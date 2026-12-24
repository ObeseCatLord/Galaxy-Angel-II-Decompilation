// t232: per-frame updates of effect model tasks: copying another object's matrix, or a position block, into the model at
// self+0x64, animating it and ending the task when the animation is over. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t213_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    void saveF20_232(const ::ga2::GuestFrame &frame, uint32_t offset)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    }

    // The model (block+4) is read again for each step, as the original does.
    void animate232(uint32_t block, float dt)
    {
        EffectModelAnimUpdate(gptr<void>(at<uint32_t>(block + 4u)), dt);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(block + 4u)));
    }

    // True when bit 0 of the first word of the model's clump animation is clear (the animation is over).
    bool over232(uint32_t block)
    {
        return Axl_GetBit0OfWord0(gptr<void>(at<uint32_t>(at<uint32_t>(block + 4u) + 4u))) == 0u;
    }

    // The model takes the matrix of the object at block+8 (four lq, then four sq); once the animation is over the clump
    // animation gets `time` and `word`. Frame 0x10: s0 +0, ra +8.
    void copyMatrixModel232(gptr<void> self, float dt, uint32_t timeBits, uint32_t word)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kRa);
        const uint32_t block = self.addr + 0x60u;
        t213vu::identity(at<uint32_t>(block + 4u) + 0x10u);
        const uint32_t matrix = at<uint32_t>(block + 4u) + 0x10u;
        const uint32_t source = at<uint32_t>(block + 8u);
        __m128i rows[4];
        for (uint32_t i = 0; i < 4u; ++i)
            rows[i] = ::ga2::load128(source + 0x10u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::store128(matrix + 0x10u * i, rows[i]);
        animate232(block, dt);
        if (over232(block))
        {
            Axl_SetFloat_4(gptr<void>(at<uint32_t>(at<uint32_t>(block + 4u) + 4u)), ::ga2::floatFromBits(timeBits));
            Axl_SetWord_0(gptr<void>(at<uint32_t>(at<uint32_t>(block + 4u) + 4u)), word);
        }
    }

    // Model position (+0x40..+0x48) = block +0x10..+0x18 plus the three floats at `offset` of the object at block+8, one
    // component at a time.
    void placeAt232(uint32_t model, uint32_t block, uint32_t source)
    {
        for (uint32_t i = 0; i < 3u; ++i)
        {
            const float base = at<float>(block + 0x10u + 4u * i);
            const float add = at<float>(source + 4u * i);
            at<float>(model + 0x40u + 4u * i) = base + add;
        }
    }

    // Unit matrix, placement and animation; a finished model queues self (tail call). Frame 0x20: s0 +0, s1 +8, ra +0x10,
    // f20 +0x18. `offset` is the position block of the object at self+0x68; `scaled` also writes block+0x20 to the diagonal.
    void placedModel232(gptr<void> self, float dt, uint32_t offset, bool scaled)
    {
        const uint32_t block = self.addr + 0x60u;
        bool queue = false;
        {
            ::ga2::GuestFrame frame(0x20u);
            w114::save(frame, 0x00u, w114::kS0);
            w114::save(frame, 0x08u, w114::kS1);
            saveF20_232(frame, 0x18u);
            w114::save(frame, 0x10u, w114::kRa);
            sceVu0UnitMatrix(gptr<float>(at<uint32_t>(block + 4u) + 0x10u));
            const uint32_t model = at<uint32_t>(block + 4u);
            uint32_t source;
            if (scaled)
            {
                const uint32_t scale = at<uint32_t>(block + 0x20u);
                const uint32_t other = at<uint32_t>(block + 8u);
                at<uint32_t>(model + 0x10u) = scale;
                at<uint32_t>(model + 0x38u) = scale;
                source = other + offset;
                at<uint32_t>(model + 0x24u) = scale;
            }
            else
                source = at<uint32_t>(block + 8u) + offset;
            placeAt232(model, block, source);
            EffectModelAnimUpdate(gptr<void>(model), dt);
            Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(block + 4u)));
            queue = over232(block);
        }
        if (queue)
            Common_QueueTreeOfWord30_C00090(self);
    }
}

// orig zettai 0x0019e1c0, mugen-1 0x001abf28, mugen-2 0x0019fc60, eigou-1 0x001b14c8, eigou-2 0x001acab0; cluster C02505
// When over, the clump animation gets time 0.0 and word 1.
void Game_UpdateCopiedModel_C02505(gptr<void> self, float dt)
{
    copyMatrixModel232(self, dt, 0u, 1u);
}

// orig zettai 0x0019e628, mugen-1 0x001ac390, mugen-2 0x001a00c8, eigou-1 0x001b1930, eigou-2 0x001acf18; cluster C02511
// When over, the clump animation gets time 1.0 and word 0.
void Game_UpdateCopiedModel_C02511(gptr<void> self, float dt)
{
    copyMatrixModel232(self, dt, 0x3f800000u, 0u);
}

// orig zettai 0x0019ea90, mugen-1 0x001ac7f8, mugen-2 0x001a0530, eigou-1 0x001b1d98, eigou-2 0x001ad380; cluster C02517
// When over, the clump animation gets time 0.5 and word 1.
void Game_UpdateCopiedModel_C02517(gptr<void> self, float dt)
{
    copyMatrixModel232(self, dt, 0x3f000000u, 1u);
}

// orig zettai 0x0019a230, mugen-1 0x001a7f08, mugen-2 0x0019bcd0, eigou-1 0x001ad4a8, eigou-2 0x001a8a90; cluster C02440
// Unit matrix and position block +0x10..+0x18 (self+0x70), then the animation; a finished model queues self (tail call). Not
// on zettai and mugen-2, dt is first divided by the float block+0x20. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_UpdateModelTask_C02440(gptr<void> self, float dt)
{
    const uint32_t block = self.addr + 0x60u;
    bool queue = false;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
#if !GA2_FAMILY_IS(A)
        dt = ::ga2::fdivS(dt, at<float>(block + 0x20u));
#endif
        t213vu::identity(at<uint32_t>(block + 4u) + 0x10u);
        const uint32_t model = at<uint32_t>(block + 4u);
        for (uint32_t i = 0; i < 3u; ++i)
            at<uint32_t>(model + 0x40u + 4u * i) = at<uint32_t>(block + 0x10u + 4u * i);
        EffectModelAnimUpdate(gptr<void>(model), dt);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(block + 4u)));
        queue = over232(block);
    }
    if (queue)
        Common_QueueTreeOfWord30_C00090(self);
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x001b96f0, mugen-2 0x001bb190; cluster C07119
// The position block is +0x180 of the object at self+0x68.
void Game_UpdatePlacedModel_C07119(gptr<void> self, float dt)
{
    placedModel232(self, dt, 0x180u, false);
}

// orig zettai 0x001b9ad0, mugen-2 0x001bb570; cluster C07125
// The same code as C07119.
void Game_UpdatePlacedModel_C07125(gptr<void> self, float dt)
{
    placedModel232(self, dt, 0x180u, false);
}
#else
// orig mugen-1 0x001d5840, eigou-1 0x001dd030, eigou-2 0x001d63d8; cluster C03105
// Position block +0x190, with block+0x20 (self+0x80) as the model's diagonal scale.
void Game_UpdateScaledPlacedModel_C03105(gptr<void> self, float dt)
{
    placedModel232(self, dt, 0x190u, true);
}

// orig mugen-1 0x001d5f58, eigou-1 0x001dd748, eigou-2 0x001d6af0; cluster C03115
// Position block +0x190, unit scale.
void Game_UpdatePlacedModel_C03115(gptr<void> self, float dt)
{
    placedModel232(self, dt, 0x190u, false);
}
#endif
GA2_END_DISC_NS
