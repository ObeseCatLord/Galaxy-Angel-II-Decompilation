// t222: the update of a model task on the zettai engine (C06972).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::load128;
using ::ga2::store;
using ::ga2::store128;
namespace vu = ::ga2::vu0;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
    void copyMatrix222(uint32_t to, uint32_t from) // four lq, then four sq
    {
        const __m128i row0 = load128(from), row1 = load128(from + 0x10u), row2 = load128(from + 0x20u),
                      row3 = load128(from + 0x30u);
        store128(to, row0);
        store128(to + 0x10u, row1);
        store128(to + 0x20u, row2);
        store128(to + 0x30u, row3);
    }

    void identity222m(uint32_t to)
    {
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
        const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
        const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::sqc2(to + 0x30u, vf4);
        vu::sqc2(to + 0x20u, vf5);
        vu::sqc2(to + 0x10u, vf6);
        vu::sqc2(to, vf7);
    }

    // rows := each row of `rows` through the matrix at `matrix` (vf4..vf7 loaded once)
    void transformRows222(uint32_t matrix, uint32_t rows)
    {
        const vu::Vec vf4 = vu::lqc2(matrix), vf5 = vu::lqc2(matrix + 0x10u), vf6 = vu::lqc2(matrix + 0x20u),
                      vf7 = vu::lqc2(matrix + 0x30u);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const vu::Vec vf8 = vu::lqc2(rows + 0x10u * i);
            vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), vf4, vu::bc<0>(vf8));
            acc = vu::madda<vu::XYZW>(acc, vf5, vu::bc<1>(vf8));
            acc = vu::madda<vu::XYZW>(acc, vf6, vu::bc<2>(vf8));
            const vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, vf7, vu::bc<3>(vf8));
            vu::setAcc(acc);
            vu::set(8, vf8);
            vu::set(9, vf9);
            vu::sqc2(rows + 0x10u * i, vf9);
        }
    }
}

// orig zettai 0x00196798, mugen-2 0x00198238; cluster C06972
// Descriptive name: with the game's mode word +0x708 clear, only counts the delay at +0xb0 down. Else places the model
// at +0x64 (block +0x60): the matrix pointed to by +0x68, else the parent at +0x6c's position under the block's matrix
// (+0x70), else the block's matrix itself; then advances the model by dt and queues the object once the model has ended.
// Frame 0x60: the matrix at +0, s0 +0x40, s1 +0x48, ra +0x50, f20 +0x58.
void Game_UpdateModelTask_C06972(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x60u);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const uint32_t sp = frame.addr(), object = self.addr, block = object + 0x60u;
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x48u, w114::kS1);
    store<float>(sp + 0x58u, ctx->f[20]);
    w114::save(frame, 0x50u, w114::kRa);

    if (load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t222) + 0x708u) == 0u)
    {
        const float delay = load<float>(block + 0x50u);
        if (0.0f < delay)
        {
            store<float>(block + 0x50u, delay - dt);
            return;
        }
    }
    uint32_t model = load<uint32_t>(block + 4u);
    identity222m(model + 0x10u);
    const uint32_t follow = load<uint32_t>(block + 8u);
    if (follow != 0u)
        copyMatrix222(load<uint32_t>(block + 4u) + 0x10u, follow);
    else if (load<uint32_t>(block + 0xcu) == 0u)
        copyMatrix222(load<uint32_t>(block + 4u) + 0x10u, block + 0x10u);
    else
    {
        const uint32_t mode = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_Game_t222)));
        store<uint32_t>(block + 0x54u, mode);
        if (mode == 0u)
        {
            model = load<uint32_t>(block + 4u);
            const float small = ::ga2::floatFromBits(0x3a83126eu);
            store<float>(model + 0x38u, small);
            store<float>(model + 0x10u, small);
            store<float>(model + 0x24u, small);
        }
        copyMatrix222(sp, block + 0x10u);
        vu::sqc2(sp + 0x30u, vu::reg(0));
        model = load<uint32_t>(block + 4u);
        store<float>(sp + 0x3cu, 1.0f);
        transformRows222(sp, model + 0x10u);
        const uint32_t to = load<uint32_t>(block + 4u) + 0x40u;
        const uint32_t from = load<uint32_t>(block + 0xcu) + 0x180u;
        store128(to, load128(from));
        if (load<uint32_t>(block + 0x54u) == 0u)
        {
            model = load<uint32_t>(block + 4u);
            const float small = ::ga2::floatFromBits(0x3a83126eu);
            const float x = load<float>(model + 0x40u);
            const float z = load<float>(model + 0x48u);
            store<uint32_t>(model + 0x44u, 0u);
            store<float>(model + 0x40u, x * small);
            store<float>(model + 0x48u, z * small);
        }
    }
    EffectModelAnimUpdate(gptr<void>(load<uint32_t>(block + 4u)), dt);
    Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(block + 4u)));
    if (Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(block + 4u) + 4u))) == 0u)
        Common_QueueTreeOfWord30_C00090(self);
}
#endif
GA2_END_DISC_NS
