// t230: the draws of the game objects' model clumps (the create functions C07039, C07051, C07111, C07117 and C03113 install
// them). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t230.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    inline uint64_t sxDraw230(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // Plug-in 1, the Z states 6, 5 off and 4 on, the render parameter and flag 4.
    void drawStates230()
    {
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        (void)Axl_SetRenderParam7_C04746(sxDraw230(at<uint32_t>(kData_Ptr_RenderParam_t230)));
        Axl_SetFlag(4);
    }

    // self+0x60 is s0; its word +4 is the model set: +0 the clump, +8 the atomic list (+0x18 links), +0x10 the matrix.
    void drawSet230(uint32_t s0)
    {
        const uint32_t set = at<uint32_t>(s0 + 4u);
        (void)EffectModelClumpUpdateFrame(sxDraw230(at<uint32_t>(set)), gptr<float>(set + 0x10u));
        const uint32_t again = at<uint32_t>(s0 + 4u);
        const int32_t count = at<int32_t>(at<uint32_t>(again) + 0x1cu);
        uint32_t node = at<uint32_t>(again + 8u);
        if (count > 0)
        {
            int32_t left = count;
            do
            {
                const uint32_t atomic = at<uint32_t>(node);
                --left;
                (void)AxlAtomicRender(sxDraw230(atomic));
                node = at<uint32_t>(node + 0x18u);
            } while (left != 0);
        }
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // The body of the four zettai / mugen-2 draws; `testEnable` is the only difference. Frame 0x20: s0 +0, s1 +8, ra +0x10.
    int32_t drawGameModel230(gptr<void> self, uint32_t testEnable)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0u, w114::kS0);
        const uint32_t s0 = self.addr + 0x60u;
        w114::save(frame, 8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        if (Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_GameHolder_t230))) == 0u)
            return 1;
        (void)Gs_SetZStateContext(0u, testEnable, 2u, 0u);
        (void)Gs_SetAlphaPreset(0u, 1u);
        drawStates230();
        drawSet230(s0);
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        return 1;
    }
#endif
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001add98, mugen-2 0x001af838; cluster C07037
// Descriptive name. While the holder's word +0x448 is non-zero, draws the model set self+0x64 with the Z test off.
int32_t Game_DrawModelAtomics_C07037(gptr<void> self)
{
    return drawGameModel230(self, 0u);
}

// orig zettai 0x001afda0, mugen-2 0x001b1840; cluster C07049
// Descriptive name. The same draw with the Z test on.
int32_t Game_DrawModelAtomics_C07049(gptr<void> self)
{
    return drawGameModel230(self, 1u);
}

// orig zettai 0x001b9000, mugen-2 0x001baaa0; cluster C07109
// Descriptive name. The same code as C07049 at another address.
int32_t Game_DrawModelAtomics_C07109(gptr<void> self)
{
    return drawGameModel230(self, 1u);
}

// orig zettai 0x001b93d8, mugen-2 0x001bae78; cluster C07115
// Descriptive name. The same code as C07049 at another address.
int32_t Game_DrawModelAtomics_C07115(gptr<void> self)
{
    return drawGameModel230(self, 1u);
}
#else
// orig mugen-1 0x001d5c58, eigou-1 0x001dd448, eigou-2 0x001d67f0; cluster C03111
// Descriptive name. While the holder's view word is non-zero, draws the model set self+0x64 (Z test on, no alpha preset).
// v0 = 1. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_DrawModelAtomics_C03111(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kViewWord = 0x4f0u;
#else
    constexpr uint32_t kViewWord = 0x450u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    const uint32_t s0 = self.addr + 0x60u;
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (at<uint32_t>(at<uint32_t>(kData_Ptr_GameHolder_t230) + kViewWord) == 0u)
        return 1;
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    drawStates230();
    drawSet230(s0);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#endif
GA2_END_DISC_NS
