// Art-free synthetic tests for the timer-object readers of wave t78 (C04568 Folded, C04569 Scaled). The timer object's
// "registers" are RAM words (the same path as n5_k_tests.cpp). Expected floats are computed from the listing's formulas with
// operands whose single-precision products and quotients are exact, and compared bit for bit.
#include "ga2gen.h"

#include "ga2/data_addr_n4_s.h"
#include "ga2/fpu.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        uint32_t bitsOf(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        float fromBits(uint32_t b)
        {
            float f;
            std::memcpy(&f, &b, 4);
            return f;
        }

        struct Timer
        {
            uint32_t object = 0x00630000u, mode = 0x00630100u, count = 0x00630104u;
            void set(int32_t sign, uint64_t high, uint32_t countWord, uint32_t modeWord)
            {
                ::ga2::store<uint32_t>(object + 0x00, mode);
                ::ga2::store<uint32_t>(object + 0x04, count);
                ::ga2::store<uint64_t>(object + 0x10, high);
                ::ga2::store<int32_t>(object + 0x18, sign);
                ::ga2::store<uint32_t>(count, countWord);
                ::ga2::store<uint32_t>(mode, modeWord);
            }
        };
    }

    int runWT78Timer()
    {
        const int before = counters().failures;
        R5900Context &c = installContext();
        Timer t;
        ::ga2::store<int32_t>(kData_TickScaleInt, 4);
        ::ga2::store<uint32_t>(kData_TickScaleFloat, bitsOf(2.0f));
        const float k0 = fromBits(0x31e90452u), k1 = fromBits(0x33e90452u), k2 = fromBits(0x35e90452u);
        for (int enabled = 0; enabled < 2; ++enabled)
        {
            c.cop0_status = enabled ? 0x00010001u : 0x00000001u;
            const uint32_t statusBefore = c.cop0_status;
            // running timer: ticks = (high << 16) | count with the pending-overflow bit adding one to high; the count word is
            // the low 16 bits, so ticks = 2^k are exact in float. high 3, count 0 -> ticks 0x30000 is not a power of two: use
            // high 4 (ticks 0x40000), and high 3 + overflow (ticks 0x40000 again).
            struct Case { int32_t sign; uint64_t high; uint32_t count; uint32_t modeWord; uint64_t ticks; };
            const Case cases[] = {
                {0, 4, 0, 0x000u, 0x40000u},       // clock 0, no overflow
                {0, 3, 0, 0x800u, 0x40000u},       // clock 0, pending overflow adds one to the high part
                {0, 0, 0x2000u, 0x001u, 0x2000u},  // clock 1
                {0, 0, 0x4000u, 0x002u, 0x4000u},  // clock 2, bit 0x800 clear
                {0, 8, 0, 0x003u, 0x80000u},       // clock 3
                {0, 7, 0, 0x803u, 0x80000u},       // clock 3 with the overflow bit (bits above 3 do not change the clock)
                {-1, 0x1234, 0x10000u, 0x000u, 0x10000u},   // free running: +0x18 negative, count only (high part ignored)
                {-5, 0x1234, 0x20000u, 0x003u, 0x20000u},   // negative values other than -1
                {-1, 0x1234, 0x80000000u, 0x002u, 0x80000000u}, // count with the top bit set is zero-extended
            };
            for (const Case &k : cases)
            {
                c.cop0_status = statusBefore;
                t.set(k.sign, k.high, k.count, k.modeWord);
                const uint32_t clock = k.modeWord & 3u;
                const float f = static_cast<float>(k.ticks); // exact: a power of two
                // C04560 (Folded): clocks 0..2 scale by the constants, clock 3 by 1 / (float)4
                float folded = clock == 0 ? f * k0 : clock == 1 ? f * k1 : clock == 2 ? f * k2 : f * 0.25f;
                const float got = Timer_ElapsedFolded_C04568(gptr<void>(t.object));
                GA2T_CHECK(bitsOf(got) == bitsOf(folded));
                GA2T_CHECK(c.cop0_status == statusBefore); // interrupts restored as they were
                // C04561 (Scaled): w = 2.0, w * 100 = 200; clock 3 divides by 4 (exact), the others by the bus clock
                const float busClock = fromBits(0x4d0ca000u);
                const float w100 = 200.0f;
                float scaled = clock == 0 ? f * ::ga2::fdivS(w100, busClock)
                             : clock == 1 ? f * ::ga2::fdivS(w100 * 16.0f, busClock)
                             : clock == 2 ? f * ::ga2::fdivS(w100 * 256.0f, busClock)
                                          : f * 50.0f;
                c.cop0_status = statusBefore;
                t.set(k.sign, k.high, k.count, k.modeWord);
                const float gotScaled = Timer_ElapsedScaled_C04569(gptr<void>(t.object));
                GA2T_CHECK(bitsOf(gotScaled) == bitsOf(scaled));
                GA2T_CHECK(c.cop0_status == statusBefore);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT78Timer);
} // namespace tests
GA2_END_DISC_NS
