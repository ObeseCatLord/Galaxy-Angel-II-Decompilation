// t214: blocks the effect drawing functions of this slice share (each block as the listings issue it).
#pragma once
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t214.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace w214
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    namespace vu = ::ga2::vu0;

    inline uint64_t sx(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    inline float fb(uint32_t bits) { return std::bit_cast<float>(bits); }
    inline uint32_t word(uint32_t address) { return load<uint32_t>(address); }
    inline float flt(uint32_t address) { return load<float>(address); }
    inline void put(uint32_t address, float value) { store<float>(address, value); }
    inline void putWord(uint32_t address, uint32_t value) { store<uint32_t>(address, value); }

    // the prologue's sd / swc1 into the frame
    inline void save(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned reg) { w114::save(frame, offset, reg); }
    inline void saveF(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<float>(frame.addr() + offset, ::ga2::g_env.ctx->f[number]);
    }

    // Gs_SetZStateContext(0, 1, 2, write), the plug-in and the three Z words 6, 5 and 4
    inline void stateBlock(uint32_t write, uint32_t z6, uint32_t z5, uint32_t z4)
    {
        (void)Gs_SetZStateContext(0u, 1u, 2u, write);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, z6);
        (void)Gs_SetZState(5u, z5);
        (void)Gs_SetZState(4u, z4);
    }
    // Clears the raster flags 3, 5, 6, 7 and 8 between setting 1 and setting 2 and 4
    inline void flags()
    {
        Axl_SetFlag(1);
        Axl_ClearFlag(3);
        Axl_ClearFlag(5);
        Axl_ClearFlag(6);
        Axl_ClearFlag(7);
        Axl_ClearFlag(8);
        Axl_SetFlag(2);
        Axl_SetFlag(4);
    }
    // ldl/ldr + sdl/sdr of 0x20 bytes: three doublewords loaded and stored, then the fourth
    inline void copy32(uint32_t to, uint32_t from)
    {
        const uint64_t a = load<uint64_t>(from), b = load<uint64_t>(from + 8u), c = load<uint64_t>(from + 16u);
        store<uint64_t>(to, a);
        store<uint64_t>(to + 8u, b);
        store<uint64_t>(to + 16u, c);
        const uint64_t d = load<uint64_t>(from + 24u);
        store<uint64_t>(to + 24u, d);
    }
    // div.s
    inline float divS(float a, float b) { return ::ga2::fdivS(a, b); }
    // lq t0..t3 from `from`, then sq t0..t3 to `to`
    inline void copyQuads(uint32_t to, uint32_t from)
    {
        __m128i quad[4];
        for (uint32_t i = 0; i < 4u; ++i)
            quad[i] = ::ga2::load128(from + 0x10u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::store128(to + 0x10u * i, quad[i]);
    }
    // The view object's matrix at +0x60 to `world`, the one at +0x20 to `view`, whose translation row is cleared and which
    // is then inverted in place as a rigid matrix (lq / pextlw / pextuw / pcpyld / pcpyud / vmulax ...).
    inline void loadView(uint32_t object, uint32_t world, uint32_t view)
    {
        copyQuads(world, object + 0x60u);
        copyQuads(view, object + 0x20u);
        for (int32_t i = 2; i >= 0; --i)
            store<uint32_t>(view + 0x30u + 4u * static_cast<uint32_t>(i), 0u);
        const __m128i row0 = ::ga2::load128(view);
        const __m128i row1 = ::ga2::load128(view + 0x10u);
        const __m128i row2 = ::ga2::load128(view + 0x20u);
        vu::Vec moved = vu::lqc2(view + 0x30u);
        const vu::Vec translation = vu::move<vu::XYZW>(vu::reg(5), moved);
        vu::set(5, translation);
        moved = vu::sub<vu::XYZ>(moved, moved, moved);
        const vu::Vec kept = vu::move<vu::XYZW>(vu::reg(9), moved);
        vu::set(9, kept);
        const __m128i row3 = vu::qmfc2(moved);
        const __m128i low01 = _mm_unpacklo_epi32(row0, row1);
        const __m128i high01 = _mm_unpackhi_epi32(row0, row1);
        const __m128i low23 = _mm_unpacklo_epi32(row2, row3);
        const __m128i high23 = _mm_unpackhi_epi32(row2, row3);
        const __m128i column0 = _mm_unpacklo_epi64(low01, low23);
        const __m128i column1 = _mm_unpackhi_epi64(low01, low23);
        const __m128i column2 = _mm_unpacklo_epi64(high01, high23);
        const vu::Vec a = vu::qmtc2(column0), b = vu::qmtc2(column1), c = vu::qmtc2(column2);
        vu::set(6, a);
        vu::set(7, b);
        vu::set(8, c);
        vu::Vec acc = vu::mula<vu::XYZ>(vu::acc(), a, vu::bc<vu::x>(translation));
        acc = vu::madda<vu::XYZ>(acc, b, vu::bc<vu::y>(translation));
        vu::setAcc(acc);
        moved = vu::madd<vu::XYZ>(moved, acc, c, vu::bc<vu::z>(translation));
        moved = vu::sub<vu::XYZ>(moved, kept, moved);
        vu::set(4, moved);
        ::ga2::store128(view, column0);
        ::ga2::store128(view + 0x10u, column1);
        ::ga2::store128(view + 0x20u, column2);
        vu::sqc2(view + 0x30u, moved);
    }

    // Every node of the set's frame list (word +8 of the set; count at header+8) whose object lacks flag bit 0: `work`
    // becomes the unit matrix, its diagonal is scaled by `diagonal(matrix word, object factor address)`, the frame's
    // position goes into the world translation, world = work x world (rows), and the result is copied to the frame's
    // +0x70. The set pointer is read again after every placed node. Returns the set last read.
    template <class Diagonal>
    inline uint32_t placeFrames(uint32_t setWord, uint32_t world, uint32_t view, uint32_t work, Diagonal diagonal)
    {
        uint32_t set = word(setWord);
        uint32_t node = word(set + 8u);
        if (load<uint16_t>(word(set + 4u) + 8u) == 0u)
            return set;
        int32_t done = 0;
        for (;;)
        {
            if ((word(word(node + 0xcu)) & 1u) != 0u)
                node = word(node + 0x18u);
            else
            {
                copyQuads(world, view);
                t35vu::makeIdentity(work);
                const uint32_t frame = word(node + 4u);
                const uint32_t object = word(node + 0xcu);
                for (uint32_t k = 0; k < 3u; ++k)
                {
                    diagonal(work + 0x14u * k, object + 0x30u + 4u * k);
                    put(world + 0x30u + 4u * k, flt(frame + 0xa0u + 4u * k));
                }
                t35vu::multiplyRows(work, world, world, 4u);
                copyQuads(word(node + 4u) + 0x70u, world);
                node = word(node + 0x18u);
                set = word(setWord);
            }
            const uint32_t header = word(set + 4u);
            ++done;
            if (!(done < static_cast<int32_t>(load<uint16_t>(header + 8u))))
                break;
        }
        return set;
    }
    // diagonal *= object factor
    inline void plainDiagonal(uint32_t matrix, uint32_t factor) { put(matrix, flt(matrix) * flt(factor)); }

    // AxlAtomicRender for every atomic of the set (count at (*set)+0x1c, list at +8 linked through +0x18)
    inline void renderAtomics(uint32_t set)
    {
        const int32_t count = load<int32_t>(word(set) + 0x1cu);
        uint32_t entry = word(set + 8u);
        if (count > 0)
        {
            int32_t left = count;
            do
            {
                const uint32_t atomic = word(entry);
                --left;
                (void)AxlAtomicRender(sx(atomic));
                entry = word(entry + 0x18u);
            } while (left != 0);
        }
    }
    // As renderAtomics, with alpha preset 1 before an atomic whose material id (+0x10 of the atomic, word +4) is 20000
    // and preset 0 before any other
    inline void renderAtomicsByMaterial(uint32_t set)
    {
        const int32_t count = load<int32_t>(word(set) + 0x1cu);
        uint32_t entry = word(set + 8u);
        if (count > 0)
        {
            int32_t left = count;
            do
            {
                const uint32_t material = word(word(entry) + 0x10u);
                if (word(material + 4u) == 0x4e20u)
                    (void)Gs_SetAlphaPreset(0u, 1u);
                else
                    (void)Gs_SetAlphaPreset(0u, 0u);
                (void)AxlAtomicRender(sx(word(entry)));
                --left;
                entry = word(entry + 0x18u);
            } while (left != 0);
        }
    }
    // the four corners (x, y, 0, 1) of the square of half side `side` at `quad`, in the listings' store order
    inline void quadCorners(uint32_t quad, float side)
    {
        const float back = -side, one = 1.0f;
        put(quad + 0x34u, side);
        put(quad + 0x3cu, one);
        putWord(quad + 0x08u, 0u);
        put(quad + 0x0cu, one);
        put(quad + 0x20u, back);
        put(quad + 0x00u, back);
        put(quad + 0x04u, back);
        put(quad + 0x14u, back);
        put(quad + 0x10u, side);
        putWord(quad + 0x18u, 0u);
        put(quad + 0x1cu, one);
        put(quad + 0x24u, side);
        putWord(quad + 0x28u, 0u);
        put(quad + 0x2cu, one);
        put(quad + 0x30u, side);
        putWord(quad + 0x38u, 0u);
    }
    // the four texture coordinate pairs at `uv` and corners at `quad` (stride 0x10) as chunk points
    inline void drawCorners(uint32_t quad, uint32_t uv)
    {
        for (uint32_t i = 0; i < 4u; ++i)
        {
            Axl_SetVec2Slot(flt(uv + 8u * i), flt(uv + 8u * i + 4u), 0u);
            const uint32_t v = quad + 0x10u * i;
            (void)Axl_AddChunkPoint_C04765(flt(v), flt(v + 4u), flt(v + 8u));
        }
        (void)Axl_CountAndFlush_C04764();
    }
    // EffectModelClumpUpdateFrame(set->clump, set+0x10)
    inline void updateClump(uint32_t set)
    {
        (void)EffectModelClumpUpdateFrame(sx(word(set)), gptr<float>(set + 0x10u));
    }
}
GA2_END_DISC_NS
