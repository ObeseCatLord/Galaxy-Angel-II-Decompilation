// t219: two effect model tasks of the later discs (mugen-1, eigou): an update that rebuilds the model matrix and a draw.
#include "ga2gen.h"

#include "common/w_t219_support.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t219.h"
#include "game/w_t219_vu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu0 = ::ga2::vu0;

namespace
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kModeOffset219 = 0x4f0u;
#else
    constexpr uint32_t kModeOffset219 = 0x450u;
#endif
}

// orig mugen-1 0x001a4890, eigou-1 0x001a9e10, eigou-2 0x001a5418; cluster C02398
// descriptive name: after its delay (+0xb0, run down unless the object's flag word is set, the age +0xb8 clamped to
// +0xb4) places the effect model: the identity, the matrix (copied from +0x68 to +0x70) and the position (+0xa0, from
// +0x6c) either scaled to a thousandth (mode 0) or as they are; then the animation and frames step, and the model is
// queued unless bit 1 of its flag word or bit 0 is set. eigou-1 skips the two steps while the flag word is set.
void Game_UpdatePlacedEffect_C02398(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x50u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t task = self.addr + 0x60u;
    const uint32_t globalWord = kData_Word_ModeObject_t219;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlag = 0xd98u;
#else
    constexpr uint32_t kFlag = 0xbacu;
#endif
    if (load<uint32_t>(load<uint32_t>(globalWord) + kFlag) == 0u)
    {
        float age = load<float>(task + 0x58u);
        float delay = load<float>(task + 0x50u);
        age = age + dt;
        float limit = load<float>(task + 0x54u);
        delay = delay - dt;
        store<float>(task + 0x58u, age);
        store<float>(task + 0x50u, delay);
        if (!(limit < age))
            limit = age;
        const float left = load<float>(task + 0x50u);
        store<float>(task + 0x58u, limit);
        if (0.0f < left)
            return;
    }
    w219::identity(load<uint32_t>(task + 4u) + 0x10u);
    const uint32_t source = load<uint32_t>(task + 8u);
    const uint32_t placement = task + 0x10u;
    if (source != 0u)
        w219::copyQuads4(placement, source);
    const uint32_t mover = load<uint32_t>(task + 0xcu);
    if (mover != 0u)
        vu0::sqc2(task + 0x40u, vu0::lqc2(mover + 0x190u));
    const uint32_t mode = load<uint32_t>(load<uint32_t>(globalWord) + kModeOffset219);
    store<uint32_t>(task + 0x60u, mode);
    if (mode == 0u)
    {
        const uint32_t scaled = load<uint32_t>(task + 4u);
        const float scale = std::bit_cast<float>(0x3a83126eu);
        store<float>(scaled + 0x38u, scale);
        store<float>(scaled + 0x10u, scale);
        store<float>(scaled + 0x24u, scale);
        w219::copyQuads4(sp, placement);
        vu0::sqc2(sp + 0x30u, vu0::reg(0));
        const uint32_t matrix = load<uint32_t>(task + 4u) + 0x10u;
        store<float>(sp + 0x3cu, 1.0f);
        w219::transformRows(sp, matrix, matrix);
        const uint32_t row = load<uint32_t>(task + 4u) + 0x40u;
        vu0::sqc2(row, vu0::lqc2(task + 0x40u));
        const uint32_t model = load<uint32_t>(task + 4u);
        float x = load<float>(model + 0x40u);
        float z = load<float>(model + 0x48u);
        x = x * scale;
        store<uint32_t>(model + 0x44u, 0u);
        z = z * scale;
        store<float>(model + 0x40u, x);
        store<float>(model + 0x48u, z);
    }
    else
    {
        w219::copyQuads4(load<uint32_t>(task + 4u) + 0x10u, placement);
    }
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t model = load<uint32_t>(task + 4u);
    if (load<uint32_t>(load<uint32_t>(globalWord) + kFlag) == 0u)
    {
        EffectModelAnimUpdate(gptr<void>(model), dt);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(task + 4u)));
    }
    const uint32_t atomic = load<uint32_t>(load<uint32_t>(task + 4u) + 4u);
#else
    EffectModelAnimUpdate(gptr<void>(load<uint32_t>(task + 4u)), dt);
    Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(task + 4u)));
    const uint32_t atomic = load<uint32_t>(load<uint32_t>(task + 4u) + 4u);
#endif
    if ((load<uint32_t>(atomic) & 2u) != 0u)
        return;
    if (Axl_GetBit0OfWord0(gptr<void>(atomic)) != 0u)
        return;
    Common_QueueTreeOfWord30_C00090(self);
}

// orig mugen-1 0x001d51f0, eigou-1 0x001dc9e0, eigou-2 0x001d5d88; cluster C03100
// descriptive name: the draw of a placed effect task: nothing while +0x68 is 0 or the word +0x104 is over 2; when the
// mode differs from the one kept at +0x114 the model matrix is rebuilt (mode 0: the identity, its diagonal at a
// thousandth, then the matrix at +0xc0 and the thousandth of the point at +0x140; else the matrix at +0xc0). Draws the
// atomics with the frame mask set around them. Returns 1.
int32_t Game_DrawPlacedEffect_C03100(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t object = self.addr;
    const uint32_t task = object + 0x60u;
    if (load<float>(task + 8u) == 0.0f)
        return 1;
    if (2 < load<int32_t>(object + 0x104u))
        return 1;
    const uint32_t kept = load<uint32_t>(object + 0x114u);
    const uint32_t mode = load<uint32_t>(load<uint32_t>(kData_Word_ModeObject_t219) + kModeOffset219);
    if (kept != mode)
    {
        store<uint32_t>(task + 0xb4u, mode);
        const uint32_t placement = object + 0xc0u;
        if (mode == 0u)
        {
            w219::identity(load<uint32_t>(task + 4u) + 0x10u);
            const uint32_t model = load<uint32_t>(task + 4u);
            const float scale = std::bit_cast<float>(0x3a83126eu);
            const float x = load<float>(model + 0x10u) * scale;
            const uint32_t matrix = model + 0x10u;
            const float y = load<float>(model + 0x24u) * scale;
            const float z = load<float>(model + 0x38u) * scale;
            store<float>(model + 0x10u, x);
            store<float>(model + 0x24u, y);
            store<float>(model + 0x38u, z);
            w219::transformRows(placement, matrix, matrix);
            const uint32_t point = load<uint32_t>(task + 0xe0u);
            const uint32_t moved = load<uint32_t>(task + 4u);
            const float px = load<float>(point);
            store<float>(moved + 0x44u, 0.0f);
            store<float>(moved + 0x40u, px * scale);
            const float pz = load<float>(point + 8u);
            store<float>(moved + 0x48u, pz * scale);
        }
        else
        {
            w219::copyQuads4(load<uint32_t>(task + 4u) + 0x10u, placement);
        }
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(task + 4u)), 0.0f);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(task + 4u)));
    }
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    (void)Gs_SetAlphaPreset(0u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    (void)Axl_SetRenderParam7_C04746(w219::sx(load<uint32_t>(kData_Word_DrawParam_t201)));
    Axl_SetFlag(4);
    (void)Gs_SetFrameMask(0u, 0u);
    {
        const uint32_t model = load<uint32_t>(task + 4u);
        (void)EffectModelClumpUpdateFrame(w219::sx(load<uint32_t>(model)), gptr<float>(model + 0x10u));
    }
    const uint32_t model = load<uint32_t>(task + 4u);
    int32_t atomics = load<int32_t>(load<uint32_t>(model) + 0x1cu);
    uint32_t node = load<uint32_t>(model + 8u);
    if (atomics > 0)
    {
        do
        {
            (void)AxlAtomicRender(w219::sx(load<uint32_t>(node)));
            --atomics;
            node = load<uint32_t>(node + 0x18u);
        } while (atomics != 0);
    }
    (void)Gs_SetFrameMask(0u, 0xff000000u);
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}

GA2_END_DISC_NS
