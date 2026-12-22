// t206: the column text drawer of a scrolling list, a panel destructor, the constructor of a claw object and a sprite
// drawer. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t206.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxObj206(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void saveFloat206(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned fpr)
    {
        store<float>(frame.addr() + offset, ::ga2::g_env.ctx->f[fpr]);
    }

    // The unsigned word to float conversion the compiler emits.
    float fromWord206(uint32_t value)
    {
        if (static_cast<int32_t>(value) >= 0)
            return static_cast<float>(static_cast<int32_t>(value));
        const float half = static_cast<float>(static_cast<int32_t>((value >> 1) | (value & 1u)));
        return half + half;
    }
}

// orig zettai 0x00205898, mugen-1 0x0021efc8, mugen-2 0x00207340, eigou-1 0x0022bc80, eigou-2 0x00220038; cluster C04193
// Draws the glyph records (0x2a bytes) of group `index` from `first` on, each at (its x, its y + scroll) with the alpha
// in the top byte of the colour; records above the screen or below 480 are skipped. Returns the first one drawn, else
// `first`. Frame 0x70: s0..s7 at +0..+0x38, fp at +0x40, ra at +0x48, f20, f21, f22 at +0x50, +0x58, +0x60.
uint32_t Game_DrawScrollGlyphs_C04193(gptr<void> self, int32_t index, uint32_t first, float scroll, float alpha)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x18u, w114::kS3);
    saveFloat206(frame, 0x50u, 20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x38u, 23u);
    w114::save(frame, 0x40u, 30u);
    w114::save(frame, 0x48u, w114::kRa);
    saveFloat206(frame, 0x60u, 22u);
    saveFloat206(frame, 0x58u, 21u);

    const float scaled = alpha * 128.0f;
    uint32_t level;
    if (2147483648.0f <= scaled)
        level = static_cast<uint32_t>(::ga2::cvtWS(scaled - 2147483648.0f)) | 0x80000000u;
    else
        level = static_cast<uint32_t>(::ga2::cvtWS(scaled));

    const uint32_t group = load<uint32_t>(self.addr + 4u) + (static_cast<uint32_t>(index) << 4);
    uint32_t begin = load<uint32_t>(group + 4u);
    uint32_t end = load<uint32_t>(group + 8u);
    const auto count = [&]() {
        return static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 1) * 0x3cf3cf3du;
    };
    uint32_t shown = first;
    if (!(first < count()))
        return shown;
    const uint32_t outline = level << 24;
    const uint32_t color = outline | 0x707070u;
    bool drawn = false;
    uint32_t at = first;
    uint32_t offset = first * 0x2au;
    uint32_t elem = begin + offset;
    for (;;)
    {
        offset += 0x2au;
        const int32_t top = load<int16_t>(elem + 0x28u);
        const uint32_t size = load<uint8_t>(elem + 0x24u);
        const uint32_t kind = load<uint8_t>(elem + 0x25u);
        uint32_t flags = 8u;
        if (kind == 2u)
            flags = 9u;
        if (kind == 1u)
            flags = 10u;
        const float y = static_cast<float>(top) + scroll;
        const float bottom = y + static_cast<float>(static_cast<int32_t>(size));
        if (!(bottom <= 0.0f) && !(480.0f < y))
        {
            if (960.0f < y)
                return shown;
            const int32_t x = load<int16_t>(elem + 0x26u);
            if (!drawn)
            {
                drawn = true;
                shown = at;
            }
            (void)Common_DrawAlignedSjisText_C00277(0u, static_cast<int32_t>(size), color, outline, flags,
                                                    gptr<const uint8_t>(elem), static_cast<float>(x), y);
            end = load<uint32_t>(group + 8u);
            begin = load<uint32_t>(group + 4u);
        }
        ++at;
        if (!(at < count()))
            break;
        elem = begin + offset;
    }
    return shown;
}

// orig zettai 0x001455a0, mugen-1 0x00148320, mugen-2 0x00145ec0, eigou-1 0x00149250, eigou-2 0x00148e18; cluster C01149
// Destructor of a panel: deletes each child widget through its vtable, releases the two pool nodes of the pair and the
// pair, deletes the CG node list, and with flags bit 0 frees the object (returning the free's result, else 0). Frame
// 0x40: s0..s5 at +0..+0x28, ra at +0x30.
uint64_t Game_DestroyOmakePanel_C01149(gptr<void> self, uint64_t flags)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kChildren = 0x30u, kChildCount = 6u, kPair = 0x48u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kChildren = 0x2cu, kChildCount = 3u, kPair = 0x38u;
#else
    constexpr uint32_t kChildren = 0x2cu, kChildCount = 4u, kPair = 0x3cu;
#endif
    {
        ::ga2::GuestFrame frame(0x40u);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x30u, w114::kRa);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x28u, w114::kS5);
        uint32_t slot = self.addr + kChildren;
        for (uint32_t i = 0u; i < kChildCount; ++i, slot += 4u)
        {
            const uint32_t child = load<uint32_t>(slot);
            if (child == 0u)
                continue;
            const uint32_t entry = load<uint32_t>(child + 0x10u) + 8u;
            const int32_t adjust = load<int16_t>(entry);
            const uint32_t method = load<uint32_t>(entry + 4u);
            ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(method, sxObj206(child + static_cast<uint32_t>(adjust)),
                                                            uint64_t{3u}, sxObj206(child));
            store<uint32_t>(slot, 0u);
        }
        const uint32_t pairSlot = self.addr + kPair;
        const uint32_t pair = load<uint32_t>(pairSlot);
        if (pair != 0u)
        {
            Common_ReleasePoolNode_C00195(sxObj206(load<uint32_t>(pair)));
            Common_ReleasePoolNode_C00195(sxObj206(load<uint32_t>(pair + 4u)));
            (void)C00060(gptr<void>(pair));
            store<uint32_t>(pairSlot, 0u);
        }
        const uint32_t listSlot = self.addr + 4u;
        const uint32_t list = load<uint32_t>(listSlot);
        if (list != 0u)
        {
            Common_DeleteCgNodeList_C00578(gptr<void>(list), 3u);
            store<uint32_t>(listSlot, 0u);
        }
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x001c7ec8, mugen-1 0x001cc570, mugen-2 0x001c9968, eigou-1 0x001d3bf0, eigou-2 0x001cd108; cluster C03048
// Constructor of COCKungFuClaw: the task base (group 0x82), its vtables, the fields from the arguments, the identity
// matrix at +0x60 and four (0, 0, 0, 1) vectors at +0xc0; `owner` gets +0xdc = 1 and +0xd0 = 0. Frame 0x30: s0..s4 at
// +0..+0x20, ra at +0x28.
void Game_ConstructKungFuClaw_C03048(gptr<void> self, uint32_t a1, uint32_t a2, gptr<void> owner, uint32_t t0)
{
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t s = self.addr;
    const uint32_t o = owner.addr;
    (void)Common_ConstructTaskBase_C00086(self, 0x82u, 0u);
    store<uint32_t>(s + 0xb0u, t0);
    store<uint32_t>(s + 0x8u, kData_Vtbl_ClawA_t206);
    store<uint32_t>(s + 0xb4u, 0u);
    store<uint32_t>(s + 0x24u, kData_Vtbl_ClawB_t206);
    store<uint32_t>(s + 0x2cu, kData_Vtbl_ClawC_t206);
    store<uint32_t>(s + 0x50u, a2);
    store<uint32_t>(s + 0x4cu, 0u);
    store<uint32_t>(s + 0x54u, o);
    store<uint32_t>(s + 0x58u, 0u);
    store<uint32_t>(s + 0xacu, 0u);
    store<uint32_t>(s + 0xa8u, 0u);
    const float scale = load<float>(kData_Float_ClawScale_t206);
    store<uint32_t>(o + 0xdcu, 1u);
    store<float>(s + 0xa4u, scale);
    store<uint32_t>(o + 0xd0u, 0u);
    store<uint32_t>(s + 0x48u, a1);
    store<uint32_t>(s + 0xb8u, 0u);

    const vu::Vec vf0 = vu::reg(0);
    vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
    vf4 = vu::add<vu::W>(vf4, vf4, vf0);
    const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
    const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
    const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::set(7, vf7);
    vu::sqc2(s + 0x90u, vf4);
    vu::sqc2(s + 0x80u, vf5);
    vu::sqc2(s + 0x70u, vf6);
    vu::sqc2(s + 0x60u, vf7);
    vu::sqc2(s + 0xc0u, vf0);
    vu::sqc2(s + 0xd0u, vf0);
    vu::sqc2(s + 0xe0u, vf0);
    vu::sqc2(s + 0xf0u, vf0);
    store<uint32_t>(s + 0xa0u, 0u);
}

// orig zettai 0x001e4200, mugen-1 0x001fc820, mugen-2 0x001e5ca8, eigou-1 0x00207058, eigou-2 0x001fd400; cluster C03662
// Draws the whole of texture `index` of the object with its top left at (x, y) and the given alpha. Frame 0x50: the
// ninth float argument at +0, s0 at +0x10, ra at +0x18, f20..f24 at +0x20..+0x40.
void Game_DrawIndexedTexture_C03662(gptr<void> self, int32_t index, float x, float y, float alpha)
{
    ::ga2::GuestFrame frame(0x50u);
    saveFloat206(frame, 0x40u, 24u);
    saveFloat206(frame, 0x38u, 23u);
    saveFloat206(frame, 0x30u, 22u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    saveFloat206(frame, 0x28u, 21u);
    saveFloat206(frame, 0x20u, 20u);
    const uint32_t texture = load<uint32_t>(self.addr + (static_cast<uint32_t>(index) << 2) + 0x94u);
    const float width = fromWord206(Axl_GetU16_54(gptr<void>(texture)));
    const float height = fromWord206(Axl_GetU16_56(gptr<void>(texture)));
    (void)Axl_SetRasterTextureState_C04711(sxObj206(texture), 0);
    store<float>(frame.addr(), alpha);
    Common_DrawTexturedSprite_C00198(1u, x, y, x + width, y + height, 0.0f, 0.0f, width, height, alpha);
}
GA2_END_DISC_NS
