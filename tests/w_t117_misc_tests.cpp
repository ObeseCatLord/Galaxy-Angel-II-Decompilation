// t117: art-free tests of C02167, C01518 and C01939 (src/game/w_t117_misc.cpp). The callback of C01518 is a stub handler in the test
// function table (tests/w_t112_support.h). Every case runs as a guest entry (through the real call-in thunk) and as a C++ call.
// Expected values come from the listings: the words stored, the branch conditions, the register the callee sees and the whole v0;
// the float model of C01939 is written out step by step from the listing's single-precision operations with the callees
// (atan2f wrapper, modff, both with their own tests) as the oracle for their part.
#include "ga2gen.h"

#include <cstdio>

#include "w_t112_support.h"

#include <bit>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t112test;

    namespace
    {
        constexpr uint32_t kObj = 0x00900400u;
        constexpr uint64_t kResult = 0x8877665544332211ull;

        void checkRestored(Fixture &f)
        {
            GA2T_CHECK(get(f.ctx, 29u) == kStack);
            GA2T_CHECK(get(f.ctx, 31u) == kReturn);
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // ------------------------------------------------------------------------------------------------ C02167
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kState = 0x354u, kA = 0x3ECu, kB = 0x208u, kC = 0x35Cu, kSelf = 0x360u, kClear = 0xB74u, kMode = 20u, kCheck = 0x7FCu,
                           kOneOrConst = 0x3Du;
#else
        constexpr uint32_t kState = 0x334u, kA = 0x3BCu, kB = 0x204u, kC = 0x33Cu, kSelf = 0x340u, kClear = 0xA74u, kMode = 10u, kCheck = 0x71Cu,
                           kOneOrConst = 0x33u;
#endif
        constexpr uint32_t kSize2167 = 0xC00u;

        void caseResetScene(bool guest, uint32_t word16c, uint32_t check, uint32_t flags)
        {
            Fixture f(0);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            for (uint32_t offset = 0; offset < kSize2167; offset += 4u)
                put32(kObj + offset, 0x55550000u + offset);
            put32(kObj + 0x16Cu, word16c);
            put32(kObj + kCheck, check);
            put32(kObj + 0x3Cu, flags);
            set(f.ctx, 4u, kObj);
            uint64_t result;
            if (guest)
            {
                f.ctx.pc = kAddr_Game_ResetSceneObject_C02167;
                ::ga2::abi::callin<&Game_ResetSceneObject_C02167, 0u>(::ga2::g_arena, &f.ctx, &f.runtime());
                GA2T_CHECK(f.ctx.pc == static_cast<uint32_t>(kReturn));
                result = get(f.ctx, 2u);
            }
            else
            {
                f.ctx.pc = 0x00400100u;
                result = static_cast<uint64_t>(static_cast<int64_t>(Game_ResetSceneObject_C02167(gptr<void>(kObj))));
            }
            const bool clearsWord = word16c == 1u || word16c == kOneOrConst;
            const bool setsBit = !(word16c == kMode && check == 0u);
            GA2T_CHECK(ld64(kStack - 0x10u) == kJunk + 16u);
            GA2T_CHECK(ld64(kStack - 0x10u + 8u) == kReturn);
            for (uint32_t offset = 0; offset < kSize2167; offset += 4u)
            {
                uint32_t expected = 0x55550000u + offset;
                if (offset == kState)
                    expected = 9u;
                if (offset == 0x1B8u || offset == kA || offset == kB || offset == kC)
                    expected = 0u;
                if (offset == kSelf)
                    expected = kObj;
                if (offset == kClear && clearsWord)
                    expected = 0u;
                if (offset == 0x16Cu)
                    expected = word16c;
                if (offset == kCheck)
                    expected = check;
                if (offset == 0x3Cu)
                    expected = setsBit ? (flags | 1u) : flags;
                GA2T_CHECK(get32(kObj + offset) == expected);
            }
            GA2T_CHECK(result == (setsBit ? sx(flags | 1u) : 0u));
            checkRestored(f);
            GA2T_CHECK(get(f.ctx, 16u) == kJunk + 16u);
        }
#endif

        // ------------------------------------------------------------------------------------------------ C01518
        void caseStartCgSlot(bool guest, uint32_t flags6c, bool hasCallback, bool upper, uint32_t objFlags, uint32_t word7c)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            constexpr uint32_t manager = 0x00910000u, object = 0x00911000u;
            for (uint32_t offset = 0; offset < 0x100u; offset += 4u)
                put32(kObj + offset, 0x66660000u + offset);
            for (uint32_t offset = 0; offset < 0x100u; offset += 4u)
                put32(object + offset, 0);
            put32(object + 0x10u, objFlags);
            put32(object + 0x38u, 0x00123456u);
            put32(kObj + 0x48u, manager);
            put32(kObj + 0x50u, object);
            put32(kObj + 0x6Cu, flags6c);
            put32(kObj + 0x78u, hasCallback ? stubAddress(0) : 0u);
            put32(kObj + 0x7Cu, word7c);
            g_stubs[0].fallback = kResult;
            const uint64_t self = upper ? (0x0000007700000000ull | kObj) : kObj;
            set(f.ctx, 4u, self);
            uint64_t result;
            if (guest)
            {
                f.ctx.pc = kAddr_Game_StartCgSlotObject_C01518;
                ::ga2::abi::callin<&Game_StartCgSlotObject_C01518, 0u>(::ga2::g_arena, &f.ctx, &f.runtime());
                GA2T_CHECK(f.ctx.pc == static_cast<uint32_t>(kReturn));
                result = get(f.ctx, 2u);
            }
            else
            {
                f.ctx.pc = 0x00400100u;
                result = Game_StartCgSlotObject_C01518(self);
            }
            GA2T_CHECK(ld64(kStack - 0x10u) == kJunk + 16u); // the caller's s0 (sd before s0 = a0)
            GA2T_CHECK(ld64(kStack - 0x10u + 8u) == kReturn);
            const bool run = (flags6c & 1u) != 0u;
            const uint32_t newFlags = (flags6c & 0xfffffff6u) | 0x10u;
            for (uint32_t offset = 0; offset < 0x100u; offset += 4u)
            {
                uint32_t expected = 0x66660000u + offset;
                if (offset == 0x48u)
                    expected = manager;
                if (offset == 0x50u)
                    expected = object;
                if (offset == 0x6Cu)
                    expected = run ? newFlags : flags6c;
                if (offset == 0x78u)
                    expected = hasCallback ? stubAddress(0) : 0u;
                if (offset == 0x7Cu)
                    expected = word7c;
                GA2T_CHECK(get32(kObj + offset) == expected);
            }
            // Cg_Start(0.0f, manager, object, 2): bit 29 set and bit 1 clear -> flags (f & ~5) | 2, duration 0.0f at +0x74, +0x70 = 0,
            // the high byte of +0x38 = 0xff (the zero object has kind 0)
            const bool started = run && (objFlags & 0x20000000u) != 0u && (objFlags & 2u) == 0u;
            GA2T_CHECK(get32(object + 0x10u) == (started ? ((objFlags & 0xfffffffau) | 2u) : objFlags));
            GA2T_CHECK(get32(object + 0x38u) == (started ? 0xff123456u : 0x00123456u));
            GA2T_CHECK(get32(object + 0x74u) == 0u && get32(object + 0x70u) == 0u);
            if (run && hasCallback)
            {
                GA2T_CHECK(g_stubs[0].seen.size() == 1u);
                if (g_stubs[0].seen.size() == 1u)
                {
                    GA2T_CHECK(g_stubs[0].seen[0].a0 == self); // the whole register
                    GA2T_CHECK(g_stubs[0].seen[0].a1 == 4u);
                    GA2T_CHECK(g_stubs[0].seen[0].a2 == sx(word7c));
                    GA2T_CHECK(static_cast<uint32_t>(g_stubs[0].seen[0].sp) < kStack - 0x10u);
                }
                GA2T_CHECK(result == kResult);
            }
            else
            {
                GA2T_CHECK(g_stubs[0].seen.empty());
                GA2T_CHECK(result == (run ? sx(newFlags) : 0u));
            }
            checkRestored(f);
        }

        // ------------------------------------------------------------------------------------------------ C01939
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kY = 0x190u, kX = 0x198u;
#else
        constexpr uint32_t kY = 0x1A0u, kX = 0x1A8u;
#endif
        int g_wrapDown = 0, g_wrapUp = 0; // how often the model took the two wrap branches
        uint32_t bitsOf(float v) { return std::bit_cast<uint32_t>(v); }
        float floatOf(uint32_t b) { return std::bit_cast<float>(b); }

        void caseAngle(bool guest, uint32_t yBits, uint32_t xBits)
        {
            Fixture f(0);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            for (uint32_t offset = 0; offset < 0x200u; offset += 4u)
                put32(kObj + offset, 0x77770000u + offset);
            put32(kObj + kY, yBits);
            put32(kObj + kX, xBits);
            const uint32_t f20Before = 0x41234567u;
            f.ctx.f[20] = floatOf(f20Before);
            // the model: the listing's operations in order (the callees are the oracle for their part)
            const float twoPi = floatOf(0x40C90FDAu), pi = floatOf(0x40490FDAu);
            const float atan = Libc_Atan2fWrapper_C05484(floatOf(yBits), floatOf(xBits));
            const float quotient = atan / twoPi;
            uint32_t modffStore = 0x00930000u;
            const float fraction = Libc_modff(quotient, gptr<float>(modffStore));
            float expected = fraction * twoPi;
            if (pi < expected)
            {
                expected = expected - twoPi;
                ++g_wrapDown;
            }
            else if (expected <= -pi)
            {
                expected = expected + twoPi;
                ++g_wrapUp;
            }
            set(f.ctx, 4u, kObj);
            uint32_t got;
            if (guest)
            {
                f.ctx.pc = kAddr_Game_AngleOfFloatPair_C01939;
                ::ga2::abi::callin<&Game_AngleOfFloatPair_C01939, 0u>(::ga2::g_arena, &f.ctx, &f.runtime());
                GA2T_CHECK(f.ctx.pc == static_cast<uint32_t>(kReturn));
                got = bitsOf(f.ctx.f[0]);
            }
            else
            {
                f.ctx.pc = 0x00400100u;
                got = bitsOf(Game_AngleOfFloatPair_C01939(gptr<void>(kObj)));
            }
            GA2T_CHECK(got == bitsOf(expected));
            // the frame: f20 at +0x18, ra at +0x10; f20 itself comes back
            GA2T_CHECK(get32(kStack - 0x20u + 0x18u) == f20Before);
            GA2T_CHECK(ld64(kStack - 0x20u + 0x10u) == kReturn);
            GA2T_CHECK(bitsOf(f.ctx.f[20]) == f20Before);
            checkRestored(f);
            // the object is only read
            for (uint32_t offset = 0; offset < 0x200u; offset += 4u)
                if (offset != kY && offset != kX)
                    GA2T_CHECK(get32(kObj + offset) == 0x77770000u + offset);
        }
    }

    int runW117ResetScene()
    {
        const int before = counters().failures;
        const int checksBefore = counters().checks;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        for (const bool guest : {true, false})
        {
            for (const uint32_t flags : {0u, 0x80000000u, 0x00000001u, 0xfffffffeu})
            {
                for (const uint32_t check : {0u, 1u, 0x80000000u})
                {
                    for (const uint32_t word : {1u, kOneOrConst, kMode, 0u, 5u, 0x80000000u, 0xffffffffu})
                        caseResetScene(guest, word, check, flags);
                }
            }
            caseResetScene(guest, kOneOrConst == 0x33u ? 0x3Du : 0x33u, 0u, 0x10u); // the other family's constant: not a match
        }
#endif
        std::printf("[t117] %s %s: %d checks\n", GA2_DISC_NAME, __func__, counters().checks - checksBefore);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW117ResetScene);

    int runW117StartCgSlot()
    {
        const int before = counters().failures;
        const int checksBefore = counters().checks;
        for (const bool guest : {true, false})
        {
            for (const bool upper : {false, true})
            {
                caseStartCgSlot(guest, 0xf000000fu, false, upper, 0x20000000u, 0x1234u);   // run, no callback, object started
                caseStartCgSlot(guest, 0xf000000fu, true, upper, 0x20000000u, 0x80000001u); // run, callback with a negative word
                caseStartCgSlot(guest, 0x00000001u, true, upper, 0x00000000u, 0u);         // run, bit 29 clear: Cg_Start refuses
                caseStartCgSlot(guest, 0x00000001u, false, upper, 0x20000002u, 7u);        // bit 1 set: Cg_Start refuses
                caseStartCgSlot(guest, 0x00000008u, true, upper, 0x20000000u, 9u);         // bit 0 clear: nothing
                caseStartCgSlot(guest, 0xfffffffeu, false, upper, 0x20000000u, 9u);        // bit 0 clear, other bits set
                caseStartCgSlot(guest, 0x00000009u, false, upper, 0x20000004u, 3u);        // bits 0 and 3: cleared to 0x10
            }
        }
        std::printf("[t117] %s %s: %d checks\n", GA2_DISC_NAME, __func__, counters().checks - checksBefore);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW117StartCgSlot);

    int runW117AngleOfPair()
    {
        const int before = counters().failures;
        const int checksBefore = counters().checks;
        const uint32_t values[] = {0x00000000u, 0x80000000u, 0x3f800000u, 0xbf800000u, 0x40000000u, 0xc0400000u, 0x3dcccccdu,
                                   0xbe99999au, 0x42c80000u, 0xc2c80000u, 0x7f7fffffu, 0x00800000u};
        for (const bool guest : {true, false})
        {
            for (const uint32_t y : values)
                for (const uint32_t x : values)
                    caseAngle(guest, y, x);
        }
        // both wrap branches of the listing were taken (atan2f(+-0, -1) is a ulp beyond +-pi)
        GA2T_CHECK(g_wrapDown > 0 && g_wrapUp > 0);
        std::printf("[t117] %s %s: %d checks\n", GA2_DISC_NAME, __func__, counters().checks - checksBefore);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW117AngleOfPair);
}
GA2_END_DISC_NS
