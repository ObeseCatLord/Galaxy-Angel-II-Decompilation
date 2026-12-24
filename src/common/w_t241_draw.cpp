// t241: render callbacks of the programs that have them (mugen-1, eigou-1, eigou-2), siblings of C06185
// (w_t235_small.cpp): an atomic drawn with an alpha test and a blend, both put back afterwards. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
namespace
{
    // Frame 0x10: s0 +0, ra +8.
    void drawTested241(uint64_t atomic, uint32_t method, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kRa);
        (void)Gs_SetAlphaTest(0u, 1u, method, 0x80u, 0u);
        (void)Gs_SetAlphaBlend(0u, a, b, c, d, 0x80u);
        (void)AxlAtomicRender(atomic);
        (void)Gs_SetAlphaTest(0u, 0u, 4u, 0u, 0u);
        (void)Gs_SetAlphaPreset(0u, 0u);
    }
}

// orig mugen-1 0x0029f638, eigou-1 0x002ac3b8, eigou-2 0x002a06b8; cluster C06183
// Alpha test method 2, blend (0, 1, 2, 1).
void Game_DrawAtomicAlphaTested_C06183(uint64_t atomic) { drawTested241(atomic, 2u, 0u, 1u, 2u, 1u); }

// orig mugen-1 0x0029f6b8, eigou-1 0x002ac438, eigou-2 0x002a0738; cluster C06184
// Alpha test method 6, blend (2, 2, 2, 0).
void Game_DrawAtomicAlphaTested_C06184(uint64_t atomic) { drawTested241(atomic, 6u, 2u, 2u, 2u, 0u); }

// orig mugen-1 0x0029f7f0, eigou-1 0x002ac570, eigou-2 0x002a0870; cluster C06186
// The same code as C06184 at another address.
void Game_DrawAtomicAlphaTested_C06186(uint64_t atomic) { drawTested241(atomic, 6u, 2u, 2u, 2u, 0u); }
#endif
GA2_END_DISC_NS
