// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: GPL-2.0-only
//
// The control message of swarm-core-toy-protocol.cc (#102). No ns-3 in here: a
// protocol keeps its wire format in its simulator-free core (org rule 3), and
// its adapter turns the bytes into packets. test/swarm-core-test-suite.cc has
// the roundtrip and malformed-input tests every wire format needs.
#ifndef SWARM_CORE_TOY_MESSAGE_H
#define SWARM_CORE_TOY_MESSAGE_H

#include "ns3/swarm-types.h"
#include "ns3/swarm-wire.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

namespace toy {

// The control kinds.
constexpr std::uint8_t kRequest = 1;
constexpr std::uint8_t kReply = 2;

/// The one control message: version, kind, origin, target, seq.
struct Message {
    static constexpr std::uint8_t kVersion = 1;
    static constexpr std::uint32_t kSize = 14;
    std::uint8_t kind = kRequest;
    swarm::core::NodeAddress origin = swarm::core::kInvalidAddress;  ///< who asked
    swarm::core::NodeAddress target = swarm::core::kInvalidAddress;  ///< who is looked for
    std::uint32_t seq = 0;  ///< the origin's request number

    std::array<std::uint8_t, kSize> Encode() const {
        swarm::core::FixedWireWriter<kSize> w;
        w.version(kVersion);
        w.u8(kind);
        w.i32(origin);
        w.i32(target);
        w.u32(seq);
        std::array<std::uint8_t, kSize> out{};
        std::ranges::copy(w.bytes(), out.begin());
        return out;
    }

    /// False for anything that is not exactly one well-formed message.
    static bool Decode(std::span<const std::uint8_t> bytes, Message& m) {
        swarm::core::WireReader r(bytes);
        r.expectVersion(kVersion);
        m.kind = r.u8();
        m.origin = r.i32();
        m.target = r.i32();
        m.seq = r.u32();
        return r.atEnd() && (m.kind == kRequest || m.kind == kReply);
    }
};

}  // namespace toy

#endif  // SWARM_CORE_TOY_MESSAGE_H
