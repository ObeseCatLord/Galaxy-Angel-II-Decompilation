// t219: a textured rectangle scrolled vertically inside its texture.
#include "ga2gen.h"

#include "common/w_t219_support.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using w219::saveF;
using w219::toFloat;

// orig zettai 0x001bf0a8, mugen-1 0x001c2b40, mugen-2 0x001c0b48, eigou-1 0x001ca0e0, eigou-2 0x001c36d8; cluster C02952
// descriptive name: a quad at (x - 0.5, quadTop), w x quadHeight, tinted by the halved bytes of `color`, showing the part of
// an image that is `imageHeight` high on screen with its top at imageTop - 0.5: the texture rectangle (in texture rows)
// starts at (quadTop - top) * rows / imageHeight, or at row 0 with the height reduced when that is above the image. The
// return is the last callee's. (The small leaf after it in the cluster's range is another routine.)
gptr<void> Game_DrawScrolledQuad_C02952(uint64_t texture, uint32_t color, uint32_t context, float x, float imageTop, float w,
                                        float imageHeight, float quadTop, float quadHeight)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    saveF(frame, 0x68u, 26u);
    saveF(frame, 0x60u, 25u);
    saveF(frame, 0x58u, 24u);
    saveF(frame, 0x50u, 23u);
    saveF(frame, 0x48u, 22u);
    saveF(frame, 0x40u, 21u);
    w114::save(frame, 0x30u, w114::kRa);
    saveF(frame, 0x38u, 20u);
    const uint32_t red = ((color & 0xffu) + 1u) >> 1;
    const uint32_t green = (((color >> 8) & 0xffu) + 1u) >> 1;
    const uint32_t blue = (((color >> 16) & 0xffu) + 1u) >> 1;
    const uint32_t alpha = ((color >> 24) + 1u) >> 1;
    const float left = x - 0.5f;
    const float top = imageTop - 0.5f;
    (void)Axl_SetRasterTextureState_C04711(texture, 0);
    Axl_SetRecordBytes_2cf4a0(blue, green, red, alpha);
    const gptr<void> image(static_cast<uint32_t>(texture));
    const float width = toFloat(static_cast<int64_t>(w219::sx(Axl_GetU16_54(image))));
    const float height = toFloat(static_cast<int64_t>(w219::sx(Axl_GetU16_56(image))));
    const float offset = quadTop - top;
    const float ratio = ::ga2::fdivS(height, imageHeight);
    const float above = offset * ratio;
    const float rows = quadHeight * ratio;
    if (0.0f < above)
        Axl_SetRectF(0.0f, above, width, rows);
    else
        Axl_SetRectF(0.0f, 0.0f, width, rows + above);
    Axl_SetRecordCorners4_2cf4a0(context, left, quadTop, left + w, quadTop + quadHeight);
    return Axl_CopyRecordTail_C04798();
}

GA2_END_DISC_NS
