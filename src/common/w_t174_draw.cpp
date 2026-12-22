// Wave t174, common: two flat rectangle draws (C00301, C00710), the two passes over a clump's atomics (C00433, C00434), the
// upload of a clipped grid of 16 x 16 tiles (C00470) and the resume of the IPU feed thread (C00477). Descriptive names.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t174.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t sext174(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x00113048, mugen-1 0x001130d8, mugen-2 0x001130c8, eigou-1 0x001130d8, eigou-2 0x001130d8; cluster C00301
// Draws the rectangle (x, y)-(x + w, y + h) in one colour (bytes r, g, b, a from the low byte up): alpha preset 0, the Z state of
// context 0 saved (Axl_GetEntry12), Z mode 2 without test or write, the colour and corners put in the static record, the record
// copied to the packet, the Z state restored. Frame 0x60: the three saved words at +0, +4, +8.
void Common_FillRect_C00301(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color)
{
    using ::ga2::gptr;
    using ::ga2::load;
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Axl_GetEntry12(0u, gptr<uint32_t>(sp), gptr<uint32_t>(sp + 8u), gptr<uint32_t>(sp + 4u));
    (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
    Axl_SetRecordBytes_2cf4e0(color & 0xffu, (color >> 8) & 0xffu, (color >> 16) & 0xffu, color >> 24);
    const uint32_t x0 = static_cast<uint32_t>(x), y0 = static_cast<uint32_t>(y);
    Axl_SetRecordCentered4_2cf4e0(x0, y0, x0 + static_cast<uint32_t>(w), y0 + static_cast<uint32_t>(h), 0u);
    (void)Axl_CopyFloatBlock3ToPacket();
    const uint32_t a = load<uint32_t>(sp);
    const uint32_t c = load<uint32_t>(sp + 8u);
    const uint32_t b = load<uint32_t>(sp + 4u);
    (void)Gs_SetZStateContext(0u, a, c, b);
}

// orig zettai 0x00128a10, mugen-1 0x00129288, mugen-2 0x001290d0, eigou-1 0x001293e8, eigou-2 0x00129288; cluster C00710
// A screen-wide fade: obj +0 the kind (1: from full to nothing, 2: from nothing to full), +8 the colour (rgb), +0xc the length and
// +0x10 the position (floats). The level is position / length (1.0f minus it for kind 1), 0 for another kind; level 0 draws
// nothing. Else the rectangle from 0 to the size words +8/+0xc of Axl_GetStateMember with alpha level * 128 (truncated, as an
// unsigned conversion), Z mode 1, alpha preset 0, the Z state restored after it. Frame 0x30.
void Common_DrawFadeOverlay_C00710(::ga2::gptr<void> obj)
{
    using ::ga2::gptr;
    using ::ga2::load;
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    const uint32_t self = obj.addr;
    const float position = load<float>(self + 0x10u);
    const float length = load<float>(self + 0xcu);
    const uint32_t kind = load<uint32_t>(self);
    const float ratio = ::ga2::fdivS(position, length);
    float level = 0.0f;
    if (kind == 1u)
        level = 1.0f - ratio;
    else if (kind == 2u)
        level = ratio;
    if (level == 0.0f)
        return;
    const uint32_t screen = Axl_GetStateMember().addr;
    (void)Axl_GetEntry12(0u, gptr<uint32_t>(sp), gptr<uint32_t>(sp + 8u), gptr<uint32_t>(sp + 4u));
    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
    (void)Gs_SetAlphaPreset(0u, 0u);
    const float scaled = level * 128.0f;
    const uint32_t color = load<uint32_t>(self + 8u);
    uint32_t alpha;
    if (!(2147483648.0f <= scaled))
        alpha = static_cast<uint32_t>(::ga2::cvtWS(scaled));
    else
        alpha = static_cast<uint32_t>(::ga2::cvtWS(scaled - 2147483648.0f)) | 0x80000000u;
    Axl_SetRecordBytes_2cf4e0(color & 0xffu, (color >> 8) & 0xffu, (color >> 16) & 0xffu, alpha);
    const uint32_t height = load<uint32_t>(screen + 0xcu);
    const uint32_t width = load<uint32_t>(screen + 8u);
    Axl_SetRecordCentered4_2cf4e0(0u, 0u, width, height, 0u);
    (void)Axl_CopyFloatBlock3ToPacket();
    const uint32_t a = load<uint32_t>(sp);
    const uint32_t c = load<uint32_t>(sp + 8u);
    const uint32_t b = load<uint32_t>(sp + 4u);
    (void)Gs_SetZStateContext(0u, a, c, b);
}

// orig zettai 0x00118028, mugen-1 0x00118140, mugen-2 0x001180a8, eigou-1 0x00118140, eigou-2 0x00118140; cluster C00433
// Draws every atomic of the clump (count at +0x1c, read again after each) whose header word (+0x1c, its word +8) has bit 0 clear
// or which has no header: alpha test (method 2, ref 0x80), blend (0, 1, 2, 1, FIX 0x80), the atomic rendered,
// the test and the alpha preset put back; with `fix` non-zero GS register 0x4a is 1 around it. zettai and mugen-2 take the
// clump and the flag in a1 and a2 (a0 unused), the others in a0 and a1. Frame 0x30.
void Common_DrawClumpOpaqueAtomics_C00433(uint64_t a0, uint64_t a1, uint64_t a2)
{
    using ::ga2::load;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint64_t clump = a1, fix = a2;
    (void)a0;
#else
    const uint64_t clump = a0, fix = a1;
    (void)a2;
#endif
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t self = static_cast<uint32_t>(clump);
    if (load<uint32_t>(self + 0x1cu) == 0u)
        return;
    uint32_t index = 0u;
    do
    {
        const uint32_t current = index;
        index += 1u;
        const uint32_t atomic = AxlClumpGetAtomic(clump, sext174(current)).addr;
        const uint32_t header = load<uint32_t>(atomic + 0x1cu);
        const uint32_t flags = header != 0u ? load<uint32_t>(header + 8u) : 0u;
        if ((flags & 1u) != 0u)
            continue;
        if (fix != 0u)
            (void)Gs_WriteRegister(0x4au, 1u);
        (void)Gs_SetAlphaTest(0u, 1u, 2u, 0x80u, 0u);
        (void)Gs_SetAlphaBlend(0u, 0u, 1u, 2u, 1u, 0x80u);
        (void)AxlAtomicRender(sext174(atomic));
        (void)Gs_SetAlphaTest(0u, 0u, 4u, 0u, 0u);
        (void)Gs_SetAlphaPreset(0u, 0u);
        if (fix != 0u)
            (void)Gs_WriteRegister(0x4au, 0u);
    } while (index < load<uint32_t>(self + 0x1cu));
}

// orig zettai 0x00118138, mugen-1 0x00118250, mugen-2 0x001181b8, eigou-1 0x00118250, eigou-2 0x00118250; cluster C00434
// The second pass: only the atomics whose header word has bit 0 set, with alpha test method 6 (ref 0x80) and blend
// (2, 2, 2, 0, FIX 0x80). zettai and mugen-2 take the clump in a1 (a0 unused), the others in a0. Frame 0x20.
void Common_DrawClumpBlendedAtomics_C00434(uint64_t a0, uint64_t a1)
{
    using ::ga2::load;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint64_t clump = a1;
    (void)a0;
#else
    const uint64_t clump = a0;
    (void)a1;
#endif
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t self = static_cast<uint32_t>(clump);
    if (load<uint32_t>(self + 0x1cu) == 0u)
        return;
    uint32_t index = 0u;
    do
    {
        const uint32_t current = index;
        index += 1u;
        const uint32_t atomic = AxlClumpGetAtomic(clump, sext174(current)).addr;
        const uint32_t header = load<uint32_t>(atomic + 0x1cu);
        const uint32_t flags = header != 0u ? load<uint32_t>(header + 8u) : 0u;
        if ((flags & 1u) == 0u)
            continue;
        (void)Gs_SetAlphaTest(0u, 1u, 6u, 0x80u, 0u);
        (void)Gs_SetAlphaBlend(0u, 2u, 2u, 2u, 0u, 0x80u);
        (void)AxlAtomicRender(sext174(atomic));
        (void)Gs_SetAlphaTest(0u, 0u, 4u, 0u, 0u);
        (void)Gs_SetAlphaPreset(0u, 0u);
    } while (index < load<uint32_t>(self + 0x1cu));
}

// orig zettai 0x00119fa8, mugen-1 0x0011a100, mugen-2 0x0011a028, eigou-1 0x0011a100, eigou-2 0x0011a100; cluster C00470
// Queues the 16 x 16 tiles of an image (size words +8/+0xc of the state block, 0x400 bytes of source per tile, columns outside)
// that lie inside the clip words +0x1cc..+0x1d8 (in tiles, inclusive; read again for every tile), at destination block dbp.
// The first argument is not used. Frame 0x60.
void Common_UploadClippedTiles_C00470(uint32_t unused, uint32_t dbp, uint32_t source)
{
    using ::ga2::load;
    (void)unused;
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t base = kData_Obj_UploadClip_t174;
    const uint32_t left = load<uint32_t>(base + 0x1d0u);
    const uint32_t right = load<uint32_t>(base + 0x1ccu);
    const uint32_t top = load<uint32_t>(base + 0x1d8u);
    const uint32_t width = load<uint32_t>(base + 8u);
    const uint32_t height = load<uint32_t>(base + 0xcu);
    const uint32_t negX = 0u - left;
    const uint32_t negY = 0u - top;
    const uint32_t columns = static_cast<uint32_t>(static_cast<int32_t>(width) >> 4);
    const uint32_t rows = static_cast<uint32_t>(static_cast<int32_t>(height) >> 4);
    const uint32_t dbw = (right - left + 0x3fu) >> 6;
    if (columns == 0u)
        return;
    uint32_t tile = source;
    uint32_t column = 0u;
    do
    {
        if (rows != 0u)
        {
            const uint32_t x = column << 4;
            uint32_t y = negY;
            uint32_t row = 0u;
            do
            {
                if (!(column < (load<uint32_t>(base + 0x1d0u) >> 4)) && !((load<uint32_t>(base + 0x1ccu) >> 4) < column) &&
                    !(row < (load<uint32_t>(base + 0x1d8u) >> 4)) && !((load<uint32_t>(base + 0x1d4u) >> 4) < row))
                    (void)AxlTexMgrAddUploadImagePacket(dbp, dbw, 0u, x + negX, y, 0x10u, 0x10u, tile);
                row += 1u;
                tile += 0x400u;
                y += 0x10u;
            } while (row < rows);
        }
        column += 1u;
    } while (column < columns);
}

// orig zettai 0x0011a2e0, mugen-1 0x0011a438, mugen-2 0x0011a360, eigou-1 0x0011a438, eigou-2 0x0011a438; cluster C00477
// With a thread id that is not negative: state 1 and an end value hands the end to Game_SetIpuFeedEnd_C05036, moves to state 2
// and wakes the thread; state 3 with the pending flag and an end value does the same but clears the flag and keeps the state.
// Frame 0x20.
void Common_ResumeIpuFeed_C00477()
{
    using ::ga2::load;
    using ::ga2::store;
    ::ga2::GuestFrame frame(0x20u);
    if (load<int32_t>(kData_Word_FeedThread_t174) < 0)
        return;
    const int32_t state = load<int32_t>(kData_Word_FeedState_t174);
    if (state == 1)
    {
        const uint32_t end = load<uint32_t>(kData_Word_FeedEnd_t174);
        if (end == 0u)
            return;
        (void)Game_SetIpuFeedEnd_C05036(end);
        store<uint32_t>(kData_Word_FeedState_t174, 2u);
    }
    else if (state == 3)
    {
        if (load<uint32_t>(kData_Word_FeedPending_t174) == 0u)
            return;
        const uint32_t end = load<uint32_t>(kData_Word_FeedEnd_t174);
        if (end == 0u)
            return;
        (void)Game_SetIpuFeedEnd_C05036(end);
        store<uint32_t>(kData_Word_FeedPending_t174, 0u);
    }
    else
        return;
    (void)WakeupThread(sext174(load<uint32_t>(kData_Word_FeedThread_t174)));
}

GA2_END_DISC_NS
