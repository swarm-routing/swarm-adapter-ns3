# Configuration

Every parameter of swarm-adapter-ns3: its default, its unit, where the default comes
from and how to change it. For someone reproducing a result or tuning a
scenario. The module is an ns-3 contrib module (`swarm-core`), so every
parameter is an ns-3 attribute registered by a `TypeId` in `model/`; the list
is checked against the code by the `standard` area of
`swarm-routing/.github` `tools/docs-review/check_docs.py`, and the API record
([api-surface.txt](api-surface.txt)) names each `TypeId`.

## How to set a parameter

An attribute is set as an ns-3 default, before the object is created, or on
the object after (`SwarmRoutingHelper::Install` creates them):

```cpp
Config::SetDefault("ns3::DeferredPacketQueue::MaxPackets", UintegerValue(128));
Config::SetDefault("ns3::SwarmRoutingBase::PurgeInterval", TimeValue(MilliSeconds(250)));
// or per object, by its Ptr
queue->SetAttribute("MaxAge", TimeValue(Seconds(10)));
```

or, in a program that calls `CommandLine::Parse`, as an ns-3 default on the
command line: `--ns3::DeferredPacketQueue::MaxAge=10s`.

The "Source" column is the paper, the issue or the implementation reason the
default stands on. `AntHocNet for NS-3` is
[10.5281/zenodo.20981979](https://doi.org/10.5281/zenodo.20981979), whose
`adaptive-routing-base` and monitors the glue derives from; `AODV` is ns-3's
own `src/aodv` default, which this module matches so protocols buffer alike.

## Deferred packet queue

`ns3::DeferredPacketQueue` ([`model/swarm-deferred-packet-queue.h`](../model/swarm-deferred-packet-queue.h)):
the data packets held while a route is looked for.

| Name | Type | Default | Unit | Range | Source | Set by |
|---|---|---|---|---|---|---|
| `MaxPackets` ([`model/swarm-deferred-packet-queue.cc`](../model/swarm-deferred-packet-queue.cc)) | `uint32_t` | `64` | packets | >= 1 | ns-3 AODV's default, so protocols buffer alike (org rule 7: the queue is bounded) | `ns3::DeferredPacketQueue::MaxPackets` |
| `MaxAge` ([`model/swarm-deferred-packet-queue.cc`](../model/swarm-deferred-packet-queue.cc)) | `Time` | `30 s` | s | >= 0 s | ns-3 AODV's default | `ns3::DeferredPacketQueue::MaxAge` |
| `RearmOnEnqueue` ([`model/swarm-deferred-packet-queue.cc`](../model/swarm-deferred-packet-queue.cc)) | `bool` | `false` | none | `true`, `false` | AntHocNet's `QueueTimeout` is the `true` behaviour (#126); `false` counts `MaxAge` from the first enqueue | `ns3::DeferredPacketQueue::RearmOnEnqueue` |

## SwarmRoutingBase

`ns3::SwarmRoutingBase` ([`model/swarm-routing-base.h`](../model/swarm-routing-base.h)):
the base every protocol's routing class derives from. A protocol's own
attributes sit on its class; these are inherited by every derived `TypeId`.

| Name | Type | Default | Unit | Range | Source | Set by |
|---|---|---|---|---|---|---|
| `DeferredQueue` ([`model/swarm-routing-base.cc`](../model/swarm-routing-base.cc)) | `Ptr<DeferredPacketQueue>` | a queue created by the constructor with the defaults above | none | any `DeferredPacketQueue` | implementation choice: one queue per routing object, bounded by its own attributes | `ns3::SwarmRoutingBase::DeferredQueue` |
| `PurgeInterval` ([`model/swarm-routing-base.cc`](../model/swarm-routing-base.cc)) | `Time` | `500 ms` | ms | >= 1 ms | AntHocNet's adaptive `RoutingBase` ([AntHocNet for NS-3](https://doi.org/10.5281/zenodo.20981979)) | `ns3::SwarmRoutingBase::PurgeInterval` |
| `PeriodicPurge` ([`model/swarm-routing-base.cc`](../model/swarm-routing-base.cc)) | `bool` | `true` | none | `true`, `false` | #166: `false` reproduces AntHocNet's own pending queue, which purged only on use | `ns3::SwarmRoutingBase::PeriodicPurge` |
| `IslHelloSuppression` ([`model/swarm-routing-base.cc`](../model/swarm-routing-base.cc)) | `bool` | `false` | none | `true`, `false` | #4 (inter-satellite links learn their peer from link state); off so shared media and existing scenarios keep their beacons | `ns3::SwarmRoutingBase::IslHelloSuppression` |
| `MaxPeerRoutes` ([`model/swarm-routing-base.cc`](../model/swarm-routing-base.cc)) | `uint32_t` | `1024` | entries | >= 1 | #127; implementation choice: a bound on the peer map (org rule 7) | `ns3::SwarmRoutingBase::MaxPeerRoutes` |

## Link monitors

`ns3::WifiLinkMonitor` ([`model/swarm-wifi-link-monitor.h`](../model/swarm-wifi-link-monitor.h))
and `ns3::IslLinkMonitor` ([`model/swarm-isl-link-monitor.h`](../model/swarm-isl-link-monitor.h)).

| Name | Type | Default | Unit | Range | Source | Set by |
|---|---|---|---|---|---|---|
| `ServiceTimeAlpha` on `WifiLinkMonitor` ([`model/swarm-wifi-link-monitor.cc`](../model/swarm-wifi-link-monitor.cc)) | `double` | `0.9` | none | 0 to 1 | AntHocNet's `MacServiceAlpha` ([AntHocNet for NS-3](https://doi.org/10.5281/zenodo.20981979)) | `ns3::WifiLinkMonitor::ServiceTimeAlpha` |
| `MaxNeighbors` ([`model/swarm-wifi-link-monitor.cc`](../model/swarm-wifi-link-monitor.cc)) | `uint32_t` | `256` | neighbours | >= 1 | implementation choice: a bound on the per-neighbour SINR and IP table (org rule 7) | `ns3::WifiLinkMonitor::MaxNeighbors` |
| `ServiceTimeAlpha` on `IslLinkMonitor` ([`model/swarm-isl-link-monitor.cc`](../model/swarm-isl-link-monitor.cc)) | `double` | `0.9` | none | 0 to 1 | AntHocNet's `MacServiceAlpha` ([AntHocNet for NS-3](https://doi.org/10.5281/zenodo.20981979)) | `ns3::IslLinkMonitor::ServiceTimeAlpha` |
| `TrustAfterFailure` ([`model/swarm-isl-link-monitor.cc`](../model/swarm-isl-link-monitor.cc)) | `bool` | `false` | none | `true`, `false` | #4, the ISL seam gate: after one failure, hello must come back before link state alone is trusted | `ns3::IslLinkMonitor::TrustAfterFailure` |

`EnergyMetricHook` and `MobilityLocationProvider` register no attribute.

## Build arguments

Not ns-3 attributes; they change what is built ([README](../README.md),
[development.md](development.md)).

| Name | Type | Default | Unit | Range | Source | Set by |
|---|---|---|---|---|---|---|
| `SWARM_CORE_DIR` ([`CMakeLists.txt`](../CMakeLists.txt)) | path | unset: the release `swarm-core.lock` names | none | a swarm-core checkout's `core/` | development only against an unreleased swarm-core; nothing committed names it | `-DSWARM_CORE_DIR=<checkout>/core` |
| `SWARM_CORE_FROM_PACKAGE` ([`CMakeLists.txt`](../CMakeLists.txt)) | `bool` | `OFF` | none | `ON`, `OFF`; `ON` takes precedence over `SWARM_CORE_DIR`, so it must be `OFF` to build on a checkout | the vcpkg port builds on the installed swarm-core package (swarm-routing/vcpkg-registry#76) | `-DSWARM_CORE_FROM_PACKAGE=ON` |

## Changing a default

A change needs its source: the paper section, the issue, or the benchmark run
that shows its effect on at least 20 seeds (golden rule 6), and the
fidelity-sheet row of the protocol that leaves its paper. A default is an API
item once it is in a registered `TypeId` ([api-policy.md](api-policy.md)):
the change is noted in the release, and a downstream protocol that pins the
old behaviour sets the attribute itself. Edit this table in the same PR; it
is the only table of defaults. The README's Configuration list repeats four
(`MaxPackets`, `MaxAge`, `PurgeInterval`, `IslHelloSuppression`): update
those values in the same PR when one of them changes.
