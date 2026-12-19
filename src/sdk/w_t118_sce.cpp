// t118, sdk: iSetTimerAlarm (C06026), the libkernel routine that arms a one-shot alarm through a pooled record.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t118.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x0027aae8, mugen-1 0x002966e8, mugen-2 0x0027c5a8, eigou-1 0x002a3468, eigou-2 0x00297768; cluster C06026
// iSetTimerAlarm (SDK symbol database name): (compare, target, argument, unused). The target (a1, tested as a whole register)
// must not be 0, else 0x80000016. A record is popped from the free list kData_Word_836500_t118 (0x80008005 when it is empty);
// a counter comes from iAllocTimerCounter. When that fails (negative) the record goes back on the list, its +4 word is
// cleared and the counter's error is returned. Otherwise the record gets the target (low word) at +8, the argument at +0xc and
// the counter at +4; iSetTimerHandler(counter, compare = a0 whole, handler = the code address of cluster C06024 (the
// listing's lui/addiu pair; the timer handler), common = record) and iStartTimerCounter(counter) follow, and the result is
// record << 4 | counter & 0xfe | 1. The frame is 0x70 with s0..s5 and ra; the callees run below it.
int32_t iSetTimerAlarm(uint64_t compare, uint64_t target, uint32_t argument)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint64_t kTimerHandler = 0x296558u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint64_t kTimerHandler = 0x27c418u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint64_t kTimerHandler = 0x2a32d8u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint64_t kTimerHandler = 0x2975d8u;
#else
    constexpr uint64_t kTimerHandler = 0x27a958u;
#endif
    ::ga2::GuestFrame frame(0x70u);
    auto *const ctx = ::ga2::g_env.ctx;
    const auto gpr = [ctx](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    ::ga2::store<uint64_t>(frame.addr() + 0x50u, gpr(21u));
    ::ga2::store<uint64_t>(frame.addr() + 0x40u, gpr(20u));
    ::ga2::store<uint64_t>(frame.addr() + 0x30u, gpr(19u));
    ::ga2::store<uint64_t>(frame.addr() + 0x60u, gpr(31u));
    ::ga2::store<uint64_t>(frame.addr() + 0x20u, gpr(18u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(17u));
    ::ga2::store<uint64_t>(frame.addr() + 0x00u, gpr(16u));
    if (target == 0u)
        return static_cast<int32_t>(0x80000016u);
    const uint32_t record = at<uint32_t>(kData_Word_836500_t118);
    if (record == 0u)
        return static_cast<int32_t>(0x80008005u);
    at<uint32_t>(kData_Word_836500_t118) = at<uint32_t>(record);
    const int32_t counter = iAllocTimerCounter();
    if (counter < 0)
    {
        const uint32_t head = at<uint32_t>(kData_Word_836500_t118);
        at<uint32_t>(kData_Word_836500_t118) = record;
        at<uint32_t>(record) = head;
        at<uint32_t>(record + 4u) = 0u;
        return counter;
    }
    at<uint32_t>(record + 8u) = static_cast<uint32_t>(target);
    at<uint32_t>(record + 0xcu) = argument;
    at<uint32_t>(record + 4u) = static_cast<uint32_t>(counter);
    (void)iSetTimerHandler(counter, compare, kTimerHandler, record);
    (void)iStartTimerCounter(counter);
    return static_cast<int32_t>((record << 4) | (static_cast<uint32_t>(counter) & 0xfeu) | 1u);
}
GA2_END_DISC_NS
