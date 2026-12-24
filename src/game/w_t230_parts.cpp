// t230: the frame steps of a part overlay (C02949) and of a model object (C03207), and the release of a model set effect
// (C03133). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t230.h"
#include "ga2/ee.h"
#include "ga2/bits.h"
#include "ga2/field.h"

#include <cstdint>

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    inline uint64_t sxParts230(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kViewWord230 = 0x4f0u, kCg230 = 0x500u, kQueueOwner230 = 0xe68u, kBusy230 = 0x3ecu, kModel230 = 0x764u,
                       kClumps230 = 0x734u;
#else
    constexpr uint32_t kViewWord230 = 0x450u, kCg230 = 0x460u, kQueueOwner230 = 0xc7cu, kBusy230 = 0x3bcu, kModel230 = 0x684u,
                       kClumps230 = 0x670u;
#endif
}

// orig mugen-1 0x001c2898, eigou-1 0x001c9e98, eigou-2 0x001c3430; cluster C02949
// Descriptive name. self+0x60 (s0): +0 the CG object, +4 the time, +8 its end, +0xc an owner, +0x18 a stop word. Unless
// stopped, the object is shown (only in view 5), its time set, and the time stepped by dt. The queue is dropped when the
// end is reached, or when an owner is there and not busy. Frame 0x30: s0..s2 +0, ra +0x18, f20 +0x20.
void Game_StepPartOverlay_C02949(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    store<float>(frame.addr() + 0x20u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x10u, w114::kS2);
    const uint32_t s0 = self.addr + 0x60u;
    w114::save(frame, 0x18u, w114::kRa);
    if (at<uint32_t>(s0 + 0x18u) != 0u)
        return;
    {
        const uint32_t holder = at<uint32_t>(kData_Ptr_GameHolder_t230);
        const uint32_t view = at<uint32_t>(holder + kViewWord230);
        const uint32_t cg = at<uint32_t>(holder + kCg230);
        (void)Cg_SetVisible(gptr<void>(cg), gptr<void>(at<uint32_t>(s0)), view == 5u ? 1 : 0);
    }
    {
        const uint32_t holder = at<uint32_t>(kData_Ptr_GameHolder_t230);
        const uint32_t object = at<uint32_t>(s0);
        const float time = load<float>(s0 + 4u);
        (void)Cg_SetTime(time, gptr<void>(at<uint32_t>(holder + kCg230)), gptr<void>(object));
    }
    const float stepped = load<float>(s0 + 4u) + dt;
    const float end = load<float>(s0 + 8u);
    store<float>(s0 + 4u, stepped);
    if (end <= stepped)
    {
        const uint32_t holder = at<uint32_t>(kData_Ptr_GameHolder_t230);
        Game_DropQueueAndSetBankSource_C02959(gptr<void>(at<uint32_t>(holder + kQueueOwner230)));
        return;
    }
    const uint32_t owner = at<uint32_t>(s0 + 0xcu);
    if (owner == 0u || at<uint32_t>(owner + kBusy230) != 0u)
        return;
    const uint32_t holder = at<uint32_t>(kData_Ptr_GameHolder_t230);
    Game_DropQueueAndSetBankSource_C02959(gptr<void>(at<uint32_t>(holder + kQueueOwner230)));
}

// orig mugen-1 0x001e2210, eigou-1 0x001ec150, eigou-2 0x001e2df0; cluster C03207
// Descriptive name. self+0x60 (s1): +4 the model, +8 the owner. The matrix of the model (+0x10) is set from the owner's
// model (vtable slot +0x78), the animation stepped, the y position lowered by 50 and the frames updated. While the flag of
// the model's +4 word is clear, the object's +0x30 tree is queued (a tail call). Frame 0x30: s0..s2 +0, ra +0x18, f20 +0x20.
void Game_StepModelObject_C03207(gptr<void> self, float dt)
{
    const uint32_t s1 = self.addr + 0x60u;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        store<float>(frame.addr() + 0x20u, ::ga2::g_env.ctx->f[20]);
        w114::save(frame, 0x18u, w114::kRa);
        sceVu0UnitMatrix(gptr<float>(at<uint32_t>(s1 + 4u) + 0x10u));
        const uint32_t matrix = at<uint32_t>(s1 + 4u) + 0x10u;
        const uint32_t owner = at<uint32_t>(s1 + 8u);
        const uint32_t object = at<uint32_t>(owner + kModel230);
        const uint32_t slot = at<uint32_t>(object) + 0x78u;
        const uint32_t adjust = static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(slot)));
        const uint32_t function = at<uint32_t>(slot + 4u);
        const uint32_t source = static_cast<uint32_t>(
            ::ga2::call<uint64_t(uint64_t, uint64_t)>(function, sxParts230(object + adjust), sxParts230(object)));
        __m128i rows[4];
        for (uint32_t i = 0; i < 4u; ++i)
            rows[i] = ::ga2::load128(source + 0x10u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::store128(matrix + 0x10u * i, rows[i]);
        EffectModelAnimUpdate(gptr<void>(at<uint32_t>(s1 + 4u)), dt);
        const uint32_t model = at<uint32_t>(s1 + 4u);
        store<float>(model + 0x44u, load<float>(model + 0x44u) - ::ga2::floatFromBits(0x42480000u));
        Common_UpdateObjectFrames(gptr<void>(model));
        if (Axl_GetBit0OfWord0(gptr<void>(at<uint32_t>(at<uint32_t>(s1 + 4u) + 4u))) != 0u)
            return;
    }
    Common_QueueTreeOfWord30_C00090(self);
}

// orig mugen-1 0x001d9198, eigou-1 0x001e0a88, eigou-2 0x001d9d30; cluster C03133
// Descriptive name. self+0x60 (s0): +0 an object, +4..+0x10 four clumps, +0x14 a task tree. The object's key is removed
// from the holder's list, the object destroyed (vtable slot +8, flags 3), the tree queued and the four clumps released.
// Eigou 1 then clears bit (n) of the holder's word +0xb80 when self+0x114 is set and n = [[self+0x78]+0x170] is 1..15.
// Frame 0x20 (0x30 on Eigou 1): s0..s2 +0 (s3 +0x18), ra +0x18 (+0x20).
void Game_ReleaseModelSetEffect_C03133(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
#else
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
#endif
    const uint32_t s0 = self.addr + 0x60u;
    {
        const uint32_t list = at<uint32_t>(at<uint32_t>(kData_Ptr_Cameras_t230) + 4u);
        Common_RemoveWordFromList28_C00429(gptr<void>(list), at<uint32_t>(s0));
    }
    const uint32_t object = at<uint32_t>(s0);
    if (object != 0u)
    {
        const uint32_t slot = at<uint32_t>(object + 0x1cu) + 8u;
        const uint32_t adjust = static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(slot)));
        const uint32_t function = at<uint32_t>(slot + 4u);
        (void)::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(function, sxParts230(object + adjust), 3u, sxParts230(object));
    }
    const uint32_t tree = at<uint32_t>(s0 + 0x14u);
    if (tree != 0u)
        Common_QueueTreeOfWord30_C00090(gptr<void>(tree));
    for (uint32_t i = 0; i < 4u; ++i)
    {
        const uint32_t holder = at<uint32_t>(kData_Ptr_GameHolder_t230);
        Common_ReleaseClumpParts_C00646(gptr<void>(holder + kClumps230), gptr<void>(at<uint32_t>(s0 + 4u + 4u * i)));
    }
#if GA2_DISC_IS(EIGOU_1)
    if (at<uint32_t>(s0 + 0xb4u) == 0u)
        return;
    const uint32_t kind = at<uint32_t>(at<uint32_t>(s0 + 0x18u) + 0x170u);
    if (kind - 1u < 0xfu)
    {
        const uint32_t holder = at<uint32_t>(kData_Ptr_GameHolder_t230);
        at<uint32_t>(holder + 0xb80u) = at<uint32_t>(holder + 0xb80u) & ~(1u << (kind & 31u));
    }
#endif
}
GA2_END_DISC_NS
#endif
