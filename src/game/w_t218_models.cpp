// t218: the drawing of seven game objects that each own one model set (a clump, its atomic list and its matrix): the
// matrix is rebuilt when the view changed, then the set is rendered with its own GS state. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sx218m(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // 0x3a83126e: the factor the model is shrunk by in view 0
    float small218() { return ::ga2::floatFromBits(0x3a83126eu); }

    // lq t0..t3 from `from`, then sq t0..t3 to `to`
    void copyQuads218(uint32_t to, uint32_t from)
    {
        __m128i quad[4];
        for (uint32_t i = 0; i < 4u; ++i)
            quad[i] = ::ga2::load128(from + 0x10u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::store128(to + 0x10u * i, quad[i]);
    }

    // Z test and alpha preset, plug-in 1, Z states, render parameter, flag 4. `zTest` is the context's test mode word.
    void beginDraw218(uint32_t zTest)
    {
        (void)Gs_SetZStateContext(0u, zTest, 2u, 0u);
        (void)Gs_SetAlphaPreset(0u, 1u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        (void)Axl_SetRenderParam7_C04746(sx218m(at<uint32_t>(kData_Ptr_RenderParam_t189)));
        Axl_SetFlag(4);
    }

    // EffectModelClumpUpdateFrame of the set's clump with the matrix at set+0x10
    void updateClump218(uint32_t setWord)
    {
        const uint32_t set = at<uint32_t>(setWord);
        (void)EffectModelClumpUpdateFrame(sx218m(at<uint32_t>(set)), gptr<float>(set + 0x10u));
    }

    // Renders the clump's atomics, following the list from set+8.
    void renderAtomics218(uint32_t set)
    {
        const int32_t count = at<int32_t>(at<uint32_t>(set) + 0x1cu);
        uint32_t entry = at<uint32_t>(set + 8u);
        if (count > 0)
        {
            int32_t left = count;
            do
            {
                const uint32_t atomic = at<uint32_t>(entry);
                --left;
                (void)AxlAtomicRender(sx218m(atomic));
                entry = at<uint32_t>(entry + 0x18u);
            } while (left != 0);
        }
    }

    void endDraw218()
    {
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }

    // The diagonal of the matrix at set+0x10 times the small factor.
    void shrinkDiagonal218(uint32_t set)
    {
        const float x = load<float>(set + 0x10u);
        const float y = load<float>(set + 0x24u);
        const float z = load<float>(set + 0x38u);
        const float factor = small218();
        store<float>(set + 0x10u, x * factor);
        store<float>(set + 0x24u, y * factor);
        store<float>(set + 0x38u, z * factor);
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // EffectModelAnimUpdate with no time step, then the frames of the set.
    void animate218(uint32_t setWord)
    {
        EffectModelAnimUpdate(gptr<void>(at<uint32_t>(setWord)), 0.0f);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(setWord)));
    }
#endif
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001b74b8, mugen-2 0x001b8f58; cluster C07098
// Descriptive name. self+0x60 (s1): +4 the model set, +0xc an owner whose +0x180 is the position, +0x18 an enable word,
// +0x1c the view number the matrix was made for. View 0 shrinks the model and multiplies it by the view object's +0x60
// matrix; other views take that matrix itself. Returns 1.
int32_t Game_DrawViewModel_C07098(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t s1 = self.addr + 0x60u;
    if (at<uint32_t>(s1 + 0x18u) == 0u)
        return 1;
    if (at<uint32_t>(self.addr + 0x7cu) != Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_t189))))
    {
        t35vu::makeIdentity(at<uint32_t>(s1 + 4u) + 0x10u);
        at<uint32_t>(s1 + 0x1cu) = Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_t189)));
        const uint32_t cameras = at<uint32_t>(kData_Ptr_Cameras_t189);
        const uint32_t holder = at<uint32_t>(kData_GamePtr_t189);
        const uint32_t table = at<uint32_t>(cameras + 0xcu);
        const uint32_t index = Game_GetWord448(gptr<void>(holder));
        const uint32_t made = at<uint32_t>(s1 + 0x1cu);
        const uint32_t object = at<uint32_t>(table + (index << 2));
        if (made == 0u)
        {
            const uint32_t set = at<uint32_t>(s1 + 4u);
            const float x = load<float>(set + 0x10u), y = load<float>(set + 0x24u), z = load<float>(set + 0x38u);
            const uint32_t position = at<uint32_t>(s1 + 0xcu) + 0x180u;
            const float factor = small218();
            store<float>(set + 0x10u, x * factor);
            store<float>(set + 0x24u, y * factor);
            store<float>(set + 0x38u, z * factor);
            const float px = load<float>(position);
            store<uint32_t>(set + 0x44u, 0u);
            store<float>(set + 0x40u, px * factor);
            store<float>(set + 0x48u, load<float>(position + 8u) * factor);
            t35vu::multiplyRows(object + 0x60u, set + 0x10u, set + 0x10u, 4u);
        }
        else
        {
            copyQuads218(at<uint32_t>(s1 + 4u) + 0x10u, object + 0x60u);
            const uint32_t position = at<uint32_t>(s1 + 0xcu) + 0x180u;
            const uint32_t set = at<uint32_t>(s1 + 4u);
            store<float>(set + 0x40u, load<float>(position));
            store<float>(set + 0x44u, load<float>(position + 4u));
            store<float>(set + 0x48u, load<float>(position + 8u));
        }
        animate218(s1 + 4u);
    }
    beginDraw218(1u);
    updateClump218(s1 + 4u);
    renderAtomics218(at<uint32_t>(s1 + 4u));
    endDraw218();
    return 1;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001b8810, mugen-2 0x001ba2b0; cluster C07104
// Descriptive name. self+0x60 (s1): +4 the model set, +8 a float (0 draws nothing), +0x10 the position, +0x50 the view
// matrix, +0xd0 the view number the matrix was made for. Nothing is drawn either while self+0x110 is 2 or more (signed)
// and the view number is still 0. Returns 1. f20 is saved.
int32_t Game_DrawOwnViewModel_C07104(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    store<float>(frame.addr() + 0x28u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t s1 = self.addr + 0x60u;
    if (load<float>(s1 + 8u) == 0.0f)
        return 1;
    if (!(at<int32_t>(self.addr + 0x110u) < 2) && at<uint32_t>(s1 + 0xd0u) == 0u)
        return 1;
    if (at<uint32_t>(self.addr + 0x130u) != Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_t189))))
    {
        const uint32_t word = Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_t189)));
        const uint32_t model = at<uint32_t>(s1 + 4u) + 0x10u;
        at<uint32_t>(s1 + 0xd0u) = word;
        t35vu::makeIdentity(model);
        const uint32_t view = self.addr + 0xb0u;
        if (at<uint32_t>(s1 + 0xd0u) == 0u)
        {
            const uint32_t set = at<uint32_t>(s1 + 4u);
            shrinkDiagonal218(set);
            t35vu::multiplyRows(view, set + 0x10u, set + 0x10u, 4u);
            const float px = load<float>(s1 + 0x10u);
            const uint32_t target = at<uint32_t>(s1 + 4u);
            const float x = px * small218();
            store<uint32_t>(target + 0x44u, 0u);
            store<float>(target + 0x40u, x);
            store<float>(target + 0x48u, load<float>(s1 + 0x18u) * small218());
        }
        else
        {
            const uint32_t set = at<uint32_t>(s1 + 4u);
            t35vu::multiplyRows(view, set + 0x10u, set + 0x10u, 4u);
            const float px = load<float>(s1 + 0x10u);
            const uint32_t target = at<uint32_t>(s1 + 4u);
            store<float>(target + 0x40u, px);
            store<float>(target + 0x44u, load<float>(s1 + 0x14u));
            store<float>(target + 0x48u, load<float>(s1 + 0x18u));
        }
        animate218(s1 + 4u);
    }
    beginDraw218(1u);
    updateClump218(s1 + 4u);
    renderAtomics218(at<uint32_t>(s1 + 4u));
    endDraw218();
    return 1;
}

// orig zettai 0x001b3308, mugen-2 0x001b4da8; cluster C07074
// Descriptive name. As C07104 with the float at self+0x148 (drawn only when it is not above 0), the view matrix at
// self+0x80, the view number at self+0x158, and the model rows multiplied by the view matrix. Returns 1.
int32_t Game_DrawOwnViewModel_C07074(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    store<float>(frame.addr() + 0x28u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t s1 = self.addr + 0x60u;
    if (0.0f < load<float>(s1 + 0xe8u))
        return 1;
    if (at<uint32_t>(self.addr + 0x158u) != Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_t189))))
    {
        t35vu::makeIdentity(at<uint32_t>(s1 + 4u) + 0x10u);
        const uint32_t word = Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_t189)));
        at<uint32_t>(s1 + 0xf8u) = word;
        const uint32_t view = self.addr + 0x80u;
        if (word == 0u)
        {
            const uint32_t set = at<uint32_t>(s1 + 4u);
            shrinkDiagonal218(set);
            t35vu::multiplyRows(set + 0x10u, view, set + 0x10u, 4u);
            const float px = load<float>(s1 + 0x10u);
            const uint32_t target = at<uint32_t>(s1 + 4u);
            const float x = px * small218();
            store<uint32_t>(target + 0x44u, 0u);
            store<float>(target + 0x40u, x);
            store<float>(target + 0x48u, load<float>(s1 + 0x18u) * small218());
        }
        else
        {
            const uint32_t set = at<uint32_t>(s1 + 4u);
            t35vu::multiplyRows(set + 0x10u, view, set + 0x10u, 4u);
            const float px = load<float>(s1 + 0x10u);
            const uint32_t target = at<uint32_t>(s1 + 4u);
            store<float>(target + 0x40u, px);
            store<float>(target + 0x44u, load<float>(s1 + 0x14u));
            store<float>(target + 0x48u, load<float>(s1 + 0x18u));
        }
        animate218(s1 + 4u);
    }
    beginDraw218(1u);
    updateClump218(s1 + 4u);
    renderAtomics218(at<uint32_t>(s1 + 4u));
    endDraw218();
    return 1;
}
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
namespace
{
    // holder +kView218: the view number
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kView218 = 0x4f0u, kOwnerMatrix218 = 0x870u, kFocus218 = 0x5fcu, kType218 = 0x41u;
#else
    constexpr uint32_t kView218 = 0x450u, kOwnerMatrix218 = 0x780u, kFocus218 = 0x554u, kType218 = 0x37u;
#endif

    uint32_t view218() { return at<uint32_t>(at<uint32_t>(kData_GamePtr_t189) + kView218); }

    uint32_t camera218(uint32_t index)
    {
        const uint32_t cameras = at<uint32_t>(kData_Ptr_Cameras_t189);
        return at<uint32_t>(at<uint32_t>(cameras + 0xcu) + (index << 2));
    }

    void animateB218(uint32_t setWord)
    {
        EffectModelAnimUpdate(gptr<void>(at<uint32_t>(setWord)), 0.0f);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(setWord)));
    }
}

// orig mugen-1 0x001d6ba0, eigou-1 0x001de420, eigou-2 0x001d7738; cluster C03118
// Descriptive name. self+0x60 (s0): +4 the model set, +0x20 the position, +0x4c a state, +0x58 the view number the matrix
// was made for. In view 0 nothing happens below state 3 (signed). State 1 keeps Z testing for the draw state, only state 3
// renders. Returns 1.
int32_t Game_DrawStateModel_C03118(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t s0 = self.addr + 0x60u;
    if (view218() == 0u && at<int32_t>(s0 + 0x4cu) < 3)
        return 1;
    if (at<uint32_t>(s0 + 0x58u) != view218())
    {
        t35vu::makeIdentity(at<uint32_t>(s0 + 4u) + 0x10u);
        const uint32_t word = view218();
        at<uint32_t>(s0 + 0x58u) = word;
        const uint32_t object = camera218(view218());
        const uint32_t set = at<uint32_t>(s0 + 4u);
        if (word == 0u)
        {
            const float x = load<float>(set + 0x10u), y = load<float>(set + 0x24u), z = load<float>(set + 0x38u);
            const float factor = small218();
            store<float>(set + 0x10u, x * factor);
            store<float>(set + 0x24u, y * factor);
            store<float>(set + 0x38u, z * factor);
            const float px = load<float>(s0 + 0x20u);
            store<uint32_t>(set + 0x44u, 0u);
            store<float>(set + 0x40u, px * factor);
            store<float>(set + 0x48u, load<float>(s0 + 0x28u) * factor);
            t35vu::multiplyRows(object + 0x60u, set + 0x10u, set + 0x10u, 4u);
        }
        else
        {
            copyQuads218(set + 0x10u, object + 0x60u);
            const float px = load<float>(s0 + 0x20u);
            const uint32_t target = at<uint32_t>(s0 + 4u);
            store<float>(target + 0x40u, px);
            store<float>(target + 0x44u, load<float>(s0 + 0x24u));
            store<float>(target + 0x48u, load<float>(s0 + 0x28u));
        }
        animateB218(s0 + 4u);
    }
    beginDraw218(at<uint32_t>(s0 + 0x4cu) == 1u ? 1u : 0u);
    if (at<uint32_t>(s0 + 0x4cu) == 3u)
    {
        updateClump218(s0 + 4u);
        renderAtomics218(at<uint32_t>(s0 + 4u));
    }
    endDraw218();
    return 1;
}

// orig mugen-1 0x001da3b8, eigou-1 0x001e1cf8, eigou-2 0x001daf50; cluster C03139
// Descriptive name. self+0x60 (s0): +4 the model set, +0x10 the position, +0x94 a float (drawn only when it is not above
// 0), +0xa8 the view number the matrix was made for; self+0x80 the view matrix the model rows are multiplied by.
// Returns 1.
int32_t Game_DrawOwnViewModel_C03139(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t s0 = self.addr + 0x60u;
    if (0.0f < load<float>(s0 + 0x94u))
        return 1;
    if (at<uint32_t>(self.addr + 0x108u) != view218())
    {
        t35vu::makeIdentity(at<uint32_t>(s0 + 4u) + 0x10u);
        const uint32_t word = view218();
        at<uint32_t>(s0 + 0xa8u) = word;
        const uint32_t view = self.addr + 0x80u;
        if (word == 0u)
        {
            const uint32_t set = at<uint32_t>(s0 + 4u);
            shrinkDiagonal218(set);
            t35vu::multiplyRows(set + 0x10u, view, set + 0x10u, 4u);
            const float px = load<float>(s0 + 0x10u);
            const uint32_t target = at<uint32_t>(s0 + 4u);
            const float x = px * small218();
            store<uint32_t>(target + 0x44u, 0u);
            store<float>(target + 0x40u, x);
            store<float>(target + 0x48u, load<float>(s0 + 0x18u) * small218());
        }
        else
        {
            const uint32_t set = at<uint32_t>(s0 + 4u);
            t35vu::multiplyRows(set + 0x10u, view, set + 0x10u, 4u);
            const float px = load<float>(s0 + 0x10u);
            const uint32_t target = at<uint32_t>(s0 + 4u);
            store<float>(target + 0x40u, px);
            store<float>(target + 0x44u, load<float>(s0 + 0x14u));
            store<float>(target + 0x48u, load<float>(s0 + 0x18u));
        }
        animateB218(s0 + 4u);
    }
    beginDraw218(1u);
    updateClump218(s0 + 4u);
    renderAtomics218(at<uint32_t>(s0 + 4u));
    endDraw218();
    return 1;
}

// orig mugen-1 0x001a8da8, eigou-1 0x001ae348, eigou-2 0x001a9930; cluster C02457
// Descriptive name. self+0x60 (s0): +4 the model set, +0x10 an offset vector, +0x20 an owner (+0x190 its position, may be
// null), +0x24 the owner's number, +0x28 a word that lets view 0 draw, +0x2c the scale. The scale is taken times
// 0x3e999999 in view 2 and times 0x3a83126e in view 0; the matrix is multiplied by the view object's +0x60 matrix and
// takes the owner's position plus the offset (only the offset without an owner). In view 2 the owner in the holder's
// focus word draws without the Z test. Returns 1.
int32_t Game_DrawAttachedModel_C02457(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t s0 = self.addr + 0x60u;
    if (view218() == 0u && at<uint32_t>(s0 + 0x28u) == 0u)
        return 1;
    const uint32_t matrix = at<uint32_t>(s0 + 4u) + 0x10u;
    float scale = load<float>(s0 + 0x2cu);
    t35vu::makeIdentity(matrix);
    const uint32_t shown = view218();
    if (shown == 2u)
        scale = scale * ::ga2::floatFromBits(0x3e999999u);
    else if (shown == 0u)
        scale = scale * small218();
    const uint32_t set = at<uint32_t>(s0 + 4u);
    for (uint32_t k = 0; k < 3u; ++k)
    {
        const uint32_t diagonal = set + 0x10u + 0x14u * k;
        store<float>(diagonal, load<float>(diagonal) * scale);
    }
    {
        const uint32_t index = view218();
        const uint32_t object = camera218(index);
        t35vu::multiplyRows(set + 0x10u, object + 0x60u, set + 0x10u, 4u);
    }
    const uint32_t owner = at<uint32_t>(s0 + 0x20u);
    if (owner != 0u)
    {
        const uint32_t target = at<uint32_t>(s0 + 4u) + 0x40u;
        vu::Vec vf4 = vu::lqc2(owner + 0x190u);
        const vu::Vec vf5 = vu::lqc2(s0 + 0x10u);
        vf4 = vu::add<vu::XYZ>(vf4, vf4, vf5);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(target, vf4);
    }
    else
    {
        const uint32_t target = at<uint32_t>(s0 + 4u) + 0x40u;
        ::ga2::store128(target, ::ga2::load128(s0 + 0x10u));
    }
    if (view218() == 0u)
    {
        const uint32_t target = at<uint32_t>(s0 + 4u);
        const float x = load<float>(target + 0x40u);
        const float z = load<float>(target + 0x48u);
        const float factor = small218();
        store<uint32_t>(target + 0x44u, 0u);
        store<float>(target + 0x40u, x * factor);
        store<float>(target + 0x48u, z * factor);
    }
    uint32_t zTest = 1u;
    if (view218() == 2u &&
        at<uint32_t>(s0 + 0x24u) == at<uint32_t>(at<uint32_t>(kData_GamePtr_t189) + kFocus218))
        zTest = 0u;
    beginDraw218(zTest);
    updateClump218(s0 + 4u);
    renderAtomics218(at<uint32_t>(s0 + 4u));
    endDraw218();
    return 1;
}
#endif

// orig zettai 0x0019b940, mugen-1 0x001a9720, mugen-2 0x0019d3e0, eigou-1 0x001aecc0, eigou-2 0x001aa2a8; cluster C02466
// Descriptive name. self+0x60: +4 the model set, +8 the owner, +0x10 the view number the matrix was made for. Nothing is
// drawn in view 2. View 0 sets the diagonal to 0x3a83126e and takes the owner's position shrunk; other views multiply the
// matrix by the owner's matrix and take its position. After the clump update every node of the list gets one of two
// colours by the owner's type. Returns 1.
int32_t Game_DrawTintedModel_C02466(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t ownerPosition = 0x180u, ownerMatrix = 0x710u, typeWanted = 0x37u;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t s2 = self.addr + 0x60u;
    if (Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_t189))) == 2u)
        return 1;
    const bool changed =
        Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_t189))) != at<uint32_t>(self.addr + 0x70u);
#else
    constexpr uint32_t ownerPosition = 0x190u, ownerMatrix = kOwnerMatrix218, typeWanted = kType218;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t s2 = self.addr + 0x60u;
    const uint32_t shown = view218();
    if (shown == 2u)
        return 1;
    const bool changed = at<uint32_t>(self.addr + 0x70u) != shown;
#endif
    if (changed)
    {
        t35vu::makeIdentity(at<uint32_t>(s2 + 4u) + 0x10u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t word = Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_t189)));
#else
        const uint32_t word = view218();
#endif
        at<uint32_t>(s2 + 0x10u) = word;
        if (word == 0u)
        {
            const uint32_t set = at<uint32_t>(s2 + 4u);
            const float factor = small218();
            const uint32_t owner = at<uint32_t>(s2 + 8u);
            store<float>(set + 0x10u, factor);
            store<float>(set + 0x24u, factor);
            const uint32_t position = owner + ownerPosition;
            store<float>(set + 0x38u, factor);
            const float px = load<float>(position);
            store<uint32_t>(set + 0x44u, 0u);
            store<float>(set + 0x40u, px * factor);
            store<float>(set + 0x48u, load<float>(position + 8u) * factor);
        }
        else
        {
            const uint32_t matrix = at<uint32_t>(s2 + 4u) + 0x10u;
            t35vu::multiplyRows(at<uint32_t>(s2 + 8u) + ownerMatrix, matrix, matrix, 4u);
            const uint32_t position = at<uint32_t>(s2 + 8u) + ownerPosition;
            const uint32_t set = at<uint32_t>(s2 + 4u);
            store<float>(set + 0x40u, load<float>(position));
            store<float>(set + 0x44u, load<float>(position + 4u));
            store<float>(set + 0x48u, load<float>(position + 8u));
        }
    }
    beginDraw218(1u);
    updateClump218(s2 + 4u);

    const uint32_t set = at<uint32_t>(s2 + 4u);
    uint32_t left = at<uint16_t>(at<uint32_t>(set + 4u) + 0xau);
    uint32_t node = at<uint32_t>(set + 8u);
    if (left != 0u)
    {
        const uint32_t type = at<uint32_t>(at<uint32_t>(s2 + 8u) + 0x168u);
        do
        {
            const uint32_t colour = at<uint32_t>(node + 0x10u);
            if (type == typeWanted)
            {
                store<uint32_t>(colour + 8u, 0x3ed80000u);
                store<uint32_t>(colour + 0u, 0x3ed20000u);
                store<uint32_t>(colour + 4u, 0x3f7e0000u);
            }
            else
            {
                store<uint32_t>(colour + 8u, 0x3f4a0000u);
                store<uint32_t>(colour + 0u, 0x3ed80000u);
                store<uint32_t>(colour + 4u, 0x3f400000u);
            }
            --left;
            node = at<uint32_t>(node + 0x18u);
        } while (left != 0u);
    }
    renderAtomics218(set);
    endDraw218();
    return 1;
}

GA2_END_DISC_NS
