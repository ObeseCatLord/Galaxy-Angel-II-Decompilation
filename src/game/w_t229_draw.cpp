// t229: the draw callbacks of one-clump effect models (the object's state word gates them). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t229.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t sx229d(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The state word of the game object: Game_GetWord448 on zettai and mugen-2, inlined (moved) on the other discs.
    uint32_t gameState229()
    {
        const uint32_t game = at<uint32_t>(kData_Ptr_Game_t229);
#if GA2_FAMILY_IS(A)
        return Game_GetWord448(gptr<void>(game));
#elif GA2_DISC_IS(EIGOU_1)
        return at<uint32_t>(game + 0x4f0u);
#else
        return at<uint32_t>(game + 0x450u);
#endif
    }

    // The shared body: set up the GS state, update the clump frame of the model at self+0x64 and render its atomics.
    // `testEnable` is the second argument of the first Gs_SetZStateContext. Frame 0x20: s0 +0, s1 +8, ra +0x10.
    int32_t drawModelParts229(uint32_t self, uint32_t testEnable)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        if (gameState229() != 0u)
        {
            (void)Gs_SetZStateContext(0u, testEnable, 2u, 0u);
            (void)Gs_SetAlphaPreset(0u, 1u);
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 1u);
            (void)Axl_SetRenderParam7_C04746(sx229d(at<uint32_t>(kData_Ptr_RenderParam_t229)));
            Axl_SetFlag(4);
            const uint32_t first = at<uint32_t>(self + 0x64u);
            (void)EffectModelClumpUpdateFrame(sx229d(at<uint32_t>(first)), gptr<float>(first + 0x10u));
            const uint32_t model = at<uint32_t>(self + 0x64u);
            int32_t count = static_cast<int32_t>(at<uint32_t>(at<uint32_t>(model) + 0x1cu));
            uint32_t node = at<uint32_t>(model + 8u);
            if (count > 0)
            {
                do
                {
                    (void)AxlAtomicRender(sx229d(at<uint32_t>(node)));
                    --count;
                    node = at<uint32_t>(node + 0x18u);
                } while (count != 0);
            }
            (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        }
        return 1;
    }
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x001997b8, mugen-2 0x0019b258; cluster C06998
// Draws the model at self+0x64 (z test on). Returns 1.
int32_t Game_DrawModelParts_C06998(gptr<void> self) { return drawModelParts229(self.addr, 1u); }
#endif

// orig zettai 0x001993b8, mugen-1 0x001a7420, mugen-2 0x0019ae58, eigou-1 0x001ac9c0, eigou-2 0x001a7fa8; cluster C02430
// Draws the model at self+0x64 with the z test off. Returns 1.
int32_t Game_DrawModelParts_C02430(gptr<void> self) { return drawModelParts229(self.addr, 0u); }

// orig zettai 0x0019ab30, mugen-1 0x001a8858, mugen-2 0x0019c5d0, eigou-1 0x001addf8, eigou-2 0x001a93e0; cluster C02451
// Draws the model at self+0x64. Returns 1.
int32_t Game_DrawModelParts_C02451(gptr<void> self) { return drawModelParts229(self.addr, 1u); }

// orig zettai 0x0019de68, mugen-1 0x001abbd0, mugen-2 0x0019f908, eigou-1 0x001b1170, eigou-2 0x001ac758; cluster C02501
// Draws the model at self+0x64. Returns 1.
int32_t Game_DrawModelParts_C02501(gptr<void> self) { return drawModelParts229(self.addr, 1u); }

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001d5910, eigou-1 0x001dd100, eigou-2 0x001d64a8; cluster C03106
// Draws the model at self+0x64. Returns 1.
int32_t Game_DrawModelParts_C03106(gptr<void> self) { return drawModelParts229(self.addr, 1u); }
#endif

GA2_END_DISC_NS
