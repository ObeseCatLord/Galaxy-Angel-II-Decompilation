// orig zettai 0x119530, mugen-1 0x119688, mugen-2 0x1195b0, eigou-1 0x119688, eigou-2 0x119688; cluster C00465
// One step of a movie drawn into a texture: advances the stream position, uploads the decoded picture into a temporary
// texture as clipped tiles and draws it as a rectangle, then releases the texture.
#include "ga2gen.h"

#include "common/w_t208_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// When the frame shown (+0x20) is not the frame wanted (+0x1c), it becomes the wanted one, or the word +0x28 of the
// stream information when its byte +0x11 is set; either way Common_C00480 gets the frame shown. Then, while a texture
// pool is open, the picture is drawn. Returns 1. Frame 0x80: stream information +0, s0..s3 +0x50, ra +0x70.
int32_t Common_DrawMovieFrame_C00465(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x80u);
    w208::saveRegisters(frame, 4u, 0x70u, 0x50u);
    const uint32_t sp = frame.addr();
    const uint32_t movie = self.addr;
    uint32_t shown = w208::lw(movie + 0x20u);
    const uint32_t wanted = w208::lw(movie + 0x1cu);
    if (wanted != shown)
    {
        (void)Game_SoundGetStreamInfo_C04258(static_cast<int64_t>(w208::sx(w208::lw(movie + 0x34u))), gptr<void>(sp));
        if (::ga2::load<uint8_t>(sp + 0x11u) != 0u)
            shown = w208::lw(sp + 0x28u);
        else
            shown = w208::lw(movie + 0x1cu);
        w208::sw(movie + 0x20u, shown);
    }
    Common_C00480(shown);
    Common_ResumeIpuFeed_C00477();
    const uint32_t state = kData_MovieState_t208;
    const uint32_t pool = w208::lw(kData_TexPool_t208);
    if (static_cast<int32_t>(pool) < 0)
        return 1;
    const uint32_t size = Axl_TexSizeCount(0u, w208::lw(state + 8u), w208::lw(state + 0xcu));
    const uint32_t blocks = static_cast<uint32_t>(Axl_ReserveBlockRange(static_cast<int64_t>((size + 0x1fu) >> 5u)));
    w208::sw(movie + 0xcu, blocks);
    const uint32_t stride = (w208::lw(state + 0x1ccu) - w208::lw(state + 0x1d0u) + 0x3fu) >> 6u;
    const gptr<void> texture = Axl_CreateTextureEntry(
        gptr<const char>(kData_StrMovieName_t208), 0u, w208::sx(w208::lw(state + 8u)), w208::sx(w208::lw(state + 0xcu)),
        blocks, stride, w208::sx(blocks + size));
    w208::sw(movie + 0x14u, texture.addr);
    const int64_t picture = Unknown_GetIndexedAddress_C05045(static_cast<int64_t>(w208::sx(pool)));
    Common_UploadClippedTiles_C00470(movie, w208::lw(movie + 0xcu), static_cast<uint32_t>(picture));
    (void)Axl_SetRasterTextureState_C04711(w208::sx(w208::lw(movie + 0x14u)), 0);
    (void)Gs_SetZStateContext(0u, 1u, 1u, 0u);
    Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, 0x80u);
    const int32_t height = static_cast<int32_t>(w208::lw(state + 0xcu));
    Axl_SetRect(0, 0, static_cast<int32_t>(w208::lw(state + 8u)), height);
    Common_C04796(0, 0, static_cast<int16_t>(w208::lw(movie + 0x24u)), static_cast<int16_t>(w208::lw(movie + 0x28u)), 0u);
    (void)Axl_CopyRecordTail_C04798();
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    (void)Axl_ReleaseTexture_C04692(gptr<void>(w208::lw(movie + 0x14u)));
    Axl_ReleaseBlockEntries(static_cast<int32_t>(w208::lw(movie + 0xcu)));
    if (Axl_GetBlitModeResult() != 0u)
        (void)Game_ResetIpuInput_C05030();
    return 1;
}
GA2_END_DISC_NS
