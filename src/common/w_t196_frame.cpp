// Wave t196, common: drawing a window from four textures (corner, side edge, top edge, middle), the other sides mirrored.
// Name descriptive.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // One piece: the whole texture stretched to the quad; nothing drawn without a positive level.
    void piece196(uint32_t table, uint32_t offset, int32_t level, float x0, float y0, float x1, float y1)
    {
        const uint32_t texture = ::ga2::load<uint32_t>(table + offset);
        const uint32_t width = Axl_GetU16_54(gptr<void>(texture));
        const uint32_t height = Axl_GetU16_56(gptr<void>(texture));
        if (level <= 0)
            return;
        (void)Axl_SetRasterTextureState_C04711(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(texture))), 0);
        Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, static_cast<uint32_t>(level));
        Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
        Axl_SetRecordCorners4_2cf4a0(0x00ffffffu, x0, y0, x1, y1);
        (void)Axl_CopyRecordTail_C04798();
    }
}

// orig zettai 0x001e30d8, mugen-1 0x001fb6a0, mugen-2 0x001e4b80, eigou-1 0x00205ed8, eigou-2 0x001fc280; cluster C03648
//
// `textures` holds the four texture pointers; the window is (x, y, width, height) with a border of 16. Nothing is done
// for a height below 32.
void Common_DrawFourPieceWindow_C03648(gptr<void> textures, float x, float y, float width, float height, float alpha)
{
    if (height < 32.0f)
        return;
    const uint32_t table = textures.addr;
    const float right = x + width;
    const float bottom = y + height;
    const float left = x + 16.0f;
    const float rightIn = right - 16.0f;
    const float bottomIn = bottom - 16.0f;
    const float top = y + 16.0f;
    const float sideEnd = bottomIn + 0.0f;
    const int32_t level = ::ga2::cvtWS(alpha * 128.0f);
    piece196(table, 0x0u, level, x, y, left, top);
    piece196(table, 0x4u, level, x, top, left, sideEnd);
    piece196(table, 0x0u, level, x, bottom, left, bottomIn);
    piece196(table, 0x8u, level, left, y, rightIn, top);
    piece196(table, 0xcu, level, left, top, rightIn, sideEnd);
    piece196(table, 0x8u, level, left, bottom, rightIn, bottomIn);
    piece196(table, 0x0u, level, right, y, rightIn, top);
    piece196(table, 0x4u, level, right, top, rightIn, sideEnd);
    piece196(table, 0x0u, level, right, bottom, rightIn, bottomIn);
}
GA2_END_DISC_NS
