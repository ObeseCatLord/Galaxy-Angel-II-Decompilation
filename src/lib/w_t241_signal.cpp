// t241: newlib's signal() (the reentrant form with the default reent pointer).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr.h"
#include "ga2/native_entry.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00268538, mugen-1 0x00284140, mugen-2 0x00269fe8, eigou-1 0x00290ec0, eigou-2 0x002851b0; cluster C05658
// signal(number, handler): a tail call of C05654 with the default reent pointer; both arguments pass on whole. Returns
// the previous handler (or -1). Frame 0x10: ra +0, popped before the tail call.
gptr<void> Libc_signal_C05658(uint64_t number, uint64_t handler)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
    }
    const uint32_t reent = ::ga2::load<uint32_t>(kData_ReentVar);
    // Libc_SetSignalHandler_C05654 reads its arguments from a0..a2 (and its frame from sp) in the context
    const ::ga2::native_entry::Saved saved;
    saved.arg(4u, reent);
    saved.arg64(5u, number);
    saved.arg64(6u, handler);
    const gptr<void> previous = Libc_SetSignalHandler_C05654(gptr<void>(reent), static_cast<uint32_t>(number),
                                                             gptr<void>(static_cast<uint32_t>(handler)));
    saved.restore();
    return previous;
}
GA2_END_DISC_NS
