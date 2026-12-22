// The deleting destructor of the background model (t185).
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x1d3ee8, mugen-1 0x1ec118, mugen-2 0x1d5988, eigou-1 0x1f6108, eigou-2 0x1eccf8; cluster C03358
// Releases the background model; frees the object itself when flags bit 0 is set (the call is a tail call).
void Game_DeleteBgModel_C03358(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        Game_ReleaseBgModel_C03349(self);
    }
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}
GA2_END_DISC_NS
