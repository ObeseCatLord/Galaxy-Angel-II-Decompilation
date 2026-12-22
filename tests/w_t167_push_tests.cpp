// t167: art-free tests of the push apart update (C06894 on zettai / mugen-2, C02151 on the others). A plain object uses the
// state whose size is a word of the object (stored doubled, with a scale of 0.5) and whose centre is its position (a zero
// child offset); a busy object takes size and centre from its record. Positions are offset by kBase. All of this keeps the
// geometry exact except for the one rotated case, which is compared with a tolerance.
#include "ga2gen.h"

#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t115.h"
#include "w_t57_env.h"

#include <cmath>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2::gptr;
        using namespace t57env;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kScale = 0x7f0u, kDirection = 0x190u, kRank = 0x1a8u, kHit = 0x248u, kReach = 0x210u,
                           kPosition = 0x180u, kSize = 0x680u, kSub = 0x650u, kTable = 0x174u, kHandle = 0x62cu,
                           kCheck = 0x364u, kPeer = 0x2fcu, kResult = 0xaacu, kResultIndex = 0x544u;
        constexpr uint32_t kRecordSlot = 90u; // outside the 80 slots the loop visits
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kScale = 0x968u, kDirection = 0x1a0u, kRank = 0x1b8u, kHit = 0x290u, kReach = 0x258u,
                           kPosition = 0x190u, kSize = 0x7c0u, kSub = 0x790u, kTable = 0x178u, kHandle = 0x76cu,
                           kCheck = 0x3ecu, kPeer = 0x360u, kResult = 0xd74u, kResultIndex = 0x5fcu;
        constexpr uint32_t kRecordSlot = 30u; // beyond the count
#else
        constexpr uint32_t kScale = 0x860u, kDirection = 0x1a0u, kRank = 0x1b8u, kHit = 0x284u, kReach = 0x24cu,
                           kPosition = 0x190u, kSize = 0x6e0u, kSub = 0x6b0u, kTable = 0x178u, kHandle = 0x68cu,
                           kCheck = 0x3bcu, kPeer = 0x340u, kResult = 0xc74u, kResultIndex = 0x554u;
        constexpr uint32_t kRecordSlot = 30u; // beyond the count
#endif
        constexpr uint32_t kManager = 0x00700000u, kSelf = 0x00710000u, kOther = 0x00720000u, kRecord = 0x00730000u,
                           kBusyData = 0x00740000u;
        constexpr float kBase[3] = {16.0f, 32.0f, 64.0f};

        void putF(uint32_t at, float v) { std::memcpy(mem(at), &v, 4); }
        float getF(uint32_t at)
        {
            float v;
            std::memcpy(&v, mem(at), 4);
            return v;
        }
        void putW(uint32_t at, uint32_t v) { std::memcpy(mem(at), &v, 4); }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        uint32_t load32(uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, mem(at), 4);
            return v;
        }
#endif
        uint32_t getW(uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, mem(at), 4);
            return v;
        }
        uint32_t bitsF(float v)
        {
            uint32_t b;
            std::memcpy(&b, &v, 4);
            return b;
        }
        void vector(uint32_t at, float x, float y, float z)
        {
            putF(at, x);
            putF(at + 4u, y);
            putF(at + 8u, z);
            putF(at + 12u, 0.0f);
        }

        struct Case
        {
            float selfSize = 2.0f, otherSize = 5.0f;
            float otherX = 0.0f, otherZ = -4.0f; // relative to self
            float reach = 1.0f, dt = 0.5f;
            float selfRank = 0.0f, otherRank = 1.0f;
            float otherFacing = 1.0f;
            uint32_t hit = 0u;
            uint32_t turnFlag = 0u;
            float turn = 0.0f;
            bool selfBusy = false, otherBusy = false;
            int32_t slotResult = -1; // -1: no record; otherwise the record's result word
            uint32_t otherIndex = 11u;
            uint32_t otherPresent = 1u, otherLife = 1u, selfEnable = 1u;
            uint32_t count = 12u;
        };

        // the record a busy object's size comes from: handle -> entry -> record -> +4 -> +0x20 -> +0x24
        void busyRecord(uint32_t object, uint32_t data, float size)
        {
            std::memset(mem(data), 0, 0x200);
            const uint32_t handle = data, entries = data + 0x60u, entry = data + 0x70u, records = data + 0x80u,
                           record = data + 0x90u, result = data + 0xa0u, shape = data + 0x100u;
            putW(object + kHandle, handle);
            putW(handle + 0x24u, records);
            putW(handle + 0x44u, entries);
            putW(handle + 0x50u, 1u);
            putW(entries + 4u, entry);
            putW(entry, 2u);
            putW(records + 8u, record);
            putW(record + 4u, result);
            putW(result + 0x20u, shape);
            putF(shape + 0x24u, size);
        }

        void object(uint32_t at, uint32_t slot, float size, bool busy, uint32_t data)
        {
            std::memset(mem(at), 0, 0x1000);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            putW(at + 0x168u, busy ? slot - 9u : slot); // +0x168 is both the slot and the class: 1..5 is busy
            putW(at + 0x364u, 1u);
#else
            putW(at + 0x168u, slot);
#if GA2_DISC_IS(EIGOU_1)
            putW(at + 0x16cu, busy ? 1u : 0x14u);
            putW(at + 0x3ecu, 1u);
            putW(at + 0x208u, 1u);
            putW(at + 0x39cu, 1u);
#else
            putW(at + 0x16cu, busy ? 1u : 0xau);
            putW(at + 0x3bcu, 1u);
            putW(at + 0x37cu, 1u);
#endif
#endif
            putW(at + kSub + 0x58u, at);
            // a busy object's own size word and scale must not be used
            putF(at + kSize, busy ? 999.0f : size * 2.0f);
            putF(at + kScale, 0.5f);
            if (busy)
                busyRecord(at, data, size);
        }

        void run(Env57 &env, const Case &c)
        {
            env.reseed();
            std::memset(mem(kManager), 0, 0x1000);
            std::memset(mem(kRecord), 0, 0x1000);
            putW(kData_Ptr_C02633, kManager);
            // the coefficients of the sine polynomial the quaternion natives read (t^9 .. t^3)
            const float sine[4] = {2.7557319e-06f, -1.984127e-04f, 8.3333333e-03f, -1.6666667e-01f};
            for (unsigned i = 0u; i < 4u; ++i)
                putF(kData_AxlSinCoefs + 4u * i, sine[i]);
#if GA2_DISC_IS(EIGOU_1)
            putW(kManager + 0x308u, c.count);
            putF(kManager + 0x634u, 3.0f);
#elif !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
            putW(kManager + 0x2b8u, c.count);
            putF(kManager + 0x588u, 3.0f);
#endif
            uint32_t selfSlot = 10u, otherSlot = 11u;
            object(kSelf, selfSlot, c.selfSize, c.selfBusy, kBusyData);
            object(kOther, otherSlot, c.otherSize, c.otherBusy, kBusyData + 0x400u);
            uint32_t otherIndex = c.otherIndex;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            selfSlot = load32(kSelf + 0x168u);
            if (otherIndex == 11u)
                otherIndex = load32(kOther + 0x168u);
            putW(kOther + 0x364u, c.otherPresent);
#elif GA2_DISC_IS(EIGOU_1)
            putW(kOther + 0x3ecu, c.otherPresent);
            putW(kOther + 0x208u, c.otherLife);
            putW(kSelf + 0x39cu, c.selfEnable);
#else
            putW(kOther + 0x3bcu, c.otherPresent);
            putW(kSelf + 0x37cu, c.selfEnable);
#endif
            putW(kManager + kTable + 4u * selfSlot, kSelf);
            putW(kManager + kTable + 4u * otherIndex, kOther);
            if (c.slotResult >= 0)
            {
                putW(kManager + kResultIndex, kRecordSlot);
                putW(kManager + kTable + 4u * kRecordSlot, kRecord);
                putW(kRecord + kCheck, 1u);
                putW(kRecord + kPeer, kSelf);
                putW(kRecord + kResult, static_cast<uint32_t>(c.slotResult));
            }
            vector(kSelf + kDirection, 0.0f, 0.0f, 1.0f);
            vector(kOther + kDirection, 0.0f, 0.0f, c.otherFacing);
            vector(kSelf + kPosition, kBase[0], kBase[1], kBase[2]);
            vector(kOther + kPosition, kBase[0] + c.otherX, kBase[1], kBase[2] + c.otherZ);
            putF(kSelf + kRank, c.selfRank); // overlaps nothing of the direction
            putF(kOther + kRank, c.otherRank);
            putF(kSelf + kReach, c.reach);
            putW(kSelf + kHit, c.hit);
#if GA2_DISC_IS(EIGOU_1)
            putW(kSelf + 0x3b4u, c.turnFlag);
            putF(kSelf + 0x3b8u, c.turn);
#endif
            for (unsigned reg = 16u; reg <= 23u; ++reg)
                ::t36test::set(env.ctx, reg, 0x1100000000ull + reg);
            for (unsigned reg = 20u; reg <= 24u; ++reg)
                env.ctx.f[reg] = 100.0f + static_cast<float>(reg);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            Game_PushApart_C06894(gptr<void>(kSelf), c.dt);
#else
            Game_PushApart_C02151(gptr<void>(kSelf), c.dt);
#endif
            GA2T_CHECK(::t36test::get(env.ctx, 29u) == kStack57);
            GA2T_CHECK(::ga2::load<uint64_t>(kStack57 - 0x150u + 0xd0u) == 0x1100000010ull);
            for (unsigned i = 0u; i < 5u; ++i)
                GA2T_CHECK(getF(kStack57 - 0x150u + 0x120u + 8u * i) == 120.0f + static_cast<float>(i));
        }

        // relative to where self started
        void checkPosition(float x, float y, float z)
        {
            GA2T_CHECK(bitsF(getF(kSelf + kPosition)) == bitsF(kBase[0] + x));
            GA2T_CHECK(bitsF(getF(kSelf + kPosition + 4u)) == bitsF(kBase[1] + y));
            GA2T_CHECK(bitsF(getF(kSelf + kPosition + 8u)) == bitsF(kBase[2] + z));
        }
        void checkUnmoved() { checkPosition(0.0f, 0.0f, 0.0f); }

        float accumulated(unsigned lane) { return getF(kSelf + 0x1f0u + 4u * lane); }
        bool marked() { return getW(kSelf + kHit) != 0u; }
    }

    int runW167PushApart()
    {
        const int before = ::ga2test::counters().failures;
        Env57 env;
        { // the other one is behind: self is moved to the other's size away from it; rank 0 keeps the mark
            Case c;
            run(env, c);
            checkPosition(0.0f, 0.0f, 1.0f);
            GA2T_CHECK(marked());
        }
        { // with a rank: the mark is cleared because self faces away, and (not on zettai / mugen-2) the push is accumulated
            Case c;
            c.selfRank = 2.0f;
            c.otherRank = 3.0f;
            run(env, c);
            checkPosition(0.0f, 0.0f, 1.0f);
            GA2T_CHECK(!marked());
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
            // the push (0, 0, 1) times rank 2 * other 5 / self 2 * speed 3
            GA2T_CHECK(accumulated(0u) == 0.0f && accumulated(1u) == 0.0f && accumulated(2u) == 15.0f);
#else
            GA2T_CHECK(accumulated(2u) == 0.0f);
#endif
        }
        { // out of reach: nothing
            Case c;
            c.otherZ = -15.0f;
            run(env, c);
            checkUnmoved();
            GA2T_CHECK(!marked());
            // beyond twice the sizes the mark is not looked at either
            c.hit = 1u;
            c.selfRank = 2.0f;
            c.otherRank = 3.0f;
            run(env, c);
            checkUnmoved();
            GA2T_CHECK(marked());
        }
        { // the bigger one is not moved
            Case c;
            c.selfSize = 6.0f;
            run(env, c);
            checkUnmoved();
            c.selfSize = 5.0f; // equal sizes: moved
            run(env, c);
            checkPosition(0.0f, 0.0f, 1.0f);
        }
        { // beyond the other's size plus reach * dt
            Case c;
            c.otherZ = -6.0f;
            run(env, c);
            checkPosition(0.0f, 0.0f, 0.0f);
            c.reach = 3.0f;
            run(env, c);
            checkPosition(0.0f, 0.0f, -1.0f);
        }
        { // a marked object larger than 200 reaches by its own size, not scaled by dt: the limit is 300 + 300 = 600
            Case c;
            c.selfSize = 300.0f;
            c.otherSize = 300.0f;
            c.otherZ = -500.0f; // beyond 300 + 300 * dt = 450
            c.reach = 0.0f;
            c.dt = 0.5f;
            run(env, c);
            checkPosition(0.0f, 0.0f, 0.0f); // unmarked: the limit is 300 + reach * dt
            c.hit = 1u;
            run(env, c);
            checkPosition(0.0f, 0.0f, -200.0f);
            c.otherZ = -601.0f;
            run(env, c);
            checkPosition(0.0f, 0.0f, 0.0f);
            // not above 200: the reach word, scaled by dt
            c.selfSize = 200.0f;
            c.otherZ = -450.0f;
            c.reach = 400.0f;
            run(env, c);
            checkPosition(0.0f, 0.0f, -150.0f);
            c.otherZ = -550.0f;
            run(env, c);
            checkPosition(0.0f, 0.0f, 0.0f);
        }
        { // busy, self only: the sizes still decide
            Case c;
            c.selfBusy = true;
            run(env, c);
            checkPosition(0.0f, 0.0f, 1.0f);
            c.selfSize = 6.0f;
            run(env, c);
            checkUnmoved();
        }
        { // busy, the other only: from ahead it does not push self ...
            Case c;
            c.otherBusy = true;
            run(env, c);
            checkUnmoved();
            GA2T_CHECK(!marked());
            c.otherBusy = false;
            run(env, c);
            checkPosition(0.0f, 0.0f, 1.0f);
            // ... but exactly to the side with a rank, it is not looked at whether it is busy
            c.otherBusy = true;
            c.otherX = 4.0f;
            c.otherZ = 0.0f;
            c.selfRank = 2.0f;
            c.otherRank = 1.0f;
            run(env, c);
            checkPosition(-1.0f, 0.0f, 0.0f);
            c.selfSize = 6.0f;
            run(env, c);
            checkUnmoved();
        }
        { // busy, both (exactly to the side, so that self yields): the ranks decide, not the sizes
            Case c;
            c.selfBusy = true;
            c.otherBusy = true;
            c.otherX = 4.0f;
            c.otherZ = 0.0f;
            c.selfSize = 6.0f;
            c.selfRank = 2.0f;
            c.otherRank = 1.0f;
            run(env, c);
            checkPosition(-1.0f, 0.0f, 0.0f);
            c.selfSize = 2.0f;
            c.selfRank = 1.0f;
            c.otherRank = 2.0f;
            run(env, c);
            checkUnmoved();
            c.otherRank = 1.0f; // equal ranks: not moved
            run(env, c);
            checkUnmoved();
        }
        { // the other faces the push direction and ranks higher: the mark is cleared
            Case c;
            c.hit = 1u;
            c.otherFacing = -1.0f;
            run(env, c);
            checkUnmoved();
            GA2T_CHECK(!marked());
            c.otherFacing = 1.0f; // the dot is negative: the mark stays (rank 0)
            c.otherZ = -6.0f;     // out of the margin, so only the mark is looked at
            run(env, c);
            checkUnmoved();
            GA2T_CHECK(marked());
            c.otherFacing = -1.0f; // the rank is not below the other's: rank 0 keeps the mark
            c.otherRank = 0.0f;
            run(env, c);
            GA2T_CHECK(marked());
        }
        { // exactly to the side with rank 0: the slot result decides whether the other's facing and rank are looked at
            Case c;
            c.otherX = 4.0f;
            c.otherZ = 0.0f;
            run(env, c); // no record: they are, and the other does not face self
            checkUnmoved();
            c.slotResult = 0;
            run(env, c);
            checkUnmoved();
            c.slotResult = 7;
            run(env, c);
            checkPosition(-1.0f, 0.0f, 0.0f);
            // the dot of the other's facing and the direction is zero and it ranks higher: that already clears the mark
            GA2T_CHECK(!marked());
        }
        { // which slots are looked at
            Case c;
            c.otherPresent = 0u;
            run(env, c);
            checkUnmoved();
            c.otherPresent = 1u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            c.otherIndex = 79u; // the last of the 80
            run(env, c);
            checkPosition(0.0f, 0.0f, 1.0f);
            c.otherIndex = 80u;
            run(env, c);
            checkUnmoved();
#else
            c.otherIndex = 12u; // the slot numbered count is still visited
            run(env, c);
            checkPosition(0.0f, 0.0f, 1.0f);
            c.otherIndex = 13u;
            run(env, c);
            checkUnmoved();
            c.otherIndex = 0u;
            c.count = 0u;
            run(env, c);
            checkPosition(0.0f, 0.0f, 1.0f);
            c.count = 0xffffffffu;
            run(env, c);
            checkUnmoved();
            c.count = 12u;
            c.otherIndex = 11u;
            c.selfEnable = 0u;
            run(env, c);
            checkUnmoved();
            c.selfEnable = 1u;
#endif
#if GA2_DISC_IS(EIGOU_1)
            c.otherLife = 0u;
            run(env, c);
            checkUnmoved();
            c.otherLife = 0xffffffffu;
            run(env, c);
            checkUnmoved();
#endif
        }
        { // ahead and to the side: the push (-0.6, 0, -0.8) is turned about (0, 1, 0) by acos(-0.8) - pi / 2
            Case c;
            c.otherX = 3.0f;
            c.otherZ = 4.0f;
            c.otherFacing = -1.0f;
            run(env, c);
            // Rodrigues' rotation of the push about the unit axis push x facing, worked out here rather than with the
            // quaternion natives; hence a tolerance instead of a bit comparison
            const double pushX = -0.6, pushZ = -0.8;
            const double angle = std::acos(pushZ) - std::acos(0.0);
            const double turnedX = pushX * std::cos(angle) + pushZ * std::sin(angle); // axis x push = (pushZ, 0, -pushX)
            const double turnedZ = pushZ * std::cos(angle) - pushX * std::sin(angle);
            const double x = turnedX - 3.0, z = turnedZ - 4.0; // self + turned push - other
            const double length = std::sqrt(x * x + z * z);
            const double wantX = 3.0 + 5.0 * x / length, wantZ = 4.0 + 5.0 * z / length;
            GA2T_CHECK(std::fabs(getF(kSelf + kPosition) - (kBase[0] + wantX)) < 1e-4);
            GA2T_CHECK(std::fabs(getF(kSelf + kPosition + 4u) - kBase[1]) < 1e-4);
            GA2T_CHECK(std::fabs(getF(kSelf + kPosition + 8u) - (kBase[2] + wantZ)) < 1e-4);
            GA2T_CHECK(marked());
        }
        { // the other one straight ahead: the push is turned a quarter about the axis (1, 0, 0)
            Case c;
            c.otherZ = 4.0f;
            c.otherFacing = -1.0f;
            run(env, c);
            float matrix[16];
            const uint32_t quat = 0x00730000u, axis = 0x00730010u, out = 0x00730040u;
            Axl_QuatIdentity(gptr<float>(quat));
            vector(axis, 1.0f, 0.0f, 0.0f);
            Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(axis),
                                Libc_acosf_C05483(-1.0f) - __builtin_bit_cast(float, 0x3fc90fdau));
            Axl_QuatToMatrix(gptr<float>(out), gptr<float>(quat));
            std::memcpy(matrix, mem(out), sizeof matrix);
            // row vector (0, 0, -1, 0) times the matrix, added to self, minus the other at (0, 0, 4), normalised, times its size
            float v[3];
            for (int i = 0; i < 3; ++i)
                v[i] = -matrix[8 + i];
            for (int i = 0; i < 3; ++i)
            {
                volatile float moved = kBase[i] + v[i];
                volatile float other = i == 2 ? kBase[i] + 4.0f : kBase[i];
                v[i] = moved - other;
            }
            volatile float sum = v[0] * v[0];
            sum = sum + v[1] * v[1];
            sum = sum + v[2] * v[2];
            volatile float length = std::sqrt(sum);
            volatile float inverse = 1.0f / length;
            volatile float x = v[0] * inverse, y = v[1] * inverse, z = v[2] * inverse;
            volatile float px = x * 5.0f, py = y * 5.0f, pz = z * 5.0f;
            volatile float otherZ = kBase[2] + 4.0f;
            GA2T_CHECK(bitsF(getF(kSelf + kPosition)) == bitsF(px + kBase[0]));
            GA2T_CHECK(bitsF(getF(kSelf + kPosition + 4u)) == bitsF(py + kBase[1]));
            GA2T_CHECK(bitsF(getF(kSelf + kPosition + 8u)) == bitsF(pz + otherZ));
        }
#if GA2_DISC_IS(EIGOU_1)
        { // ahead and to the side: the turn (+0x3b8) records the sidestep angle
            Case c;
            c.otherX = 3.0f;
            c.otherZ = 4.0f;
            c.otherFacing = -1.0f;
            c.turnFlag = 1u;
            c.turn = -5.0f;
            run(env, c);
            volatile float inverse = 1.0f / 5.0f;
            const float along = -4.0f * inverse;
            const float angle = Libc_acosf_C05483(along) - __builtin_bit_cast(float, 0x3fc90fdau);
            GA2T_CHECK(bitsF(getF(kSelf + 0x3b8u)) == bitsF(angle));
            // nearly sideways with a negative turn: the angle is dropped and the turn is kept
            c.otherX = 4.0f;
            c.otherZ = 0.01f;
            run(env, c);
            GA2T_CHECK(getF(kSelf + 0x3b8u) == -5.0f);
            // the same on the other side: the axis points down, so the sign of the stored turn is flipped
            c.otherX = -3.0f;
            c.otherZ = 4.0f;
            c.turn = 5.0f;
            run(env, c);
            GA2T_CHECK(bitsF(getF(kSelf + 0x3b8u)) == bitsF(-angle));
            c.otherX = -4.0f;
            c.otherZ = 0.01f;
            run(env, c);
            GA2T_CHECK(getF(kSelf + 0x3b8u) == 5.0f);
        }
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW167PushApart);
}
GA2_END_DISC_NS
