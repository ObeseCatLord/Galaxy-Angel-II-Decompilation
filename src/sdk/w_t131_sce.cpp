// Wave t131, sdk: SetTimerAlarm (C06025), the interrupt-safe form of iSetTimerAlarm (C06026, src/sdk/w_t118_sce.cpp).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t131.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x0027a9b8, mugen-1 0x002965b8, mugen-2 0x0027c478, eigou-1 0x002a3338, eigou-2 0x00297638; cluster C06025
// SetTimerAlarm (SDK symbol database name): (compare, target, argument). The target (a1, tested as a whole register) must not be 0,
// else 0x80000016. Then DIntr (its result, non-zero when interrupts were enabled, decides every EIntr below); a record is popped
// from the free list kData_Word_836500_t131 (EIntr when it was enabled and 0x80008005 when the list is empty); a counter comes
// from AllocTimerCounter. When that fails (negative) the record goes back on the list, its +4 word is cleared, EIntr follows and the
// counter's error is returned. Otherwise the record gets the target (low word) at +8, the argument at +0xc and the counter at +4;
// SetTimerHandler(counter, compare = a0 whole, handler = the code address of cluster C06024 (the listing's lui/addiu pair; the
// timer handler), common = record) and StartTimerCounter(counter) follow, EIntr when enabled, and the result is
// record << 4 | counter & 0xfe | 1. The frame is 0x80 with s0 .. s6 at 0x10 intervals and ra at +0x70; the callees run below it.
int32_t SetTimerAlarm(uint64_t compare, uint64_t target, uint32_t argument)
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
    const auto gpr = [](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); };
    ::ga2::GuestFrame frame(0x80u);
    for (unsigned n = 0; n < 7u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + 0x10u * n, gpr(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + 0x70u, gpr(31u));
    if (target == 0u)
        return static_cast<int32_t>(0x80000016u);
    const int32_t wasEnabled = DIntr();
    const uint32_t record = at<uint32_t>(kData_Word_836500_t131);
    if (record != 0u)
        at<uint32_t>(kData_Word_836500_t131) = at<uint32_t>(record);
    if (record == 0u)
    {
        if (wasEnabled != 0)
            (void)EIntr();
        return static_cast<int32_t>(0x80008005u);
    }
    const int32_t counter = AllocTimerCounter();
    if (counter < 0)
    {
        const uint32_t head = at<uint32_t>(kData_Word_836500_t131);
        at<uint32_t>(kData_Word_836500_t131) = record;
        at<uint32_t>(record) = head;
        at<uint32_t>(record + 4u) = 0u;
        if (wasEnabled != 0)
            (void)EIntr();
        return counter;
    }
    at<uint32_t>(record + 8u) = static_cast<uint32_t>(target);
    at<uint32_t>(record + 0xcu) = argument;
    at<uint32_t>(record + 4u) = static_cast<uint32_t>(counter);
    (void)SetTimerHandler(counter, compare, kTimerHandler, record);
    (void)StartTimerCounter(counter);
    if (wasEnabled != 0)
        (void)EIntr();
    return static_cast<int32_t>((record << 4) | (static_cast<uint32_t>(counter) & 0xfeu) | 1u);
}
GA2_END_DISC_NS
