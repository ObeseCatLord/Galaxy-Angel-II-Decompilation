// t198: newlib's _raise_r (SDK symbol database match).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/native_entry.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x002683a8, mugen-1 0x00283fb0, mugen-2 0x00269e58, eigou-1 0x00290d30, eigou-2 0x00285020; cluster C05655
// _raise_r: a signal number (whole register) of 32 or more sets errno 22 and gives -1. The handler table at +0x1d4 is
// made when missing (-1 when that fails). No handler: _kill_r with the process id (tail call). SIG_IGN (1): 0. SIG_ERR
// (-1): errno 22, 1. Else the slot is cleared, the handler is called with the signal and the result is 0.
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t _raise_r(gptr<void> reent, uint64_t signal)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x10, w114::kRa);
        if (signal >= 0x20u)
        {
            ::ga2::store<uint32_t>(reent.addr, 0x16u);
            return -1;
        }
        uint32_t table = ::ga2::load<uint32_t>(reent.addr + 0x1d4u);
        if (table == 0u)
        {
            // Libc_InitReentBuffer_C05653 reads its argument from a0 (and its frame from sp) in the context
            const ::ga2::native_entry::Saved saved;
            saved.arg(4u, reent.addr);
            const int32_t status = Libc_InitReentBuffer_C05653(reent);
            saved.restore();
            if (status != 0)
                return -1;
            table = ::ga2::load<uint32_t>(reent.addr + 0x1d4u);
        }
        const uint32_t slot = table + (static_cast<uint32_t>(signal) << 2);
        const uint32_t handler = ::ga2::load<uint32_t>(slot);
        if (handler != 0u)
        {
            if (handler == 1u)
                return 0;
            if (handler == 0xffffffffu)
            {
                ::ga2::store<uint32_t>(reent.addr, 0x16u);
                return 1;
            }
            ::ga2::store<uint32_t>(slot, 0u);
            ::ga2::call<void(uint64_t)>(handler, signal);
            return 0;
        }
        // the frame is popped before the tail call
    }
    const int32_t pid = Common_ForwardReturnConstant_C05660();
    return Libc_kill_r_C05659(gptr<int32_t>(reent.addr), static_cast<int64_t>(pid), signal);
}
GA2_END_DISC_NS
