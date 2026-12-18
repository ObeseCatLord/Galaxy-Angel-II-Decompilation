// t115: art-free tests of the first jalr slice, part A: the sub-object vtable calls (C02217, C02216, C02178) and the child
// loops (C00353, C00346, C00462). Each indirect call goes to a stub registered in the test function table at an address with
// no function (tests/w_t115_support.h); every case runs as a guest entry through the call-in thunk and as a C++ call. Expected
// values come from the instruction listings: the frame the original builds around the jalr (size and what it stores), the
// registers the callee sees, the result and the registers afterwards.
#include "ga2gen.h"

#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSub = 0x764u; // lw a1, 0x764($a0) in the listings
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kSub = 0x684u;
#else
        constexpr uint32_t kSub = 0x624u;
#endif
        constexpr uint32_t kGame = 0x00900000u, kSubObject = 0x00901000u, kTable = 0x00902000u, kTarget = 0x00903000u;

        bool framePatternOk(const Seen &seen, std::initializer_list<unsigned> regs, uint32_t raSlot)
        {
            uint32_t slot = 0;
            for (unsigned reg : regs)
                if (seen.frame[slot++] != pattern(reg))
                    return false;
            return seen.frame[raSlot] == kReturn;
        }
    }

    // C02217: slot 0x60 of the sub-object returns the address of a word that is cleared.
    int runW115ClearWord()
    {
        const int before = counters().failures;
        struct Case
        {
            int16_t adjust;
            uint64_t returned;
        };
        const Case cases[] = {{0x20, kTarget}, {-0x10, kTarget}, {0, 0x1234567800000000ull | kTarget}, {static_cast<int16_t>(0x8000), kTarget}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kGame + kSub, kSubObject);
                vtableSlot(kSubObject, kTable, 0x60u, c.adjust, stubAddress(0));
                stubs().results[0] = {c.returned};
                put32(kTarget - 4u, 0x9abcdef0u);
                put32(kTarget, 0xdeadbeefu);
                put32(kTarget + 4u, 0x12345678u);
                (void)invoke<&Game_ClearSubObjectWord_C02217>(env, guest, kAddr_Game_ClearSubObjectWord_C02217, gptr<void>(kGame));
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() != 1u)
                    continue;
                GA2T_CHECK(seen[0].a0 == sx(kSubObject + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap); // frame of 0x10: the callee runs below it
                GA2T_CHECK(seen[0].frame[0] == kReturn);  // sd ra, 0(sp)
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(get32(kTarget) == 0u && get32(kTarget + 4u) == 0x12345678u && get32(kTarget - 4u) == 0x9abcdef0u);
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW115ClearWord);

    // C02216: release the sub-object through slot 0x18 and clear the pointer; nothing for a null pointer.
    int runW115ReleaseSub()
    {
        const int before = counters().failures;
        for (bool guest : {true, false})
            for (int variant = 0; variant < 3; ++variant)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const int16_t adjust = variant == 1 ? static_cast<int16_t>(-8) : 0x40;
                if (variant != 2)
                {
                    put32(kGame + kSub, kSubObject);
                    vtableSlot(kSubObject, kTable, 0x18u, adjust, stubAddress(1));
                }
                stubs().peekAddress = kGame + kSub;
                put32(kGame + kSub + 4u, 0x55667788u);
                put32(kGame + kSub - 4u, 0x11223344u);
                (void)invoke<&Game_ReleaseSubObject_C02216>(env, guest, kAddr_Game_ReleaseSubObject_C02216, gptr<void>(kGame));
                const auto &seen = stubs().seen;
                if (variant == 2)
                {
                    GA2T_CHECK(seen.empty());
                    GA2T_CHECK(get32(kGame + kSub) == 0u);
                }
                else
                {
                    GA2T_CHECK(seen.size() == 1u);
                    if (seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].stub == 1u);
                        GA2T_CHECK(seen[0].a0 == sx(kSubObject + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
                        GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap);
                        GA2T_CHECK(seen[0].frame[0] == pattern(16u) && seen[0].frame[1] == kReturn); // sd s0, 0(sp); sd ra, 8(sp)
                        GA2T_CHECK(seen[0].peek == kSubObject); // the pointer is cleared only after the call
                    }
                    GA2T_CHECK(get32(kGame + kSub) == 0u);
                }
                GA2T_CHECK(get32(kGame + kSub + 4u) == 0x55667788u && get32(kGame + kSub - 4u) == 0x11223344u);
                // the prologue stores happen on every path
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16u) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW115ReleaseSub);

    // C02178: slot 0x78 returns a record; its quadword at +0x20 is copied to out (LQ/SQ drop the low four address bits).
    int runW115CopyQuad()
    {
        const int before = counters().failures;
        constexpr uint32_t kRecord = 0x00904008u, kOut = 0x00905000u;
        struct Case
        {
            uint64_t record;
            uint32_t out;
            int16_t adjust;
        };
        const Case cases[] = {{kRecord, kOut + 4u, 0x10}, {0x7700000000000000ull | (kRecord + 0x8u), kOut, -4}, {kRecord + 0x7u, kOut + 0xfu, 0},
                              {0x00904020u - 0x20u, kOut + 8u, 0x24}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kGame + kSub, kSubObject);
                vtableSlot(kSubObject, kTable, 0x78u, c.adjust, stubAddress(2));
                stubs().results[2] = {c.record};
                uint8_t data[16];
                for (unsigned i = 0; i < 16u; ++i)
                {
                    data[i] = static_cast<uint8_t>(0xa0u + i);
                    *mem(0x00904020u + i) = data[i];
                    *mem(0x0090401fu - i) = 0x33; // bytes before and after the source quadword
                    *mem(kOut + 0x10u + i) = 0x44;
                    *mem(kOut - 1u - i) = 0x55;
                    *mem(kOut + i) = 0x66;
                }
                // the quadword read is at ((record + 0x20) & ~0xf)
                const uint32_t source = (static_cast<uint32_t>(c.record) + 0x20u) & ~0xfu;
                std::memcpy(data, mem(source), 16);
                (void)invoke<&Game_CopySubObjectQuad_C02178>(env, guest, kAddr_Game_CopySubObjectQuad_C02178, gptr<void>(kGame), gptr<void>(c.out));
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(kSubObject + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                    GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap);
                    GA2T_CHECK(seen[0].frame[0] == pattern(16u) && seen[0].frame[1] == kReturn);
                }
                GA2T_CHECK(std::memcmp(mem(kOut), data, 16) == 0);
                for (unsigned i = 0; i < 16u; ++i)
                    GA2T_CHECK(*mem(kOut + 0x10u + i) == 0x44 && *mem(kOut - 1u - i) == 0x55);
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW115CopyQuad);

    namespace
    {
        constexpr uint32_t kSelf = 0x00900100u;
        constexpr uint32_t kChild[16] = {0x00910000u, 0x00911000u, 0x00912000u, 0x00913000u, 0x00914000u, 0x00915000u, 0x00916000u, 0x00917000u,
                                         0x00918000u, 0x00919000u, 0x0091a000u, 0x0091b000u, 0x0091c000u, 0x0091d000u, 0x0091e000u, 0x0091f000u};
        constexpr uint32_t kChildTable = 0x00920000u;

        // Sets child `index` of the object at kSelf: a vtable of its own at kChildTable + 0x100 * index with the slot at `slot`.
        void setChild(unsigned index, uint32_t slot, int16_t adjust, unsigned stub)
        {
            put32(kSelf + 4u * index, kChild[index]);
            vtableSlot(kChild[index], kChildTable + 0x100u * index, slot, adjust, stubAddress(stub));
        }
    }

    // C00353: slot 0x40 of each child; 0x80 when the argument is 4 (whole register), 5, or 6 or 7 (low word).
    int runW115Broadcast()
    {
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            // the initial result with no child (and with a nonzero +0x40 word, which skips the calls)
            struct Init
            {
                uint64_t arg;
                uint64_t expect;
            };
            const Init inits[] = {{0, 0},       {3, 0},       {4, 0x80},    {5, 0x80},    {6, 0x80},    {7, 0x80},    {8, 0},
                                  {0x100000004ull, 0}, {0x100000005ull, 0}, {0x100000006ull, 0x80}, {0x100000007ull, 0x80}, {0xfffffffaull, 0},
                                  {0xffffffffffffffffull, 0}, {0x80000006ull, 0}, {0x1ull << 63 | 7u, 0x80}};
            for (const Init &i : inits)
                for (int blocked = 0; blocked < 2; ++blocked)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    setChild(3, 0x40u, 0, 0);
                    put32(kSelf + 0x40u, blocked ? 0xfff00000u : 0u);
                    stubs().results[0] = {0x7766554433221100ull};
                    const uint64_t got = invoke<&Common_BroadcastSlot40_C00353>(env, guest, kAddr_Common_BroadcastSlot40_C00353, gptr<void>(kSelf), i.arg);
                    if (blocked)
                    {
                        GA2T_CHECK(stubs().seen.empty());
                        GA2T_CHECK(got == i.expect);
                    }
                    else
                    {
                        GA2T_CHECK(stubs().seen.size() == 1u);
                        GA2T_CHECK(got == 0x7766554433221100ull); // the call's whole v0 replaces the initial value
                    }
                    GA2T_CHECK(env.preserved());
                }
            // calls in child order with the argument passed on whole; the last v0 stays (also when it is 0)
            for (int variant = 0; variant < 3; ++variant)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                setChild(0, 0x40u, 0x10, 0);
                setChild(2, 0x40u, -0x20, 1);
                setChild(15, 0x40u, 0x28, 2);
                put32(kSelf + 0x3cu + 4u, 0u); // +0x40 stays 0
                const uint64_t arg = variant == 2 ? 0x2ull : 0x100000005ull;
                stubs().results[0] = {0x1111111122222222ull};
                stubs().results[1] = {0x3333333344444444ull};
                stubs().results[2] = {variant == 1 ? 0ull : 0x8899aabbccddeeffull};
                const uint64_t got = invoke<&Common_BroadcastSlot40_C00353>(env, guest, kAddr_Common_BroadcastSlot40_C00353, gptr<void>(kSelf), arg);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 3u);
                if (seen.size() == 3u)
                {
                    GA2T_CHECK(seen[0].stub == 0u && seen[1].stub == 1u && seen[2].stub == 2u);
                    GA2T_CHECK(seen[0].a0 == sx(kChild[0] + 0x10u) && seen[1].a0 == sx(kChild[2] - 0x20u) && seen[2].a0 == sx(kChild[15] + 0x28u));
                    for (const Seen &s : seen)
                    {
                        GA2T_CHECK(s.a1 == arg);
                        GA2T_CHECK(s.sp == kStack - 0x30u - kCalloutGap);
                        GA2T_CHECK(framePatternOk(s, {16u, 17u, 18u, 19u}, 4u)); // sd s0..s3 at 0..0x18, sd ra at 0x20
                    }
                }
                GA2T_CHECK(got == (variant == 1 ? 0ull : 0x8899aabbccddeeffull));
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW115Broadcast);

    // C00346: slot 8 of each child; 1 when any whole v0 is nonzero; nothing when +0x40 is set; the argument loses bits 16..23
    // (whole register mask 0xffffff... 00ffff) when +0x4c is zero.
    int runW115AnyChild()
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
                setChild(1, 8u, 0x30, 0);
                setChild(7, 8u, -0x30, 1);
                setChild(14, 8u, 0, 2);
                put32(kSelf + 0x40u, c.w40);
                put32(kSelf + 0x4cu, c.w4c);
                stubs().results[0] = {c.r0};
                stubs().results[1] = {c.r1};
                stubs().results[2] = {c.r2};
                const uint64_t got = invoke<&Common_AnyChildSlot8_C00346>(env, guest, kAddr_Common_AnyChildSlot8_C00346, gptr<void>(kSelf), c.arg);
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
                        GA2T_CHECK(s.sp == kStack - 0x40u - kCalloutGap);
                        // sd s0..s5 at 0..0x28, sd ra at 0x30
                        GA2T_CHECK(framePatternOk(s, {16u, 17u, 18u, 19u, 20u, 21u}, 6u));
                    }
                }
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW115AnyChild);

    // C00462: end one child (slot 0x10 of the vtable at child +0xc8, dt in f12) or all six; resets the word at +0x18.
    int runW115EndChildren()
    {
        const int before = counters().failures;
        constexpr uint32_t kSecond = 0x00930000u; // the +0xc8 vtables
        const auto place = [](unsigned index, int16_t adjust, unsigned stub) {
            put32(kSelf + 4u * index, kChild[index]);
            put32(kChild[index] + 0xc8u, kSecond + 0x100u * index);
            put16(kSecond + 0x100u * index + 0x10u, static_cast<uint16_t>(adjust));
            put32(kSecond + 0x100u * index + 0x14u, stubAddress(stub));
        };
        struct Case
        {
            int64_t index;
            uint32_t current; // the word at +0x18
            bool resets;
            std::vector<unsigned> called; // the children called, in order
        };
        const float dt = 1.5f;
        const Case cases[] = {
            {-1, 7u, true, {0u, 1u, 2u, 3u, 5u}},
            {-1, 0xffffffffu, true, {0u, 1u, 2u, 3u, 5u}},
            {2, 2u, true, {2u}},
            {2, 3u, false, {2u}},
            {4, 4u, true, {}},                        // child 4 is null: no call, still reset
            {0x100000002ll, 2u, false, {2u}},           // low 32 bits address child 2, but the compare uses the whole register
            {0x100000000ll, 0u, false, {0u}},          // child 0
            {-2, 0xfffffffeu, true, {}},                // 0xfffffffe words before self: null
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                place(0, 0x10, 0);
                place(1, -0x10, 1);
                place(2, 0x4, 0);
                place(3, 0, 2);
                place(5, 0x7ff0, 3);
                put32(kSelf + 0x18u, c.current);
                put32(kSelf - 4u, 0u);
                (void)invoke<&Common_EndChildren_C00462>(env, guest, kAddr_Common_EndChildren_C00462, gptr<void>(kSelf), c.index, dt);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == c.called.size());
                unsigned n = 0;
                if (seen.size() == c.called.size())
                    for (unsigned child : c.called)
                    {
                        const Seen &s = seen[n++];
                        const int16_t adjusts[6] = {0x10, -0x10, 0x4, 0, 0, 0x7ff0};
                        GA2T_CHECK(s.a0 == sx(kChild[child] + static_cast<uint32_t>(static_cast<int32_t>(adjusts[child]))));
                        GA2T_CHECK(s.f12 == floatBitsOf(dt));
                        GA2T_CHECK(s.f20 == floatBitsOf(dt)); // mov.s f20, f12 before the calls
                        GA2T_CHECK(s.sp == kStack - 0x30u - kCalloutGap);
                        GA2T_CHECK(s.frame[0] == pattern(16u) && s.frame[1] == pattern(17u) && s.frame[2] == pattern(18u) && s.frame[3] == kReturn);
                        GA2T_CHECK(static_cast<uint32_t>(s.frame[4]) == 0x3f000000u + 20u); // swc1 f20, 0x20(sp): the caller's f20
                    }
                GA2T_CHECK(get32(kSelf + 0x18u) == (c.resets ? 0xffffffffu : c.current));
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW115EndChildren);
}
GA2_END_DISC_NS
