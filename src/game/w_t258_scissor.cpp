// The full-screen scissor command.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1e1e78, eigou-1 0x1ebdb8, eigou-2 0x1e2a58; cluster C03200
// Set context zero's scissor to (0, 0) through (639, 479).
int32_t Game_SetFullScissor_C03200()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Gs_SetScissor(0u, 0u, 0x27fu, 0u, 0x1dfu);
}
#endif
GA2_END_DISC_NS
