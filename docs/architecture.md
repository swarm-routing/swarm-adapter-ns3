# Architecture

How swarm-adapter-ns3 is built: its layers, the ports between them, and which class
does what. For someone about to read or change the code. Where it sits in
the org: [the org's architecture](https://github.com/swarm-routing/.github/blob/main/docs/architecture.md).

## Layers

```mermaid
flowchart TB
    host["ns-3: Ipv4, sockets, WifiNetDevice, EnergySource, MobilityModel, Simulator"] --> glue["model/ + helper/ (this repository, GPL-2.0-only)"]
    glue -->|ports| core["swarm-core's core/: swarm::core primitives, ports, router observer"]
    proto["a protocol's ns-3 adapter (ARA, BeeAdHoc, AntHocNet, ...)"] -->|derives SwarmRoutingBase| glue
    proto -->|its own core/| core
```

- **swarm-core's `core/`** ([swarm-routing/swarm-core](https://github.com/swarm-routing/swarm-core),
  `MIT OR GPL-2.0-only`) holds the simulator-free primitives and the port
  interfaces (`IClock`, `IRng`, `ITimerScheduler`, `INeighborProvider`,
  `ILinkState`, `ILinkQuality`, `IEnergy`, `IEnergyProvider`,
  `ILocationProvider`, `IRouterObserver`). It reaches nothing of ns-3.
  This repository has no `core/`: the release `swarm-core.lock` names is
  fetched and linked `PUBLIC` (golden rule 10).
- **This module** is the only code that includes `ns3/*` for those ports.
  It implements each port on an ns-3 interface and adds the cross-layer glue.
  It holds no protocol decision rule (golden rule 11).
- **A protocol's adapter** derives from `SwarmRoutingBase`, calls its own
  core, and returns the core's `RouteDecision`s through `Execute`.

## Classes and ports

The class pages are generated from the headers and published at
[the class documentation](https://swarm-routing.github.io/swarm-adapter-ns3/api/).

| Class or port | File | What it does | Concept |
|---|---|---|---|
| [`ns3::SwarmRoutingBase`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1SwarmRoutingBase.html) | [`model/swarm-routing-base.h`](../model/swarm-routing-base.h) | The `Ipv4RoutingProtocol` a protocol derives from: sockets, deferred route, previous-hop tag, `Execute` of a `RouteDecision`, node lifecycle hooks, the peer map, the `IRouterObserver` as trace sources. | [AntHocNet for NS-3](https://doi.org/10.5281/zenodo.20981979), its `adaptive-routing-base` |
| [`ns3::SwarmPrevHopTag`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1SwarmPrevHopTag.html) | [`model/swarm-routing-base.h`](../model/swarm-routing-base.h) | Packet tag that carries the previous hop to the next node. | [AntHocNet for NS-3](https://doi.org/10.5281/zenodo.20981979) |
| [`ns3::DeferredPacketQueue`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1DeferredPacketQueue.html) | [`model/swarm-deferred-packet-queue.h`](../model/swarm-deferred-packet-queue.h) | Bounded queue of data packets waiting for a route: `MaxPackets`, `MaxAge`, hold classes, drop accounting. | ns-3 AODV's buffer limits |
| [`ns3::SwarmClock`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1SwarmClock.html) | [`model/swarm-ns3-ports.h`](../model/swarm-ns3-ports.h) | Carries out `IClock` on `Simulator::Now()`. | [ns-3](https://doi.org/10.1007/978-3-642-12331-3_2) |
| [`ns3::SwarmRng`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1SwarmRng.html) | [`model/swarm-ns3-ports.h`](../model/swarm-ns3-ports.h) | Carries out `IRng` on an ns-3 random stream (`AssignStreams` pins it; org rule 5). | [ns-3](https://doi.org/10.1007/978-3-642-12331-3_2) |
| [`ns3::SwarmTimerScheduler`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1SwarmTimerScheduler.html) | [`model/swarm-ns3-ports.h`](../model/swarm-ns3-ports.h) | Carries out `ITimerScheduler` on `Simulator::Schedule`. | [ns-3](https://doi.org/10.1007/978-3-642-12331-3_2) |
| [`ns3::SwarmEnergyProvider`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1SwarmEnergyProvider.html) | [`model/swarm-ns3-ports.h`](../model/swarm-ns3-ports.h) | Carries out `IEnergyProvider` over an `IEnergy`. | |
| [`ns3::NullLinkState`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1NullLinkState.html), [`ns3::NullLinkQuality`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1NullLinkQuality.html), [`ns3::NullEnergy`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1NullEnergy.html), [`ns3::NullNeighborProvider`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1NullNeighborProvider.html) | [`model/swarm-ns3-ports.h`](../model/swarm-ns3-ports.h) | The port a node gets when no monitor is installed: `ILinkState`, `ILinkQuality`, `IEnergy`, `INeighborProvider` that report nothing. | |
| [`ns3::WifiLinkMonitor`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1WifiLinkMonitor.html) | [`model/swarm-wifi-link-monitor.h`](../model/swarm-wifi-link-monitor.h) | Carries out `ILinkState` and `ILinkQuality` from the Wi-Fi device's trace sources; a retry-limit drop is a `LinkFailure`. | [AntHocNet for NS-3](https://doi.org/10.5281/zenodo.20981979), `MacServiceAlpha` |
| [`ns3::IslLinkMonitor`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1IslLinkMonitor.html) (experimental) | [`model/swarm-isl-link-monitor.h`](../model/swarm-isl-link-monitor.h) | Carries out `INeighborProvider` and `ILinkState` on point-to-point links, so the neighbour comes from link state, not hello. | #4 |
| [`ns3::EnergyMetricHook`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1EnergyMetricHook.html) | [`model/swarm-energy-metric-hook.h`](../model/swarm-energy-metric-hook.h) | Carries out `IEnergy` from an `EnergySource`'s `RemainingEnergy` trace. | |
| [`ns3::MobilityLocationProvider`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1MobilityLocationProvider.html) (experimental) | [`model/swarm-mobility-location-provider.h`](../model/swarm-mobility-location-provider.h) | Carries out `ILocationProvider` from the node's `MobilityModel`, read-only. | |
| [`ns3::BufferWireWriter`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1BufferWireWriter.html), `ReadWireBytes` | [`model/swarm-wire-buffer.h`](../model/swarm-wire-buffer.h) | Writes and reads swarm-core's wire format straight into and out of an ns-3 `Buffer`. | |
| `ns3::kSwarmCoreApiVersion`, `ns3::SwarmCoreSeed` | [`model/swarm-core.h`](../model/swarm-core.h) | The API version a build has; the seed helper the determinism gate uses. | |
| [`ns3::SwarmRoutingHelper`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1SwarmRoutingHelper.html), [`ns3::SwarmMonitorHelper`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1SwarmMonitorHelper.html) | [`helper/swarm-routing-helper.h`](../helper/swarm-routing-helper.h) | One-call install of a protocol and its monitors, `AssignStreams`, `CollectStats` into `SwarmRoutingStats`. | |
| [`ns3::SwarmLifecycleHelper`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1SwarmLifecycleHelper.html) | [`helper/swarm-lifecycle-helper.h`](../helper/swarm-lifecycle-helper.h) | Scripts shutdown, crash and restart (and the Ipv4 and Wi-Fi radio state) the same for every protocol; #43, #288. | |

The monitors are node-level objects aggregated to the node; they read trace
sources only. `SwarmRoutingBase` hands out the aggregated monitor as the port,
or a null port when none is installed, so a protocol core never tests for one.

## Data flow

One data packet with no route, then the route found:

```mermaid
sequenceDiagram
    participant App as Application
    participant B as SwarmRoutingBase
    participant Q as DeferredPacketQueue
    participant C as protocol core (swarm::core)
    participant M as WifiLinkMonitor
    App->>B: RouteOutput / RouteInput (no next hop)
    B->>Q: Enqueue (hold class, MaxAge)
    B->>C: the core's data-packet handler, through the ports
    C-->>B: RouteDecision (send an ant, hold)
    B->>B: Execute: broadcast or unicast the control packet
    C-->>B: route learned
    B->>Q: Release(dst), then Requeue once for packets still without a next hop
    B->>App: forwarded data
    M-->>B: LinkFailure (retry limit) -> core's link-down input
```

`Execute` carries out the decisions that need no data packet in hand: a
control `Unicast` or `Broadcast`, `DiscardPending` and `None`. For `Queue`,
`Deliver` and `Drop`, which are about the data packet `RouteInput` holds, it
returns `false` and the protocol's adapter handles them there.

Three observation paths, kept apart:

- `SwarmRoutingBase`'s trace sources `ControlTx`, `ControlRx`,
  `RouteChanged`, `DataDecision` and `StateSize` report what the core's
  `IRouterObserver` calls. A sink on them must not call the node's routing
  protocol (`RouteInput`, `RouteOutput` or its own methods), not even to read,
  nor send a packet from that node: the core may be in the middle of a change,
  and a read may age or expire its tables. Use `Simulator::ScheduleNow` for
  that. `Shutdown`, `Crash` and `Start` are the exception: they may be called
  directly. That gives no clean cut: a last control packet or decision of the
  old life may still leave, and state just cleared may get one stale entry. For
  a clean cut, schedule these too, with `Simulator::ScheduleNow`.
- `Lifecycle` is emitted by the base itself during shutdown, crash and start,
  not through `IRouterObserver`.
- `SwarmRoutingHelper::CollectStats` does not read trace sources: it calls
  each protocol's `GetRouterStats()` and merges the counter snapshots, per
  node and in total.

## Wire format

None of its own. The control headers are each protocol's; the codec
(`WireWriter`, `WireReader`, fail-closed, version byte; golden rule 3) is
swarm-core's. `BufferWireWriter` and `ReadWireBytes`
([`model/swarm-wire-buffer.h`](../model/swarm-wire-buffer.h)) only move those
bytes into and out of an ns-3 `Buffer`, never reading past its size.

## Decisions

- [ADR-0001](adr/0001-record-architecture-decisions.md): record architecture decisions.
- [ADR-0002](adr/0002-node-address-is-an-opaque-node-id.md): a node address is an opaque 32-bit node id; the host maps addresses to it.
- [ADR-0003](adr/0003-forward-data-in-user-space-off-ns3.md): off ns-3, data is forwarded in user space through an overlay device.
- [api-policy.md](api-policy.md): what the API is and how it is deprecated; [adopters.md](adopters.md): which protocol uses which piece.
