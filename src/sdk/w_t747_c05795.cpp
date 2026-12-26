#include "ga2gen.h"
#include "../common/w_t114_frame.h"
#include "runtime/ga2_abi.h"
#include <atomic>

GA2_BEGIN_DISC_NS
// orig zettai 0x26fc40, mugen-1 0x28b840, mugen-2 0x271700, eigou-1 0x2985c0, eigou-2 0x28c8c0; cluster C05795
// The registered flag can record the edge even when the hardware latch has already been cleared.
uint64_t VSync2()
{
    constexpr uint32_t status = 0x1000f000u;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, 31u);
    const uint32_t flag = frame.addr();
    const uint32_t tick = flag | 8u;
    ::ga2::store<uint32_t>(flag, 0u);
    SetVSyncFlag(flag, tick);
    const int32_t enabled = DIntr();
    ::ga2::store<uint32_t>(status, 4u);
    std::atomic_thread_fence(std::memory_order_seq_cst);
    if (enabled) EIntr();
    while ((::ga2::load<uint32_t>(status) & 4u) == 0u && ::ga2::load<uint32_t>(flag) == 0u)
        ::ga2::abi::spin();
    const int32_t restore = DIntr();
    ::ga2::store<uint32_t>(status, 4u);
    std::atomic_thread_fence(std::memory_order_seq_cst);
    if (restore) EIntr();
    return ::ga2::load<uint64_t>(frame.addr() + 8u);
}
GA2_END_DISC_NS
