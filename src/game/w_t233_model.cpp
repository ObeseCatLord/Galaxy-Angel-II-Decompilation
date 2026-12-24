// t233: model tasks (update and release). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t213_vu.h"
#include "game/w_t233_vcall.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t233.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    void saveFloat233(const ::ga2::GuestFrame &frame, uint32_t offset, int number)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // self+0x60 (s0): +4 a model, +8 the object whose word `source` points at the matrix. The model takes the unit matrix,
    // then that matrix, is animated by dt and its frames are updated; returns whether its bit 0 has gone clear.
    // Frame 0x20: s0 +0, s1 +8, ra +0x10, f20 +0x18.
    bool updateModel233(gptr<void> self, float dt, uint32_t source)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        saveFloat233(frame, 0x18u, 20);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t part = self.addr + 0x60u;
        sceVu0UnitMatrix(gptr<float>(at<uint32_t>(part + 4u) + 0x10u));
        const uint32_t matrix = at<uint32_t>(part + 4u) + 0x10u;
        const uint32_t from = at<uint32_t>(at<uint32_t>(part + 8u) + source);
        __m128i rows[4];
        for (uint32_t i = 0; i < 4u; ++i)
            rows[i] = ::ga2::load128(from + 0x10u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::store128(matrix + 0x10u * i, rows[i]);
        EffectModelAnimUpdate(gptr<void>(at<uint32_t>(part + 4u)), dt);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(part + 4u)));
        const uint32_t model = at<uint32_t>(part + 4u);
        return Axl_GetBit0OfWord0(gptr<void>(at<uint32_t>(model + 4u))) == 0u;
    }
#endif
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001ae098, mugen-2 0x001afb38; cluster C07041
// Matrix from [self+0x68]+0x978; the task is queued for removal when the model has finished.
void Game_UpdateModelAtMatrix_C07041(gptr<void> self, float dt)
{
    if (updateModel233(self, dt, 0x978u))
        Common_QueueTreeOfWord30_C00090(self);
}

// orig zettai 0x001b00a0, mugen-2 0x001b1b40; cluster C07053
// The same with the matrix from [self+0x68]+8.
void Game_UpdateModelAtMatrix_C07053(gptr<void> self, float dt)
{
    if (updateModel233(self, dt, 0x8u))
        Common_QueueTreeOfWord30_C00090(self);
}

// orig zettai 0x001b9300, mugen-2 0x001bada0; cluster C07113
// The same with the matrix from [self+0x68]+0x978.
void Game_UpdateModelAtMatrix_C07113(gptr<void> self, float dt)
{
    if (updateModel233(self, dt, 0x978u))
        Common_QueueTreeOfWord30_C00090(self);
}
#endif

// orig zettai 0x0019a928, mugen-1 0x001a8650, mugen-2 0x0019c3c8, eigou-1 0x001adbf0, eigou-2 0x001a91d8; cluster C02447
// The model (self+0x64) takes the unit matrix placed at the three words self+0x70..+0x78, is animated by dt and its
// frames are updated; the task is queued for removal when the model has finished. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_UpdateModelAtPosition_C02447(gptr<void> self, float dt)
{
    bool queue;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t part = self.addr + 0x60u;
        t213vu::identity(at<uint32_t>(part + 4u) + 0x10u);
        const uint32_t model = at<uint32_t>(part + 4u);
        at<uint32_t>(model + 0x40u) = at<uint32_t>(part + 0x10u);
        at<uint32_t>(model + 0x44u) = at<uint32_t>(part + 0x14u);
        at<uint32_t>(model + 0x48u) = at<uint32_t>(part + 0x18u);
        EffectModelAnimUpdate(gptr<void>(model), dt);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(part + 4u)));
        const uint32_t after = at<uint32_t>(part + 4u);
        queue = Axl_GetBit0OfWord0(gptr<void>(at<uint32_t>(after + 4u))) == 0u;
    }
    if (queue)
        Common_QueueTreeOfWord30_C00090(self);
}

namespace
{
    // The first steps of the releases: the word self+0x60 leaves the holder's key list, the object it names is destroyed
    // (vtable at +0x1c, slot +8, flags 3).
    void removeKey233(uint32_t cursor)
    {
        const uint32_t holder = at<uint32_t>(kData_Ptr_Handles_t233);
        Common_RemoveWordFromList28_C00429(gptr<void>(at<uint32_t>(holder + 4u)), at<uint32_t>(cursor));
    }
}

// The game holder's clump pool offset per disc.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
#define T233_CLUMPS 0x5c0u
#elif GA2_DISC_IS(EIGOU_1)
#define T233_CLUMPS 0x734u
#else
#define T233_CLUMPS 0x670u
#endif

namespace
{
    // self+0x60: +0 an object, +4..+0xc three clumps. `always` calls the release for an empty clump word too.
    // Frame 0x20: s0..s2 +0, ra +0x18.
    void releaseModelSet233(gptr<void> self, bool always)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        const uint32_t part = self.addr + 0x60u;
        removeKey233(part);
        const uint32_t object = at<uint32_t>(part);
        if (object != 0u)
            t233::destroy2(object, 0x1cu);
        for (uint32_t i = 0; i < 3u; ++i)
        {
            const uint32_t clump = at<uint32_t>(part + 4u + 4u * i);
            if (always || clump != 0u)
            {
                const uint32_t game = at<uint32_t>(kData_Ptr_GameHolder_t233);
                Common_ReleaseClumpParts_C00646(gptr<void>(game + T233_CLUMPS), gptr<void>(clump));
            }
        }
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001a6bd0, eigou-1 0x001ac170, eigou-2 0x001a7758; cluster C02420
// Removes and destroys the object at +0x60 and releases the three clumps at +0x64..+0x6c that are set.
void Game_ReleaseModelSet_C02420(gptr<void> self)
{
    releaseModelSet233(self, false);
}

// orig mugen-1 0x001da688, eigou-1 0x001e1fc8, eigou-2 0x001db220; cluster C03140
// Removes the word +0x60 from the key list, destroys its object, frees the heap blocks +0xe4 and +0xe0 (clearing each)
// and releases the clump +0x64. Frame 0x20: s0..s2 +0, ra +0x18.
void Game_ReleaseModelEffect_C03140(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t part = self.addr + 0x60u;
    removeKey233(part);
    const uint32_t object = at<uint32_t>(part);
    if (object != 0u)
        t233::destroy3(object, 0x1cu);
    for (const uint32_t offset : {0xe4u, 0xe0u})
    {
        const uint32_t block = at<uint32_t>(self.addr + offset);
        if (block != 0u)
        {
            (void)C00062(gptr<void>(block));
            at<uint32_t>(self.addr + offset) = 0u;
        }
    }
    const uint32_t clump = at<uint32_t>(part + 4u);
    const uint32_t game = at<uint32_t>(kData_Ptr_GameHolder_t233);
    Common_ReleaseClumpParts_C00646(gptr<void>(game + T233_CLUMPS), gptr<void>(clump));
}

// orig mugen-1 0x001dc050, eigou-1 0x001e39d8, eigou-2 0x001dcbe8; cluster C03146
// Removes and destroys the object at +0x60 and releases the clumps +0x64 and +0x68. Eigou 1 then clears bit n of the
// game's word +0xb80 when n = [[self+0x78]+0x170] is 1..15. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_ReleaseShotEffect_C03146(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t part = self.addr + 0x60u;
    removeKey233(part);
    const uint32_t object = at<uint32_t>(part);
    if (object != 0u)
        t233::destroy3(object, 0x1cu);
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t clump = at<uint32_t>(part + 4u + 4u * i);
        const uint32_t game = at<uint32_t>(kData_Ptr_GameHolder_t233);
        Common_ReleaseClumpParts_C00646(gptr<void>(game + T233_CLUMPS), gptr<void>(clump));
    }
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t kindObject = at<uint32_t>(part + 0x18u);
    const uint32_t game = at<uint32_t>(kData_Ptr_GameHolder_t233);
    const uint32_t kind = at<uint32_t>(kindObject + 0x170u);
    if (kind - 1u < 0xfu)
        at<uint32_t>(game + 0xb80u) = at<uint32_t>(game + 0xb80u) & ~(1u << (kind & 31u));
#endif
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00198b90, mugen-2 0x0019a630; cluster C06995
// Removes and destroys the object at +0x60 and releases the three clumps at +0x64..+0x6c that are set.
void Game_ReleaseModelSet_C06995(gptr<void> self)
{
    releaseModelSet233(self, false);
}

// orig zettai 0x001b1b30, mugen-2 0x001b35d0; cluster C07063
// The same, the release being called for all three words.
void Game_ReleaseModelSet_C07063(gptr<void> self)
{
    releaseModelSet233(self, true);
}
#endif
#undef T233_CLUMPS
GA2_END_DISC_NS
