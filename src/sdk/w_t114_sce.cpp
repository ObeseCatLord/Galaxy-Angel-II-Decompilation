// t114, sdk: get_iob (C05888, SDK symbol database match) and the interrupt-protected FreeTimerCounter (C06006).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t114.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x273dc8, mugen-1 0x28f9c8, mugen-2 0x275888, eigou-1 0x29c748, eigou-2 0x290a48; cluster C05888
// SDK symbol database name get_iob: with the stdio semaphores created (_sceFsIobSemaMK) and the first one taken, an index below
// 0x20 (the whole register) gives the address of the 0x10 byte entry of the file table kData_Table_833980_t114, any other index
// 0; the semaphore (id word kData_Word_2d25c8_t106, read again for each call) is given back either way. The original's frame
// is 0x30 bytes (s0 at 0, s1 at 0x10, ra at 0x20): _sceFsIobSemaMK's own frame sits below it.
gptr<void> get_iob(uint64_t index)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x20, w114::kRa);
    _sceFsIobSemaMK();
    (void)WaitSema(static_cast<uint64_t>(static_cast<int64_t>(at<int32_t>(kData_Word_2d25c8_t106))));
    uint32_t entry = 0u;
    if (index < 0x20u)
        entry = (static_cast<uint32_t>(index) << 4) + kData_Table_833980_t114;
    (void)SignalSema(static_cast<uint64_t>(static_cast<int64_t>(at<int32_t>(kData_Word_2d25c8_t106))));
    return gptr<void>(entry);
}

// orig zettai 0x27a0a8, mugen-1 0x295ca8, mugen-2 0x27bb68, eigou-1 0x2a2a28, eigou-2 0x296d28; cluster C06006
// descriptive name (the SDK names the interrupt-safe form FreeTimerCounter after iFreeTimerCounter, C06005, as GetTimerCount
// wraps iGetTimerCount): DIntr; iFreeTimerCounter(id, the whole register); EIntr again only when DIntr's result (the
// whole register) was non-zero; the callee's result (sign-extended to 64 bits, as passed on) is returned.
int32_t FreeTimerCounter(int64_t id)
{
    const int32_t wasEnabled = DIntr();
    const int32_t result = iFreeTimerCounter(id);
    if (wasEnabled != 0)
        (void)EIntr();
    return result;
}
GA2_END_DISC_NS
