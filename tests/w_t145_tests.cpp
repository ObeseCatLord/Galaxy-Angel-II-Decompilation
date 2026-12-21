// t145: art-free tests of C01160, C01758, C02076 (src/game/w_t145_small.cpp) and C00106 (src/common/w_t145_common.cpp). Each case runs
// as a guest entry (call-in thunk, registers set) and as a C++ call; the indirect callees are stubs in the test function table, the
// native callees (C00361, C00464, C06107) run for real on synthetic guest memory. Expected values are written from the instruction
// listings. g_env.ctx is restored on every path (CtxScope).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t145.h"
#include "w_t127_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
        uint64_t sxi(int32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(v)); }
    }

    // ------------------------------------------------------------------------------------------------ C01160
    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kObj = 0x00901000u, kVt = 0x00902000u, kEntries = 0x00903000u;
        constexpr int16_t kAdjust = -0x18;

        void keyCase(unsigned mask, bool guest) // bit k-1 of the mask: the table entry of key k is non-zero
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            for (uint32_t o = 0; o < 0x60u; o += 4u)
                put32(kSelf + o, 0u);
            put32(kSelf, kObj);              // one object, the other fifteen words are null
            put32(kSelf + 0x48u, kEntries);  // entry table
            put32(kSelf + 0x4cu, 1u);        // no mask on the entry values
            put32(kObj, kVt);
            put16(kVt + 0x10u, static_cast<uint16_t>(kAdjust));
            put32(kVt + 0x14u, stubAddress(0));
            for (uint32_t key = 0; key < 8u; ++key)
                put32(kEntries + 4u * key, (key >= 1u && key <= 4u && ((mask >> (key - 1u)) & 1u) != 0u) ? 0x100u + key : 0u);
            stubs().results[0] = {1u, 1u, 1u, 1u, 1u, 1u};
            const uint64_t got = invoke<&Game_WhichDispatchKey_C01160>(env, guest, kAddr_Game_WhichDispatchKey_C01160, gptr<void>(kSelf));
            // the listing asks the keys 1, 2, 4, 3 and stops at the first non-zero answer (an entry that is zero answers 0 without a call;
            // the stub of a non-zero entry answers 1)
            const unsigned keys[4] = {1, 2, 4, 3};
            const int32_t answers[4] = {0, 2, 1, 3};
            int32_t want = -1;
            std::vector<unsigned> asked;
            for (unsigned i = 0; i < 4u; ++i)
                if (((mask >> (keys[i] - 1u)) & 1u) != 0u)
                {
                    asked.push_back(keys[i]);
                    want = answers[i];
                    break;
                }
            GA2T_CHECK(got == sxi(want));
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == asked.size());
            for (size_t i = 0; i < asked.size() && i < seen.size(); ++i)
            {
                GA2T_CHECK(seen[i].a0 == sx(kObj + static_cast<uint32_t>(static_cast<int32_t>(kAdjust))));
                GA2T_CHECK(seen[i].a1 == 0x100u + asked[i]);
                GA2T_CHECK(seen[i].sp == kStack - 0x20u - 0x40u - kCalloutGap);
            }
            // the frame of C01160 (0x20): s0 +0, s1 +8, ra +0x10
            GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW145WhichDispatchKey()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        for (bool guest : {true, false})
            for (unsigned mask = 0; mask < 16u; ++mask)
                keyCase(mask, guest);
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW145WhichDispatchKey);

    // ------------------------------------------------------------------------------------------------ C01758
    namespace
    {
        constexpr uint32_t kOwnerA = 0x00921000u, kOwnerB = 0x00922000u, kSlotsA = 0x00923000u, kSlotsB = 0x00924000u;
        constexpr uint32_t kObjects = 0x00930000u, kTables = 0x00940000u;
        constexpr uint32_t objectOf(unsigned k) { return kObjects + 0x100u * k; }
        constexpr uint32_t tableOf(unsigned k) { return kTables + 0x40u * k; }
        constexpr int16_t adjustOf(unsigned k) { return static_cast<int16_t>(0x10 * static_cast<int>(k) - 0x30); }
        int g_swap = 0;
        void swapEffect(unsigned, R5900Context *)
        {
            if (stubs().seen.size() != 1u)
                return;
            if (g_swap == 1)
                put32(kData_Ptr_C01758_Owner_t145, kOwnerB); // the owner pointer word changes during the first release
            else if (g_swap == 2)
                put32(kOwnerA + 0xCu, kSlotsB);              // only the slot block word of the owner changes
        }

        void clearCase(int swap, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            g_swap = swap;
            for (unsigned k = 0; k < 12u; ++k)
            {
                put32(objectOf(k) + 0xC8u, tableOf(k));
                put16(tableOf(k) + 8u, static_cast<uint16_t>(adjustOf(k)));
                put32(tableOf(k) + 0xCu, stubAddress(0));
            }
            // slot block A: objects 0, -, 2, -, 4, 5; slot block B: 6, 7, -, 8, 9, -; the word +0x18 of both is a marker
            const uint32_t a[6] = {objectOf(0), 0u, objectOf(2), 0u, objectOf(4), objectOf(5)};
            const uint32_t b[6] = {objectOf(6), objectOf(7), 0u, objectOf(8), objectOf(9), 0u};
            for (unsigned i = 0; i < 6u; ++i)
            {
                put32(kSlotsA + 4u * i, a[i]);
                put32(kSlotsB + 4u * i, b[i]);
            }
            put32(kSlotsA + 0x18u, 0x5a5a5a5au);
            put32(kSlotsB + 0x18u, 0x6b6b6b6bu);
            put32(kOwnerA + 0xCu, kSlotsA);
            put32(kOwnerB + 0xCu, kSlotsB);
            put32(kData_Ptr_C01758_Owner_t145, kOwnerA);
            stubs().effect = &swapEffect;
            (void)invoke<&Game_ClearSixSlotObjects_C01758>(env, guest, kAddr_Game_ClearSixSlotObjects_C01758);
            // the model: index 0 .. 5 each time on the block the owner has then; the first release happens on block A
            std::vector<unsigned> called;
            uint32_t wantA[6], wantB[6];
            std::memcpy(wantA, a, sizeof a);
            std::memcpy(wantB, b, sizeof b);
            uint32_t *block = wantA;
            bool markerA = false, markerB = false;
            for (unsigned i = 0; i < 6u; ++i)
            {
                const uint32_t previous = block[i];
                uint32_t *current = block;
                if (previous != 0u)
                {
                    called.push_back((previous - kObjects) / 0x100u);
                    if (called.size() == 1u && swap != 0)
                        block = wantB; // the effect of the first stub: the next iterations read the other block
                }
                current[i] = 0u;
                (current == wantA ? markerA : markerB) = true;
            }
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == called.size());
            for (size_t i = 0; i < called.size() && i < seen.size(); ++i)
            {
                GA2T_CHECK(seen[i].a0 == sx(objectOf(called[i]) + static_cast<uint32_t>(static_cast<int32_t>(adjustOf(called[i])))));
                GA2T_CHECK(seen[i].a1 == 3u);
                GA2T_CHECK(seen[i].sp == kStack - 0x10u - 0x20u - kCalloutGap);
            }
            for (unsigned i = 0; i < 6u; ++i)
            {
                GA2T_CHECK(get32(kSlotsA + 4u * i) == wantA[i]);
                GA2T_CHECK(get32(kSlotsB + 4u * i) == wantB[i]);
            }
            GA2T_CHECK(get32(kSlotsA + 0x18u) == (markerA ? 0xffffffffu : 0x5a5a5a5au));
            GA2T_CHECK(get32(kSlotsB + 0x18u) == (markerB ? 0xffffffffu : 0x6b6b6b6bu));
            // the frame of C01758 (0x10): s0 +0, ra +8
            GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
            g_swap = 0;
        }
    }

    int runW145ClearSixSlotObjects()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Ptr_C01758_Owner_t145 == 0x2b0000u + 0x6640u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Ptr_C01758_Owner_t145 == 0x2d0000u + 0x2b40u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Ptr_C01758_Owner_t145 == 0x2c0000u - 0x7ec0u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Ptr_C01758_Owner_t145 == 0x2e0000u + 0xbc0u);
#else
        GA2T_CHECK(kData_Ptr_C01758_Owner_t145 == 0x2d0000u + 0x3bc0u);
#endif
        for (bool guest : {true, false})
            for (int swap : {0, 1, 2})
                clearCase(swap, guest);
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW145ClearSixSlotObjects);

    // ------------------------------------------------------------------------------------------------ C02076
    namespace
    {
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kState = 0x970u, kSub = 0x624u, kTime = 0x9C4u, kClearA = 0x338u, kClearB = 0x9C0u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kState = 0xA50u, kSub = 0x684u, kTime = 0xAB4u, kClearA = 0x378u, kClearB = 0xAB0u;
#else
        constexpr uint32_t kState = 0xB50u, kSub = 0x764u, kTime = 0xBB4u, kClearA = 0x398u, kClearB = 0xBB0u;
#endif
        constexpr uint32_t kObjectS = 0x00950000u, kSub1 = 0x00951000u, kSub2 = 0x00952000u, kVt1 = 0x00953000u, kVt2 = 0x00954000u;
        constexpr int16_t kAdj38 = -0x20, kAdj28 = 0x44, kAdj28b = -0x68;
        bool g_changeSub = false;
        void changeSub(unsigned stub, R5900Context *)
        {
            if (g_changeSub && stub == 0u)
                put32(kObjectS + kSub, kSub2); // the first virtual call replaces the sub object
        }

        struct StepCase
        {
            uint32_t state;
            uint64_t answer;     // v0 of the entry +0x38
            float time, dt, limit;
            bool changeSub = false;
        };

        void stepCase(const StepCase &c, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            put32(kObjectS + kState, c.state);
            put32(kObjectS + kSub, kSub1);
            put32(kObjectS + kTime, floatBitsOf(c.time));
            put32(kObjectS + kClearA, 0x11111111u);
            put32(kObjectS + kClearB, 0x22222222u);
            put32(kSub1, kVt1);
            put16(kVt1 + 0x38u, static_cast<uint16_t>(kAdj38));
            put32(kVt1 + 0x3cu, stubAddress(0));
            put16(kVt1 + 0x28u, static_cast<uint16_t>(kAdj28));
            put32(kVt1 + 0x2cu, stubAddress(1));
            put32(kSub2, kVt2);
            put16(kVt2 + 0x28u, static_cast<uint16_t>(kAdj28b));
            put32(kVt2 + 0x2cu, stubAddress(1));
            const uint32_t savedLimit = get32(kData_Float_C02076_Limit_t145);
            put32(kData_Float_C02076_Limit_t145, floatBitsOf(c.limit));
            stubs().results[0] = {c.answer};
            stubs().results[1] = {0x7777u};
            stubs().peekAddress = kObjectS + kState;
            stubs().effect = &changeSub;
            g_changeSub = c.changeSub;
            (void)invoke<&Game_StepTimedState_C02076>(env, guest, kAddr_Game_StepTimedState_C02076, gptr<void>(kObjectS), c.dt);
            g_changeSub = false;
            const auto &seen = stubs().seen;
            const bool asks = c.state == 3u;
            const bool releases = asks && c.answer == 0u;
            GA2T_CHECK(seen.size() == (releases ? 2u : asks ? 1u : 0u));
            if (asks && seen.size() >= 1u)
            {
                GA2T_CHECK(seen[0].stub == 0u);
                GA2T_CHECK(seen[0].a0 == sx(kSub1 + static_cast<uint32_t>(static_cast<int32_t>(kAdj38))) && seen[0].a1 == kSub1);
                GA2T_CHECK(seen[0].peek == 3u);
                GA2T_CHECK(seen[0].f20 == floatBitsOf(c.dt)); // mov.s f20, f12 before the call
                GA2T_CHECK(seen[0].sp == kStack - 0x20u - kCalloutGap);
                // the frame: s0 +0, ra +8, the caller's f20 +0x10 (low word)
                GA2T_CHECK(seen[0].frame[0] == pattern(16) && seen[0].frame[1] == kReturn);
                GA2T_CHECK(static_cast<uint32_t>(seen[0].frame[2]) == 0x3f000000u + 20u);
            }
            if (releases && seen.size() == 2u)
            {
                const uint32_t sub = c.changeSub ? kSub2 : kSub1;
                const int16_t adjust = c.changeSub ? kAdj28b : kAdj28;
                GA2T_CHECK(seen[1].stub == 1u);
                GA2T_CHECK(seen[1].a0 == sx(sub + static_cast<uint32_t>(static_cast<int32_t>(adjust))) && seen[1].a1 == 0u && seen[1].a2 == sub);
                GA2T_CHECK(seen[1].peek == 0u); // the state word is cleared before the second call
                GA2T_CHECK(seen[1].f20 == floatBitsOf(c.dt));
            }
            GA2T_CHECK(get32(kObjectS + kState) == (releases ? 0u : c.state));
            const float sum = c.time + c.dt;
            GA2T_CHECK(get32(kObjectS + kTime) == floatBitsOf(sum));
            const bool cleared = c.limit <= sum;
            GA2T_CHECK(get32(kObjectS + kClearA) == (cleared ? 0u : 0x11111111u));
            GA2T_CHECK(get32(kObjectS + kClearB) == (cleared ? 0u : 0x22222222u));
            put32(kData_Float_C02076_Limit_t145, savedLimit);
            GA2T_CHECK(env.preserved() && entered(env, guest)); // f20 and sp are back
        }
    }

    int runW145StepTimedState()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        const float next = std::nextafter(1.75f, 2.0f);
        const StepCase cases[] = {
            {3u, 0u, 1.5f, 0.25f, 1.75f},               // asks, releases, the limit equals the new time: cleared
            {3u, 0u, 1.5f, 0.25f, next},                // the limit is just above: not cleared
            {3u, 0u, 1.5f, 0.25f, 1.0f},                // limit below: cleared
            {3u, 0x100000000ull, 1.5f, 0.25f, 1.0f},    // the whole v0 is tested: the upper word makes it non-zero, no second call
            {3u, 1u, 0.0f, 0.5f, 10.0f},
            {3u, 0u, 1.5f, 0.25f, 1.75f, true},         // the sub object is read again for the second call
            {0u, 0u, 1.5f, 0.25f, 1.75f},               // not state 3: only the time step
            {2u, 0u, -3.0f, 1.0f, -2.0f},               // -2 <= -2: cleared
            {4u, 0u, 100.0f, 0.125f, 1000.0f},
            {0x80000003u, 0u, 1.0f, 1.0f, 3.0f},        // the word is compared as a signed word: not 3
            {0x00000103u, 0u, 1.0f, 1.0f, 2.5f},
        };
        for (bool guest : {true, false})
            for (const StepCase &c : cases)
                stepCase(c, guest);
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Float_C02076_Limit_t145 == 0x2d0000u - 0x2ec4u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Float_C02076_Limit_t145 == 0x2f0000u - 0x693cu);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Float_C02076_Limit_t145 == 0x2d0000u - 0x13a4u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Float_C02076_Limit_t145 == 0x2f0000u + 0x7774u);
#else
        GA2T_CHECK(kData_Float_C02076_Limit_t145 == 0x2f0000u - 0x588cu);
#endif
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW145StepTimedState);

    // ------------------------------------------------------------------------------------------------ C00106
    namespace
    {
        constexpr uint32_t kSelfC = 0x00900000u, kList = 0x00920000u, kObjectsC = 0x00A00000u;
        uint32_t objectAt(uint32_t idx) { return kObjectsC + idx * 0x100u; }

        void flagCase(int32_t flags, const std::vector<int32_t> &listed, int64_t count, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            put32(kSelfC, 0u);
            for (uint32_t idx = 0; idx < 256u; ++idx)
            {
                put32(kSelfC + 0x30u + idx * 0xCu, objectAt(idx) + 0x1Cu); // the link; its word 0 (next link) stays 0
                put32(objectAt(idx) + 0x3Cu, 0xA5A5A5A4u | (idx & 1u));
            }
            for (size_t i = 0; i < listed.size(); ++i)
                put32(kList + 4u * static_cast<uint32_t>(i), static_cast<uint32_t>(listed[i]));
            (void)invoke<&Common_ApplyFlagWordToListed_C00106>(env, guest, kAddr_Common_ApplyFlagWordToListed_C00106, gptr<void>(kSelfC), flags,
                                                               gptr<void>(kList), count);
            for (uint32_t idx = 0; idx < 256u; ++idx)
            {
                bool applied = false;
                if (count > 0)
                    for (int64_t i = 0; i < count && i < static_cast<int64_t>(listed.size()); ++i)
                        applied = applied || static_cast<int64_t>(listed[static_cast<size_t>(i)]) == static_cast<int64_t>(idx);
                const uint32_t initial = 0xA5A5A5A4u | (idx & 1u);
                // C06107 sets bit 0 of the object's word +0x3c from the flag word (non-zero: set, zero: clear)
                const uint32_t expected = applied ? (flags != 0 ? (initial | 1u) : (initial & ~1u)) : initial;
                GA2T_CHECK(get32(objectAt(idx) + 0x3Cu) == expected);
            }
            // the frame: the flag word at its base, s0..s3 and ra above
            GA2T_CHECK(get32(kStack - 0x40u) == static_cast<uint32_t>(flags));
            for (unsigned i = 0; i < 4u; ++i)
                GA2T_CHECK(get64(kStack - 0x40u + 0x10u + 8u * i) == pattern(16 + i));
            GA2T_CHECK(get64(kStack - 0x40u + 0x30u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW145ApplyFlagWordToListed()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        for (const bool guest : {true, false})
        {
            flagCase(1, {3, 7, 255, 0}, 4, guest);
            flagCase(0, {3, 7, 255, 0}, 4, guest);
            flagCase(-1, {3, 7, 255, 0}, 4, guest);
            flagCase(0x100, {3, 7, 255, 0}, 4, guest);
            // only the first `count` words are looked at
            flagCase(1, {9, 11, 13}, 2, guest);
            // out of range entries never match
            flagCase(1, {256, -1, 0x7FFFFFFF, static_cast<int32_t>(0x80000000)}, 4, guest);
            // sign-extended words: -1 is not index 255
            flagCase(0, {-1, -256}, 2, guest);
            // count zero and negative: nothing is applied
            flagCase(1, {3, 7}, 0, guest);
            flagCase(1, {3, 7}, -5, guest);
            // a 64 bit count: the low word 3 with upper bits set is negative as a whole: nothing is applied
            flagCase(1, {3, 7, 9}, static_cast<int64_t>(0xFFFFFFFF00000003ull), guest);
            // one word
            flagCase(1, {128}, 1, guest);
            // a duplicate entry applies once per index
            flagCase(0, {5, 5, 6}, 3, guest);
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW145ApplyFlagWordToListed);
}
GA2_END_DISC_NS
