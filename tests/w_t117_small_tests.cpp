// t117: art-free tests of C02832, C01451, C01380 and C01021 (src/game/w_t117_small.cpp). The jalr callee of C01021 and the opcode
// handler behind C02832 are stub handlers in the test function table (tests/w_t112_support.h). Every case runs as a guest entry
// (through the real call-in thunk, which also checks that ra and sp come back) and as a C++ call. Expected values come from the
// listings: the frame words, the constants stored at the per-disc offsets, the register the callee sees and the whole v0.
#include "ga2gen.h"

#include <cstdio>

#include "ga2/data_addr_wave_t117.h"
#include "w_t112_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t112test;

    namespace
    {
        constexpr uint32_t kObj = 0x00900400u;
        constexpr uint32_t L117(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Fade_C01021 == L117(0x2B, 0x68F4) && kData_Object_C01021 == L117(0x2B, 0x6640));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Fade_C01021 == L117(0x2D, 0x2DF4) && kData_Object_C01021 == L117(0x2D, 0x2B40));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Fade_C01021 == L117(0x2C, -0x7C0C) && kData_Object_C01021 == L117(0x2C, -0x7EC0));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Fade_C01021 == L117(0x2E, 0xE74) && kData_Object_C01021 == L117(0x2E, 0xBC0));
#else
        static_assert(kData_Fade_C01021 == L117(0x2D, 0x3E74) && kData_Object_C01021 == L117(0x2D, 0x3BC0));
#endif
        constexpr uint64_t kResult = 0x8877665544332211ull;

        template <auto Fn, class... Args>
        uint64_t enter(Fixture &f, bool guest, uint32_t entry, Args... args)
        {
            if (guest)
            {
                f.ctx.pc = entry;
                ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &f.ctx, &f.runtime());
                GA2T_CHECK(f.ctx.pc == static_cast<uint32_t>(kReturn));
                return get(f.ctx, 2u);
            }
            f.ctx.pc = 0x00400100u;
            return static_cast<uint64_t>(Fn(args...));
        }
        void checkRestored(Fixture &f)
        {
            GA2T_CHECK(get(f.ctx, 29u) == kStack);
            GA2T_CHECK(get(f.ctx, 31u) == kReturn);
        }

        // ------------------------------------------------------------------------------------------------ C02832
        // a0 (the object) -> word at +0 is the state: +0 the handler table, +8 the stream, +0xC the run state
        void caseOpcode(bool guest, uint32_t mode, uint64_t handlerResult, uint32_t expected, bool upper, uint32_t floatBits)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            constexpr uint32_t state = 0x00900800u, table = 0x00901000u, stream = 0x00902000u;
            put32(kObj, state);
            put32(state, table);
            put32(state + 8u, stream);
            put32(state + 0xCu, mode);
            put32(table, stubAddress(0));
            ::ga2::store<uint8_t>(stream, 0u);      // opcode 0
            ::ga2::store<uint8_t>(stream + 1u, 5u); // operand
            g_stubs[0].fallback = handlerResult;
            const uint64_t self = upper ? (0x0000005500000000ull | kObj) : kObj;
            float value;
            std::memcpy(&value, &floatBits, 4);
            set(f.ctx, 4u, self);
            std::memcpy(&f.ctx.f[12], &floatBits, 4);
            const uint64_t result = enter<&Game_RunOpcodeStreamNonZero_C02832>(f, guest, kAddr_Game_RunOpcodeStreamNonZero_C02832, self, value);
            GA2T_CHECK(ld64(kStack - 0x10u) == kReturn); // ra at the base of the 0x10 frame
            GA2T_CHECK(result == expected);
            if (mode != 0u && mode != 2u)
            {
                GA2T_CHECK(g_stubs[0].seen.size() == 1u);
                if (g_stubs[0].seen.size() == 1u)
                {
                    GA2T_CHECK(g_stubs[0].seen[0].a0 == kObj); // C00497's own a0: the pointer, narrowed
                    GA2T_CHECK(g_stubs[0].seen[0].a1 == self); // the whole register a0 as a1
                    GA2T_CHECK(g_stubs[0].seen[0].f12 == floatBits);
                    GA2T_CHECK(static_cast<uint32_t>(g_stubs[0].seen[0].sp) < kStack - 0x10u);
                }
            }
            else
            {
                GA2T_CHECK(g_stubs[0].seen.empty());
            }
            checkRestored(f);
        }

        // ------------------------------------------------------------------------------------------------ C01451, C01380
        // The slot object C01531 works on (Game_EndCgSlotChange_C01531, tested in its own wave): with bit 0 of its flag word set it clears
        // the bit and calls the callback word with (slot, 4, the argument word). The offsets are that function's per-disc numbers.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFlags1531 = 0x1e8u, kCallback1531 = 0x1fcu, kArgument1531 = 0x200u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlags1531 = 0x24cu, kCallback1531 = 0x260u, kArgument1531 = 0x264u;
#else
        constexpr uint32_t kFlags1531 = 0x1ecu, kCallback1531 = 0x200u, kArgument1531 = 0x204u;
#endif
        constexpr uint32_t kSlotObject = 0x00910000u;
        void armSlot()
        {
            put32(kSlotObject + kFlags1531, 0x80000001u);
            put32(kSlotObject + kCallback1531, stubAddress(0));
            put32(kSlotObject + kArgument1531, 0x80000005u);
            g_stubs[0].fallback = 0u;
        }
        // the callee C01531 ran on the slot pointer: flag bit cleared, callback seen with (slot, 4, argument), below both frames
        void checkSlotEnded()
        {
            GA2T_CHECK(get32(kSlotObject + kFlags1531) == 0x80000000u);
            GA2T_CHECK(g_stubs[0].seen.size() == 1u);
            if (g_stubs[0].seen.size() == 1u)
            {
                GA2T_CHECK(g_stubs[0].seen[0].a0 == kSlotObject);
                GA2T_CHECK(g_stubs[0].seen[0].a1 == 4u);
                GA2T_CHECK(g_stubs[0].seen[0].a2 == sx(0x80000005u));
                GA2T_CHECK(static_cast<uint32_t>(g_stubs[0].seen[0].sp) < kStack - 0x10u - 0x20u);
            }
        }

#if !GA2_DISC_IS(ZETTAI)
        void caseSlotState(bool guest)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            constexpr uint32_t slot = kSlotObject;
            for (uint32_t offset = 0; offset < 0x40u; offset += 4u)
                put32(kObj + offset, 0x11110000u + offset);
            put32(kObj + 8u, slot);
            armSlot();
            set(f.ctx, 4u, kObj);
            const uint64_t result = enter<&Game_ResetCgSlotState_C01451>(f, guest, kAddr_Game_ResetCgSlotState_C01451, gptr<void>(kObj));
            GA2T_CHECK(result == 0xffffffffffffffffull); // v0 = -1, sign-extended
            GA2T_CHECK(ld64(kStack - 0x10u) == kJunk + 16u);       // s0
            GA2T_CHECK(ld64(kStack - 0x10u + 8u) == kReturn);      // ra
            for (uint32_t offset = 0; offset < 0x40u; offset += 4u)
            {
                uint32_t expected = 0x11110000u + offset;
                if (offset == 0x10u || offset == 0xCu)
                    expected = 4u;
                if (offset == 0x14u || offset == 0x18u || offset == 0x20u)
                    expected = 0xffffffffu;
                if (offset == 8u)
                    expected = slot; // the slot pointer is read, not changed
                GA2T_CHECK(get32(kObj + offset) == expected);
            }
            checkSlotEnded();
            checkRestored(f);
            GA2T_CHECK(get(f.ctx, 16u) == kJunk + 16u);
        }
#endif

        void caseSlotStateBig(bool guest)
        {
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kSlot = 0x1E4u, kA = 0xE50u, kB = 0xE68u, kC = 0xE4Cu, kD = 0xE54u, kE = 0xE58u, kF = 0xF70u, kG = 0xE70u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kSlot = 0x1B0u, kA = 0x10C0u, kB = 0x10D8u, kC = 0x10BCu, kD = 0x10C4u, kE = 0x10C8u, kF = 0x11E0u, kG = 0x10E0u;
#elif GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kSlot = 0x1E8u, kA = 0xE54u, kB = 0xE6Cu, kC = 0xE50u, kD = 0xE58u, kE = 0xE5Cu, kF = 0xF74u, kG = 0xE74u;
#else
            constexpr uint32_t kSlot = 0x148u, kA = 0xD14u, kB = 0xD2Cu, kC = 0xD10u, kD = 0xD18u, kE = 0xD1Cu, kF = 0xE34u, kG = 0xD34u;
#endif
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            constexpr uint32_t slot = kSlotObject, size = 0x1400u;
            for (uint32_t offset = 0; offset < size; offset += 4u)
                put32(kObj + offset, 0x22220000u + offset);
            put32(kObj + kSlot, slot);
            armSlot();
            set(f.ctx, 4u, kObj);
            const uint64_t result = enter<&Game_ResetCgSlotStateBig_C01380>(f, guest, kAddr_Game_ResetCgSlotStateBig_C01380, gptr<void>(kObj));
            GA2T_CHECK(result == 0xffffffffffffffffull);
            GA2T_CHECK(ld64(kStack - 0x10u) == kJunk + 16u);
            GA2T_CHECK(ld64(kStack - 0x10u + 8u) == kReturn);
            for (uint32_t offset = 0; offset < size; offset += 4u)
            {
                uint32_t expected = 0x22220000u + offset;
                if (offset == kSlot)
                    expected = slot;
                if (offset == kA || offset == kC)
                    expected = 4u;
                if (offset == kB || offset == kD || offset == kE)
                    expected = 0xffffffffu;
                if (offset == (kF & ~3u))
                    expected = (expected & ~(0xffu << ((kF & 3u) * 8u)));
                if (offset == (kG & ~3u))
                    expected = (expected & ~(0xffu << ((kG & 3u) * 8u)));
                GA2T_CHECK(get32(kObj + offset) == expected);
            }
            checkSlotEnded();
            checkRestored(f);
        }

        // ------------------------------------------------------------------------------------------------ C01021
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kCleared1021 = 0xA0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCleared1021 = 0x88u;
#else
        constexpr uint32_t kCleared1021 = 0x68u;
#endif
        void caseFadeAndNotify(bool guest, int16_t adjustment, uint64_t stubResult)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            constexpr uint32_t fade = 0x00920000u, holder = 0x00921000u, object = 0x00922000u, vtable = 0x00923000u;
            constexpr uint32_t selfSize = 0x100u;
            for (uint32_t offset = 0; offset < selfSize; offset += 4u)
                put32(kObj + offset, 0x33330000u + offset);
            for (uint32_t offset = 0; offset < 0x20u; offset += 4u)
                put32(fade + offset, 0x44440000u + offset);
            put32(kData_Fade_C01021, fade);
            put32(kData_Object_C01021, holder);
            put32(holder, object);
            put32(object + 0x34u, vtable);
            put16(vtable + 0x20u, static_cast<uint16_t>(adjustment));
            put32(vtable + 0x24u, stubAddress(0));
            g_stubs[0].fallback = stubResult;
            set(f.ctx, 4u, kObj);
            const uint64_t result = enter<&Game_ResetFadeAndNotify_C01021>(f, guest, kAddr_Game_ResetFadeAndNotify_C01021, gptr<void>(kObj));
            GA2T_CHECK(result == stubResult);
            // the frame: s0 at +0, ra at +8
            GA2T_CHECK(ld64(kStack - 0x10u) == kJunk + 16u);
            GA2T_CHECK(ld64(kStack - 0x10u + 8u) == kReturn);
            for (uint32_t offset = 0; offset < selfSize; offset += 4u)
            {
                const uint32_t expected = (offset == kCleared1021 || offset == 8u) ? 0u : 0x33330000u + offset;
                GA2T_CHECK(get32(kObj + offset) == expected);
            }
            // Common_InitFade: +0x10 = 0, +8 = 0x80000000, +0xc = 0x3f000000, +0 = +4 = 0; the rest untouched
            GA2T_CHECK(get32(fade + 0u) == 0u && get32(fade + 4u) == 0u && get32(fade + 8u) == 0x80000000u);
            GA2T_CHECK(get32(fade + 0xCu) == 0x3f000000u && get32(fade + 0x10u) == 0u && get32(fade + 0x14u) == 0x44440014u);
            GA2T_CHECK(g_stubs[0].seen.size() == 1u);
            if (g_stubs[0].seen.size() == 1u)
            {
                const Seen &s = g_stubs[0].seen[0];
                GA2T_CHECK(s.a0 == sx(object + static_cast<uint32_t>(static_cast<int32_t>(adjustment))));
                GA2T_CHECK(s.a1 == 9u && s.a2 == 2u);
                GA2T_CHECK(static_cast<uint32_t>(s.sp) < kStack - 0x10u);
            }
            checkRestored(f);
        }
    }

    int runW117Opcode()
    {
        const int before = counters().failures;
        const int checksBefore = counters().checks;
        for (const bool guest : {true, false})
        {
            for (const bool upper : {false, true})
            {
                for (const uint32_t floatBits : {0x3fc00000u, 0x80000000u, 0x7fc01234u})
                {
                    caseOpcode(guest, 0u, 0u, 1u, upper, floatBits);          // run state 0: C00497 returns 2 -> 1
                    caseOpcode(guest, 2u, 0u, 1u, upper, floatBits);          // run state 2: C00497 returns 1 -> 1
                    caseOpcode(guest, 1u, 7u, 0u, upper, floatBits);          // another handler result: C00497 returns 0 -> 0
                    caseOpcode(guest, 1u, 2u, 1u, upper, floatBits);          // handler result 2: returns 1 -> 1
                    caseOpcode(guest, 1u, 0x100000000ull, 0u, upper, floatBits); // whole-register result with a zero low word: not 0, not 2
                }
            }
        }
        std::printf("[t117] %s %s: %d checks\n", GA2_DISC_NAME, __func__, counters().checks - checksBefore);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW117Opcode);

    int runW117SlotState()
    {
        const int before = counters().failures;
        const int checksBefore = counters().checks;
        for (const bool guest : {true, false})
        {
#if !GA2_DISC_IS(ZETTAI)
            caseSlotState(guest);
#endif
            caseSlotStateBig(guest);
        }
        std::printf("[t117] %s %s: %d checks\n", GA2_DISC_NAME, __func__, counters().checks - checksBefore);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW117SlotState);

    int runW117FadeAndNotify()
    {
        const int before = counters().failures;
        const int checksBefore = counters().checks;
        for (const bool guest : {true, false})
        {
            caseFadeAndNotify(guest, 0, kResult);
            caseFadeAndNotify(guest, 0x10, 0u);
            caseFadeAndNotify(guest, -0x20, 0xffffffff80000000ull);
            caseFadeAndNotify(guest, 0x7fff, 1u);
            caseFadeAndNotify(guest, -0x8000, kResult);
        }
        std::printf("[t117] %s %s: %d checks\n", GA2_DISC_NAME, __func__, counters().checks - checksBefore);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW117FadeAndNotify);
}
GA2_END_DISC_NS
