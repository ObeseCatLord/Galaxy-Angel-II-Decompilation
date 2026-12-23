// t219: a two-sided gauge bar in a team colour.
#include "ga2gen.h"

#include "common/w_t219_support.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t219.h"
#include "game/w_t219_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00186010, mugen-1 0x00192d50, mugen-2 0x00187ab0, eigou-1 0x001983e0, eigou-2 0x001938b0; cluster C02231
// descriptive name: a textured quad from (x1, y1) to (x1, y2) widened by half the width (+0x88) at one end and by the
// width at the other, in the colour of the unit's kind (1 .. 5, later discs 1 .. 6; others black, on the later discs as
// kind 1). Frame 0x80: the unit matrix at +0x10.
int32_t Game_DrawTeamColourBar_C02231(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x68u, w114::kS3);
    w114::save(frame, 0x50u, w114::kS0);
    w114::save(frame, 0x58u, w114::kS1);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x70u, w114::kRa);
    w219::saveF(frame, 0x78u, 20u);
    const uint32_t task = self.addr + 0x60u;
    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    const uint32_t matrix = frame.addr() + 0x10u;
    w219::identity(matrix);
    AxlAddMatrix(1u, gptr<float>(matrix));
    (void)Axl_SetRenderParam7_C04746(w219::sx(load<uint32_t>(kData_Word_DrawParam_t201)));
    Axl_SetFlag(1);
    constexpr int32_t kCleared[]{3, 5, 6, 7, 8};
    for (const int32_t flag : kCleared)
        Axl_ClearFlag(flag);
    Axl_SetFlag(2);
    Axl_SetFlag(4);
#if !GA2_FAMILY_IS(A)
    constexpr uint32_t kKind = 0x170u;
    uint32_t red = 0x80u, green = 0x4fu, blue = 0x2bu;
#else
    constexpr uint32_t kKind = 0x16cu;
    uint32_t red = 0u, green = 0u, blue = 0u;
#endif
    switch (load<uint32_t>(load<uint32_t>(task + 0x2cu) + kKind) - 1u)
    {
    case 0u: red = 0x80u; green = 0x4fu; blue = 0x2bu; break;
    case 1u: red = 0x3du; green = 0x75u; blue = 0x4bu; break;
    case 2u: red = 0x36u; green = 0x60u; blue = 0x65u; break;
    case 3u: red = 0x24u; green = 0x3bu; blue = 0x80u; break;
    case 4u: red = 0x76u; green = 0x3fu; blue = 0x4du; break;
#if !GA2_FAMILY_IS(A)
    case 5u: red = 0x7bu; green = 0x59u; blue = 0x7bu; break;
#endif
    default: break;
    }
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kList = 0x6f8u, kTexture = 0x6cu;
#elif !GA2_FAMILY_IS(A)
    constexpr uint32_t kList = 0x634u, kTexture = 0x6cu;
#else
    constexpr uint32_t kList = 0x584u, kTexture = 0x8u;
#endif
    const uint32_t textures = load<uint32_t>(load<uint32_t>(kData_Word_ModeObject_t219) + kList);
    (void)Axl_SetRasterTextureState_C04711(w219::sx(load<uint32_t>(textures + kTexture)), 0);
    Axl_SetRecordBytes_2cf690(red, green, blue, 0x80u);
    Axl_SetFloatBlock_2cf690(0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    const float width = load<float>(task + 0x28u);
    float narrow = 0.0f;
    if (0.0f < width)
    {
        const float half = width * 0.5f;
        narrow = width - half;
    }
    const float x = load<float>(task + 0x10u);
    constexpr uint32_t kWhite = 0x00ffffffu;
    const float y1 = load<float>(task + 4u);
    const float z = load<float>(task + 8u);
    const float left = x - narrow;
    const float bottom = y1 - width;
    const float y = load<float>(task + 0x14u);
    const float right = x + narrow;
    const float top = y1 + width;
    Axl_SetRecordCorners8_2cf690(kWhite, kWhite, kWhite, kWhite, right, y, left, y, top, z, bottom, z);
    (void)Axl_CopyFloatBlock6ToPacket();
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}

GA2_END_DISC_NS
