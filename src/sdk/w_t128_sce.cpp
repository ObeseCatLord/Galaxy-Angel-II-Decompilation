// t128, sdk: SetTimerHandler (C06019), the interrupt-safe wrapper of iSetTimerHandler (w_t113_sce.cpp) in libkernel.
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x0027a6e0, mugen-1 0x002962e0, mugen-2 0x0027c1a0, eigou-1 0x002a3060, eigou-2 0x00297360; cluster C06019
// SetTimerHandler (SDK symbol database name): (id, compare, handler, common) passed on untouched to iSetTimerHandler between
// DIntr and EIntr; EIntr runs only when DIntr's result (whole register s4) is not 0, that is when interrupts had been enabled.
// Returns iSetTimerHandler's v0. The original's frame (0x60: s0 +0 .. s4 +0x40, ra +0x50) is not built: the callees
// are natives that read no frame (as iSetTimerAlarm, w_t118_sce.cpp).
int32_t SetTimerHandler(int64_t id, uint64_t compare, uint64_t handler, uint32_t common)
{
    const int32_t wasEnabled = DIntr();
    const int32_t result = iSetTimerHandler(id, compare, handler, common);
    if (wasEnabled != 0)
        (void)EIntr();
    return result;
}
GA2_END_DISC_NS
