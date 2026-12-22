// t205: background view matrices, the hexagon parameter panel and the layered image composer.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxd205(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void saveFloatD205(const ::ga2::GuestFrame &frame, uint32_t offset, int number)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }
    float floatAt205(uint32_t address) { return ::ga2::floatFromBits(load<uint32_t>(address)); }
    // cvt.s.w of an unsigned word (negative ones through the halve-and-double idiom).
    float unsignedToFloat205(uint32_t value)
    {
        if (static_cast<int32_t>(value) >= 0)
            return static_cast<float>(static_cast<int32_t>(value));
        const float half = static_cast<float>(static_cast<int32_t>((value & 1u) | (value >> 1)));
        return half + half;
    }
    void copyRegisters205(uint32_t to, uint32_t from)
    {
        for (uint32_t row = 0; row < 0xc0u; row += 0x20u)
        {
            uint64_t words[4];
            for (uint32_t i = 0; i < 4u; ++i)
                words[i] = load<uint64_t>(from + row + 8u * i);
            for (uint32_t i = 0; i < 4u; ++i)
                store<uint64_t>(to + row + 8u * i, words[i]);
        }
    }
    // The VU0 identity matrix, rows stored from +0x30 (vf4) down to +0 (vf7); vf4..vf7 are left holding it.
    void storeIdentity205(uint32_t matrix)
    {
        namespace vu = ::ga2::vu0;
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
        const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
        const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
        vu::sqc2(matrix + 0x30u, vf4);
        vu::sqc2(matrix + 0x20u, vf5);
        vu::sqc2(matrix + 0x10u, vf6);
        vu::sqc2(matrix, vf7);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
    }
}

// orig zettai 0x0013a6e8, mugen-1 0x0013b2c8, mugen-2 0x0013af30, eigou-1 0x0013b428, eigou-2 0x0013bfe0; cluster C01002
// Draws the two background clumps of the current set (+0x3C) rotated by the angles +0x34 and +0x38, after giving the
// view object its angle (+0x20) and position (+0 and +0x10, two quadwords). Frame 0x70: matrix +0, s0..s4 +0x40..+0x60,
// ra +0x68.
void Game_DrawBackgroundClumps_C01002(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x50u, w114::kS2);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x58u, w114::kS3);
    w114::save(frame, 0x60u, w114::kS4);
    w114::save(frame, 0x68u, w114::kRa);
    const uint32_t sp = frame.addr(), object = self.addr;
    const uint32_t manager = load<uint32_t>(kData_Ptr_Scene_t205);
    const float angle = floatAt205(object + 0x20u);
    const uint32_t view = load<uint32_t>(load<uint32_t>(manager + 0xcu));
    Common_SetAngleA0AndScaleBC(gptr<void>(view), angle);
    ::ga2::store128(view, ::ga2::load128(object));
    ::ga2::store128(view + 0x10u, ::ga2::load128(object + 0x10u));
    Common_SelectViewObject_C00463(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_Scene_t205) + 0xcu)), 0);
    (void)Gs_SetZState(5u, 1u);
    (void)Gs_SetZState(4u, 1u);
    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t set = load<uint32_t>(object + 0x3cu);
        const uint32_t holder = load<uint32_t>(((set << 1) + i) * 4u + object + 4u + 0x20u);
        const uint32_t clump = load<uint32_t>(holder + 4u);
        storeIdentity205(sp);
        const float turn = floatAt205(object + 0x34u + i * 4u);
        sceVu0RotMatrixY(gptr<float>(sp), gptr<float>(sp), turn);
        (void)AxlClumpUpdateFrame(gptr<void>(clump), gptr<float>(sp));
        AxlClumpRender(sxd205(clump));
    }
}

// orig zettai 0x00149840, mugen-1 0x0014caa8, mugen-2 0x0014a0a8, eigou-1 0x0014df48, eigou-2 0x0014d6c0; cluster C01268
// Builds the hexagon parameter panel: clears its value arrays, sets the scale +0x9C to 1, draws the filled hexagon (a
// fan of the centre and seven ring vertices with the radii at +0x10 + 8k) as one display list entry (+8) and the ring
// outline as another (+4). Frame 0x160: vertices +0, s0..s5 +0x100..+0x128, ra +0x130, f20..f23 +0x138..+0x150.
void Game_BuildHexagonPanel_C01268(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x160u);
    w114::save(frame, 0x110u, w114::kS2);
    w114::save(frame, 0x128u, w114::kS5);
    w114::save(frame, 0x100u, w114::kS0);
    w114::save(frame, 0x108u, w114::kS1);
    w114::save(frame, 0x118u, w114::kS3);
    w114::save(frame, 0x120u, w114::kS4);
    w114::save(frame, 0x130u, w114::kRa);
    saveFloatD205(frame, 0x150u, 23);
    saveFloatD205(frame, 0x148u, 22);
    saveFloatD205(frame, 0x140u, 21);
    saveFloatD205(frame, 0x138u, 20);
    const uint32_t sp = frame.addr(), object = self.addr, radii = object + 0xcu;
    for (uint32_t i = 0; i < 6u; ++i)
        for (uint32_t j = 0; j < 2u; ++j)
        {
            const uint32_t at = radii + i * 8u + j * 4u;
            store<uint32_t>(at, 0u);
            store<uint32_t>(at + 0x30u, 0u);
            store<uint32_t>(at + 0x60u, 0u);
        }
    constexpr uint32_t kColor = 0x600080ffu;
    store<uint32_t>(sp + 4u, 0u);
    store<uint32_t>(object + 0x9cu, 0x3f800000u);
    store<uint32_t>(sp, 0u);
    store<uint32_t>(sp + 8u, kColor);
    const float six = 6.0f, turn = ::ga2::floatFromBits(0x40c90fdau);
    for (uint32_t i = 0; i < 7u; ++i)
    {
        const float angle = static_cast<float>(static_cast<int32_t>(i)) / six * turn;
        const float cosine = Axl_Cos(angle);
        const float sine = Axl_Sin(angle);
        const float radius = floatAt205(radii + (i % 6u) * 8u + 4u);
        const uint32_t vertex = sp + 0xcu + i * 0xcu;
        store<uint32_t>(vertex, ::ga2::bitsOfFloat(sine * radius));
        store<uint32_t>(vertex + 4u, ::ga2::bitsOfFloat(-cosine * radius));
        store<uint32_t>(vertex + 8u, kColor);
    }
    const float x = ::ga2::floatFromBits(0x43000000u), y = ::ga2::floatFromBits(0x43760000u);
    const gptr<void> fill = Common_InsertSortedDisplayList_C00548(gptr<void>(load<uint32_t>(object)), 6, 8,
                                                                  gptr<const void>(sp), 0x3e8u);
    const uint32_t manager = load<uint32_t>(object);
    store<uint32_t>(object + 8u, fill.addr);
    (void)Cg_SetPosition(x, y, gptr<void>(manager), fill);
    (void)Cg_SetVisible(gptr<void>(load<uint32_t>(object)), gptr<void>(load<uint32_t>(object + 8u)), 1);
    Game_BuildRingVertices(self, gptr<float>(sp));
    const gptr<void> outline = Common_InsertSortedDisplayList_C00548(gptr<void>(load<uint32_t>(object)), 3, 0x15,
                                                                     gptr<const void>(sp), 0x3e9u);
    const uint32_t manager2 = load<uint32_t>(object);
    store<uint32_t>(object + 4u, outline.addr);
    (void)Cg_SetPosition(x, y, gptr<void>(manager2), outline);
    (void)Cg_SetVisible(gptr<void>(load<uint32_t>(object)), gptr<void>(load<uint32_t>(object + 4u)), 1);
}

// orig zettai 0x0015b5b8, mugen-1 0x00161f70, mugen-2 0x0015d058, eigou-1 0x00163fb8, eigou-2 0x001629e8; cluster C01617
// Composes a new texture (returned) from the frame buffer: `self` has flags +0 (bit 1: go through a half size copy),
// size +4/+8, offset list +0xC with +0x10 entries, per layer scale +0x14 and alpha +0x18, layer count +0x1C. The GS
// context registers are saved and restored around it. Frame 0x260: registers aimed at the texture +0x20, saved +0xE0,
// sampling offset +0x1A0/+0x1A4, texture +0x1A8, copy +0x1AC, half copy +0x1B0, s0..fp +0x1D0..+0x210, ra +0x218,
// f20..f26 +0x220..+0x250.
gptr<void> Game_ComposeLayeredTexture_C01617(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x260u);
    w114::save(frame, 0x1f0u, w114::kS4);
    w114::save(frame, 0x1d0u, w114::kS0);
    w114::save(frame, 0x1d8u, w114::kS1);
    w114::save(frame, 0x1e0u, w114::kS2);
    w114::save(frame, 0x1e8u, w114::kS3);
    w114::save(frame, 0x1f8u, w114::kS5);
    w114::save(frame, 0x200u, 22u);
    w114::save(frame, 0x208u, 23u);
    w114::save(frame, 0x210u, 30u);
    w114::save(frame, 0x218u, w114::kRa);
    saveFloatD205(frame, 0x250u, 26);
    saveFloatD205(frame, 0x248u, 25);
    saveFloatD205(frame, 0x240u, 24);
    saveFloatD205(frame, 0x238u, 23);
    saveFloatD205(frame, 0x230u, 22);
    saveFloatD205(frame, 0x228u, 21);
    saveFloatD205(frame, 0x220u, 20);
    const uint32_t sp = frame.addr(), object = self.addr;
    const uint32_t current = Axl_AddrOf_7f8e10().addr;
    store<uint32_t>(sp + 0x1b0u, 0u);
    copyRegisters205(sp + 0xe0u, current);
    copyRegisters205(sp + 0x20u, sp + 0xe0u);
    const gptr<void> texture = Axl_AllocTexture_C04708(gptr<const char>(0u), 0u, sxd205(load<uint32_t>(object + 4u)),
                                                       sxd205(load<uint32_t>(object + 8u)));
    store<uint32_t>(sp + 0x1a8u, texture.addr);
    const gptr<void> copy = AxlTexCreateFrameBufferCopyTexture(gptr<const char>(0u), 1, 0u,
                                                               sxd205(load<uint32_t>(object + 4u)),
                                                               sxd205(load<uint32_t>(object + 8u)));
    store<uint32_t>(sp + 0x1acu, copy.addr);
    if ((load<uint32_t>(object) & 2u) != 0u)
    {
        const uint32_t height = load<uint32_t>(object + 8u);
        const uint32_t width = load<uint32_t>(object + 4u);
        const uint32_t source = load<uint32_t>(sp + 0x1acu);
        const gptr<void> half = AxlTexCreateResizeTexture(0u, sxd205(source), 0, 0, static_cast<int32_t>(width),
                                                          static_cast<int32_t>(height), 0u, sxd205(width >> 1),
                                                          static_cast<int32_t>(height >> 1));
        store<uint32_t>(sp + 0x1b0u, half.addr);
    }
    const uint32_t base = Axl_GetLow14(gptr<uint64_t>(load<uint32_t>(sp + 0x1a8u)));
    const uint32_t width = load<uint32_t>(object + 4u);
    const uint32_t height = load<uint32_t>(object + 8u);
    const float xOffset = unsignedToFloat205(width) * 0.5f;
    const float yOffset = unsignedToFloat205(height) * 0.5f;
    Axl_SetupGsContextRegisters(gptr<void>(sp + 0x20u), 0u, base >> 5, width, height, 0u, 0u, 0x31u, xOffset, yOffset);
    Gs_LoadRegisterBlock(gptr<void>(sp + 0x20u));
    Axl_DrawRectSprite_C04660(0, 0, static_cast<int32_t>(load<uint32_t>(object + 4u)),
                              static_cast<int32_t>(load<uint32_t>(object + 8u)), 0u, 0u, 0u, 0u, 0u, 1u, 0u);
    const uint32_t source = (load<uint32_t>(object) & 2u) != 0u ? load<uint32_t>(sp + 0x1b0u) : load<uint32_t>(sp + 0x1acu);
    (void)Axl_SetRasterTextureState_C04711(sxd205(source), 0);
    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
    (void)Axl_GetScaledPair(0u, gptr<float>(sp + 0x1a0u), gptr<float>(sp + 0x1a4u));
    uint32_t s6, s5, fp, s7;
    if ((load<uint32_t>(object) & 2u) != 0u)
    {
        fp = load<uint32_t>(object + 4u);
        s7 = load<uint32_t>(object + 8u);
        s6 = fp >> 1;
        s5 = s7 >> 1;
    }
    else
    {
        s6 = load<uint32_t>(object + 4u);
        s5 = load<uint32_t>(object + 8u);
        fp = s6;
        s7 = s5;
    }
    int32_t layers = static_cast<int32_t>(load<uint32_t>(object + 0x1cu));
    const float originX = floatAt205(sp + 0x1a0u);
    const float originY = floatAt205(sp + 0x1a4u);
    for (int32_t layer = 0; layer < layers;)
    {
        const uint32_t alphas = load<uint32_t>(object + 0x18u);
        const uint32_t scales = load<uint32_t>(object + 0x14u);
        uint32_t point = load<uint32_t>(object + 0xcu);
        const float scale = floatAt205(scales + static_cast<uint32_t>(layer) * 4u);
        const float alpha = floatAt205(alphas + static_cast<uint32_t>(layer) * 4u);
        int32_t count = static_cast<int32_t>(load<uint32_t>(object + 0x10u));
        const float wide = unsignedToFloat205(fp);
        const float high = unsignedToFloat205(s7);
        // the original reads the layer count again only after a layer with entries
        if (count <= 0)
        {
            ++layer;
        }
        else
        {
            do
            {
                const float x = floatAt205(point) * scale + originX;
                const float y = floatAt205(point + 4u) * scale + originY;
                point += 8u;
                const float right = unsignedToFloat205(s6) + 0.5f;
                const float bottom = unsignedToFloat205(s5) + 0.5f;
                Common_DrawSprite(1, x, y, x + wide, y + high, 0.5f, 0.5f, right, bottom, alpha);
                --count;
            } while (count != 0);
            layers = static_cast<int32_t>(load<uint32_t>(object + 0x1cu));
            ++layer;
        }
    }
    if ((load<uint32_t>(object) & 2u) != 0u)
        (void)Axl_ReleaseTexture_C04692(gptr<void>(load<uint32_t>(sp + 0x1b0u)));
    (void)Axl_ReleaseTexture_C04692(gptr<void>(load<uint32_t>(sp + 0x1acu)));
    Gs_LoadRegisterBlock(gptr<void>(sp + 0xe0u));
    return gptr<void>(load<uint32_t>(sp + 0x1a8u));
}
GA2_END_DISC_NS
