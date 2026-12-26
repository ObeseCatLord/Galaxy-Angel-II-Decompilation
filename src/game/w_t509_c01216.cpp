#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x147898, mugen-1 0x14a610, mugen-2 0x148140, eigou-1 0x14b940, eigou-2 0x14b1d8; cluster C01216
// Forward the Omake score-attack page's refresh to its disc-specific scene selection handler.
void C01216(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
#if GA2_FAMILY_IS(A)
    C06757(self);
#else
    Game_RefreshSceneSelection_C01144(self);
#endif
}
GA2_END_DISC_NS
