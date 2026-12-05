// Art-free tests of the N5 group K natives (COP0: DIntr/EIntr and the timer read that brackets its registers with
// them). Compiled once per disc. The functions that write DMA/IPU hardware registers (receiveDataFromIPU,
// _sceMpegStopIpuDma, dmaRefImage, Dma_Write*IpuChcr) need the runtime's hardware path and are checked by the lockstep
// harness only (L1), not here.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/fpu.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    void testIntr()
    {
        R5900Context &c = installContext();
        c.cop0_status = 0x00010001u;
        GA2T_CHECK(DIntr() == 1);
        GA2T_CHECK(c.cop0_status == 0x00000001u);
        GA2T_CHECK(DIntr() == 0);
        GA2T_CHECK(c.cop0_status == 0x00000001u);
        GA2T_CHECK(EIntr() == 0);
        GA2T_CHECK(c.cop0_status == 0x00010001u);
        GA2T_CHECK(EIntr() == 1);
        GA2T_CHECK(c.cop0_status == 0x00010001u);
        // other Status bits are left alone
        c.cop0_status = 0xff57ffffu;
        GA2T_CHECK(DIntr() == 1 && c.cop0_status == 0xff56ffffu);
        GA2T_CHECK(EIntr() == 0 && c.cop0_status == 0xff57ffffu);
    }

    // A timer object whose "registers" are RAM words (the game's are hardware addresses: same code path in the native,
    // ga2::load, which takes the fast path for RAM).
    void testTimerRead()
    {
        R5900Context &c = installContext();
        const uint32_t t = 0x00610000u, mode = 0x00610100u, count = 0x00610104u;
        ::ga2::store<uint32_t>(t + 0x00, mode);
        ::ga2::store<uint32_t>(t + 0x04, count);
        ::ga2::store<uint64_t>(t + 0x10, 0x123456789aull);
        ::ga2::store<int32_t>(t + 0x18, 0);
        ::ga2::store<uint32_t>(count, 0x0000beefu);
        ::ga2::store<uint32_t>(mode, 0x00000001u);
        c.cop0_status = 0x00010001u;
        GA2T_CHECK(Timer_ReadTicks(gptr<void>(t)) == ((0x123456789aull << 16) | 0xbeefu));
        GA2T_CHECK(c.cop0_status == 0x00010001u); // re-enabled
        // pending overflow: the high part counts one more
        ::ga2::store<uint32_t>(mode, 0x00000801u);
        GA2T_CHECK(Timer_ReadTicks(gptr<void>(t)) == (((0x123456789aull + 1) << 16) | 0xbeefu));
        // interrupts disabled on entry stay disabled
        c.cop0_status = 0x00000001u;
        GA2T_CHECK(Timer_ReadTicks(gptr<void>(t)) == (((0x123456789aull + 1) << 16) | 0xbeefu));
        GA2T_CHECK(c.cop0_status == 0x00000001u);
        // a count with the top bit set is zero-extended, the high part is shifted as a 64-bit value
        ::ga2::store<uint32_t>(count, 0x80000001u);
        ::ga2::store<uint32_t>(mode, 0u);
        ::ga2::store<uint64_t>(t + 0x10, 0xffff000000000001ull);
        GA2T_CHECK(Timer_ReadTicks(gptr<void>(t)) == ((0xffff000000000001ull << 16) | 0x80000001ull));
        // free-running: +0x18 negative, count only
        ::ga2::store<int32_t>(t + 0x18, -1);
        c.cop0_status = 0x00010001u;
        GA2T_CHECK(Timer_ReadTicks(gptr<void>(t)) == 0x80000001ull);
        GA2T_CHECK(c.cop0_status == 0x00010001u);
    }

    void testElapsed()
    {
        R5900Context &c = installContext();
        c.cop0_status = 0x00010001u;
        // the game timer object is the Axl state block's member at +0x98 (Axl_GetStateMember98OrNull)
        const uint32_t timer = kData_StateBlock_7f8d20 + 0x98u;
        const uint32_t mode = 0x00620000u, count = 0x00620004u, stamp = 0x00620100u;
        ::ga2::store<int32_t>(kData_StateBlock_7f8d20 + 0x94u, 0);
        ::ga2::store<uint32_t>(timer + 0x00, mode);
        ::ga2::store<uint32_t>(timer + 0x04, count);
        ::ga2::store<int32_t>(timer + 0x18, 0);
        ::ga2::store<int32_t>(kData_TickScaleInt, 60);
        // clock source 3 (Tn_MODE & 3): units are ticks
        ::ga2::store<uint32_t>(mode, 3u);
        ::ga2::store<uint64_t>(timer + 0x10, 2u);
        ::ga2::store<uint32_t>(count, 0x1234u);
        ::ga2::store<uint64_t>(stamp + 0x10, 0x10000u);
        GA2T_CHECK(Timer_ElapsedSince(gptr<void>(stamp)) == 0x11234u);
        // 2^31 and more: the unsigned conversion path
        ::ga2::store<uint64_t>(timer + 0x10, 0x9000u);
        ::ga2::store<uint32_t>(count, 0u);
        ::ga2::store<uint64_t>(stamp + 0x10, 0u);
        GA2T_CHECK(Timer_ElapsedSince(gptr<void>(stamp)) == 0x90000000u);
        // clock source 0: ticks * 60 / 147456000
        ::ga2::store<uint32_t>(mode, 0u);
        ::ga2::store<uint64_t>(timer + 0x10, 0u);
        ::ga2::store<uint32_t>(count, 0u);
        ::ga2::store<uint64_t>(timer + 0x10, 147456000ull >> 16);
        ::ga2::store<uint32_t>(count, static_cast<uint32_t>(147456000ull & 0xffffu));
        {
            // truncation of Timer_ConvertTicks' float (the conversion itself is tested in n4_s_tests)
            const float f = Timer_ConvertTicks(147456000ull, 0);
            GA2T_CHECK(Timer_ElapsedSince(gptr<void>(stamp)) == static_cast<uint32_t>(::ga2::cvtWS(f)));
        }
        GA2T_CHECK(c.cop0_status == 0x00010001u);
    }

    int runN5K()
    {
        installArena();
        const int before = counters().failures;
        testIntr();
        testTimerRead();
        testElapsed();
        return counters().failures - before;
    }
} // namespace tests
GA2_END_DISC_NS
