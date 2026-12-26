#include "ga2gen.h"
#include "../common/w_t114_frame.h"
#include "runtime/ga2_abi.h"
#include <atomic>

GA2_BEGIN_DISC_NS
// orig zettai 0x26fbb0, mugen-1 0x28b7b0, mugen-2 0x271670, eigou-1 0x298530, eigou-2 0x28c830; cluster C05794
// Clear a stale VBlank start, wait for the next edge, then acknowledge it.
int32_t VSync()
{
    constexpr uint32_t status = 0x1000f000u;
    int32_t enabled;
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, 31u);
        enabled = DIntr();
        ::ga2::store<uint32_t>(status, 4u);
        std::atomic_thread_fence(std::memory_order_seq_cst);
        if (enabled) EIntr();
        while ((::ga2::load<uint32_t>(status) & 4u) == 0u)
            ::ga2::abi::spin();
        enabled = DIntr();
        ::ga2::store<uint32_t>(status, 4u);
        std::atomic_thread_fence(std::memory_order_seq_cst);
    }
    return enabled ? EIntr() : 0;
}
GA2_END_DISC_NS
