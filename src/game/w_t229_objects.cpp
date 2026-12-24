// t229: the crest unit destructor, the SCREAM service sweep, a screen capture and two sprite draws.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t229.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t sx229o(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void saveFloat229o(const ::ga2::GuestFrame &frame, uint32_t offset, int number)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }

    // The five floats f20..f24 the sprite draws keep in their 0x50 byte frame.
    void saveSpriteFloats229(const ::ga2::GuestFrame &frame)
    {
        saveFloat229o(frame, 0x48u, 24);
        saveFloat229o(frame, 0x40u, 23);
        saveFloat229o(frame, 0x38u, 22);
        saveFloat229o(frame, 0x30u, 21);
        saveFloat229o(frame, 0x28u, 20);
    }
}

// orig zettai 0x00176648, mugen-1 0x0017eef0, mugen-2 0x001780e8, eigou-1 0x00182d80, eigou-2 0x0017fa10; cluster C01973
// CUnitCrestPC::vfn_1 (vtable name): the destructor. mugen-1, eigou-1 and eigou-2 release five textures and two more
// first. Frame 0x20 (zettai, mugen-2: s0 +0, s1 +8, ra +0x10), else 0x30 (s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20).
void CUnitCrestPC_vfn_1(gptr<void> self, uint32_t flags)
{
    const uint32_t object = self.addr;
    {
#if GA2_FAMILY_IS(A)
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
#else
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);
#endif
        at<uint32_t>(object + 8u) = kData_Vtbl_CrestPC_t229;
        at<uint32_t>(object + 0x24u) = kData_Vtbl_CrestPCSecond_t229;
        at<uint32_t>(object + 0x2cu) = kData_Vtbl_CrestPCThird_t229;
#if GA2_FAMILY_IS(A)
        (void)CHGObjAnime_vfn_1(gptr<void>(object + 0xb14u), 2u);
        (void)CHGObjAnime_vfn_1(gptr<void>(object + 0xaf0u), 2u);
#else
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kList = 0xba8u, kFirst = 0xc68u, kSecond = 0xc70u, kAnimA = 0xde4u, kAnimB = 0xdc0u;
#else
        constexpr uint32_t kList = 0xaa8u, kFirst = 0xb68u, kSecond = 0xb70u, kAnimA = 0xce4u, kAnimB = 0xcc0u;
#endif
        for (uint32_t i = 0; i < 5u; ++i)
        {
            const uint32_t texture = at<uint32_t>(object + kList + 4u * i);
            if (texture != 0u)
                (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
        }
        for (const uint32_t offset : {kFirst, kSecond})
        {
            const uint32_t texture = at<uint32_t>(object + offset);
            if (texture != 0u)
                (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
        }
        (void)CHGObjAnime_vfn_1(gptr<void>(object + kAnimA), 2u);
        (void)CHGObjAnime_vfn_1(gptr<void>(object + kAnimB), 2u);
#endif
        CUnitCrest_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

// orig zettai 0x0012e778, mugen-1 0x0012eff0, mugen-2 0x0012ee38, eigou-1 0x0012f150, eigou-2 0x0012eff0; cluster C00810
// CScreamSoundServiceMngImp::vfn_5 (vtable name): for every item of the list, an item in a playing state (+8, word +0
// bit 8 in state 5) is sent SCREAM command F and marked 2, another is marked 4. Returns how many were not in state 5
// and had neither mark before. Frame 0x40: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, s5 +0x28, ra +0x30.
int32_t CScreamSoundServiceMngImp_vfn_5(gptr<void> self)
{
    static_cast<void>(self);
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t list = kData_Obj_C00810_List_t229;
    uint32_t node = at<uint32_t>(list);
    uint32_t count = 0u;
    if (node != at<uint32_t>(at<uint32_t>(list + 4u)))
    {
        do
        {
            const uint32_t item = at<uint32_t>(node + 8u);
            uint32_t counted = 0u;
            const uint32_t next = at<uint32_t>(node);
            if (at<uint32_t>(item + 8u) != 5u)
                counted = (at<uint32_t>(item) & 6u) == 0u ? 1u : 0u;
            bool playing = false;
            if (at<uint32_t>(item + 8u) != 0u)
                playing = at<uint32_t>(item + 8u) != 5u || (at<uint32_t>(item) & 0x100u) != 0u;
            uint32_t mark = 4u;
            if (playing)
            {
                (void)Sce_ScreamCommandF_C05420(at<uint32_t>(item + 4u));
                mark = 2u;
            }
            at<uint32_t>(item) = at<uint32_t>(item) | mark;
            node = next;
            count += counted;
        } while (node != at<uint32_t>(at<uint32_t>(list + 4u)));
    }
    return static_cast<int32_t>(count);
}

// orig zettai 0x00203d80, mugen-1 0x0021d4b0, mugen-2 0x00205828, eigou-1 0x0022a168, eigou-2 0x0021e520; cluster C04166
// Draws a copy of the frame buffer at half size into a new 160x120 texture, queues the store of that image to the memory
// at self+0x54 (the callback gets self), releases both textures, sets the state word +0x48 to 2 and hides the object
// +0x50 of the manager +0x4c. Frame 0x30: the stacked arguments +0 and +8, s0 +0x10, s1 +0x18, s2 +0x20, ra +0x28.
uint32_t Game_CaptureScreenImage_C04166(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kStored = 0x00297078u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kStored = 0x002b3530u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kStored = 0x00298b88u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kStored = 0x002c15a0u;
#else
    constexpr uint32_t kStored = 0x002b45b0u;
#endif
    const uint32_t object = self.addr;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kRa);
    const gptr<const char> name(kData_Str_C04166_TextureName_t229);
    const uint32_t texture = Axl_AllocTexture_C04708(name, 1u, 0xa0u, 0x78u).addr;
    const uint32_t copy = AxlTexCreateFrameBufferCopyTexture(name, 1, 1u, 0x140u, 0xf0u).addr;
    Common_DrawFrameRect_C00193(gptr<void>(texture), sx229o(copy), 0.0f, 0.0f, 160.0f, 120.0f, 0.0f, 0.0f, 320.0f, 240.0f);
    const uint32_t base = Axl_GetLow14(gptr<uint64_t>(texture));
    const uint32_t buffer = at<uint32_t>(object + 0x54u);
    ::ga2::store<uint32_t>(frame.addr(), kStored);
    ::ga2::store<uint32_t>(frame.addr() + 8u, object);
    Common_AddStoreImage_C00943(static_cast<int16_t>(static_cast<uint16_t>(base)), 3, 1, 0, 0, 0xa0, 0x78, buffer, kStored,
                                object);
    (void)Axl_ReleaseTexture_C04692(gptr<void>(copy));
    (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
    at<uint32_t>(object + 0x48u) = 2u;
    const uint32_t shown = at<uint32_t>(object + 0x50u);
    const uint32_t manager = at<uint32_t>(object + 0x4cu);
    return Cg_SetVisible(gptr<void>(manager), gptr<void>(shown), 0);
}

// orig zettai 0x001d0f60, mugen-1 0x001e8a70, mugen-2 0x001d2a00, eigou-1 0x001f2a28, eigou-2 0x001e9650; cluster C03300
// Draws the texture's width x height area tinted with the RGB of `colour` and `alpha`, as a quad from (x, y) with the
// size scaled by scaleX, scaleY. Frame 0x50: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20, f20..f24 +0x28..+0x48.
gptr<void> Game_DrawScaledSprite_C03300(uint64_t texture, int32_t width, int32_t height, uint32_t anchor, uint32_t colour,
                                        float x, float y, float scaleX, float scaleY, float alpha)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    saveSpriteFloats229(frame);
    (void)Axl_SetRasterTextureState_C04711(texture, 0);
    const int32_t level = ::ga2::cvtWS(alpha * 128.0f);
    Axl_SetRecordBytes_2cf4a0(colour & 0xffu, (colour >> 8u) & 0xffu, (colour >> 16u) & 0xffu, static_cast<uint32_t>(level));
    Axl_SetRect(0, 0, width, height);
    const float w = static_cast<float>(width) * scaleX;
    const float h = static_cast<float>(height) * scaleY;
    Axl_SetRecordCorners4_2cf4a0(anchor, x, y, x + w, y + h);
    return Axl_CopyRecordTail_C04798();
}

// orig zettai 0x001e4100, mugen-1 0x001fc720, mugen-2 0x001e5ba8, eigou-1 0x00206f58, eigou-2 0x001fd300; cluster C03661
// Draws the whole texture (grey 0x80, alpha `alpha` times 128) on the quad x, y, w, h; nothing when the alpha is not
// positive. Returns what is left in v0 (the height, else C04798's result). Frame 0x50 as C03300's.
uint32_t Game_DrawTextureSprite_C03661(uint64_t texture, uint32_t anchor, float x, float y, float w, float h, float alpha)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    saveSpriteFloats229(frame);
    const gptr<void> image(static_cast<uint32_t>(texture));
    const uint32_t width = Axl_GetU16_54(image);
    const uint32_t height = Axl_GetU16_56(image);
    const int32_t level = ::ga2::cvtWS(alpha * 128.0f);
    if (level <= 0)
        return height;
    (void)Axl_SetRasterTextureState_C04711(texture, 0);
    Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, static_cast<uint32_t>(level));
    Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
    Axl_SetRecordCorners4_2cf4a0(anchor, x, y, w, h);
    return Axl_CopyRecordTail_C04798().addr;
}

GA2_END_DISC_NS
