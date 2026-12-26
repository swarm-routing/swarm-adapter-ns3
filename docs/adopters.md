# Who uses what

swarm-core holds only what two or more protocols share (golden rule 11 in
[AGENTS.md](../AGENTS.md)). This page records which protocol uses which piece,
so a piece with fewer than two users is visible before v1.0.0 freezes the API
([api-policy.md](api-policy.md), #83).

The table is **generated** from each protocol repository's `main` by
[`tools/checks/adopters.py`](../tools/checks/adopters.py) (#161): a ✓ links the
first file, in path order, that names the piece in its code. Never edit it by
hand; `make adopters` regenerates it. A protocol changes its pieces in its own
repository, so the weekly `adopters` workflow compares the table with the
protocols and keeps one `[adopters] N change(s)` issue here while they differ.
The script searches the text and does not compile it, so a missed or an extra
user is possible: open the linked file before a decision rests on a row.
The `core/` paths below are swarm-routing/swarm-core's since #231 (the
primitives' home); this module passes them on to every module that links
`${libswarm-core}`.

<!-- adopters:begin (tools/checks/adopters.py generate; do not edit) -->
| Piece | What it is for | ARA | BeeAdHoc | Termite | HOPNET | AntHocNet | Users |
|---|---|---|---|---|---|---|---|
| `RouteDecision` (`core/swarm-route-decision.h`) | The contract between a protocol's core and its adapter: the core returns decisions (forward, hold, drop, send an ant), the adapter only carries them out | [✓](https://github.com/swarm-routing/ARA/blob/main/core/ara-router.cc) | [✓](https://github.com/swarm-routing/BeeAdHoc/blob/main/core/beeadhoc-router.cc) | [✓](https://github.com/swarm-routing/Termite/blob/main/core/termite-router.cc) | [✓](https://github.com/swarm-routing/HOPNET/blob/main/core/hopnet-interzone.cc) | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/core/include/anthocnet/core/route_decision.h) | 5 |
| Ports: `IClock`, `IRng`, `ITimerScheduler`, `INeighborProvider` (`core/swarm-ports.h`) | Time, randomness, timers and neighbours without a simulator, which keeps every core deterministic and testable alone | [✓](https://github.com/swarm-routing/ARA/blob/main/core/ara-router.cc) | [✓](https://github.com/swarm-routing/BeeAdHoc/blob/main/core/beeadhoc-forager.cc) | [✓](https://github.com/swarm-routing/Termite/blob/main/core/termite-router.cc) | [✓](https://github.com/swarm-routing/HOPNET/blob/main/core/hopnet-intrazone.h) | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/core/include/anthocnet/core/ports.h) | 5 |
| `IRouterObserver` (`core/swarm-observer.h`) | The same internal metrics from every protocol: control traffic by kind, route changes, data decisions, state size | [✓](https://github.com/swarm-routing/ARA/blob/main/core/ara-ant.h) | [✓](https://github.com/swarm-routing/BeeAdHoc/blob/main/core/beeadhoc-forager.cc) | [✓](https://github.com/swarm-routing/Termite/blob/main/core/termite-packet.h) | [✓](https://github.com/swarm-routing/HOPNET/blob/main/core/hopnet-ant.cc) | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/core/include/anthocnet/core/ports.h) | 5 |
| `WireWriter`, `WireReader`, `FixedWireWriter` (`core/swarm-wire.h`) | Versioned, bounds-checked little-endian headers (org golden rule 3) | [✓](https://github.com/swarm-routing/ARA/blob/main/core/ara-ant.cc) | [✓](https://github.com/swarm-routing/BeeAdHoc/blob/main/core/beeadhoc-scout.cc) | [✓](https://github.com/swarm-routing/Termite/blob/main/core/termite-packet.cc) | [✓](https://github.com/swarm-routing/HOPNET/blob/main/core/hopnet-ant.cc) | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/core/src/ant_message_codec.cpp) | 5 |
| `Envelope` (`core/swarm-envelope.h`) | The common header that names the protocol of a control packet | – | – | – | – | – | 0 |
| `DedupHistory` (`core/swarm-dedup-history.h`) | Bounded duplicate suppression, optional entry lifetime | [✓](https://github.com/swarm-routing/ARA/blob/main/core/ara-router.h) | [✓](https://github.com/swarm-routing/BeeAdHoc/blob/main/core/beeadhoc-router.h) | – | [✓](https://github.com/swarm-routing/HOPNET/blob/main/core/hopnet-interzone.h) | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/core/include/anthocnet/core/ant_router_logic.h) | 4 |
| `PheromoneTable` (`core/swarm-pheromone-table.h`) | Per-destination pheromone rows, best entry, evaporation with ages (#124) | [✓](https://github.com/swarm-routing/ARA/blob/main/core/ara-router.h) | – | [✓](https://github.com/swarm-routing/Termite/blob/main/core/termite-router.cc) | [✓](https://github.com/swarm-routing/HOPNET/blob/main/core/hopnet-intrazone-table.h) | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/core/include/anthocnet/core/pheromone_table.h) | 4 |
| Roulette selection, `evaporationFactor` (`core/swarm-selection.h`) | Probabilistic next-hop choice and decay | [✓](https://github.com/swarm-routing/ARA/blob/main/core/ara-router.cc) | – | [✓](https://github.com/swarm-routing/Termite/blob/main/core/termite-router.cc) | [✓](https://github.com/swarm-routing/HOPNET/blob/main/core/hopnet-intrazone.cc) | – | 3 |
| `det::pow`, `det::exp` (`core/swarm-det-math.h`) | Mathematics with the same bits on every platform | – | – | [✓](https://github.com/swarm-routing/Termite/blob/main/core/termite-router.cc) | – | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/core/include/anthocnet/core/link_metric.h) | 2 |
| `VisitedPath` (`core/swarm-visited-path.h`) | The bounded path an ant carries, with back-times (#125) | – | – | – | [✓](https://github.com/swarm-routing/HOPNET/blob/main/core/hopnet-ant.h) | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/core/include/anthocnet/core/visited_path.h) | 2 |
| Link seam: `ILinkMetric`, `ILinkState`, `ILinkQuality` (`core/swarm-link-metric.h`, `core/swarm-ports.h`) | A link's cost, MAC state and signal, whatever measures them | – | – | – | [✓](https://github.com/swarm-routing/HOPNET/blob/main/core/hopnet-intrazone.h) | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/core/include/anthocnet/core/link_metric.h) | 2 |
| Energy ports: `IEnergy`, `IEnergyProvider` (`core/swarm-ports.h`) | A node's battery without a simulator | – | [✓](https://github.com/swarm-routing/BeeAdHoc/blob/main/core/beeadhoc-router.cc) | – | – | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/core/include/anthocnet/core/ports.h) | 2 |
| `EnergyMetric` (`core/swarm-energy-metric.h`) | Battery-aware link cost (1 / residual energy per hop) | – | – | – | – | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/core/include/anthocnet/core/link_metric.h) | 1 |
| `FuzzyMetric` (`core/swarm-fuzzy-metric.h`, #3), experimental | Fuzzy delay × stability link quality | – | – | – | – | – | 0 |
| `ILocationProvider`, `ILocationService` (`core/swarm-location.h`), `MobilityLocationProvider` (`model/swarm-mobility-location-provider.h`, #232), experimental | A node's position, and the ns-3 one from its `MobilityModel` | – | – | – | – | – | 0 |
| `SwarmRoutingBase` (`model/swarm-routing-base.h`) | ns-3 adapter base: sockets, held packets, previous hop, node lifecycle, observer trace sources | [✓](https://github.com/swarm-routing/ARA/blob/main/ns3/model/ara-routing-protocol.cc) | [✓](https://github.com/swarm-routing/BeeAdHoc/blob/main/ns3/model/beeadhoc-routing-protocol.cc) | [✓](https://github.com/swarm-routing/Termite/blob/main/ns3/model/termite-routing-protocol.cc) | [✓](https://github.com/swarm-routing/HOPNET/blob/main/ns3/model/hopnet-routing-protocol.cc) | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/ns3/anthocnet/model/anthocnet-routing-protocol.cc) | 5 |
| `SwarmRoutingHelper`, `SwarmMonitorHelper` (`helper/swarm-routing-helper.h`) | One-call install of a protocol and its monitors, streams and statistics | [✓](https://github.com/swarm-routing/ARA/blob/main/ns3/helper/ara-helper.cc) | [✓](https://github.com/swarm-routing/BeeAdHoc/blob/main/ns3/helper/beeadhoc-helper.cc) | [✓](https://github.com/swarm-routing/Termite/blob/main/ns3/helper/termite-helper.cc) | [✓](https://github.com/swarm-routing/HOPNET/blob/main/ns3/helper/hopnet-helper.cc) | – | 4 |
| ns-3 ports: `SwarmClock`, `SwarmRng`, `SwarmTimerScheduler`, the null ports (`model/swarm-ns3-ports.h`) | swarm-core's ports on ns-3's clock, random streams and events | [✓](https://github.com/swarm-routing/ARA/blob/main/ns3/model/ara-routing-protocol.cc) | [✓](https://github.com/swarm-routing/BeeAdHoc/blob/main/ns3/model/beeadhoc-routing-protocol.cc) | [✓](https://github.com/swarm-routing/Termite/blob/main/ns3/model/termite-routing-protocol.cc) | [✓](https://github.com/swarm-routing/HOPNET/blob/main/ns3/model/hopnet-routing-protocol.cc) | through the base | 5 |
| `BufferWireWriter`, `ReadWireBytes` (`model/swarm-wire-buffer.h`, #46) | The core's wire format straight into and out of an ns-3 `Buffer` | [✓](https://github.com/swarm-routing/ARA/blob/main/ns3/model/ara-header.cc) | [✓](https://github.com/swarm-routing/BeeAdHoc/blob/main/ns3/model/beeadhoc-header.cc) | [✓](https://github.com/swarm-routing/Termite/blob/main/ns3/model/termite-header.cc) | – | – | 3 |
| `DeferredPacketQueue` (`model/swarm-deferred-packet-queue.h`) | Packets waiting for a route, with hold classes (#126) | [✓](https://github.com/swarm-routing/ARA/blob/main/ns3/model/ara-routing-protocol.cc) | [✓](https://github.com/swarm-routing/BeeAdHoc/blob/main/ns3/model/beeadhoc-routing-protocol.cc) | [✓](https://github.com/swarm-routing/Termite/blob/main/ns3/model/termite-routing-protocol.cc) | through the base | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/ns3/anthocnet/model/anthocnet-routing-protocol.cc) | 5 |
| `WifiLinkMonitor` (`model/swarm-wifi-link-monitor.h`) | Link breaks from Wi-Fi retry-limit drops, `OnTxFailure` (#128) | through the helper | through the helper | through the helper | through the helper | [✓](https://github.com/swarm-routing/AntHocNet/blob/main/ns3/anthocnet/model/anthocnet-routing-protocol.cc) | 5 |
| `EnergyMetricHook` (`model/swarm-energy-metric-hook.h`) | `IEnergy` from an ns-3 `EnergySource` | – | – | – | – | – | 0 |
| `IslLinkMonitor` (`model/swarm-isl-link-monitor.h`, #4), experimental | Inter-satellite links without hello | – | – | – | – | – | 0 |
| `SwarmLifecycleHelper` (`helper/swarm-lifecycle-helper.h`, #43) | Scripted shutdown, crash and restart, the same for every arm | [tests](https://github.com/swarm-routing/ARA/blob/main/ns3/test/ara-test-suite.cc) | [tests](https://github.com/swarm-routing/BeeAdHoc/blob/main/ns3/test/beeadhoc-test-suite.cc) | [tests](https://github.com/swarm-routing/Termite/blob/main/ns3/test/termite-test-suite.cc) | [tests](https://github.com/swarm-routing/HOPNET/blob/main/ns3/test/hopnet-test-suite.cc) | – | 4 |
| Testbench (`core/testbench/swarm-testbench.h`, #15) | A protocol core's trends tested without ns-3 | [tests](https://github.com/swarm-routing/ARA/blob/main/core/test/test-contract.cc) | [tests](https://github.com/swarm-routing/BeeAdHoc/blob/main/core/test/beeadhoc-testbench-node.h) | [tests](https://github.com/swarm-routing/Termite/blob/main/core/test/test-contract.cc) | [tests](https://github.com/swarm-routing/HOPNET/blob/main/core/test/hopnet-bench-node.h) | [tests](https://github.com/swarm-routing/AntHocNet/blob/main/core/tests/test_swarm_contract.cpp) | 5 |
<!-- adopters:end -->

"through the base" means the protocol uses the piece only through
`SwarmRoutingBase`, which owns one. "through the helper" means its helper
derives from `SwarmRoutingHelper`, whose `Install` puts the monitor on every
node it applies to (`EnergyMetricHook` counts only when the protocol also reads
`IEnergy`). Both count as a user. "tests" is a use in the protocol's tests or
benchmarks, counted only for the pieces made for them (below).

AntHocNet's port onto swarm-core (swarm-routing/AntHocNet#1019, #14) is done:
its slices S0–S11 are in its `main`. It keeps its own next-hop selection and
its own ns-3 helper, so those rows stay empty for it.

`SwarmLifecycleHelper` switches radios too (#288): a crash turns every Wi-Fi
radio of the node off (`WifiPhy::SetOffMode`) and empties its MAC queues, so
its neighbours see a lost link (the retry limit, `WifiLinkMonitor`'s
`LinkFailure`, `OnDataUndelivered`, a stock protocol's link-layer feedback);
a shutdown turns them off 100 ms after the latest lifecycle operation on the
node, so its leaving control goes out; a start turns them on before the
interfaces come up. A radio that is sending goes off when that frame ends, so
the frame on the air completes (#384; ns-3 aborts otherwise,
[NS3-007](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-wifi-off-mid-tx.md)).
Before #288 the radio stayed on and kept acknowledging,
so crash results on Wi-Fi from an earlier release differ: compare crash
scenarios only within one release.

`Start`, `Shutdown`, `Crash` and `SwarmLifecycleHelper::Apply` called directly
from inside a callback of this module (#381, #384):

- Promised: the simulation does not abort, and a start asked during the
  teardown takes effect once that is complete.
- Not specified: what the interrupted call still does. A last control packet or
  decision of the old life may leave, and state just cleared may get one stale
  entry. A scenario that needs a clean cut schedules the call with
  `Simulator::ScheduleNow`, at the same simulated time.
- From a trace source or listener of ns-3's own Wi-Fi PHY and MAC, always
  schedule `Apply`: it switches the radio off in the middle of ns-3's work, and
  ns-3 then aborts (in `PhyTxBegin`, `PhyRxBegin` or the MAC queue's `Enqueue`,
  for example).

## Pieces without two users

Counting rule: a protocol counts as a user when its `core/` or `ns3/` uses
the piece, without their tests, benchmarks and examples. The test and
benchmark tools are the exception: the testbench and `SwarmLifecycleHelper`
exist for tests and benchmarks, so their users are counted from those. The
comparison benchmark that runs `SwarmLifecycleHelper` for every protocol moved
to swarm-routing/ns3-tools (`ns3/routing-bench`), which the table does not
read, so its row shows only a protocol's own use.

`FuzzyMetric` and `IslLinkMonitor` (with `SwarmRoutingBase`'s
`IslHelloSuppression`, `OnLinkUp`, `BeaconSuppressed` and
`IsLinkStateNeighbor`) have no protocol user yet. They are **experimental**,
outside the 1.0 SemVer promise ([api-policy.md](api-policy.md)
"Experimental", #160, maintainer decision 2026-11-15): kept, not deprecated,
and whether a second protocol adopts each is decided in a release after
1.0.0. AntHocNet has no fuzzy metric to port; its inline ISL code is where
`IslLinkMonitor` came from (#3, #4).

`Envelope`, `EnergyMetric` and `EnergyMetricHook` are below two users too, and
frozen: the first two in swarm-core's API, the hook in this module's. Marking
a frozen item experimental is a breaking change, so what remains for a piece
no second protocol adopts is deprecation, in a minor release, by the two-step
rule in [api-policy.md](api-policy.md).
