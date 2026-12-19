// t125 part A: the common-area indirect-call routines C00349, C00372, C00373, C00528 and C00857. Indirect calls go to stubs in
// the test function table (tests/w_t115_support.h); every case runs as a guest entry through the call-in thunk and as a C++ call.
// Expected values are written out from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t125.h"
#include "w_t115_support.h"

#include <array>
#include <cmath>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900100u;

        uint32_t bitsOf(float f) { return floatBitsOf(f); }
        void putF(uint32_t addr, float f) { put32(addr, bitsOf(f)); }

        bool frameIs(const Seen &s, std::initializer_list<unsigned> regs, uint32_t raSlot, uint32_t size)
        {
            uint32_t slot = 0;
            for (unsigned reg : regs)
                if (s.frame[slot++] != pattern(reg))
                    return false;
            return s.frame[raSlot] == kReturn && s.sp == kStack - size - kCalloutGap;
        }

        // ---------------------------------------------------------------- C00349
        constexpr uint32_t kChild[16] = {0x00910000u, 0x00911000u, 0x00912000u, 0x00913000u, 0x00914000u, 0x00915000u, 0x00916000u, 0x00917000u,
                                         0x00918000u, 0x00919000u, 0x0091a000u, 0x0091b000u, 0x0091c000u, 0x0091d000u, 0x0091e000u, 0x0091f000u};
        constexpr uint32_t kChildTable = 0x00920000u;

        void setChild(unsigned index, uint32_t slot, int16_t adjust, unsigned stub)
        {
            put32(kSelf + 4u * index, kChild[index]);
            vtableSlot(kChild[index], kChildTable + 0x100u * index, slot, adjust, stubAddress(stub));
        }
    }

    // C00349: slot 0x20 of each child; 1 when any whole v0 is nonzero; nothing when +0x40 is set; the argument loses bits 16..23
    // (whole register) when +0x4c is zero.
    int runW125AnyChild()
    {
        const int before = counters().failures;
        struct Case
        {
            uint32_t w40, w4c;
            uint64_t arg;
            uint64_t r0, r1, r2;
            uint32_t expect;
            bool called;
        };
        const Case cases[] = {
            {0, 0, 0x123456789abcdef0ull, 0, 0, 0, 0u, true},
            {0, 1, 0x123456789abcdef0ull, 0, 0, 0, 0u, true},
            {0, 0, 0xffffffffffffffffull, 0, 0x100000000ull, 0, 1u, true}, // v0 tested as a whole register
            {0, 5, 0x00ff0000ull, 0x8000000000000000ull, 0, 0, 1u, true},
            {0, 0, 0x00ff0000ull, 0, 0, 1, 1u, true},
            {0, 0, 0x5, 7, 8, 9, 1u, true}, // later zero results do not clear it
            {1, 0, 0x123456789abcdef0ull, 7, 8, 9, 0u, false},
            {0x80000000u, 0, 0x1ull, 7, 8, 9, 0u, false},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                setChild(1, 0x20u, 0x30, 0);
                setChild(7, 0x20u, -0x30, 1);
                setChild(14, 0x20u, 0, 2);
                put32(kChildTable + 0x100u * 1u + 0x28u, 0xdeadbeefu); // decoy: only slot 0x20 may be used
                put32(kChildTable + 0x100u * 1u + 0x18u, 0xdeadbeefu);
                put32(kSelf + 0x40u, c.w40);
                put32(kSelf + 0x4cu, c.w4c);
                stubs().results[0] = {c.r0};
                stubs().results[1] = {c.r1};
                stubs().results[2] = {c.r2};
                const uint64_t got = invoke<&Common_AnyChildSlot20_C00349>(env, guest, kAddr_Common_AnyChildSlot20_C00349, gptr<void>(kSelf), c.arg);
                GA2T_CHECK(got == c.expect);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == (c.called ? 3u : 0u));
                if (c.called && seen.size() == 3u)
                {
                    const uint64_t arg = c.w4c == 0u ? (c.arg & 0xffffffffff00ffffull) : c.arg;
                    GA2T_CHECK(seen[0].a0 == sx(kChild[1] + 0x30u) && seen[1].a0 == sx(kChild[7] - 0x30u) && seen[2].a0 == sx(kChild[14]));
                    for (const Seen &s : seen)
                    {
                        GA2T_CHECK(s.a1 == arg);
                        GA2T_CHECK(frameIs(s, {16u, 17u, 18u, 19u, 20u, 21u}, 6u, 0x40u));
                    }
                }
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW125AnyChild);

    namespace
    {
        // ---------------------------------------------------------------- C00372 / C00373
        constexpr uint32_t kTable = 0x00901000u, kEntries = 0x00902000u;
        uint64_t g_t[2];
        void captureT(unsigned, R5900Context *ctx)
        {
            g_t[0] = get(*ctx, 8u);
            g_t[1] = get(*ctx, 9u);
        }

        struct Step
        {
            int32_t kind;
            uint32_t value;   // +8 as a word / float bits
            uint32_t minimum; // +0xC
            uint32_t maximum; // +0x10
            uint32_t step;    // +0x14
            int32_t scale;
            uint32_t expect; // +8 afterwards
        };

        template <auto Fn>
        int stepCases(uint32_t entryAddress, bool subtract, const Step *steps, size_t count)
        {
            const int before = counters().failures;
            for (bool guest : {true, false})
                for (size_t i = 0; i < count; ++i)
                    for (int withCallback = 0; withCallback < 2; ++withCallback)
                    {
                        const Step &c = steps[i];
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        stubs().effect = &captureT;
                        g_t[0] = g_t[1] = 0;
                        const uint32_t entry = kEntries + 0x40u;
                        put32(kSelf + 4u, kTable);
                        put32(kSelf + 0x10u, 2u);
                        put32(kTable + 0u, kEntries);
                        put32(kTable + 4u, kEntries + 0x20u);
                        put32(kTable + 8u, entry);
                        put32(kTable + 12u, kEntries + 0x80u);
                        for (uint32_t off = 0; off < 0x40u; off += 4u)
                            put32(entry + off, 0x70000000u + off); // distinct filler (also in the untouched words)
                        put32(entry + 0u, static_cast<uint32_t>(c.kind));
                        put32(entry + 4u, 0xfffffff0u);
                        put32(entry + 8u, c.value);
                        put32(entry + 0xcu, c.minimum);
                        put32(entry + 0x10u, c.maximum);
                        put32(entry + 0x14u, c.step);
                        put32(entry + 0x18u, withCallback ? stubAddress(0) : 0u);
                        put32(entry + 0x1cu, 0x12345678u);
                        put32(entry + 0x20u, 0x9abcdef0u);
                        stubs().results[0] = {0x5555555500000000ull};
                        (void)invoke<Fn>(env, guest, entryAddress, gptr<void>(kSelf), c.scale);
                        GA2T_CHECK(get32(entry + 8u) == c.expect);
                        // every other word of the entry is untouched
                        for (uint32_t off = 0; off < 0x40u; off += 4u)
                        {
                            if (off == 8u)
                                continue;
                            const uint32_t expect = off == 0u ? static_cast<uint32_t>(c.kind) : off == 4u ? 0xfffffff0u : off == 0xcu ? c.minimum
                                                  : off == 0x10u ? c.maximum : off == 0x14u ? c.step : off == 0x18u ? (withCallback ? stubAddress(0) : 0u)
                                                  : off == 0x1cu ? 0x12345678u : off == 0x20u ? 0x9abcdef0u : 0x70000000u + off;
                            GA2T_CHECK(get32(entry + off) == expect);
                        }
                        const auto &seen = stubs().seen;
                        GA2T_CHECK(seen.size() == (withCallback ? 1u : 0u));
                        if (withCallback && seen.size() == 1u)
                        {
                            GA2T_CHECK(seen[0].a0 == sx(kSelf) && seen[0].a1 == sx(0xfffffff0u) && seen[0].a2 == 0u);
                            GA2T_CHECK(seen[0].a3 == sx(c.expect)); // lw: a negative float word is sign extended
                            GA2T_CHECK(g_t[0] == sx(0x12345678u) && g_t[1] == sx(0x9abcdef0u));
                            GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap && seen[0].frame[0] == kReturn);
                        }
                        GA2T_CHECK(env.preserved());
                        if (guest)
                            GA2T_CHECK(env.ctx.pc == kReturn);
                        (void)subtract;
                    }
            return counters().failures - before;
        }

        constexpr uint32_t F(float f)
        {
            return __builtin_bit_cast(uint32_t, f);
        }
    }

    // C00372 (add) / C00373 (subtract). Kind 1: 32-bit integer wrapping past the range; kind 0: toggled word; kind 2: float clamped;
    // another kind changes nothing; the callback runs in every case that has one.
    int runW125StepEntry()
    {
        const int before = counters().failures;
        const Step add[] = {
            // kind, value, min, max, step, scale, expect
            {1, 10, 0, 100, 5, 3, 25},                                    // 10 + 15
            {1, 90, 0, 100, 5, 3, 0},                                      // 105 > 100 -> min
            {1, 5, 2, 100, 5, -3, 100},                                    // -10 < 2 -> max
            {1, 95, 0, 100, 5, 1, 100},                                    // exactly max stays
            {1, 3, 3, 100, 0, 7, 3},                                       // exactly min stays
            {1, 0x7ffffff0u, static_cast<uint32_t>(-5), 0x7fffffffu, 0x10, 1, 0x7fffffffu}, // wraps to INT_MIN: below the minimum -> max
            {1, 7, 0, 100, 0x10000, 0x10000, 7},                          // the product is 32 bits: 0
            {0, 0, 0, 0, 0, 1, 1},                                         // flag 0 -> 1
            {0, 5, 0, 0, 0, 1, 0},                                         // non zero -> 0
            {0, 0x80000000u, 0, 0, 0, 1, 0},
            {3, 0x11111111u, 1, 2, 3, 4, 0x11111111u},                     // unknown kinds do nothing
            {-1, 0x22222222u, 1, 2, 3, 4, 0x22222222u},
            {2, F(1.0f), F(0.0f), F(10.0f), F(0.5f), 1, F(1.5f)},
            {2, F(9.75f), F(0.0f), F(10.0f), F(0.5f), 1, F(10.0f)},        // 10.25 >= max -> max
            {2, F(10.0f), F(0.0f), F(10.0f), F(0.0f), 1, F(10.0f)},        // equal to max -> max
            {2, F(-2.0f), F(0.0f), F(10.0f), F(0.5f), 1, F(0.0f)},         // -1.5 < min -> min
            {2, F(-2.0f), F(-4.0f), F(10.0f), F(0.5f), 1, F(-1.5f)},
            {2, F(5.0f), F(10.0f), F(3.0f), F(0.0f), 1, F(10.0f)},         // max < min: the minimum
            {2, F(1.0f), F(10.0f), F(3.0f), F(0.0f), 1, F(10.0f)},         // below max and below min
            {2, F(2.0f), F(1.0f), F(3.0f), F(-0.5f), 1, F(1.5f)},
            {2, F(-1.0f), F(-3.0f), F(-2.0f), F(0.25f), 1, F(-2.0f)},      // -0.75 >= max -> max
            {2, 0x7fc00000u, F(0.0f), F(10.0f), F(1.0f), 1, F(10.0f)},     // NaN is not below the maximum -> max
        };
        stepCases<&Common_StepEntryAdd_C00372>(kAddr_Common_StepEntryAdd_C00372, false, add, sizeof(add) / sizeof(add[0]));
        const Step sub[] = {
            {1, 25, 0, 100, 5, 3, 10},                                     // 25 - 15
            {1, 10, 0, 100, 5, 3, 100},                                    // -5 < 0 -> max
            {1, 5, 2, 100, 5, -30, 2},                                     // 155 > 100 -> min
            {1, 0x80000010u, static_cast<uint32_t>(-5), 0x7fffffffu, 0x20, 1, 0x7ffffff0u}, // wraps to a large positive value
            {0, 0, 0, 0, 0, 1, 1},
            {0, 9, 0, 0, 0, 1, 0},
            {2, F(1.0f), F(0.0f), F(10.0f), F(0.5f), 1, F(0.5f)},
            {2, F(0.25f), F(0.0f), F(10.0f), F(0.5f), 1, F(0.0f)},         // -0.25 < min -> min
            {2, F(20.0f), F(0.0f), F(10.0f), F(0.5f), 1, F(10.0f)},        // 19.5 >= max -> max
            {2, F(5.0f), F(10.0f), F(3.0f), F(0.0f), 1, F(10.0f)},         // max < min
            {2, F(-1.0f), F(-3.0f), F(-2.0f), F(-0.25f), 1, F(-2.0f)},
            {7, 0x33333333u, 1, 2, 3, 4, 0x33333333u},
        };
        stepCases<&Common_StepEntrySub_C00373>(kAddr_Common_StepEntrySub_C00373, true, sub, sizeof(sub) / sizeof(sub[0]));
        // a negative entry index: nothing at all happens (the table decoy is not touched, no callback)
        for (bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            env.prepare();
            put32(kSelf + 4u, kTable);
            put32(kSelf + 0x10u, 0xffffffffu);
            put32(kTable - 4u, kEntries + 0x40u);
            put32(kEntries + 0x40u, 1u);
            put32(kEntries + 0x48u, 77u);
            put32(kEntries + 0x40u + 0x18u, stubAddress(0));
            (void)invoke<&Common_StepEntryAdd_C00372>(env, guest, kAddr_Common_StepEntryAdd_C00372, gptr<void>(kSelf), 1);
            GA2T_CHECK(get32(kEntries + 0x48u) == 77u && stubs().seen.empty());
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn); // sd ra happens before the test
            GA2T_CHECK(env.preserved());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW125StepEntry);
}
GA2_END_DISC_NS
