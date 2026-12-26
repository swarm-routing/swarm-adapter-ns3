// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: GPL-2.0-only
//
// Needs ns-3.42+ (scoped TestCase::Duration); older releases are on demand only.
//
// The ns-3 glue's cases (model/, helper/) come from swarm-glue-tests.cc. The
// primitives' own tests run in swarm-routing/swarm-core, which releases them
// (#231). The example protocol's wire format is tested here (#102).
#include "../examples/swarm-core-toy-message.h"
#include "swarm-glue-tests.h"

#include "ns3/swarm-core-module.h"
#include "ns3/random-variable-stream.h"
#include "ns3/rng-seed-manager.h"
#include "ns3/test.h"

#include <random>
#include <vector>

using namespace ns3;

namespace {

// ns-3 hands each new random variable the next stream number, so two
// variables only draw alike when their stream is pinned (as AssignStreams does).
double FirstDraw(uint32_t seed) {
    SwarmCoreSeed(seed);
    Ptr<UniformRandomVariable> u = CreateObject<UniformRandomVariable>();
    u->SetStream(1);
    return u->GetValue();
}

}  // namespace

class SwarmCoreSeedTestCase : public TestCase {
public:
    SwarmCoreSeedTestCase() : TestCase("SwarmCoreSeed: same seed same stream, other seed other") {}

private:
    void DoRun() override {
        // Frozen at v1.0.0 for all of 1.x (docs/api-policy.md): a change here is a major.
        NS_TEST_ASSERT_MSG_EQ(kSwarmCoreApiVersion, 2u, "API version, frozen at v1.0.0");
        const double a = FirstDraw(7);
        NS_TEST_ASSERT_MSG_EQ(RngSeedManager::GetSeed(), 1u, "seed is always 1");
        NS_TEST_ASSERT_MSG_EQ(RngSeedManager::GetRun(), 7u, "the run is the seed");
        NS_TEST_ASSERT_MSG_EQ(FirstDraw(7), a, "same seed, same first draw");
        NS_TEST_ASSERT_MSG_NE(FirstDraw(8), a, "another seed, another first draw");
    }
};

class ToyMessageTestCase : public TestCase {
public:
    ToyMessageTestCase() : TestCase("toy message: roundtrip, malformed input, seeded fuzz") {}

private:
    using Bytes = std::vector<uint8_t>;

    static bool Accepts(const Bytes& bytes) {
        toy::Message m;
        return toy::Message::Decode(bytes, m);
    }

    void DoRun() override {
        const toy::Message sent{toy::kReply, 0x0a010101, -2, 0x01020304};
        const auto encoded = sent.Encode();
        const Bytes good(encoded.begin(), encoded.end());
        const Bytes wire{1, 2, 1, 1, 1, 10, 0xfe, 0xff, 0xff, 0xff, 4, 3, 2, 1};
        NS_TEST_ASSERT_MSG_EQ((good == wire), true, "version, kind, then little-endian fields");

        for (std::size_t n = 0; n < good.size(); ++n) {
            NS_TEST_EXPECT_MSG_EQ(Accepts(Bytes(good.begin(), good.begin() + n)), false,
                                  "cut to " << n << " bytes");
        }
        Bytes bad = good;
        bad.push_back(0);
        NS_TEST_EXPECT_MSG_EQ(Accepts(bad), false, "a trailing byte");
        bad = good;
        bad[0] = toy::Message::kVersion + 1;
        NS_TEST_EXPECT_MSG_EQ(Accepts(bad), false, "another version");
        for (uint8_t kind : {0, 3, 255}) {
            bad = good;
            bad[1] = kind;
            NS_TEST_EXPECT_MSG_EQ(Accepts(bad), false, "unknown kind " << +kind);
        }

        // Fuzz: random bytes of random length, half of them with a valid start
        // and size. What is accepted must encode to the very same bytes.
        std::mt19937 rng(1);
        uint32_t accepted = 0;
        for (uint32_t i = 0; i < 20000; ++i) {
            Bytes bytes(i % 2 == 0 ? toy::Message::kSize : rng() % 32);
            for (uint8_t& b : bytes) {
                b = static_cast<uint8_t>(rng());
            }
            if (i % 2 == 0) {
                bytes[0] = toy::Message::kVersion;
                bytes[1] = static_cast<uint8_t>(rng() % 4);
            }
            toy::Message m;
            if (toy::Message::Decode(bytes, m)) {
                ++accepted;
                const auto again = m.Encode();
                NS_TEST_ASSERT_MSG_EQ((Bytes(again.begin(), again.end()) == bytes), true,
                                      "accepted bytes roundtrip, input " << i);
            }
        }
        NS_TEST_EXPECT_MSG_GT(accepted, 1000u, "the fuzz reaches the accepting path");
    }
};

class SwarmCoreTestSuite : public TestSuite {
public:
    SwarmCoreTestSuite() : TestSuite("swarm-core", Type::UNIT) {
        AddTestCase(new SwarmCoreSeedTestCase, TestCase::Duration::QUICK);
        AddTestCase(new ToyMessageTestCase, TestCase::Duration::QUICK);
        for (TestCase* t : swarmtest::MakeGlueTestCases()) {
            AddTestCase(t, TestCase::Duration::QUICK);
        }
        for (TestCase* t : swarmtest::MakeLifecycleReentryTestCases()) {
            AddTestCase(t, TestCase::Duration::QUICK);
        }
    }
};

static SwarmCoreTestSuite g_swarmCoreTestSuite;
