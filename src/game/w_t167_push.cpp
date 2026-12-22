// Wave t167, game: the per-frame push apart of an object against the other objects of the global manager (VU0 macro mode).
// C06894 (zettai, mugen-2) and C02151 (mugen-1, eigou-2, eigou-1) are the same routine over three object layouts.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::gptr;

    uint32_t load167(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    void store167(uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); }
    float loadF167(uint32_t address) { return ::ga2::load<float>(address); }
    void storeF167(uint32_t address, float value) { ::ga2::store<float>(address, value); }
    float bits167(uint32_t bits) { return __builtin_bit_cast(float, bits); }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kEnable = 0u, kScale = 0x7f0u, kDirection = 0x190u, kRank = 0x1a8u, kHit = 0x248u, kReach = 0x210u,
                       kPosition = 0x180u, kPresent = 0x364u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kEnable = 0x39cu, kScale = 0x968u, kDirection = 0x1a0u, kRank = 0x1b8u, kHit = 0x290u, kReach = 0x258u,
                       kPosition = 0x190u, kCount = 0x308u, kSpeed = 0x634u;
#else
    constexpr uint32_t kEnable = 0x37cu, kScale = 0x860u, kDirection = 0x1a0u, kRank = 0x1b8u, kHit = 0x284u, kReach = 0x24cu,
                       kPosition = 0x190u, kCount = 0x2b8u, kSpeed = 0x588u, kPresent = 0x3bcu;
#endif

    // lqc2 vf4, 0(a); lqc2 vf5, 0(b); the dot product of the xyz into vf4x; qmfc2 t9, vf4
    float dot167(uint32_t a, uint32_t b)
    {
        vu::Vec vf4 = vu::lqc2(a);
        const vu::Vec vf5 = vu::lqc2(b);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        return vu::lane<vu::x>(vf4);
    }

    // lqc2 vf4, 0(address) .. vmulq.xyz vf6, vf4, Q; sqc2 vf6, 0(address): the xyz divided by the length, w = 0
    void normalise167(uint32_t address)
    {
        const vu::Vec vf4 = vu::lqc2(address);
        vu::Vec vf5 = t35vu::squaredLength(vu::reg(5), vf4);
        vu::Vec vf6 = vu::reg(6);
        t35vu::normalise(vf4, vf5, vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::sqc2(address, vf6);
    }

    // lqc2 vf4, 0(a); lqc2 vf5, 0(b); op(vf4, vf4, vf5) on the lanes D; sqc2 vf4, 0(destination)
    template <unsigned D, bool Subtract>
    void combine167(uint32_t a, uint32_t b, uint32_t destination)
    {
        vu::Vec vf4 = vu::lqc2(a);
        const vu::Vec vf5 = vu::lqc2(b);
        if constexpr (Subtract)
            vf4 = vu::sub<D>(vf4, vf4, vf5);
        else
            vf4 = vu::add<D>(vf4, vf4, vf5);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(destination, vf4);
    }

    // vopmula.xyz ACC, vf4, vf5; vopmsub.xyz vf4, vf5, vf4; sqc2 vf4, 0(destination)
    void cross167(uint32_t first, uint32_t second, uint32_t destination)
    {
        vu::Vec vf4 = vu::lqc2(first);
        const vu::Vec vf5 = vu::lqc2(second);
        const vu::Vec acc = vu::opmula(vu::acc(), vf4, vf5);
        vf4 = vu::opmsub(vf4, acc, vf5, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setAcc(acc);
        vu::sqc2(destination, vf4);
    }

    // vf4 = vf4 * s on every lane, through mfc1 t9 / qmtc2 t9, vf5; lqc2 vf4, 0(source) comes first
    void scale167(uint32_t source, float s, uint32_t destination)
    {
        vu::Vec vf4 = vu::lqc2(source);
        const vu::Vec vf5 = t35vu::mfc1Qmtc2(25, s);
        vf4 = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<vu::x>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(destination, vf4);
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    float size167(uint32_t object)
    {
        float size = Game_GetFloatByRange168(gptr<void>(object));
        if (Game_RangeBaseOfWord168(gptr<void>(object)) == 10 || Game_RangeBaseOfWord168(gptr<void>(object)) == 0)
            size = size * loadF167(object + kScale);
        return size;
    }
    void centre167(uint32_t object, uint32_t out) { Game_ComputeObjectPointByRange(gptr<void>(object), gptr<void>(out)); }
    int32_t busy167(uint32_t object) { return Game_IsStateInPrimaryRanges_C06840(gptr<void>(object)); }
    uint32_t entry167(uint32_t manager, uint32_t index)
    {
        return Game_GetTableWord174(gptr<void>(manager), static_cast<int32_t>(index));
    }
#else
    float size167(uint32_t object)
    {
        float size = Game_GetFloatByState16C(gptr<void>(object));
        if (Game_IsWord16COneOrConst(gptr<void>(object)) == 0u)
            size = size * loadF167(object + kScale);
        return size;
    }
    void centre167(uint32_t object, uint32_t out) { Game_ComputeObjectPoint(gptr<void>(object), gptr<void>(out)); }
    int32_t busy167(uint32_t object) { return static_cast<int32_t>(Game_IsWord16COneOrConst(gptr<void>(object))); }
    uint32_t entry167(uint32_t manager, uint32_t index)
    {
#if GA2_DISC_IS(EIGOU_1)
        return Game_GetTableWord174(gptr<void>(manager), static_cast<int32_t>(index));
#else
        return Game_GetTableWord178(gptr<void>(manager), static_cast<int32_t>(index));
#endif
    }
#endif

    // The other object of slot `index`, or 0 when the slot is skipped.
    uint32_t candidate167(uint32_t self, uint32_t indexAt)
    {
        const uint32_t index = load167(indexAt);
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t other = entry167(load167(kData_Ptr_C02633), index);
        if (other == 0u || load167(other + 0x3ecu) == 0u || static_cast<int32_t>(load167(other + 0x208u)) <= 0 ||
            load167(self + 0x168u) == load167(indexAt))
            return 0u;
        return other;
#else
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        if (load167(self + 0x168u) == index)
            return 0u;
#endif
        if (entry167(load167(kData_Ptr_C02633), index) == 0u)
            return 0u;
        if (load167(entry167(load167(kData_Ptr_C02633), load167(indexAt)) + kPresent) == 0u)
            return 0u;
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        if (load167(self + 0x168u) == load167(indexAt))
            return 0u;
#endif
        return entry167(load167(kData_Ptr_C02633), load167(indexAt));
#endif
    }

    // self (size f23) against other: when they are within reach, self is moved off the other one.
    void against167(uint32_t self, uint32_t other, uint32_t sp, float selfSize, float dt)
    {
        const float otherSize = size167(other);
        const uint32_t mine = sp, theirs = sp + 0x10u, direction = sp + 0x20u, push = sp + 0x30u, sum = sp + 0x40u,
                       quaternion = sp + 0x50u, matrix = sp + 0x60u, axis = sp + 0xa0u, fallback = sp + 0xb0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        (void)Libc_memset(gptr<void>(mine), 0, 0x10u);
        (void)Libc_memset(gptr<void>(theirs), 0, 0x10u);
        (void)Libc_memset(gptr<void>(direction), 0, 0x10u);
#endif
        centre167(self, mine);
        centre167(other, theirs);

        // the distance of the two centres
        {
            const vu::Vec vf4 = vu::lqc2(mine);
            vu::Vec vf5 = vu::lqc2(theirs);
            vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
            vf5 = t35vu::squaredLength(vf5, vf5);
            vu::set(4, vf4);
            vu::set(5, vf5);
            vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
        }
        const float distance = vu::q();
        float reach = selfSize + otherSize;
        reach = reach + reach;
        if (reach < distance)
            return;

        combine167<vu::XYZW, true>(theirs, mine, direction);
        normalise167(direction);

        bool yields = true; // whether self is the one to be moved
        const uint32_t facing = self + kDirection;
        const float ahead = dot167(direction, facing);
        bool check = !(0.0f <= ahead);
        if (!check && loadF167(self + kRank) == 0.0f)
            check = Game_GetSlotResult(gptr<void>(self)) == 0u;
        if (check)
            yields = busy167(other) == 0 && dot167(direction, other + kDirection) < 0.0f &&
                     loadF167(self + kRank) < loadF167(other + kRank);

        if (yields)
        {
            bool near;
            if (busy167(self) != 0 && busy167(other) != 0)
            {
                const float mineRank = loadF167(self + kRank);
                near = loadF167(other + kRank) < mineRank;
            }
            else
                near = selfSize <= otherSize;
            if (near)
            {
                float margin;
                // the marked large arm branches past the mul.s: its size is not scaled by dt
                if (load167(self + kHit) != 0u && 200.0f < selfSize)
                    margin = selfSize;
                else
                    margin = loadF167(self + kReach) * dt;
                margin = otherSize + margin;
                if (distance <= margin)
                {
                    store167(self + kHit, 1u);
                    const uint32_t position = self + kPosition;
                    combine167<vu::XYZW, true>(position, theirs, push);
                    normalise167(push);
                    float along = dot167(push, facing);
                    if (1.0f <= along)
                        along = 1.0f;
                    else if (along <= -1.0f)
                        along = -1.0f;
                    if (along < 0.0f)
                    {
                        Axl_QuatIdentity(gptr<float>(quaternion));
                        t35vu::makeIdentity(matrix);
                        float angle = Libc_acosf_C05483(along) - bits167(0x3fc90fdau);
                        cross167(push, facing, axis);
                        {
                            vu::Vec vf4 = vu::lqc2(axis);
                            vf4 = t35vu::squaredLength(vf4, vf4);
                            vu::set(4, vf4);
                            vu::setQ(vu::sqrt(vu::lane<vu::x>(vf4)));
                        }
                        const float length = vu::q();
                        t35vu::setGprLow(25, vu::bits(length));
                        if (length < bits167(0x38d1b717u))
                        {
                            (void)Libc_memset(gptr<void>(fallback), 0, 0x10u);
                            const float y = -loadF167(self + kDirection + 4u);
                            const float z = -loadF167(self + kDirection + 8u);
                            const float x = loadF167(facing);
                            storeF167(fallback + 8u, x);
                            storeF167(fallback, y);
                            storeF167(fallback + 4u, z);
                            cross167(facing, fallback, axis);
                        }
                        normalise167(axis);
#if GA2_DISC_IS(EIGOU_1)
                        if (load167(self + 0x3b4u) != 0u)
                        {
                            const float up = loadF167(axis + 4u);
                            if (!(up == 0.0f) && !(angle == 0.0f))
                            {
                                float sign = 1.0f;
                                storeF167(axis, 0.0f);
                                if (!(0.0f <= up))
                                    sign = -1.0f;
                                float turn = loadF167(self + 0x3b8u);
                                store167(axis + 8u, 0u);
                                turn = turn * sign;
                                storeF167(axis + 4u, sign);
                                const float zero = loadF167(axis + 8u);
                                if (turn < zero && angle < bits167(0x3c23d70au))
                                    angle = zero;
                                else
                                    storeF167(self + 0x3b8u, angle * loadF167(axis + 4u));
                            }
                        }
#endif
                        Axl_AxisAngleToQuat(gptr<float>(quaternion), gptr<float>(axis), angle);
                        Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quaternion));
                        t35vu::multiplyRows(push, matrix, push, 1);
                        combine167<vu::XYZW, false>(position, push, push);
                        combine167<vu::XYZW, true>(push, theirs, push);
                        normalise167(push);
                    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                    scale167(push, otherSize, push);
#else
                    float amount = loadF167(self + kRank) * otherSize;
                    const float speed = loadF167(load167(kData_Ptr_C02633) + kSpeed);
                    amount = ::ga2::fdivS(amount, selfSize);
                    amount = amount * speed;
                    scale167(push, amount, sum);
                    {
                        const vu::Vec vf4 = vu::lqc2(self + 0x1f0u);
                        const vu::Vec vf5 = vu::lqc2(sum);
                        const vu::Vec result = vu::add<vu::XYZ>(vf4, vf4, vf5);
                        vu::set(4, result);
                        vu::set(5, vf5);
                        vu::sqc2(self + 0x1f0u, result);
                    }
                    scale167(push, otherSize, push);
#endif
                    combine167<vu::XYZW, false>(push, theirs, sum);
                    for (uint32_t i = 0u; i < 3u; ++i)
                        storeF167(position + 4u * i, loadF167(sum + 4u * i));
                }
            }
        }

        // the mark of having been pushed is cleared once the other one is behind
        if (load167(self + kHit) == 0u)
            return;
        const float rank = loadF167(self + kRank);
        if (rank < loadF167(other + kRank) && 0.0f <= dot167(direction, other + kDirection))
        {
            store167(self + kHit, 0u);
            return;
        }
        if (rank == 0.0f)
            return;
        if (dot167(direction, self + kDirection) < 0.0f)
            store167(self + kHit, 0u);
    }

    void pushApart167(uint32_t self, float dt)
    {
        ::ga2::GuestFrame frame(0x150u);
        w114::save(frame, 0xd0, w114::kS0);
        w114::save(frame, 0xd8, w114::kS1);
        w114::save(frame, 0xe0, w114::kS2);
        w114::save(frame, 0xe8, w114::kS3);
        w114::save(frame, 0xf0, w114::kS4);
        w114::save(frame, 0xf8, w114::kS5);
        w114::save(frame, 0x100, 22u);
        w114::save(frame, 0x108, 23u);
        w114::save(frame, 0x110, 30u);
        w114::save(frame, 0x118, w114::kRa);
        const uint32_t sp = frame.addr();
        for (unsigned i = 0u; i < 5u; ++i)
            storeF167(sp + 0x120u + 8u * i, ::ga2::g_env.ctx->f[20u + i]);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const float selfSize = size167(self);
        const uint32_t indexAt = sp + 0xc0u;
        store167(indexAt, 0u);
        uint32_t next = 0u;
        do
        {
            const uint32_t other = candidate167(self, indexAt);
            if (other != 0u)
                against167(self, other, sp, selfSize, dt);
            next = load167(indexAt) + 1u;
            store167(indexAt, next);
        } while (static_cast<int32_t>(next) < 0x50);
#else
        float selfSize = Game_GetFloatByState16C(gptr<void>(self));
        if (load167(self + kEnable) == 0u)
            return;
        if (Game_IsWord16COneOrConst(gptr<void>(self)) == 0u)
            selfSize = selfSize * loadF167(self + kScale);
        const uint32_t indexAt = sp + 0xc4u, countAt = sp + 0xc0u;
        store167(indexAt, 0u);
        const uint32_t count = load167(load167(kData_Ptr_C02633) + kCount);
        store167(countAt, count);
        if (static_cast<int32_t>(count) < 0)
            return;
        // the slots 0 .. count, both included
        uint32_t next = 0u;
        do
        {
            const uint32_t other = candidate167(self, indexAt);
            if (other != 0u)
                against167(self, other, sp, selfSize, dt);
            const uint32_t last = load167(countAt);
            next = load167(indexAt) + 1u;
            store167(indexAt, next);
            if (static_cast<int32_t>(last) < static_cast<int32_t>(next))
                break;
        } while (true);
#endif
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x17fc70, mugen-2 0x181710; cluster C06894
// descriptive name: pushes the object away from each of the 80 manager slots it overlaps (dt scales the reach).
void Game_PushApart_C06894(gptr<void> self, float dt) { pushApart167(self.addr, dt); }
#else
// orig mugen-1 0x18a660, eigou-1 0x18fc58, eigou-2 0x18b180; cluster C02151
// descriptive name: pushes the object away from each manager slot it overlaps (dt scales the reach) and accumulates the push
// into +0x1f0. eigou-1 also keeps the turn direction of the sidestep (+0x3b4 / +0x3b8).
void Game_PushApart_C02151(gptr<void> self, float dt) { pushApart167(self.addr, dt); }
#endif
GA2_END_DISC_NS
