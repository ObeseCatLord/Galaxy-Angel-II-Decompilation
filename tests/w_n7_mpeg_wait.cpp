// N7: the parts of _sceMpegDispatchMpegCbNodata (C05258) that need no runtime: its null checks. The callback call, the wait
// loop and the IPU registers need a runtime and are covered by ps2x_tests (indirect calls) and the lockstep runs.
#include "ga2gen.h"

#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    int runN7MpegWait()
    {
        installArena();
        const int before = counters().failures;
        R5900Context &ctx = installContext();
        ctx.r[29] = _mm_cvtsi64_si128(0x00f00000);
        const uint32_t mpeg = 0x00300000u, table = 0x00310000u;
        // no object: returns 1 without looking further
        GA2T_CHECK(_sceMpegDispatchMpegCbNodata(::ga2::gptr<void>(0u)) == 1);
        // an object without a callback table
        GA2T_CHECK(_sceMpegDispatchMpegCbNodata(::ga2::gptr<void>(mpeg)) == 1);
        // a table without a function
        *reinterpret_cast<uint32_t *>(mem(mpeg + 0x40u)) = table;
        GA2T_CHECK(_sceMpegDispatchMpegCbNodata(::ga2::gptr<void>(mpeg)) == 1);
        // the frame is given back: sp and gp as they were
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[29]) == 0x00f00000);
        return counters().failures - before;
    }
    GA2T_REGISTER(runN7MpegWait);
} // namespace tests
GA2_END_DISC_NS
