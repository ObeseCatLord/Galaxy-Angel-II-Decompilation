// A unit's per-frame aim: the nearest vertex of its own shape to the leader and the choice of the next target (t203).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

#if !GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    namespace vu0 = ::ga2::vu0;

#if GA2_FAMILY_IS(A)
    struct Layout203
    {
        static constexpr uint32_t leader = 0x2fcu, state = 0x5ecu, model = 0x970u, fixed = 0xaccu, chosen = 0x974u,
                                  matrix = 0x710u, position = 0x180u, vertices = 0x980u, point = 0xa80u,
                                  owner = 0x2fcu, range = 0x260u, alive = 0x364u, health = 0x1d0u, marked = 0x368u,
                                  order = 0x2f4u;
        static constexpr int32_t vertexCount = 9;
    };
#else
    struct Layout203
    {
        static constexpr uint32_t leader = 0x340u, state = 0x648u, model = 0xa50u, fixed = 0xc9cu, chosen = 0xa54u,
                                  matrix = 0x780u, position = 0x190u, vertices = 0xa60u, point = 0xb60u,
                                  owner = 0x340u, range = 0x2a0u, alive = 0x3bcu, health = 0x204u, marked = 0x3c4u,
                                  order = 0x334u;
        static constexpr int32_t vertexCount = 8;
    };
#endif
    using L203 = Layout203;

    // vertex `index` of the shape, turned by the unit's matrix (vf4..vf7, vf8), to `out` (vf9), then moved by the unit's
    // position (vf4, vf5).
    void place203(uint32_t self, uint32_t vertex, uint32_t out)
    {
        for (unsigned row = 0; row < 4u; ++row)
            vu0::set(4u + row, vu0::lqc2(self + L203::matrix + 0x10u * row));
        const vu0::Vec v = vu0::lqc2(vertex);
        vu0::set(8, v);
        vu0::Vec acc = vu0::mula<vu0::XYZW>(vu0::acc(), vu0::reg(4), vu0::bc<0>(v));
        acc = vu0::madda<vu0::XYZW>(acc, vu0::reg(5), vu0::bc<1>(v));
        acc = vu0::madda<vu0::XYZW>(acc, vu0::reg(6), vu0::bc<2>(v));
        vu0::setAcc(acc);
        vu0::set(9, vu0::madd<vu0::XYZW>(vu0::reg(9), acc, vu0::reg(7), vu0::bc<3>(v)));
        vu0::sqc2(out, vu0::reg(9));
        vu0::set(4, vu0::lqc2(out));
        vu0::set(5, vu0::lqc2(self + L203::position));
        vu0::set(4, vu0::add<vu0::XYZW>(vu0::reg(4), vu0::reg(4), vu0::reg(5)));
        vu0::sqc2(out, vu0::reg(4));
    }

    // The squared xyz distance of the points at `a` and `b` (vf4, vf5).
    float distance203(uint32_t a, uint32_t b)
    {
        vu0::set(4, vu0::lqc2(a));
        vu0::set(5, vu0::lqc2(b));
        vu0::set(5, vu0::sub<vu0::XYZ>(vu0::reg(5), vu0::reg(4), vu0::reg(5)));
        vu0::set(5, vu0::mul<vu0::XYZ>(vu0::reg(5), vu0::reg(5), vu0::reg(5)));
        vu0::set(5, vu0::add<vu0::X>(vu0::reg(5), vu0::reg(5), vu0::bc<1>(vu0::reg(5))));
        vu0::set(5, vu0::add<vu0::X>(vu0::reg(5), vu0::reg(5), vu0::bc<2>(vu0::reg(5))));
        return vu0::lane<0>(vu0::reg(5));
    }

    uint32_t game203() { return load<uint32_t>(kData_Ptr_Game_t203); }
    uint32_t record203(uint32_t index)
    {
#if GA2_FAMILY_IS(A)
        return Game_GetTableWord174(gptr<void>(game203()), static_cast<int32_t>(index));
#else
        return Game_GetTableWord178(gptr<void>(game203()), static_cast<int32_t>(index));
#endif
    }
    int32_t allowed203(uint32_t self, uint32_t index)
    {
#if GA2_FAMILY_IS(A)
        return Game_CheckRange168Transition(gptr<void>(self), static_cast<int32_t>(index));
#else
        return Game_IsSlotFlagA(gptr<void>(self), static_cast<int32_t>(index));
#endif
    }

    // While the unit leads and its sequence is below 7: updates the model and finds the vertex of the unit's shape that
    // is nearest to the leader, or places the stored one when the choice is fixed. Returns the sequence word after.
    void trackShape203(uint32_t self, uint32_t leader, uint32_t stack, float dt)
    {
        Common_UpdateModelMotion_C00398(gptr<void>(load<uint32_t>(self + L203::model)), dt);
        uint32_t chosen;
        if (load<uint32_t>(leader + L203::fixed) == 0u)
        {
            store<uint32_t>(self + L203::chosen, 0u);
            for (int32_t i = 0; i < L203::vertexCount; ++i)
            {
                const uint32_t out = stack + 0x10u * static_cast<uint32_t>(i);
                place203(self, self + L203::vertices + 0x10u * static_cast<uint32_t>(i), out);
                chosen = load<uint32_t>(self + L203::chosen);
                const float best = distance203(stack + (chosen << 4), leader + L203::position);
                const float here = distance203(out, leader + L203::position);
                if (!(best < here))
                    chosen = static_cast<uint32_t>(i);
                store<uint32_t>(self + L203::chosen, chosen);
                if (i + 1 < L203::vertexCount)
                    ::ga2::abi::spin(42u);
            }
            chosen = load<uint32_t>(self + L203::chosen);
            ::ga2::store128(self + L203::point, ::ga2::load128(stack + (chosen << 4)));
        }
        else
        {
            chosen = load<uint32_t>(self + L203::chosen);
            place203(self, self + (chosen << 4) + L203::vertices, stack + 0x80u);
            ::ga2::store128(self + L203::point, ::ga2::load128(stack + 0x80u));
        }
    }
}

// orig zettai 0x0017cf58, mugen-1 0x001878f0, mugen-2 0x0017e9f8, eigou-2 0x00188410; cluster C06881
// Per-frame aim of a unit. The leader of its group, while the group's sequence is below 7, updates its model and keeps the
// point of its shape nearest to the group leader. A follower of a group whose sequence is 7 or more picks the next target
// among the game's units: the nearest marked one and the nearest other one within its range (1e10 when the range is 0),
// the unmarked first. Zettai/mugen-2 end by copying two words of the object at +0x650; mugen-1/eigou-2 use another layout,
// take the group from the game's own index, scan up to the game's count and end with the unit's virtual call (slot at
// vtable +0x38). Frame 0xf0: the points +0..+0x8f, s0..s7 +0x90.., ra, f20..f22.
void Game_UpdateUnitAim_C06881(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0xf0u);
    const auto saveReg = [&frame](uint32_t off, unsigned number) { w114::save(frame, off, number); };
    const auto saveF = [&frame](uint32_t off, unsigned number) {
        store<float>(frame.addr() + off, ::ga2::g_env.ctx->f[number]);
    };
#if GA2_FAMILY_IS(A)
    saveReg(0x98u, w114::kS1);
    saveReg(0xa8u, w114::kS3);
    saveF(0xd0u, 20u);
    saveReg(0x90u, w114::kS0);
    saveReg(0xa0u, w114::kS2);
    saveReg(0xb0u, w114::kS4);
    saveReg(0xb8u, w114::kS5);
    saveReg(0xc0u, 22u);
    saveReg(0xc8u, w114::kRa);
    saveF(0xe0u, 22u);
    saveF(0xd8u, 21u);
#else
    saveReg(0x90u, w114::kS0);
    saveReg(0x98u, w114::kS1);
    saveF(0xd8u, 20u);
    saveReg(0xa0u, w114::kS2);
    saveReg(0xa8u, w114::kS3);
    saveReg(0xb0u, w114::kS4);
    saveReg(0xb8u, w114::kS5);
    saveReg(0xc0u, 22u);
    saveReg(0xc8u, 23u);
    saveReg(0xd0u, w114::kRa);
    saveF(0xe8u, 22u);
    saveF(0xe0u, 21u);
#endif
    const uint32_t unit = self.addr;
#if GA2_FAMILY_IS(A)
    const uint32_t group = Game_GetTableWord174(gptr<void>(game203()),
                                                static_cast<int32_t>(load<uint32_t>(game203() + 0x544u)));
#else
    uint32_t group = 0u;
    {
        const uint32_t game = game203();
        const int32_t index = load<int32_t>(game + 0x554u);
        if (index > 0)
            group = Game_GetTableWord178(gptr<void>(game), index);
    }
    if (group != 0u)
#endif
    {
        // the sequence word is read before the model update and again after it
        int32_t sequence = load<int32_t>(group + L203::state);
        if (unit == load<uint32_t>(group + L203::leader) && sequence < 7)
        {
            trackShape203(unit, group, frame.addr(), dt);
            sequence = load<int32_t>(group + L203::state);
        }
        if (sequence >= 7 && unit != load<uint32_t>(group + L203::leader) &&
            load<uint32_t>(unit + L203::owner) == group)
        {
            const float range = load<float>(unit + L203::range);
            float reach = ::ga2::floatFromBits(0x501502f8u);
            if (!(range == 0.0f))
                reach = range * range;
            float markedBest = reach, otherBest = reach;
            uint32_t marked = 0u, other = 0u;
#if GA2_FAMILY_IS(A)
            constexpr int32_t last = 79;
#else
            const int32_t last = load<int32_t>(game203() + 0x2b8u);
#endif
            for (int32_t i = 0; i <= last; ++i)
            {
                const uint32_t index = static_cast<uint32_t>(i);
                if (record203(index) != 0u && load<uint32_t>(record203(index) + L203::alive) != 0u &&
                    load<int32_t>(record203(index) + L203::health) > 0 && allowed203(unit, index) != 0 &&
                    record203(index) != group)
                {
                    const uint32_t candidate = record203(index);
                    const float distance = distance203(unit + L203::position, candidate + L203::position);
                    if (load<uint32_t>(candidate + L203::marked) != 0u && distance < markedBest)
                    {
                        markedBest = distance;
                        marked = index;
                    }
                    else if (distance < otherBest)
                    {
                        otherBest = distance;
                        other = index;
                    }
                }
                if (i < last)
                    ::ga2::abi::spin();
            }
            const auto take = [unit](uint32_t index) {
                Game_StoreTableWordIfRecordActive(gptr<void>(unit), static_cast<int32_t>(index));
                store<uint32_t>(unit + L203::order, 2u);
            };
            if (otherBest < reach - 1.0f && allowed203(unit, other) != 0)
                take(other);
            else if (markedBest < reach - 1.0f && allowed203(unit, marked) != 0)
                take(marked);
        }
    }
#if GA2_FAMILY_IS(A)
    const gptr<void> link(unit + 0x650u);
    store<uint32_t>(unit + 0x1ccu, Game_GetWord90ViaLink14(link));
    store<uint32_t>(unit + 0x1d0u, Game_GetWord8CViaLink14(link));
#else
    const uint32_t slot = load<uint32_t>(unit + 8u) + 0x38u;
    const int32_t adjust = load<int16_t>(slot);
    const uint32_t function = load<uint32_t>(slot + 4u);
    ::ga2::call<void(gptr<void>)>(function, gptr<void>(unit + static_cast<uint32_t>(adjust)));
#endif
}
GA2_END_DISC_NS
#endif
