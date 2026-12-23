// t224: per-frame updates of three effect model tasks (two clusters with the same code, one with a timer). The task's
// record at +0x60: +4 the model (matrix at +0x10), +8 the followed object. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t224.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "ga2/bits.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    namespace vu = ::ga2::vu0;

#if GA2_FAMILY_IS(A)
    constexpr uint32_t kPosition224 = 0x180u, kMatrix224 = 0x710u, kSlot224 = 0x624u, kClear224 = 0x364u;
#else
    constexpr uint32_t kPosition224 = 0x190u;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMatrix224 = 0x870u, kSlot224 = 0x764u, kClear224 = 0x3ecu;
#else
    constexpr uint32_t kMatrix224 = 0x780u, kSlot224 = 0x684u, kClear224 = 0x3bcu;
#endif
#endif

    // The word the model tasks test: +0x448 of the owner object (a call of Game_GetWord448) on zettai and mugen-2,
    // inlined with +0x450 on mugen-1 and eigou-2 and +0x4f0 on eigou-1.
    uint32_t ownerWord224()
    {
        const uint32_t owner = load<uint32_t>(kData_Ptr_EffectOwner_t224);
#if GA2_FAMILY_IS(A)
        return Game_GetWord448(gptr<void>(owner));
#elif GA2_DISC_IS(EIGOU_1)
        return load<uint32_t>(owner + 0x4f0u);
#else
        return load<uint32_t>(owner + 0x450u);
#endif
    }

    void identity224(uint32_t matrix)
    {
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
        const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
        const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
        vu::sqc2(matrix + 0x30u, vf4);
        vu::sqc2(matrix + 0x20u, vf5);
        vu::sqc2(matrix + 0x10u, vf6);
        vu::sqc2(matrix, vf7);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
    }

    // The matrix at `target` times the one at `other`, row by row, in place.
    void multiply224(uint32_t target, uint32_t other)
    {
        vu::Vec rows[4];
        for (uint32_t i = 0u; i < 4u; ++i)
        {
            rows[i] = vu::lqc2(target + 0x10u * i);
            vu::set(4u + i, rows[i]);
        }
        for (uint32_t i = 0u; i < 4u; ++i)
        {
            const vu::Vec vf8 = vu::lqc2(other + 0x10u * i);
            vu::set(8, vf8);
            vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), rows[0], vu::bc<0>(vf8));
            acc = vu::madda<vu::XYZW>(acc, rows[1], vu::bc<1>(vf8));
            acc = vu::madda<vu::XYZW>(acc, rows[2], vu::bc<2>(vf8));
            const vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, rows[3], vu::bc<3>(vf8));
            vu::setAcc(acc);
            vu::set(9, vf9);
            vu::sqc2(target + 0x10u * i, vf9);
        }
    }

    // A thousandth of the identity at the followed object's x and z (y 0).
    void placeSmall224(uint32_t slots)
    {
        const uint32_t model = load<uint32_t>(slots + 4u);
        const uint32_t followed = load<uint32_t>(slots + 8u);
        const float scale = ::ga2::floatFromBits(0x3a83126eu);
        store<float>(model + 0x10u, scale);
        store<float>(model + 0x24u, scale);
        const uint32_t place = followed + kPosition224;
        store<float>(model + 0x38u, scale);
        const float x = load<float>(place);
        store<uint32_t>(model + 0x44u, 0u);
        store<float>(model + 0x40u, x * scale);
        const float z = load<float>(place + 8u);
        store<float>(model + 0x48u, z * scale);
    }

    void copyPlace224(uint32_t model, uint32_t place)
    {
        store<uint32_t>(model + 0x40u, load<uint32_t>(place));
        store<uint32_t>(model + 0x44u, load<uint32_t>(place + 4u));
        store<uint32_t>(model + 0x48u, load<uint32_t>(place + 8u));
    }

    // Advances the model and its frames; true when the clump's bit 0 is still set.
    bool advanceModel224(uint32_t slots)
    {
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(slots + 4u)));
        const uint32_t clump = load<uint32_t>(load<uint32_t>(slots + 4u) + 4u);
        return Axl_GetBit0OfWord0(gptr<void>(clump)) != 0u;
    }

    // The body of the two clusters: the model sits under the followed object's matrix, or small at its position while
    // the owner word is 0 (kept at +0xc).
    void updateAttached224(gptr<void> self, float dt)
    {
        {
            ::ga2::GuestFrame frame(0x20u);
            w114::save(frame, 0x00u, w114::kS0);
            w114::save(frame, 0x08u, w114::kS1);
#if GA2_FAMILY_IS(A)
            store<uint32_t>(frame.addr() + 0x18u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
#endif
            w114::save(frame, 0x10u, w114::kRa);
            const uint32_t slots = self.addr + 0x60u;
            identity224(load<uint32_t>(slots + 4u) + 0x10u);
            const uint32_t word = ownerWord224();
            store<uint32_t>(slots + 0xcu, word);
            if (word == 0u)
                placeSmall224(slots);
            else
            {
                const uint32_t matrix = load<uint32_t>(slots + 4u) + 0x10u;
                multiply224(matrix, load<uint32_t>(slots + 8u) + kMatrix224);
                const uint32_t place = load<uint32_t>(slots + 8u) + kPosition224;
                copyPlace224(load<uint32_t>(slots + 4u), place);
            }
            EffectModelAnimUpdate(gptr<void>(load<uint32_t>(slots + 4u)), dt);
            if (advanceModel224(slots))
                return;
        }
        // the tail call, after the epilogue
        Common_QueueTreeOfWord30_C00090(self);
    }
}

// orig zettai 0x0019c640, mugen-1 0x001aa408, mugen-2 0x0019e0e0, eigou-1 0x001af9a8, eigou-2 0x001aaf90; cluster C02477
// Per frame: identity matrix; with the owner word 0 the model is a thousandth of its size at the followed object, else it
// takes the object's matrix (+0x710, +0x780 or +0x870) and position; advance, and queue the task once the clump's bit 0
// is clear.
void Game_UpdateAttachedModel_C02477(gptr<void> self, float dt)
{
    updateAttached224(self, dt);
}

// orig zettai 0x0019ccd0, mugen-1 0x001aaa70, mugen-2 0x0019e770, eigou-1 0x001b0010, eigou-2 0x001ab5f8; cluster C02483
// The same code as C02477 for a second task class.
void Game_UpdateAttachedModel_C02483(gptr<void> self, float dt)
{
    updateAttached224(self, dt);
}

// orig zettai 0x0019d368, mugen-1 0x001ab0e0, mugen-2 0x0019ee08, eigou-1 0x001b0680, eigou-2 0x001abc68; cluster C02489
// Per frame: the time at +0x6c grows by dt. From 0.5 on, when the object the followed one gives through its vtable slot
// +0x60 is set, that object's first word and the followed object's flag word are cleared. Then the model as in C02477
// (without the matrix), the owner word kept at +0x70.
void Game_UpdateTimedModel_C02489(gptr<void> self, float dt)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        store<uint32_t>(frame.addr() + 0x18u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t slots = self.addr + 0x60u;
        const float time = load<float>(slots + 0xcu) + dt;
        store<float>(slots + 0xcu, time);
        if (0.5f <= time)
        {
            const auto part = [&]()
            {
                const uint32_t holder = load<uint32_t>(load<uint32_t>(slots + 8u) + kSlot224);
                const uint32_t slot = load<uint32_t>(holder) + 0x60u;
                const uint32_t adjusted = holder + static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(slot)));
                return ::ga2::call<uint32_t(uint32_t)>(load<uint32_t>(slot + 4u), adjusted);
            };
            if (load<uint32_t>(part()) != 0u)
            {
                const uint32_t target = part();
                const uint32_t followed = load<uint32_t>(slots + 8u);
                store<uint32_t>(target, 0u);
                store<uint32_t>(followed + kClear224, 0u);
            }
        }
        identity224(load<uint32_t>(slots + 4u) + 0x10u);
        const uint32_t word = ownerWord224();
        store<uint32_t>(slots + 0x10u, word);
        if (word == 0u)
            placeSmall224(slots);
        else
        {
            const uint32_t place = load<uint32_t>(slots + 8u) + kPosition224;
            copyPlace224(load<uint32_t>(slots + 4u), place);
        }
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(slots + 4u)), dt);
        if (advanceModel224(slots))
            return;
    }
    Common_QueueTreeOfWord30_C00090(self);
}
GA2_END_DISC_NS
