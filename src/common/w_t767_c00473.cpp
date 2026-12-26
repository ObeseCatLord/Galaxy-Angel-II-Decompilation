// orig zettai 0x11a1d0, mugen-1 0x11a328, mugen-2 0x11a250, eigou-1 0x11a328, eigou-2 0x11a328; cluster C00473
// Clears the movie request result, dispatches movie-frame or blit work by its mode, and records successful completion.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

void C00473(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);

    const uint32_t outer = self.addr;
    const uint32_t inner = load<uint32_t>(outer + 4u);
    const int32_t mode = load<int32_t>(inner + 8u);
    store<uint32_t>(inner + 0x30u, 0u);

    int32_t result = 0;
    if (mode == 1)
        result = Common_DrawMovieFrame_C00465(gptr<void>(inner));
    else if (mode == 2)
        result = C00466(gptr<void>(inner), self);
    else
        return;

    if (result != 0)
        store<uint32_t>(load<uint32_t>(outer + 4u) + 0x30u, 1u);
}

GA2_END_DISC_NS
