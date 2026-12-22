// t189: the drawing of a game object's model (a clump with one list of atomic frames and one of atomics) seen by the
// current view, three variants. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"
#include "ga2/bits.h"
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

    inline uint64_t sx189(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // lq t0..t3 from `from`, then sq t0..t3 to `to`
    void copyQuads189(uint32_t to, uint32_t from)
    {
        __m128i quad[4];
        for (uint32_t i = 0; i < 4u; ++i)
            quad[i] = ::ga2::load128(from + 0x10u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::store128(to + 0x10u * i, quad[i]);
    }

    // this->vslot(+0x60) of the object at `object`: halfword adjustment, function word at +4; returns the callee's pointer
    uint32_t queryState189(uint32_t object)
    {
        const uint32_t slot = at<uint32_t>(object) + 0x60u;
        const uint32_t adjust = static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(slot)));
        const uint32_t function = at<uint32_t>(slot + 4u);
        return static_cast<uint32_t>(::ga2::call<uint64_t(uint64_t)>(function, sx189(object + adjust)));
    }

    // The part all three share up to the clump's frame update: GS state, plug-in, render parameter, then
    // EffectModelClumpUpdateFrame of the set's clump with the matrix at set+0x10.
    void beginDraw189(uint32_t setWord)
    {
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        (void)Gs_SetAlphaPreset(0u, 1u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        (void)Axl_SetRenderParam7_C04746(sx189(at<uint32_t>(kData_Ptr_RenderParam_t189)));
        Axl_SetFlag(4);
        const uint32_t set = at<uint32_t>(setWord);
        (void)EffectModelClumpUpdateFrame(sx189(at<uint32_t>(set)), gptr<float>(set + 0x10u));
    }

    // The view object's matrix at +0x60 to `world`, the one at +0x20 to `view`, whose translation row is cleared and which
    // is then inverted in place as a rigid matrix (lq / pextlw / pextuw / pcpyld / pcpyud / vmulax ...).
    void loadView189(uint32_t object, uint32_t world, uint32_t view)
    {
        copyQuads189(world, object + 0x60u);
        copyQuads189(view, object + 0x20u);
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

    struct Scale189
    {
        bool on;          // C02436: the diagonal also takes the object's factor and the translation the frame vector
        uint32_t factor;  // address of the object's factor float (+0x20 of self+0x60)
        float f20;        // the common factor
        uint32_t vector;  // the frame vector at sp+0
    };

    // Every node of the set's list whose object (+0xc) lacks flag bit 0: a matrix (diagonal from the object's +0x30..,
    // translation from the frame's (+4) +0xa0..) times the view matrix, copied to the frame's +0x70. Then the set's atomics are rendered
    // and the Z and alpha states put back. `work` = the matrix under construction on the frame, `world`, `view` the
    // two view matrices.
    void renderSet189(uint32_t setWord, uint32_t world, uint32_t view, uint32_t work, const Scale189 &scale)
    {
        uint32_t set = at<uint32_t>(setWord); // a0
        uint32_t node = at<uint32_t>(set + 8u);
        if (at<uint16_t>(at<uint32_t>(set + 4u) + 8u) != 0u)
        {
            uint32_t done = 0u;
            for (;;)
            {
                if ((at<uint32_t>(at<uint32_t>(node + 0xcu)) & 1u) != 0u)
                    node = at<uint32_t>(node + 0x18u);
                else
                {
                    copyQuads189(world, view);
                    t35vu::makeIdentity(work);
                    if (!scale.on)
                    {
                        const uint32_t frame = at<uint32_t>(node + 4u);
                        const uint32_t object = at<uint32_t>(node + 0xcu);
                        for (uint32_t k = 0; k < 3u; ++k)
                        {
                            const uint32_t diagonal = work + 0x14u * k;
                            store<float>(diagonal, load<float>(diagonal) * load<float>(object + 0x30u + 4u * k));
                            store<float>(world + 0x30u + 4u * k, load<float>(frame + 0xa0u + 4u * k));
                        }
                    }
                    else
                    {
                        const float own = load<float>(scale.factor);
                        const uint32_t frame = at<uint32_t>(node + 4u);
                        const float factor = own * scale.f20;
                        const uint32_t object = at<uint32_t>(node + 0xcu);
                        for (uint32_t k = 0; k < 3u; ++k)
                        {
                            const uint32_t diagonal = work + 0x14u * k;
                            float value = load<float>(diagonal) * factor;
                            store<float>(diagonal, value);
                            value = value * load<float>(object + 0x30u + 4u * k);
                            store<float>(diagonal, value);
                            store<float>(world + 0x30u + 4u * k,
                                         load<float>(frame + 0xa0u + 4u * k) * load<float>(scale.vector + 4u * k));
                        }
                    }
                    t35vu::multiplyRows(work, world, world, 4u);
                    copyQuads189(at<uint32_t>(node + 4u) + 0x70u, world);
                    node = at<uint32_t>(node + 0x18u);
                    set = at<uint32_t>(setWord);
                }
                const uint32_t header = at<uint32_t>(set + 4u);
                ++done;
                if (!(static_cast<int32_t>(done) < static_cast<int32_t>(at<uint16_t>(header + 8u))))
                    break;
            }
        }
        const int32_t count = at<int32_t>(at<uint32_t>(set) + 0x1cu);
        uint32_t entry = at<uint32_t>(set + 8u);
        if (count > 0)
        {
            int32_t left = count;
            do
            {
                const uint32_t atomic = at<uint32_t>(entry);
                --left;
                (void)AxlAtomicRender(sx189(atomic));
                entry = at<uint32_t>(entry + 0x18u);
            } while (left != 0);
        }
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00187978, mugen-2 0x00189418; cluster C06935
// Descriptive name. self+0x60 (s2): +4 the model set, +8 the owner, +0x20 the slot index, +0x50 an enable word. While the
// game holder's word +0x448 is non-zero and the mode word is not 2, the owner's state query (+0x624) says whether the
// owner's slot entry (+0x984 + 4*index) has its word +0xd0 set to 1 (only from 0), else it is cleared. The model is drawn
// only when the holder word is non-zero again, the mode word is 0, the query answers non-zero and both enable words are set.
// The view is view table[holder word +0x448] of the camera object. v0 = 1. Frame 0xf0.
int32_t Game_DrawModelAtomics_C06935(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xf0u);
    w114::save(frame, 0xd8u, w114::kS3);
    w114::save(frame, 0xc0u, w114::kS0);
    w114::save(frame, 0xd0u, w114::kS2);
    w114::save(frame, 0xc8u, w114::kS1);
    w114::save(frame, 0xe0u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t s2 = self.addr + 0x60u;
    {
        const uint32_t holder = at<uint32_t>(kData_GamePtr_t189);
        const uint32_t owner = at<uint32_t>(s2 + 8u); // s1
        const uint32_t word = Game_GetWord448(gptr<void>(holder));
        bool visible = false;
        if (word != 0u && at<uint32_t>(kData_Word_RefreshMode_t189) != 2u)
            visible = at<uint32_t>(queryState189(at<uint32_t>(at<uint32_t>(s2 + 8u) + 0x624u))) != 0u;
        const uint32_t index = at<uint32_t>(s2 + 0x20u);
        const uint32_t slot = at<uint32_t>(owner + 0x984u + (index << 2u)) + 0xd0u;
        if (!visible)
            at<uint32_t>(slot) = 0u;
        else if (at<uint32_t>(slot) == 0u)
            at<uint32_t>(slot) = 1u;
    }
    if (Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_t189))) == 0u)
        return 1;
    if (at<uint32_t>(kData_Word_RefreshMode_t189) != 0u)
        return 1;
    if (at<uint32_t>(queryState189(at<uint32_t>(at<uint32_t>(s2 + 8u) + 0x624u))) == 0u)
        return 1;
    if (at<uint32_t>(s2 + 0x50u) == 0u || at<uint32_t>(s2 + 4u) == 0u)
        return 1;

    beginDraw189(s2 + 4u);
    const uint32_t cameras = at<uint32_t>(kData_Ptr_Cameras_t189);
    const uint32_t holder = at<uint32_t>(kData_GamePtr_t189);
    const uint32_t table = at<uint32_t>(cameras + 0xcu);
    const uint32_t current = Game_GetWord448(gptr<void>(holder));
    loadView189(at<uint32_t>(table + (current << 2u)), sp, sp + 0x40u);
    renderSet189(s2 + 4u, sp, sp + 0x40u, sp + 0x80u, Scale189{false, 0u, 1.0f, 0u});
    return 1;
}
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
namespace
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kViewIndex189 = 0x4f0u, kState189 = 0xb90u, kHandle189 = 0x764u, kSlots189 = 0xb64u;
#else
    constexpr uint32_t kViewIndex189 = 0x450u, kState189 = 0xa90u, kHandle189 = 0x684u, kSlots189 = 0xa64u;
#endif
}

// orig mugen-1 0x00194cf0, eigou-1 0x0019a3a0, eigou-2 0x00195850; cluster C02245
// Descriptive name. self+0x60 (s2): +4 the model set, +0x10 the owner, +0x80 the slot index, +0xb0 an enable word. While the
// holder's view word is non-zero and the owner's state is not 3, the owner's state query says whether the slot entry has
// its word +0xd0 set to 1 (only from 0), else it is cleared. The model is drawn only when the view word is non-zero, the
// owner's state is below 2 (signed), the query answers non-zero and both enable words are set. v0 = 1. Frame 0xe0.
int32_t Game_DrawModelAtomics_C02245(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xe0u);
    w114::save(frame, 0xc8u, w114::kS1);
    w114::save(frame, 0xd0u, w114::kS2);
    w114::save(frame, 0xc0u, w114::kS0);
    w114::save(frame, 0xd8u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t s2 = self.addr + 0x60u;
    const uint32_t owner = at<uint32_t>(s2 + 0x10u); // s0
    {
        const uint32_t holder = at<uint32_t>(kData_GamePtr_t189);
        bool visible = false;
        if (at<uint32_t>(holder + kViewIndex189) != 0u && at<uint32_t>(owner + kState189) != 3u)
            visible = at<uint32_t>(queryState189(at<uint32_t>(owner + kHandle189))) != 0u;
        const uint32_t index = at<uint32_t>(s2 + 0x80u);
        const uint32_t slot = at<uint32_t>(owner + kSlots189 + (index << 2u)) + 0xd0u;
        if (!visible)
            at<uint32_t>(slot) = 0u;
        else if (at<uint32_t>(slot) == 0u)
            at<uint32_t>(slot) = 1u;
    }
    if (at<uint32_t>(at<uint32_t>(kData_GamePtr_t189) + kViewIndex189) == 0u)
        return 1;
    if (!(at<int32_t>(owner + kState189) < 2))
        return 1;
    if (at<uint32_t>(queryState189(at<uint32_t>(at<uint32_t>(s2 + 0x10u) + kHandle189))) == 0u)
        return 1;
    if (at<uint32_t>(s2 + 0xb0u) == 0u || at<uint32_t>(s2 + 4u) == 0u)
        return 1;

    beginDraw189(s2 + 4u);
    const uint32_t holder = at<uint32_t>(kData_GamePtr_t189);
    const uint32_t cameras = at<uint32_t>(kData_Ptr_Cameras_t189);
    const uint32_t current = at<uint32_t>(holder + kViewIndex189);
    loadView189(at<uint32_t>(at<uint32_t>(cameras + 0xcu) + (current << 2u)), sp, sp + 0x40u);
    renderSet189(s2 + 4u, sp, sp + 0x40u, sp + 0x80u, Scale189{false, 0u, 1.0f, 0u});
    return 1;
}

// orig mugen-1 0x001a7820, eigou-1 0x001acdc0, eigou-2 0x001a83a8; cluster C02436
// Descriptive name. self+0x60 (s0): +4 the model set, +0x20 a factor, +0x24 a word. A frame vector at sp+0 starts as the
// program's 16 byte constant with the common factor 1; when the holder's view word is zero nothing is drawn unless the word
// +0x24 is set, and then the common factor is 0x3a83126e and the vector (factor, 0, factor). The diagonal takes the factor
// +0x20 times the common factor and the translation the frame vector. v0 = 1. Frame 0xf0, f20 at +0xe8.
int32_t Game_DrawScaledModelAtomics_C02436(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xf0u);
    w114::save(frame, 0xd0u, w114::kS0);
    w114::save(frame, 0xd8u, w114::kS1);
    ::ga2::store<float>(frame.addr() + 0xe8u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0xe0u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t s0 = self.addr + 0x60u;
    {
        const uint32_t holder = at<uint32_t>(kData_GamePtr_t189);
        const uint64_t upper = at<uint64_t>(kData_Vec_Scale_t189 + 8u);
        const uint64_t lower = at<uint64_t>(kData_Vec_Scale_t189);
        at<uint64_t>(sp + 8u) = upper;
        at<uint64_t>(sp) = lower;
        if (at<uint32_t>(holder + kViewIndex189) == 0u && at<uint32_t>(s0 + 0x24u) == 0u)
            return 1;
    }
    float f20 = 1.0f;
    if (at<uint32_t>(at<uint32_t>(kData_GamePtr_t189) + kViewIndex189) == 0u)
    {
        f20 = ::ga2::floatFromBits(0x3a83126eu);
        store<uint32_t>(sp + 4u, 0u);
        store<float>(sp, f20);
        store<float>(sp + 8u, f20);
    }

    beginDraw189(s0 + 4u);
    const uint32_t holder = at<uint32_t>(kData_GamePtr_t189);
    const uint32_t cameras = at<uint32_t>(kData_Ptr_Cameras_t189);
    const uint32_t current = at<uint32_t>(holder + kViewIndex189);
    loadView189(at<uint32_t>(at<uint32_t>(cameras + 0xcu) + (current << 2u)), sp + 0x10u, sp + 0x50u);
    renderSet189(s0 + 4u, sp + 0x10u, sp + 0x50u, sp + 0x90u, Scale189{true, s0 + 0x20u, f20, sp});
    return 1;
}
#endif
GA2_END_DISC_NS
