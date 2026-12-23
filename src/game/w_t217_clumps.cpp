// t217: the draw of an object's up to four model clumps, with its effect matrix brought up to date for the screen.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t217.h"
#include "game/w_t217_vu.h"
#include "ga2/bits.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxc217(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig mugen-1 0x001d8e18, eigou-1 0x001e0708, eigou-2 0x001d99b0; cluster C03132 (no zettai, mugen-2)
// When the screen index differs from the one at +0x118, the matrix at (+0x70 -> ) +0x10 is rebuilt: identity times the
// matrix at +0x90, the translation from +0xd0 (all scaled by 0.001 on screen 0). Then the clumps in the slots +0x64 ..
// +0x70 (3 when the word +0xec is 1) that pass their object's bit 0 are updated and their atomics drawn. Returns 1.
// Frame 0x50: s0..s7 +0 .. +0x38, fp +0x40, ra +0x48.
int32_t Game_DrawUnitClumps_C03132(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kScreen = 0x4f0u;
#else
    constexpr uint32_t kScreen = 0x450u;
#endif
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x38u, 23u);
    w114::save(frame, 0x40u, 30u);
    w114::save(frame, 0x48u, w114::kRa);

    const uint32_t object = self.addr;
    const uint32_t game = kData_Word_QuadGame_t217;
    const uint32_t base = object + 0x60u;
    const uint32_t cached = load<uint32_t>(object + 0x118u);
    if (cached != load<uint32_t>(load<uint32_t>(game) + kScreen))
    {
        const uint32_t fresh = load<uint32_t>(base + 0x10u) + 0x10u;
        t217::storeIdentity(fresh);
        const uint32_t screen = load<uint32_t>(load<uint32_t>(game) + kScreen);
        store<uint32_t>(base + 0xb8u, screen);
        if (screen == 0u)
        {
            const uint32_t effect = load<uint32_t>(base + 0x10u);
            const float x = load<float>(effect + 0x10u);
            const float y = load<float>(effect + 0x24u);
            const float z = load<float>(effect + 0x38u);
            store<float>(effect + 0x10u, x * ::ga2::floatFromBits(0x3a83126eu));
            store<float>(effect + 0x24u, y * ::ga2::floatFromBits(0x3a83126eu));
            store<float>(effect + 0x38u, z * ::ga2::floatFromBits(0x3a83126eu));
            t217::mulRows(object + 0x90u, effect + 0x10u);
            const float px = load<float>(base + 0x70u);
            const uint32_t out = load<uint32_t>(base + 0x10u);
            const float sx = px * ::ga2::floatFromBits(0x3a83126eu);
            store<uint32_t>(out + 0x44u, 0u);
            store<float>(out + 0x40u, sx);
            const float pz = load<float>(base + 0x78u);
            store<float>(out + 0x48u, pz * ::ga2::floatFromBits(0x3a83126eu));
        }
        else
        {
            t217::mulRows(object + 0x90u, load<uint32_t>(base + 0x10u) + 0x10u);
            const float px = load<float>(base + 0x70u);
            const uint32_t out = load<uint32_t>(base + 0x10u);
            store<float>(out + 0x40u, px);
            const float py = load<float>(base + 0x74u);
            store<float>(out + 0x44u, py);
            const float pz = load<float>(base + 0x78u);
            store<float>(out + 0x48u, pz);
        }
    }

    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    (void)Gs_SetAlphaPreset(0u, 1u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    (void)Axl_SetRenderParam7_C04746(sxc217(load<uint32_t>(kData_Word_QuadDrawParam_t217)));
    Axl_SetFlag(4);

    const int32_t count = load<uint32_t>(base + 0x8cu) == 1u ? 3 : 4;
    const uint32_t slots = base + 4u;
    for (int32_t i = 0; i < count; ++i)
    {
        const uint32_t slot = slots + 4u * static_cast<uint32_t>(i);
        if (load<uint32_t>(slot) == 0u)
            continue;
        if (i == 0 && Axl_GetBit0OfWord0(gptr<void>{load<uint32_t>(load<uint32_t>(slots) + 4u)}) == 0u)
            continue;
        if (i == 1 && Axl_GetBit0OfWord0(gptr<void>{load<uint32_t>(load<uint32_t>(base + 8u) + 4u)}) == 0u)
            continue;
        if (i == 2 && Axl_GetBit0OfWord0(gptr<void>{load<uint32_t>(load<uint32_t>(base + 0xcu) + 4u)}) == 0u)
            continue;
        const uint32_t entry = load<uint32_t>(slot);
        (void)EffectModelClumpUpdateFrame(sxc217(load<uint32_t>(entry)), gptr<float>{entry + 0x10u});
        const uint32_t drawn = load<uint32_t>(slot);
        const int32_t atomics = load<int32_t>(load<uint32_t>(drawn) + 0x1cu);
        uint32_t link = load<uint32_t>(drawn + 8u);
        if (atomics > 0)
        {
            uint32_t left = static_cast<uint32_t>(atomics);
            do
            {
                (void)AxlAtomicRender(sxc217(load<uint32_t>(link)));
                --left;
                link = load<uint32_t>(link + 0x18u);
            } while (left != 0u);
        }
    }

    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
GA2_END_DISC_NS
#endif
