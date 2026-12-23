// t217: the draw of an effect model that follows a screen state (C06973, C07004).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t217.h"
#include "game/w_t217_vu.h"
#include "ga2/bits.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxm217(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x001969d0, mugen-2 0x00198470; cluster C06973 (no other disc)
// While +0x6c is 0 and the screen state (C06822) is 0 nothing happens. When the state differs from the one at +0xb4 (with
// +0x6c set, or +0xb0 not above 0) the model matrix (+0x64 -> +0x10) is rebuilt from the object's matrix at +0x70 without
// its translation (scaled by 0.001 in state 0), placed at (+0x6c -> +0x180) and the model updated. The clump's atomics are
// then drawn, those of pipeline 20000 with alpha preset 1. Returns 1. Frame 0x60: the matrix +0, s0..s2 +0x40, ra +0x58.
int32_t Game_DrawStateModel_C06973(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x50u, w114::kS2);
    w114::save(frame, 0x58u, w114::kRa);

    const uint32_t base = self.addr + 0x60u;
    bool follow = true;
    if (load<uint32_t>(base + 0xcu) == 0u)
    {
        if (Game_GetWord448(gptr<void>{load<uint32_t>(kData_Word_ScreenOwner_t217)}) == 0u)
            return 1;
        const float wait = load<float>(base + 0x50u);
        if (0.0f < wait)
            return 1;
        follow = load<uint32_t>(base + 0xcu) != 0u;
    }
    if (follow)
    {
        const uint32_t cached = base + 0x54u;
        const uint32_t state = Game_GetWord448(gptr<void>{load<uint32_t>(kData_Word_ScreenOwner_t217)});
        if (load<uint32_t>(cached) != state)
        {
            t217::storeIdentity(load<uint32_t>(base + 4u) + 0x10u);
            const uint32_t fresh = Game_GetWord448(gptr<void>{load<uint32_t>(kData_Word_ScreenOwner_t217)});
            store<uint32_t>(cached, fresh);
            const uint32_t source = base + 0x10u;
            const __m128i row0 = ::ga2::load128(source);
            const __m128i row1 = ::ga2::load128(source + 0x10u);
            const __m128i row2 = ::ga2::load128(source + 0x20u);
            const __m128i row3 = ::ga2::load128(source + 0x30u);
            ::ga2::store128(sp, row0);
            ::ga2::store128(sp + 0x10u, row1);
            ::ga2::store128(sp + 0x20u, row2);
            ::ga2::store128(sp + 0x30u, row3);
            store<float>(sp + 0x30u, 0.0f);
            store<float>(sp + 0x34u, 0.0f);
            store<float>(sp + 0x38u, 0.0f);
            store<float>(sp + 0x3cu, 1.0f);
            const uint32_t kind = load<uint32_t>(cached);
            if (kind == 0u)
            {
                const uint32_t model = load<uint32_t>(base + 4u);
                store<float>(model + 0x10u, ::ga2::floatFromBits(0x3a83126eu));
                store<float>(model + 0x24u, ::ga2::floatFromBits(0x3a83126eu));
                store<float>(model + 0x38u, ::ga2::floatFromBits(0x3a83126eu));
                t217::mulRows(sp, model + 0x10u);
                const uint32_t to = load<uint32_t>(base + 4u) + 0x40u;
                const uint32_t from = load<uint32_t>(base + 0xcu) + 0x180u;
                ::ga2::store128(to, ::ga2::load128(from));
                const uint32_t placed = load<uint32_t>(base + 4u);
                const float x = load<float>(placed + 0x40u);
                const float z = load<float>(placed + 0x48u);
                const float sx = x * ::ga2::floatFromBits(0x3a83126eu);
                store<uint32_t>(placed + 0x44u, 0u);
                const float sz = z * ::ga2::floatFromBits(0x3a83126eu);
                store<float>(placed + 0x40u, sx);
                store<float>(placed + 0x48u, sz);
            }
            else
            {
                t217::mulRows(sp, load<uint32_t>(base + 4u) + 0x10u);
                const uint32_t to = load<uint32_t>(base + 4u) + 0x40u;
                const uint32_t from = load<uint32_t>(base + 0xcu) + 0x180u;
                ::ga2::store128(to, ::ga2::load128(from));
            }
            EffectModelAnimUpdate(gptr<void>{load<uint32_t>(base + 4u)}, 0.0f);
            Common_UpdateObjectFrames(gptr<void>{load<uint32_t>(base + 4u)});
        }
    }

    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    (void)Axl_SetRenderParam7_C04746(sxm217(load<uint32_t>(kData_Word_ModelDrawParam_t217)));
    Axl_SetFlag(4);

    const uint32_t model = load<uint32_t>(base + 4u);
    (void)EffectModelClumpUpdateFrame(sxm217(load<uint32_t>(model)), gptr<float>{model + 0x10u});
    const uint32_t drawn = load<uint32_t>(base + 4u);
    const int32_t atomics = load<int32_t>(load<uint32_t>(drawn) + 0x1cu);
    uint32_t link = load<uint32_t>(drawn + 8u);
    if (atomics > 0)
    {
        uint32_t left = static_cast<uint32_t>(atomics);
        do
        {
            const uint32_t atomic = load<uint32_t>(link);
            const uint32_t pipeline = load<uint32_t>(load<uint32_t>(atomic + 0x10u) + 4u);
            (void)Gs_SetAlphaPreset(0u, pipeline == 20000u ? 1u : 0u);
            (void)AxlAtomicRender(sxm217(load<uint32_t>(link)));
            --left;
            link = load<uint32_t>(link + 0x18u);
        } while (left != 0u);
    }
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}

// orig zettai 0x00199c68, mugen-2 0x0019b708; cluster C07004 (no other disc)
// While the screen state (C06822) is not 0: updates the model's clump, takes the matrices +0x20 and +0x60 of the object the
// state selects in the unit table, and writes to every visible part (bit 0 of +0xc -> word 0 clear) the matrix at +0x70:
// the unit's turn transposed, translated by the part's +0xa0, times a scale by the floats +0x30 of the part's +0xc object.
// Then the atomics are drawn. Returns 1. Frame 0xe0: the matrices +0, +0x40, +0x80; s0 +0xc0, s1 +0xc8, s2 +0xd0, ra +0xd8.
int32_t Game_DrawPartModel_C07004(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xe0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0xc0u, w114::kS0);
    w114::save(frame, 0xd0u, w114::kS2);
    w114::save(frame, 0xc8u, w114::kS1);
    w114::save(frame, 0xd8u, w114::kRa);
    const uint32_t base = self.addr + 0x60u;
    if (Game_GetWord448(gptr<void>{load<uint32_t>(kData_Word_ScreenOwner_t217)}) == 0u)
        return 1;

    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    (void)Gs_SetAlphaPreset(0u, 1u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    (void)Axl_SetRenderParam7_C04746(sxm217(load<uint32_t>(kData_Word_ModelDrawParam_t217)));
    Axl_SetFlag(4);

    {
        const uint32_t model = load<uint32_t>(base + 4u);
        (void)EffectModelClumpUpdateFrame(sxm217(load<uint32_t>(model)), gptr<float>{model + 0x10u});
    }
    const uint32_t table = load<uint32_t>(kData_Word_UnitTable_t217);
    const uint32_t owner = load<uint32_t>(kData_Word_ScreenOwner_t217);
    const uint32_t units = load<uint32_t>(table + 0xcu);
    const uint32_t state = Game_GetWord448(gptr<void>{owner});
    const uint32_t unit = load<uint32_t>(units + (state << 2u));

    const auto copyMatrix = [](uint32_t to, uint32_t from) {
        const __m128i row0 = ::ga2::load128(from);
        const __m128i row1 = ::ga2::load128(from + 0x10u);
        const __m128i row2 = ::ga2::load128(from + 0x20u);
        const __m128i row3 = ::ga2::load128(from + 0x30u);
        ::ga2::store128(to, row0);
        ::ga2::store128(to + 0x10u, row1);
        ::ga2::store128(to + 0x20u, row2);
        ::ga2::store128(to + 0x30u, row3);
    };
    copyMatrix(sp, unit + 0x60u);
    const uint32_t turn = sp + 0x40u;
    copyMatrix(turn, unit + 0x20u);
    for (int32_t i = 2; i >= 0; --i)
        store<uint32_t>(turn + 0x30u + 4u * static_cast<uint32_t>(i), 0u);

    // the rotation is transposed; the translation becomes 0 - turn * 0
    {
        namespace vu = ::ga2::vu0;
        using vu::Vec;
        using vu::XYZ;
        const __m128i t0 = ::ga2::load128(turn);
        const __m128i t1 = ::ga2::load128(turn + 0x10u);
        const __m128i t2 = ::ga2::load128(turn + 0x20u);
        Vec vf4 = vu::lqc2(turn + 0x30u);
        const Vec vf5 = vf4;
        vf4 = vu::sub<XYZ>(vf4, vf4, vf4);
        const Vec vf9 = vf4;
        const __m128i t3 = vu::qmfc2(vf4);
        const __m128i t4 = _mm_unpacklo_epi32(t0, t1);
        const __m128i t5 = _mm_unpackhi_epi32(t0, t1);
        const __m128i t6 = _mm_unpacklo_epi32(t2, t3);
        const __m128i t7 = _mm_unpackhi_epi32(t2, t3);
        const __m128i row0 = _mm_unpacklo_epi64(t4, t6);
        const __m128i row1 = _mm_unpackhi_epi64(t4, t6);
        const __m128i row2 = _mm_unpacklo_epi64(t5, t7);
        const Vec vf6 = vu::qmtc2(row0);
        const Vec vf7 = vu::qmtc2(row1);
        const Vec vf8 = vu::qmtc2(row2);
        Vec acc = vu::acc();
        acc = vu::mula<XYZ>(acc, vf6, vu::bc<vu::x>(vf5));
        acc = vu::madda<XYZ>(acc, vf7, vu::bc<vu::y>(vf5));
        vf4 = vu::madd<XYZ>(vf4, acc, vf8, vu::bc<vu::z>(vf5));
        vf4 = vu::sub<XYZ>(vf4, vf9, vf4);
        ::ga2::store128(turn, row0);
        ::ga2::store128(turn + 0x10u, row1);
        ::ga2::store128(turn + 0x20u, row2);
        vu::sqc2(turn + 0x30u, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::set(8, vf8);
        vu::set(9, vf9);
        vu::setAcc(acc);
    }

    uint32_t model = load<uint32_t>(base + 4u);
    uint32_t part = load<uint32_t>(model + 8u);
    if (load<uint16_t>(load<uint32_t>(model + 4u) + 8u) != 0u)
    {
        int32_t i = 0;
        do
        {
            const uint32_t info = load<uint32_t>(part + 0xcu);
            if ((load<uint32_t>(info) & 1u) != 0u)
                part = load<uint32_t>(part + 0x18u);
            else
            {
                copyMatrix(sp, turn);
                const uint32_t scale = sp + 0x80u;
                t217::storeIdentity(scale);
                const uint32_t source = load<uint32_t>(part + 4u);
                const uint32_t values = load<uint32_t>(part + 0xcu);
                for (uint32_t axis = 0; axis < 3u; ++axis)
                {
                    const float diagonal = load<float>(scale + 0x14u * axis);
                    const float factor = load<float>(values + 0x30u + 4u * axis);
                    store<float>(scale + 0x14u * axis, diagonal * factor);
                    const float offset = load<float>(source + 0xa0u + 4u * axis);
                    store<float>(sp + 0x30u + 4u * axis, offset);
                }
                // each row of the scale matrix through the matrix at sp, written over sp
                {
                    namespace vu = ::ga2::vu0;
                    using vu::Vec;
                    using vu::XYZW;
                    const Vec vf4 = vu::lqc2(sp);
                    const Vec vf5 = vu::lqc2(sp + 0x10u);
                    const Vec vf6 = vu::lqc2(sp + 0x20u);
                    const Vec vf7 = vu::lqc2(sp + 0x30u);
                    vu::set(4, vf4);
                    vu::set(5, vf5);
                    vu::set(6, vf6);
                    vu::set(7, vf7);
                    for (uint32_t row = 0; row < 4u; ++row)
                    {
                        const Vec vf8 = vu::lqc2(scale + 0x10u * row);
                        Vec acc = vu::acc();
                        acc = vu::mula<XYZW>(acc, vf4, vu::bc<vu::x>(vf8));
                        acc = vu::madda<XYZW>(acc, vf5, vu::bc<vu::y>(vf8));
                        acc = vu::madda<XYZW>(acc, vf6, vu::bc<vu::z>(vf8));
                        const Vec vf9 = vu::madd<XYZW>(vu::reg(9), acc, vf7, vu::bc<vu::w>(vf8));
                        vu::sqc2(sp + 0x10u * row, vf9);
                        vu::set(8, vf8);
                        vu::set(9, vf9);
                        vu::setAcc(acc);
                    }
                }
                copyMatrix(load<uint32_t>(part + 4u) + 0x70u, sp);
                part = load<uint32_t>(part + 0x18u);
                model = load<uint32_t>(base + 4u);
            }
            ++i;
            if (!(i < static_cast<int32_t>(load<uint16_t>(load<uint32_t>(model + 4u) + 8u))))
                break;
        } while (true);
    }

    const int32_t atomics = load<int32_t>(load<uint32_t>(model) + 0x1cu);
    uint32_t link = load<uint32_t>(model + 8u);
    if (atomics > 0)
    {
        uint32_t left = static_cast<uint32_t>(atomics);
        do
        {
            (void)AxlAtomicRender(sxm217(load<uint32_t>(link)));
            --left;
            link = load<uint32_t>(link + 0x18u);
        } while (left != 0u);
    }
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
GA2_END_DISC_NS
#endif
