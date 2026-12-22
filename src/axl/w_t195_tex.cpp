// t195: AxlTexCreateFrameBufferCopyTexture (name from the program's own assertion strings).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t195.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx195t(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void print195t(uint32_t format, uint64_t arg1 = 0u, uint64_t arg2 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), arg1, arg2, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }
    void header195t() { print195t(kData_Str_TexError_t195, sx195t(kData_Str_TexFn_t195)); }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kCreateCopyTexture195 = 0x0022d628u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kCreateCopyTexture195 = 0x00247080u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCreateCopyTexture195 = 0x0022f0d8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCreateCopyTexture195 = 0x00253d80u;
#else
    constexpr uint32_t kCreateCopyTexture195 = 0x002480f0u;
#endif
}

// orig zettai 0x0022d628, mugen-1 0x00247080, mugen-2 0x0022f0d8, eigou-1 0x00253d80, eigou-2 0x002480f0; cluster C04690
// AxlTexCreateFrameBufferCopyTexture: creates a `width` x `height` texture of pixel format 0, 1, 2 or 10 in work video
// memory and copies the frame buffer texture of kind `sourceKind` into it with one sprite. Returns the texture entry; 0
// (after a message) for another format, or when memory, a texture entry or the temporary texture is missing. Frame 0x140:
// the format name table at +0 (bad format only), the register list at +0xa0.
gptr<void> AxlTexCreateFrameBufferCopyTexture(gptr<const char> name, int32_t sourceKind, uint64_t format, uint64_t width,
                                              uint64_t height)
{
    ::ga2::GuestFrame frame(0x140u);
    w114::save(frame, 0x100u, w114::kS2);
    w114::save(frame, 0x108u, w114::kS3);
    w114::save(frame, 0x110u, w114::kS4);
    w114::save(frame, 0x120u, 22u);
    w114::save(frame, 0x128u, 23u);
    w114::save(frame, 0xf0u, w114::kS0);
    w114::save(frame, 0xf8u, w114::kS1);
    w114::save(frame, 0x118u, w114::kS5);
    w114::save(frame, 0x130u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t widthWord = static_cast<uint32_t>(width), heightWord = static_cast<uint32_t>(height);

    if (!(format < 3u || format == 10u))
    {
        header195t();
        for (uint32_t offset = 0; offset < 0xa0u; offset += 0x20u)
        {
            uint64_t q[4];
            for (uint32_t i = 0; i < 4u; ++i)
                q[i] = load<uint64_t>(kData_Table_TexPsmNames_t195 + offset + 8u * i);
            for (uint32_t i = 0; i < 4u; ++i)
                store<uint64_t>(sp + offset + 8u * i, q[i]);
        }
        const uint32_t low = static_cast<uint32_t>(format) & 7u;
        uint32_t text = 0u;
        if ((format & ~uint64_t{0x3f}) == 0u && low < 5u)
            text = load<uint32_t>(sp + ((low << 3u) + ((static_cast<uint32_t>(format) >> 3u) & 7u)) * 4u);
        print195t(kData_Str_TexBadPsm_t195, format, sx195t(text));
        return gptr<void>(0u);
    }

    // video memory pages: 64 x 32 pixels for formats 0 and 1, 64 x 64 for 2 and 10
    const uint32_t columns = (widthWord + 0x3fu) >> 6u;
    const uint32_t pages = format < 2u ? columns * ((heightWord + 0x1fu) >> 5u) : columns * ((heightWord + 0x3fu) >> 6u);
    const int32_t base = Axl_ReserveBlockRange(static_cast<int32_t>(pages));
    if (base < 0)
    {
        header195t();
        print195t(kData_Str_TexNoVram_t195, sx195t(pages));
        return gptr<void>(0u);
    }
    const uint32_t texture = Axl_CreateTextureEntry(name, static_cast<uint32_t>(format), width, height,
                                                    static_cast<uint32_t>(base), (widthWord + 0x3fu) >> 6u, 0u)
                                 .addr;
    if (texture == 0u)
    {
        header195t();
        print195t(kData_Str_TexPoolEmpty_t195);
        Axl_ReleaseBlockEntries(base);
        return gptr<void>(0u);
    }
    store<uint8_t>(texture + 0x5au, static_cast<uint8_t>(load<uint8_t>(texture + 0x5au) | 0x20u));
    if (Axl_SetTextureRegisters_C04689(gptr<void>(texture), 0u) == 0)
        trap::assertionFailed({kData_Str_TexAssert_t195, kData_Str_TexFile_t195, 0xc9eu, kData_Str_TexFn_t195,
                               kData_Str_TexExpr_t195},
                              kCreateCopyTexture195 + 0x2d4u);

    const uint32_t source = Axl_AllocTextureEntry(gptr<const char>(0u), sourceKind).addr;
    if (source == 0u)
    {
        header195t();
        print195t(kData_Str_TexNoTemp_t195);
        (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
        return gptr<void>(0u);
    }
    {
        const uint32_t w = Axl_GetU16_54(gptr<void>(source));
        const uint32_t h = Axl_GetU16_56(gptr<void>(source));
        const uint64_t clamp = (static_cast<uint64_t>(w - 1u) << 14u) | (sx195t(h - 1u) << 34u) | 0xau;
        (void)Axl_SetRasterTextureStateModified_C04712(sx195t(source), 0, 0xbu, 1u, 1u, 0u, clamp);
    }
    store<uint64_t>(sp + 0xa0u, 0x116u); // PRIM
    store<uint64_t>(sp + 0xb0u, 0x80008u);
    store<uint64_t>(sp + 0xa8u, 0u);
    store<uint64_t>(sp + 0xb8u, 3u);
    store<uint64_t>(sp + 0xc0u, 0u);
    store<uint64_t>(sp + 0xc8u, 5u);
    const uint32_t w = Axl_GetU16_54(gptr<void>(source));
    const uint32_t h = Axl_GetU16_56(gptr<void>(source));
    const uint64_t uv = static_cast<uint64_t>((w << 4u) + 8u) | (static_cast<uint64_t>((h << 4u) + 8u) << 16u);
    const uint64_t xy = static_cast<uint64_t>(widthWord << 4u) | (static_cast<uint64_t>(heightWord << 4u) << 16u);
    store<uint64_t>(sp + 0xd0u, uv);
    store<uint64_t>(sp + 0xd8u, 3u);
    store<uint64_t>(sp + 0xe0u, xy);
    store<uint64_t>(sp + 0xe8u, 5u);
    Gs_WriteRegisterList(gptr<void>(sp + 0xa0u), 5);
    Axl_SubmitGsStatePacket_C04663();
    (void)Axl_ReleaseTexture_C04692(gptr<void>(source));
    return gptr<void>(texture);
}
GA2_END_DISC_NS
