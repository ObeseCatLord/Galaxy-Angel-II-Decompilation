// t229: model task updates, the Kung Fu Claw state step and a faded atomic draw. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t229.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "game/w_t213_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t sx229e(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void saveFloat229e(const ::ga2::GuestFrame &frame, uint32_t offset, int number)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }

    // Three lwc1/swc1 pairs.
    void copyWords229(uint32_t to, uint32_t from)
    {
        for (uint32_t k = 0; k < 3u; ++k)
            at<uint32_t>(to + 4u * k) = at<uint32_t>(from + 4u * k);
    }

    // Whether the clump of the first model (self+0x64, its +4) has bit 0 of its word 0 clear: then the object is queued
    // for removal.
    bool finished229(uint32_t self)
    {
        const uint32_t model = at<uint32_t>(self + 0x64u);
        return Axl_GetBit0OfWord0(gptr<void>(at<uint32_t>(model + 4u))) == 0u;
    }
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x00199b40, mugen-2 0x0019b5e0; cluster C07002
// While the second model (self+0x68) has a word +0x160: the first model takes the identity matrix, then the matrix that
// slot +0x78 of the second model's object (+0x624) returns; both models' frames are updated. Frame 0x30: s0 +0, s1 +8,
// s2 +0x10, ra +0x18, f20 +0x20.
void Game_UpdateModelFollower_C07002(gptr<void> self, float dt)
{
    const uint32_t object = self.addr;
    bool queue = false;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        saveFloat229e(frame, 0x20u, 20);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x18u, w114::kRa);
        if (at<uint32_t>(at<uint32_t>(object + 0x68u) + 0x160u) == 0u)
            return;
        t213vu::identity(at<uint32_t>(object + 0x64u) + 0x10u);
        const uint32_t holder = at<uint32_t>(object + 0x68u);
        const uint32_t matrix = at<uint32_t>(object + 0x64u) + 0x10u;
        const uint32_t target = at<uint32_t>(holder + 0x624u);
        const uint32_t slot = at<uint32_t>(target) + 0x78u;
        const uint32_t adjust = static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(slot)));
        const uint32_t function = at<uint32_t>(slot + 4u);
        const uint32_t source = ::ga2::call<uint32_t(uint32_t, uint32_t)>(function, target + adjust, target);
        __m128i rows[4];
        for (uint32_t i = 0; i < 4u; ++i)
            rows[i] = ::ga2::load128(source + 0x10u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::store128(matrix + 0x10u * i, rows[i]);
        EffectModelAnimUpdate(gptr<void>(at<uint32_t>(object + 0x64u)), dt);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(object + 0x64u)));
        queue = finished229(object);
    }
    if (queue)
        Common_QueueTreeOfWord30_C00090(self);
}

// orig zettai 0x001b2010, mugen-2 0x001b3ab0; cluster C07067
// The first model takes the matrix at self+0x70 and the position at self+0xb0, the second the unit matrix and the same
// position; both are animated by dt. Frame 0x20: s0 +0, s1 +8, ra +0x10, f20 +0x18.
void Game_UpdateModelPair_C07067(gptr<void> self, float dt)
{
    const uint32_t object = self.addr;
    bool queue = false;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        saveFloat229e(frame, 0x18u, 20);
        w114::save(frame, 0x10u, w114::kRa);
        sceVu0UnitMatrix(gptr<float>(at<uint32_t>(object + 0x64u) + 0x10u));
        const uint32_t matrix = at<uint32_t>(object + 0x64u) + 0x10u;
        __m128i rows[4];
        for (uint32_t i = 0; i < 4u; ++i)
            rows[i] = ::ga2::load128(object + 0x70u + 0x10u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::store128(matrix + 0x10u * i, rows[i]);
        const uint32_t first = at<uint32_t>(object + 0x64u);
        copyWords229(first + 0x40u, object + 0xb0u);
        EffectModelAnimUpdate(gptr<void>(first), dt);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(object + 0x64u)));
        sceVu0UnitMatrix(gptr<float>(at<uint32_t>(object + 0x68u) + 0x10u));
        const uint32_t second = at<uint32_t>(object + 0x68u);
        copyWords229(second + 0x40u, object + 0xb0u);
        EffectModelAnimUpdate(gptr<void>(second), dt);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(object + 0x68u)));
        queue = finished229(object);
    }
    if (queue)
        Common_QueueTreeOfWord30_C00090(self);
}
#endif

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001a5f60, eigou-1 0x001ab500, eigou-2 0x001a6ae8; cluster C02412
// The model (self+0x64) gets the identity matrix; the game's state word is kept at self+0x6c. While it is zero the matrix
// is scaled by 0.001 and placed at the x and z of the second object's (+0x68) point +0x190 (scaled, y zero), else at
// that point. Then the model is animated by dt. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_UpdateModelAtPoint_C02412(gptr<void> self, float dt)
{
    const uint32_t object = self.addr;
    bool queue = false;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        t213vu::identity(at<uint32_t>(object + 0x64u) + 0x10u);
        const uint32_t game = at<uint32_t>(kData_Ptr_Game_t229);
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t state = at<uint32_t>(game + 0x4f0u);
#else
        const uint32_t state = at<uint32_t>(game + 0x450u);
#endif
        at<uint32_t>(object + 0x6cu) = state;
        uint32_t model;
        if (state == 0u)
        {
            model = at<uint32_t>(object + 0x64u);
            const uint32_t point = at<uint32_t>(object + 0x68u) + 0x190u;
            const float scale = ::ga2::floatFromBits(0x3a83126eu);
            at<float>(model + 0x10u) = scale;
            at<float>(model + 0x24u) = scale;
            at<float>(model + 0x38u) = scale;
            const float x = at<float>(point);
            at<uint32_t>(model + 0x44u) = 0u;
            at<float>(model + 0x40u) = x * scale;
            at<float>(model + 0x48u) = at<float>(point + 8u) * scale;
        }
        else
        {
            const uint32_t point = at<uint32_t>(object + 0x68u) + 0x190u;
            model = at<uint32_t>(object + 0x64u);
            copyWords229(model + 0x40u, point);
        }
        EffectModelAnimUpdate(gptr<void>(model), dt);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(object + 0x64u)));
        queue = finished229(object);
    }
    if (queue)
        Common_QueueTreeOfWord30_C00090(self);
}
#endif

// orig zettai 0x001c66f8, mugen-1 0x001cad78, mugen-2 0x001c8198, eigou-1 0x001d23d8, eigou-2 0x001cb910; cluster C03040
// COCKungFuClaw::vfn_2 (vtable name). Unless the state (+0xa0) is 5: while the model (+0x48) has a word +0x160, the
// member function of the state (8 byte pointer-to-member records) is called with dt; then, unless it set state 5, the
// model matrix is updated. Frame 0x20: s0 +0, s1 +8, ra +0x10, f20 +0x18.
void COCKungFuClaw_vfn_2(gptr<void> self, float dt)
{
    const uint32_t object = self.addr;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    saveFloat229e(frame, 0x18u, 20);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (at<uint32_t>(object + 0xa0u) == 5u)
        return;
    if (at<uint32_t>(at<uint32_t>(object + 0x48u) + 0x160u) != 0u)
    {
        Game_QueueTreeAt58ThenState5_C03050(self);
        const uint32_t state = at<uint32_t>(object + 0xa0u);
        const uint32_t record = kData_Tbl_C03040_t229 + (state << 3u);
        const int32_t index = at<int16_t>(record + 2u);
        uint32_t function;
        uint32_t adjust;
        if (index >= 0)
        {
            const uint32_t offset = static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(record + 4u)));
            const uint32_t table = at<uint32_t>(object + offset) + (static_cast<uint32_t>(index) << 3u);
            const uint64_t entry = at<uint64_t>(table - 8u);
            function = static_cast<uint32_t>(entry >> 32u);
            adjust = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(static_cast<uint16_t>(entry)))) +
                     static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(record)));
        }
        else
        {
            function = at<uint32_t>(record + 4u);
            adjust = static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(record)));
        }
        // a1..a3 as the original leaves them at the jalr
        ::ga2::call<void(uint32_t, uint64_t, uint64_t, uint32_t, float)>(
            function, object + adjust, static_cast<uint64_t>(static_cast<int64_t>(index)), sx229e(function), state, dt);
    }
    if (at<uint32_t>(object + 0xa0u) != 5u)
    {
        Common_UpdateModelMatrix_C03051(self, dt);
        Game_SetMatrixFromMember58_C03055(self);
    }
}

// orig zettai 0x001e5d88, mugen-1 0x001fe468, mugen-2 0x001e7830, eigou-1 0x00208ca0, eigou-2 0x001ff048; cluster C03692
// AxlAtomicRender with the alpha (+0xc of the block at +0x10 of the atomic's +0x14 object) multiplied by `alpha` for the
// call; alpha 1.0 renders directly. Frame 0x30: s0 +0, s1 +8, ra +0x10, f20 +0x18, f21 +0x20.
uint64_t Game_DrawFadedAtomic_C03692(uint64_t atomic, float alpha)
{
    const bool plain = alpha == 1.0f;
    uint64_t result = 0;
    {
        ::ga2::GuestFrame frame(0x30u);
        saveFloat229e(frame, 0x20u, 21);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kRa);
        saveFloat229e(frame, 0x18u, 20);
        if (!plain)
        {
            const uint32_t material = at<uint32_t>(static_cast<uint32_t>(atomic) + 0x14u);
            const uint32_t colour = Axl_AddrOf_10(gptr<void>(material)).addr;
            const uint32_t kept = at<uint32_t>(colour + 0xcu);
            at<float>(colour + 0xcu) = ::ga2::floatFromBits(kept) * alpha;
            result = AxlAtomicRender(atomic);
            at<uint32_t>(colour + 0xcu) = kept;
        }
    }
    if (plain)
        return AxlAtomicRender(atomic);
    return result;
}

GA2_END_DISC_NS
