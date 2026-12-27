// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: GPL-2.0-only
//
// A small, complete routing protocol on SwarmRoutingBase: what the base needs
// from an adapter (#102). Documentation, not a protocol to compare against
// (golden rule 11). It floods and learns: with no route to D, a node broadcasts
// REQUEST(origin, D, seq); who hears it first from F learns "origin through F"
// and passes it on; D answers REPLY along those routes, and who hears that from
// F learns "D through F".
//
//   n0 - n1 - n2   80 m apart, radio range 100 m; one UDP flow n0 -> n2.
//   |    |    |    n1 crashes at 10 s and restarts at 20 s: a flow through
//   n3 - n4 - n5   it moves to n3, n4, n5.
//
//   ./ns3 run "swarm-core-toy-protocol --seed=1"
//
// CI's determinism gate runs it: the same seed prints the same bytes, another
// seed others (the seed itself is not printed).
#include "swarm-core-toy-message.h"

#include "ns3/command-line.h"
#include "ns3/double.h"
#include "ns3/inet-socket-address.h"
#include "ns3/ipv4-address-helper.h"
#include "ns3/mobility-helper.h"
#include "ns3/simulator.h"
#include "ns3/swarm-core-module.h"
#include "ns3/udp-socket-factory.h"
#include "ns3/uinteger.h"
#include "ns3/wifi-helper.h"
#include "ns3/yans-wifi-helper.h"

#include <array>
#include <iostream>
#include <map>

using namespace ns3;
using swarm::core::RouteAction;
using toy::kReply;
using toy::kRequest;
using toy::Message;

namespace {

// The control kinds' names, for the statistics' readers.
constexpr std::array<swarm::core::KindName, 2> kKinds{{{kRequest, "REQUEST"}, {kReply, "REPLY"}}};

class ToyProtocol : public SwarmRoutingBase {
public:
    static TypeId GetTypeId() {
        static TypeId tid = TypeId("ns3::SwarmToyProtocol")
                                .SetParent<SwarmRoutingBase>()
                                .AddConstructor<ToyProtocol>();
        return tid;
    }

protected:
    // The four hooks every adapter overrides.
    /// The UDP port of the control messages. The base opens the sockets.
    uint16_t ControlPort() const override { return 4243; }

    /// Asked for every data packet, at the source (`prev` is then 0.0.0.0) and
    /// at every relay. "No address" makes the base hold the packet in its
    /// bounded queue and call StartDiscovery.
    Ipv4Address SelectNextHop(Ipv4Address dst, Ipv4Address, Ipv4Address,
                              Ptr<const Packet>) override {
        auto it = m_routes.find(dst);
        return it == m_routes.end() ? Ipv4Address() : it->second;
    }

    /// Called once per held packet, so the protocol limits its own requests.
    void StartDiscovery(Ipv4Address dst) override {
        Observer().onDataDecision(ToNodeAddress(dst), RouteAction::Queue);
        const double now = Clock().now();
        std::erase_if(m_lastRequest,
                      [now](const auto& e) { return now - e.second >= kRequestInterval; });
        // Asked just now, or the bounded table (org rule 7) is full of requests
        // still running: the next held packet asks again.
        if (m_lastRequest.contains(dst) || m_lastRequest.size() >= kMaxRoutes) {
            return;
        }
        m_lastRequest[dst] = now;
        const Message m{kRequest, ToNodeAddress(MainAddress()), ToNodeAddress(dst), ++m_seq};
        m_seen.record(m.origin, m.seq);  // our own copy, when it echoes
        Send(m);
    }

    /// A control message from one-hop neighbour `from`: untrusted bytes.
    void RecvControl(Ptr<Packet> p, Ipv4Address from, Ipv4Address) override {
        std::array<uint8_t, Message::kSize> bytes{};
        Message m;
        if (p->GetSize() != bytes.size() || p->CopyData(bytes.data(), Message::kSize) == 0 ||
            !Message::Decode(bytes, m)) {
            return;
        }
        Observer().onControlReceived(m.kind, Message::kSize);
        if (m.kind == kReply) {
            Learn(ToIpv4Address(m.target), from);
            return Send(m);  // one hop closer to who asked
        }
        if (!m_seen.record(m.origin, m.seq)) {
            return;  // a copy of a request already handled
        }
        Learn(ToIpv4Address(m.origin), from);
        if (IsMyAddress(ToIpv4Address(m.target))) {
            m.kind = kReply;
            return Send(m);
        }
        // Neighbours heard the same broadcast: spread the copies out. Timers()
        // are cancelled for us at a shutdown or crash, Rng() is seeded.
        Timers().schedule(kMaxJitter * Rng().uniform(), [this, m]() { Send(m); });
    }

    // Optional hooks: the default does nothing.
    /// A data packet arrived here. True: go on (deliver or forward it).
    bool OnDataReceived(Ptr<const Packet>, const Ipv4Header& header, Ipv4Address) override {
        if (IsMyAddress(header.GetDestination())) {
            Observer().onDataDecision(ToNodeAddress(header.GetDestination()), RouteAction::Deliver);
        }
        return true;
    }

    /// A data packet leaves for the next hop SelectNextHop gave.
    void OnDataForwarded(Ptr<const Packet>, const Ipv4Header& header, Ipv4Address) override {
        Observer().onDataDecision(ToNodeAddress(header.GetDestination()), RouteAction::Unicast);
    }

    /// The MAC gave up on `neighbor` (WifiLinkMonitor): its routes are gone.
    void OnLinkFailure(Ipv4Address neighbor) override {
        std::erase_if(m_routes, [&](const auto& route) {
            if (route.second == neighbor) {
                ReportRoute(route, false);
            }
            return route.second == neighbor;
        });
    }

    /// Down (#43): forget what a real node would lose. m_seq goes on, so the
    /// neighbours do not take a request after the restart for an old one.
    void DoNodeShutdown() override { Forget(); }
    void DoNodeCrash() override { Forget(); }

private:
    static constexpr std::size_t kMaxRoutes = 64;
    static constexpr std::size_t kMaxSeen = 256;
    static constexpr double kRequestInterval = 1.0;  // seconds
    static constexpr double kMaxJitter = 0.01;       // seconds

    /// Broadcasts a REQUEST, unicasts a REPLY towards who asked: a decision
    /// as a simulator-free core would return it, carried out by Execute.
    void Send(const Message& m) {
        using Decision = swarm::core::RouteDecision<Message>;
        const bool flood = m.kind == kRequest;
        auto it = m_routes.find(ToIpv4Address(m.origin));
        if (!flood && it == m_routes.end()) {
            return;  // it arrived, or the way back is gone: the origin asks again
        }
        Execute(
            flood ? Decision::broadcast(m) : Decision::unicast(ToNodeAddress(it->second), m),
            [](const Message& msg) { return Create<Packet>(msg.Encode().data(), Message::kSize); });
        Observer().onControlSent(m.kind, flood, Message::kSize);
    }

    void Learn(Ipv4Address dst, Ipv4Address next) {
        auto it = m_routes.find(dst);
        if (IsMyAddress(dst) || (it == m_routes.end() && m_routes.size() >= kMaxRoutes)) {
            return;
        }
        // A refresh changes nothing; a new next hop is a removal and an addition.
        if (it == m_routes.end() || it->second != next) {
            if (it != m_routes.end()) {
                ReportRoute(*it, false);
            }
            ReportRoute(*m_routes.insert_or_assign(dst, next).first, true);
        }
        ReleaseDeferred(dst);  // the packets the base held for it
    }

    void ReportRoute(const std::pair<const Ipv4Address, Ipv4Address>& route, bool added) {
        Observer().onRouteChanged(ToNodeAddress(route.first), ToNodeAddress(route.second), added);
    }

    void Forget() {
        for (const auto& route : m_routes) {
            ReportRoute(route, false);  // lost with the node, so counted as removed
        }
        m_routes.clear();
        m_lastRequest.clear();
        m_seen.clear();
    }

    std::map<Ipv4Address, Ipv4Address> m_routes;  ///< ordered (org rule 5)
    std::map<Ipv4Address, double> m_lastRequest;
    swarm::core::DedupHistory m_seen{kMaxSeen};
    uint32_t m_seq = 0;
};

NS_OBJECT_ENSURE_REGISTERED(ToyProtocol);

/// Six nodes in a 3 x 2 grid on ad hoc 802.11a with a 100 m disc radio.
NetDeviceContainer GridWifi(const NodeContainer& nodes) {
    MobilityHelper mobility;
    mobility.SetPositionAllocator("ns3::GridPositionAllocator", "DeltaX", DoubleValue(80), "DeltaY",
                                  DoubleValue(80), "GridWidth", UintegerValue(3));
    mobility.Install(nodes);
    YansWifiChannelHelper channel;
    channel.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
    channel.AddPropagationLoss("ns3::RangePropagationLossModel", "MaxRange", DoubleValue(100));
    YansWifiPhyHelper phy;
    phy.SetChannel(channel.Create());
    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211a);
    return wifi.Install(phy, WifiMacHelper(), nodes);  // ad hoc is the default MAC
}

/// The UDP flow's two ends.
struct Flow {
    static constexpr uint16_t kPort = 9;
    uint32_t sent = 0;
    uint32_t received = 0;
    Time firstRx;
    void Send(Ptr<Socket> socket, Ipv4Address to) {
        socket->SendTo(Create<Packet>(100), 0, InetSocketAddress(to, kPort));
        ++sent;
    }
    void Receive(Ptr<Socket> socket) {
        while (socket->Recv()) {
            firstRx = received++ == 0 ? Simulator::Now() : firstRx;
        }
    }
};

}  // namespace

int main(int argc, char* argv[]) {
    uint32_t seed = 1;
    CommandLine cmd(__FILE__);
    cmd.AddValue("seed", "run number of the seeded streams", seed);
    cmd.Parse(argc, argv);
    SwarmCoreSeed(seed);
    NodeContainer nodes;
    nodes.Create(6);
    NetDeviceContainer devices = GridWifi(nodes);
    // One call: the IPv4 stack, the protocol and the monitors that apply.
    SwarmRoutingHelper routing("ns3::SwarmToyProtocol");
    routing.SetKindNames(kKinds);
    routing.Install(nodes);
    routing.AssignStreams(nodes, 100);
    WifiHelper::AssignStreams(devices, 1000);
    Ipv4AddressHelper addresses;
    addresses.SetBase("10.1.1.0", "255.255.255.0");
    const Ipv4Address sink = addresses.Assign(devices).GetAddress(2);
    Flow flow;
    Ptr<Socket> rx = Socket::CreateSocket(nodes.Get(2), UdpSocketFactory::GetTypeId());
    rx->Bind(InetSocketAddress(Ipv4Address::GetAny(), Flow::kPort));
    rx->SetRecvCallback(MakeCallback(&Flow::Receive, &flow));
    Ptr<Socket> tx = Socket::CreateSocket(nodes.Get(0), UdpSocketFactory::GetTypeId());
    for (uint32_t i = 0; i < 100; ++i) {
        Simulator::Schedule(Seconds(1.0 + 0.25 * i), &Flow::Send, &flow, tx, sink);
    }

    // The same script crashes and restarts a stock protocol's node too.
    SwarmLifecycleHelper life;
    life.Schedule(Seconds(10), nodes.Get(1), SwarmLifecycleOp::Crash);
    life.Schedule(Seconds(20), nodes.Get(1), SwarmLifecycleOp::Start);
    Simulator::Stop(Seconds(30));
    Simulator::Run();
    const swarm::core::RouterStats stats = SwarmRoutingHelper::CollectStats(nodes).aggregate;
    std::cout << "##FLOW## sent=" << flow.sent << " received=" << flow.received
              << " first_rx_ns=" << flow.firstRx.GetNanoSeconds() << "\n";
    for (const auto& [kind, c] : stats.control) {
        std::cout << "##CONTROL## kind=" << routing.KindName(kind) << " tx=" << c.txPackets
                  << " tx_bytes=" << c.txBytes << " rx=" << c.rxPackets << "\n";
    }
    std::cout << "##ROUTES## added=" << stats.routeAdds << " removed=" << stats.routeRemoves
              << " forwarded=" << stats.decisions(RouteAction::Unicast)
              << " held=" << stats.decisions(RouteAction::Queue)
              << " delivered=" << stats.decisions(RouteAction::Deliver) << "\n";
    Simulator::Destroy();
    return 0;
}
