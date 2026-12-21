// t146: art-free tests of C01852 (Game_StepSwayRecord_C01852, src/game/w_t146_sway.cpp). Each case runs as a guest entry (call-in thunk,
// registers set) and as a C++ call on synthetic guest memory; the callees run for real (Game_GetWord448, Game_BuildSwayMatrix_C01840,
// Game_RandomFloatInRecord_C01847, Game_RandomInRangeRecord_C01848 .. C01850, Game_QueueTableEntryIfGlobalWord_C01856). The expected
// memory is produced by running those callees in the listing's order on a copy of the case's start state (the control flow and the
// plain stores are written out from the listing in the test), and the time / slot words are also checked against host float values.
// g_env.ctx is restored on every path (EnvGuard / CtxScope).
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t139.h"
#include "ga2/data_addr_wave_t146.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;
    using ::t127test::CtxScope;
    using ::t127test::Range;
    using ::t127test::grab;
    using ::t127test::restore;

    namespace
    {
        constexpr uint32_t kSelf = 0x00b00000u, kGame = 0x00b10000u, kOwner = 0x00b11000u, kObjs = 0x00b12000u, kSlotBase = 0x00b13000u,
                           kTab = 0x00b20000u, kEntBase = 0x00b21000u, kHandleTab = 0x00b30000u, kFirst = 0x00b31000u, kGen = 0x00b32000u,
                           kNode = 0x00b33000u;
        // the state word of the game object: +0x448 (zettai, mugen-2), +0x4f0 (eigou-1), +0x450 (mugen-1, eigou-2)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kState = 0x448u;
        constexpr bool kBigFrame = true;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kState = 0x4F0u;
        constexpr bool kBigFrame = false;
#else
        constexpr uint32_t kState = 0x450u;
        constexpr bool kBigFrame = false;
#endif
        constexpr uint32_t kObjectState = 2u; // the state the game object holds
        constexpr uint32_t kRandomWords = 0x209u;

        uint32_t lcg(uint32_t &s)
        {
            s = s * 1664525u + 1013904223u;
            return s;
        }
        float smallFloat(uint32_t &s) { return static_cast<float>(static_cast<int32_t>(lcg(s) >> 20) - 2048) / 512.0f; }

        struct Case
        {
            const char *name;
            uint32_t flags;      // +0x3c of the object
            uint32_t state;      // +0x88 of the object (the game object holds kObjectState)
            uint32_t pending;    // +0x64
            int32_t count;       // +0x84
            uint32_t table;      // +0x60
            uint32_t slot;       // +0x80
            float time;          // +0x7c
            float step;
            float duration;      // float +4 of the entry (table, slot)
            uint64_t selfHigh;   // upper 32 bits of the a0 register
            bool queueObserved;  // the word First of the queue test holds the object's address
        };

        void seed(const Case &c)
        {
            uint32_t s = 0x1234u;
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kSelf + o, 0u);
            for (uint32_t o = 0; o < 0x600u; o += 4u)
                put32(kGame + o, 0x13570000u + o);
            put32(kGame + kState, kObjectState);
            for (uint32_t o : {0x448u, 0x450u, 0x4F0u})
                if (o != kState)
                    put32(kGame + o, kObjectState + 1u);
            put32(kData_Ptr_C01852_Game_t146, kGame);
            put32(kData_Ptr_C01852_Owner_t146, kOwner);
            put32(kOwner + 0xCu, kObjs);
            for (uint32_t k = 0; k < 4u; ++k)
            {
                put32(kObjs + 4u * k, kSlotBase + 0x1000u * k);
                for (uint32_t o = 0; o < 0x200u; o += 4u)
                    put32(kSlotBase + 0x1000u * k + o, floatBitsOf(smallFloat(s)));
                // the sway axes: unit-ish vectors
                put32(kSlotBase + 0x1000u * k + 0x120u, floatBitsOf(0.0f));
                put32(kSlotBase + 0x1000u * k + 0x124u, floatBitsOf(1.0f));
                put32(kSlotBase + 0x1000u * k + 0x128u, floatBitsOf(0.0f));
                put32(kSlotBase + 0x1000u * k + 0x12Cu, floatBitsOf(0.0f));
                put32(kSlotBase + 0x1000u * k + 0x130u, floatBitsOf(1.0f));
                put32(kSlotBase + 0x1000u * k + 0x134u, floatBitsOf(0.0f));
                put32(kSlotBase + 0x1000u * k + 0x138u, floatBitsOf(0.0f));
                put32(kSlotBase + 0x1000u * k + 0x13Cu, floatBitsOf(0.0f));
            }
            put32(kData_Ptr_C01852_Table_t146, kTab);
            for (uint32_t g = 0; g < 4u; ++g)
            {
                put32(kTab + 16u * g + 4u, kEntBase + 0x1000u * g);
                for (uint32_t e = 0; e < 5u; ++e)
                {
                    const uint32_t entry = kEntBase + 0x1000u * g + 0x38u * e;
                    for (uint32_t o = 0; o < 0x38u; o += 4u)
                        put32(entry + o, floatBitsOf(0.25f + 0.125f * static_cast<float>((lcg(s) >> 24) & 15u)));
                    put32(entry + 8u, e & 1u);
                    put32(entry + 0x10u, floatBitsOf(0.5f + static_cast<float>(g)));
                    put32(entry + 0x14u, floatBitsOf(1.5f + static_cast<float>(e)));
                }
            }
            put32(kTab + 16u * c.table + 4u, kEntBase + 0x1000u * c.table);
            put32(kEntBase + 0x1000u * c.table + 0x38u * c.slot + 4u, floatBitsOf(c.duration));
            // the object and its record
            put32(kSelf + 0x3Cu, c.flags);
            put32(kSelf + 0x60u, c.table);
            put32(kSelf + 0x64u, c.pending);
            put32(kSelf + 0x6Cu, floatBitsOf(0.5f));
            put32(kSelf + 0x70u, floatBitsOf(0.75f));
            put32(kSelf + 0x74u, floatBitsOf(1.25f));
            put32(kSelf + 0x78u, floatBitsOf(1.5f));
            put32(kSelf + 0x7Cu, floatBitsOf(c.time));
            put32(kSelf + 0x80u, c.slot);
            put32(kSelf + 0x84u, static_cast<uint32_t>(c.count));
            put32(kSelf + 0x88u, c.state);
            // the random generator: a state the index does not wrap in
            put32(kData_RandomIndex, 7u);
            for (uint32_t w = 0; w < kRandomWords; ++w)
                put32(kData_RandomState + 4u * w, lcg(s));
            // the queue test: an empty handle table, the word First holds the object's address when observed
            for (uint32_t o = 0; o < 0x1450u; o += 4u)
                put32(kHandleTab + o, 0u);
            for (uint32_t o = 0; o < 0x40u; o += 4u)
            {
                put32(kFirst + o, 0u);
                put32(kGen + o, 0u);
            }
            put32(kHandleTab + 4u, kFirst);
            put32(kHandleTab + 8u, kFirst + 32u);
            put32(kHandleTab + 0x14u, kGen);
            put32(kData_Word_C00090_HandleTable_t131, kHandleTab);
            put32(kData_Word_C01845_First_t139, c.queueObserved ? kSelf : kNode);
            put32(kData_Word_C01845_Second_t139, kNode);
        }

        std::vector<Range> ranges()
        {
            return {{kSelf, 0x100u},          {kGame, 0x600u},        {kOwner, 0x10u},
                    {kObjs, 0x10u},           {kSlotBase, 0x4000u},   {kTab, 0x40u},
                    {kEntBase, 0x4000u},      {kData_RandomIndex, 4u}, {kData_RandomState, kRandomWords * 4u},
                    {kData_Word_C01845_First_t139, 8u}};
        }

        // The listing's control flow on the callees, from the case's start state (called with the context prepared).
        void reference(const Case &c, float step, uint64_t self)
        {
            const uint32_t rec = kSelf + 0x60u;
            if (get32(kSelf + 0x3Cu) & 2u)
                return;
            if (get32(kSelf + 0x88u) != get32(kGame + kState))
            {
                Game_QueueTableEntryIfGlobalWord_C01856(static_cast<int64_t>(self));
                return;
            }
            if (get32(rec + 4u) != 0u)
                return;
            if (static_cast<int32_t>(get32(rec + 0x24u)) <= 0)
            {
                Game_QueueTableEntryIfGlobalWord_C01856(static_cast<int64_t>(self));
                return;
            }
            const uint32_t object = get32(get32(kOwner + 0xCu) + 4u * get32(kGame + kState));
            Game_BuildSwayMatrix_C01840(floatOf(get32(rec + 0x1Cu)), floatOf(get32(rec + 0xCu)), floatOf(get32(rec + 0x10u)),
                                        floatOf(get32(rec + 0x14u)), floatOf(get32(rec + 0x18u)), gptr<void>(object),
                                        static_cast<int32_t>(get32(rec)), static_cast<int32_t>(get32(rec + 0x20u)));
            const float time = floatOf(get32(rec + 0x1Cu)) + step;
            put32(rec + 0x1Cu, floatBitsOf(time));
            const uint32_t entry = get32(kTab + 16u * get32(rec) + 4u) + 0x38u * get32(rec + 0x20u);
            if (!(floatOf(get32(entry + 4u)) <= time))
                return;
            const uint32_t next = get32(rec + 0x20u) + 1u;
            put32(rec + 0x20u, next);
            if (!(static_cast<int32_t>(next) < static_cast<int32_t>(get32(rec + 0x24u))))
            {
                Game_QueueTableEntryIfGlobalWord_C01856(static_cast<int64_t>(self));
                return;
            }
            put32(rec + 0x1Cu, 0u);
            const int32_t t = static_cast<int32_t>(get32(rec)), n = static_cast<int32_t>(next);
            put32(rec + 0xCu, floatBitsOf(Game_RandomFloatInRecord_C01847(t, n)));
            put32(rec + 0x10u, floatBitsOf(Game_RandomInRangeRecord_C01848(t, n)));
            put32(rec + 0x14u, floatBitsOf(Game_RandomInRangeRecord_C01849(t, n)));
            put32(rec + 0x18u, floatBitsOf(Game_RandomInRangeRecord_C01850(t, n)));
            (void)c;
        }

        void runCase(const Case &c, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            const uint64_t self = c.selfHigh | kSelf;
            seed(c);
            const std::vector<Range> rs = ranges();
            const std::vector<uint8_t> start = grab(rs);
            env.prepare();
            reference(c, c.step, self);
            const std::vector<uint8_t> want = grab(rs);
            restore(rs, start);
            env.prepare();
            invoke<&Game_StepSwayRecord_C01852>(env, guest, kAddr_Game_StepSwayRecord_C01852, c.step, self);
            const std::vector<uint8_t> got = grab(rs);
            const bool same = got == want;
            if (!same)
                std::printf("t146 C01852 case '%s' (%s): memory differs from the callee-order reference\n", c.name, guest ? "guest" : "C++");
            GA2T_CHECK(same);
            // spot checks from the listing (host float arithmetic): a record that is stepped has the time + step, a skipped one is unchanged
            const bool stepped = !(c.flags & 2u) && c.state == kObjectState && c.pending == 0u && c.count > 0;
            if (stepped)
            {
                const float time = c.time + c.step;
                const bool advance = c.duration <= time;
                if (!advance)
                    GA2T_CHECK(get32(kSelf + 0x7Cu) == floatBitsOf(time) && get32(kSelf + 0x80u) == c.slot);
                else
                    GA2T_CHECK(get32(kSelf + 0x80u) == c.slot + 1u);
                if (advance && static_cast<int32_t>(c.slot + 1u) < c.count)
                    GA2T_CHECK(get32(kSelf + 0x7Cu) == 0u);
            }
            else
                GA2T_CHECK(get32(kSelf + 0x7Cu) == floatBitsOf(c.time) && get32(kSelf + 0x80u) == c.slot);
            // the frame the original builds around its callees
            if (kBigFrame) // 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20, f20 +0x28
                GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) && get64(kStack - 0x20u) == pattern(18) &&
                           get64(kStack - 0x18u) == pattern(19) && get64(kStack - 0x10u) == kReturn &&
                           get32(kStack - 0x08u) == 0x3f000000u + 20u);
            else // 0x20: s0 +0, s1 +8, ra +0x10, f20 +0x18
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn &&
                           get32(kStack - 0x08u) == 0x3f000000u + 20u);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW146SwayRecordStep()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        const std::vector<Case> cases = {
            {"flag bit 1 set", 2u, kObjectState, 0u, 3, 0u, 0u, 0.0f, 0.25f, 1.0f, 0, true},
            {"flag bit 1 and others", 0x13u, kObjectState, 0u, 3, 1u, 1u, 0.0f, 0.25f, 1.0f, 0, true},
            {"state differs: queued", 1u, kObjectState + 1u, 0u, 3, 0u, 0u, 0.0f, 0.25f, 1.0f, 0, true},
            {"state differs, target not matching", 1u, 0u, 0u, 3, 0u, 0u, 0.0f, 0.25f, 1.0f, 0, false},
            {"pending word set", 0u, kObjectState, 5u, 3, 0u, 0u, 0.0f, 0.25f, 1.0f, 0, true},
            {"count zero: queued", 0u, kObjectState, 0u, 0, 0u, 0u, 0.0f, 0.25f, 1.0f, 0, true},
            {"count negative: queued", 0u, kObjectState, 0u, -1, 0u, 0u, 0.0f, 0.25f, 1.0f, 0, true},
            {"count zero, upper bits set: not queued", 0u, kObjectState, 0u, 0, 0u, 0u, 0.0f, 0.25f, 1.0f, 0x0000000100000000ull, true},
            {"time below the duration", 0u, kObjectState, 0u, 3, 0u, 0u, 0.25f, 0.25f, 1.0f, 0, true},
            {"time equal to the duration", 0u, kObjectState, 0u, 3, 1u, 1u, 0.5f, 0.25f, 0.75f, 0, true},
            {"time above the duration, next slot", 0u, kObjectState, 0u, 3, 2u, 0u, 0.5f, 0.75f, 1.0f, 0, true},
            {"next slot is the last", 0u, kObjectState, 0u, 3, 3u, 1u, 0.5f, 0.75f, 1.0f, 0, true},
            {"last slot passed: queued", 0u, kObjectState, 0u, 3, 2u, 2u, 0.5f, 0.75f, 1.0f, 0, true},
            {"last slot passed, upper bits set", 0u, kObjectState, 0u, 3, 0u, 2u, 0.5f, 0.75f, 1.0f, 0x00000000deadbeefull << 32, true},
            {"single slot record", 0u, kObjectState, 0u, 1, 1u, 0u, 0.0f, 2.0f, 1.0f, 0, true},
            {"negative step", 0u, kObjectState, 0u, 3, 0u, 1u, 0.5f, -0.75f, 0.125f, 0, true},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
                runCase(c, guest);
        return t127test::report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW146SwayRecordStep);
}
GA2_END_DISC_NS
