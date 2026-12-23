// t210: CThruster's per-frame update (vtable slot 2): the ring buffer of the last matrices and the distance along them,
// and the length, spread and clock values of the flame.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t210.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <bit>
#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

namespace
{
    float loadF210(uint32_t address) { return load<float>(address); }
    void storeF210(uint32_t address, float value) { store<float>(address, value); }

    uint64_t sxT210(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // |a - b| over x, y, z: vsub.xyz vf5 = a - b; vmul.xyz; vaddy.x; vaddz.x; vsqrt Q, vf5x
    float distanceT210(uint32_t a, uint32_t b)
    {
        const vu::Vec vf4 = vu::lqc2(a);
        vu::Vec vf5 = vu::lqc2(b);
        vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
        vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
        return vu::q();
    }

    // four lq into t0 .. t3, then four sq
    void copyMatrixT210(uint32_t to, uint32_t from)
    {
        const __m128i row0 = ::ga2::load128(from);
        const __m128i row1 = ::ga2::load128(from + 0x10u);
        const __m128i row2 = ::ga2::load128(from + 0x20u);
        const __m128i row3 = ::ga2::load128(from + 0x30u);
        ::ga2::store128(to, row0);
        ::ga2::store128(to + 0x10u, row1);
        ::ga2::store128(to + 0x20u, row2);
        ::ga2::store128(to + 0x30u, row3);
    }

    // The counter of the lean (-31 .. 31), moved by the sign of the word `axis`; without a turn (|axis| <= 0.0001) and with
    // the throttle at 1 or more it goes to -15. `throttle` receives the value read for the final call. Returns the counter.
    int32_t leanT210(uint32_t self, uint32_t enabledOff, uint32_t axisOff, uint32_t counterOff, uint32_t throttleOff,
                     float &throttle)
    {
        const uint32_t counterAt = self + counterOff;
        if (load<uint32_t>(self + enabledOff) == 0u)
        {
            throttle = loadF210(self + throttleOff);
            return load<int32_t>(counterAt);
        }
        const float axis = loadF210(self + axisOff);
        if (std::bit_cast<float>(0x38d1b717u) < std::fabs(axis))
        {
            if (0.0f < axis)
            {
                int32_t counter = static_cast<int32_t>(load<uint32_t>(counterAt) + 1u);
                store<uint32_t>(counterAt, static_cast<uint32_t>(counter));
                if (counter < 0x20)
                {
                    throttle = loadF210(self + throttleOff);
                    return counter;
                }
                throttle = loadF210(self + throttleOff);
                store<uint32_t>(counterAt, 0x1fu);
                return 0x1f;
            }
            const int32_t counter = static_cast<int32_t>(load<uint32_t>(counterAt) - 1u);
            store<uint32_t>(counterAt, static_cast<uint32_t>(counter));
            throttle = loadF210(self + throttleOff);
            if (counter >= -0x1f)
                return counter;
            store<uint32_t>(counterAt, static_cast<uint32_t>(-0x1f));
            return -0x1f;
        }
        throttle = loadF210(self + throttleOff);
        int32_t counter = load<int32_t>(counterAt);
        if (1.0f <= throttle)
        {
            if (counter >= -0xe)
                store<uint32_t>(counterAt, static_cast<uint32_t>(--counter));
            else if (counter < -0xf)
                store<uint32_t>(counterAt, static_cast<uint32_t>(++counter));
        }
        return counter;
    }

    float leanScaleT210(int32_t counter)
    {
        return counter == 0 ? 1.0f : (static_cast<float>(counter) + 32.0f) / 31.0f;
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    void updateThruster210(gptr<void> object, float dt, uint32_t sp)
    {
        const uint32_t self = object.addr;
        if (load<uint32_t>(self + 0x1f0u) == 0u)
        {
            Common_QueueTreeOfWord30_C00090(object);
            return;
        }
        // moves the glow (+0x218) towards 1, or towards 0 once +0x234 is set; true when it reached 0 and the list was reset
        const auto fade = [&]() -> bool {
            float glow = loadF210(self + 0x218u);
            if (load<uint32_t>(self + 0x234u) == 0u)
            {
                glow = glow + dt / 1.5f;
                storeF210(self + 0x218u, glow);
                float next = 1.0f;
                if (!(1.0f <= glow))
                    next = glow;
                storeF210(self + 0x218u, next);
                return false;
            }
            glow = glow - dt / 1.5f;
            storeF210(self + 0x218u, glow);
            float next = 0.0f;
            if (!(glow <= 0.0f))
                next = glow;
            storeF210(self + 0x218u, next);
            if (!(next == 0.0f))
                return false;
            Game_ResetMatrixListAndQueue_C01909(object);
            return true;
        };
        float throttle;
        const auto emit = [&] {
            uint32_t node = load<uint32_t>(self + 0x198u);
            if (node != 0u)
            {
                if (load<uint32_t>(node + 0x364u) == 0u)
                {
                    Common_QueueTreeOfWord30_C00090(object);
                    node = load<uint32_t>(self + 0x198u);
                }
                const float level = loadF210(node + 0x1a8u);
                const float threshold = std::bit_cast<float>(0x3c23d70au);
                if (load<uint32_t>(self + 0x1fcu) == 0u && load<uint32_t>(self + 0x238u) == 0u)
                {
                    if (threshold < level)
                    {
                        Game_ResetMatrixBuffers(object);
                        Game_SetMatrixWithParent(object, gptr<void>(load<uint32_t>(self + 0x19cu)), 0.0f);
                        node = load<uint32_t>(self + 0x198u);
                    }
                }
                else
                {
                    if (level < threshold ||
                        (load<uint32_t>(node + 0x1e0u) != 0u && load<uint32_t>(node + 0x1dcu) == 0u))
                        store<uint32_t>(self + 0x234u, 1u);
                    const float low = loadF210(node + 0x1acu);
                    const float value = loadF210(node + 0x1a8u) - low;
                    Game_SetMatrixWithParent(object, gptr<void>(load<uint32_t>(self + 0x19cu)), value);
                    (void)fade();
                    node = load<uint32_t>(self + 0x198u);
                }
            }
            else if (load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t210) + 0x708u) == 0u)
            {
                if (fade())
                    node = load<uint32_t>(self + 0x198u);
            }
            const bool stopped = node == 0u ? load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t210) + 0x708u) != 0u
                                            : load<uint32_t>(node + 0x160u) == 0u;
            if (stopped)
            {
                throttle = loadF210(self + 0x218u);
                return false; // the call without the clock
            }
            const float time = loadF210(self + 0x204u) + dt;
            store<uint32_t>(self + 0x21cu, load<uint32_t>(self + 0x21cu) + 1u);
            storeF210(self + 0x204u, time);
            bool now = false;
            if (node != 0u)
            {
                if (Game_RangeBaseOfWord168(gptr<void>(node)) == 1)
                    now = true;
                else
                {
                    const uint32_t other = load<uint32_t>(self + 0x198u);
                    if (other != 0u && Game_RangeBaseOfWord168(gptr<void>(other)) == 0x33)
                        now = true;
                }
            }
            const float clock = loadF210(self + 0x204u);
            if (!now && !(loadF210(self + 0x184u) < clock))
            {
                throttle = loadF210(self + 0x218u);
                return true;
            }
            const float rest = clock - loadF210(self + 0x184u);

            uint32_t previous = load<uint32_t>(self + 0x1f8u);
            const uint32_t oldMask = load<uint32_t>(self + 0x17cu) - 1u;
            previous = previous - 1u;
            storeF210(self + 0x204u, rest);
            (void)Libc_memset(gptr<void>(sp), 0, 0x10u);
            previous &= oldMask;
            {
                const uint32_t history = load<uint32_t>(self + 0x1f0u);
                const uint32_t row = history + (previous << 6);
                const uint32_t count = load<uint32_t>(self + 0x17cu);
                const uint32_t cursor = load<uint32_t>(self + 0x1f8u);
                store<uint32_t>(sp, load<uint32_t>(row + 0x30u));
                const uint32_t to = history + ((cursor & (count - 1u)) << 6);
                store<uint32_t>(sp + 4u, load<uint32_t>(row + 0x34u));
                store<uint32_t>(sp + 8u, load<uint32_t>(row + 0x38u));
                copyMatrixT210(to, self + 0x1a0u);
            }
            const uint32_t count = load<uint32_t>(self + 0x17cu);
            const uint32_t cursor = load<uint32_t>(self + 0x1f8u);
            const uint32_t mask = count - 1u;
            const uint32_t distances = load<uint32_t>(self + 0x1f4u);
            const uint32_t fromAt = distances + (previous << 2);
            const uint32_t toAt = distances + ((cursor & mask) << 2);
            const float length = distanceT210(sp, self + 0x1e0u);
            float scale = loadF210(self + 0x164u);
            const uint32_t nextCursor = (cursor + 1u) & mask;
            const float factor = loadF210(self + 0x194u);
            float along = loadF210(fromAt);
            scale = scale * factor;
            store<uint32_t>(self + 0x1f8u, nextCursor);
            store<uint32_t>(self + 0x200u, 1u);
            along = along + ::ga2::fdivS(length, scale);
            storeF210(toAt, along);

            const int32_t counter = leanT210(self, 0x188u, 0x214u, 0x210u, 0x218u, throttle);
            const uint32_t unit = load<uint32_t>(self + 0x198u);
            storeF210(self + 0x20cu, leanScaleT210(counter));
            const float highest = unit != 0u ? 1.5f : 2.0f;
            const float spread = loadF210(self + 0x20cu);
            const float lowest = std::bit_cast<float>(0x3e4cccccu);
            if (highest < spread)
                storeF210(self + 0x20cu, highest);
            else if (spread < lowest)
                storeF210(self + 0x20cu, lowest);
            return true;
        };
        if (emit())
        {
            const float rate = loadF210(self + 0x190u);
            const float phase = loadF210(self + 0x208u);
            storeF210(self + 0x208u, phase + rate * dt);
        }
        Game_SetKeyedFloatOfNode9D_C01867(sxT210(self), throttle);
    }
#else
    void updateThruster210(gptr<void> object, float dt, uint32_t sp)
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kNodeBusy = 0x3ecu, kGameUnit = 0x5fcu, kNodeShots = 0xd8cu, kNodeBoost = 0x220u,
                           kNodeHold = 0x21cu, kGameStop = 0xd98u;
#else
        constexpr uint32_t kNodeBusy = 0x3bcu, kGameUnit = 0x554u, kNodeShots = 0xc8cu, kNodeBoost = 0x214u,
                           kNodeHold = 0x210u, kGameStop = 0xbacu;
#endif
        const uint32_t self = object.addr;
        if (load<uint32_t>(self + 0x200u) == 0u)
        {
            Common_QueueTreeOfWord30_C00090(object);
            return;
        }
        const auto game = [] { return load<uint32_t>(kData_Ptr_Game_t210); };
        const uint32_t owner = load<uint32_t>(self + 0x19cu);
        if (owner != 0u)
        {
            if (load<uint32_t>(self + 0x260u) != 0u && load<uint32_t>(owner + kNodeBusy) == 0u)
                Common_QueueTreeOfWord30_C00090(object);
            const uint32_t mode = load<uint32_t>(self + 0x268u);
            store<uint32_t>(self + 0x248u, 0u);
            if (mode == 1u)
            {
                const uint32_t node = load<uint32_t>(self + 0x19cu);
                const uint32_t unit = load<uint32_t>(node + 0x168u);
                storeF210(self + 0x248u, loadF210(node + 0x1b8u));
                const float level = loadF210(node + 0x1b8u);
                storeF210(self + 0x24cu, level - loadF210(node + 0x1bcu));
                if (unit == load<uint32_t>(game() + kGameUnit) && load<int32_t>(node + kNodeShots) > 0)
                {
                    storeF210(self + 0x24cu, 1.0f);
                    storeF210(self + 0x248u, 1.0f);
                }
                if (load<uint32_t>(node + kNodeBoost) != 0u && load<uint32_t>(node + kNodeHold) == 0u)
                    store<uint32_t>(self + 0x248u, 0u);
            }
        }

        float throttle;
        // returns whether the flame's clock ran (the phase then advances)
        const auto update = [&]() -> bool {
            bool skip = false;
            if (load<uint32_t>(game() + kGameStop) != 0u)
                skip = load<uint32_t>(self + 0x19cu) == 0u;
            if (!skip)
            {
                const float level = loadF210(self + 0x248u);
                if (level == loadF210(kData_Float_ThrusterIdle_t210))
                {
                    if (Game_StepFloat228(dt, object, load<int32_t>(self + 0x244u)) == 0u)
                        Game_ResetMatrixListAndQueue_C01909(object);
                }
                else
                {
                    const float threshold = std::bit_cast<float>(0x3c23d70au);
                    if (load<uint32_t>(self + 0x20cu) == 0u && load<uint32_t>(self + 0x264u) == 0u)
                    {
                        if (threshold < level)
                        {
                            Game_ResetMatrixBuffers(object);
                            Game_SetMatrixWithParent(object, gptr<void>(load<uint32_t>(self + 0x1a0u)), 0.0f);
                        }
                    }
                    else
                    {
                        if (level < threshold)
                            store<uint32_t>(self + 0x244u, 1u);
                        const uint32_t source = load<uint32_t>(self + 0x1a0u);
                        Game_SetMatrixWithParent(object, gptr<void>(source), loadF210(self + 0x24cu));
                        if (Game_StepFloat228(dt, object, load<int32_t>(self + 0x244u)) == 0u)
                            Game_ResetMatrixListAndQueue_C01909(object);
                    }
                }
            }
            const uint32_t node = skip ? 0u : load<uint32_t>(self + 0x19cu);
            const bool stopped = node == 0u ? (skip || load<uint32_t>(game() + kGameStop) != 0u)
                                            : load<uint32_t>(node + 0x160u) == 0u;
            if (stopped)
            {
                throttle = loadF210(self + 0x228u);
                return false;
            }
            float time = loadF210(self + 0x214u);
            const uint32_t tick = load<uint32_t>(self + 0x22cu) + 1u;
            time = time + dt;
            store<uint32_t>(self + 0x22cu, tick);
            storeF210(self + 0x214u, time);
            bool now = false;
            if (node != 0u)
                now = Game_IsWord16COneOrConst(gptr<void>(node)) != 0u;
            const float clock = loadF210(self + 0x214u);
            if (!now && !(loadF210(self + 0x184u) < clock))
            {
                throttle = loadF210(self + 0x228u);
                return true;
            }
            const float rest = clock - loadF210(self + 0x184u);

            uint32_t previous = load<uint32_t>(self + 0x208u);
            {
                const uint32_t mask = load<uint32_t>(self + 0x17cu) - 1u;
                previous = previous - 1u;
                const uint32_t history = load<uint32_t>(self + 0x200u);
                previous &= mask;
                storeF210(self + 0x214u, rest);
                ::ga2::store128(sp, ::ga2::load128(history + (previous << 6) + 0x30u));
            }
            {
                const uint32_t count = load<uint32_t>(self + 0x17cu);
                const uint32_t cursor = load<uint32_t>(self + 0x208u);
                const uint32_t history = load<uint32_t>(self + 0x200u);
                copyMatrixT210(history + ((cursor & (count - 1u)) << 6), self + 0x1b0u);
            }
            const uint32_t count = load<uint32_t>(self + 0x17cu);
            const uint32_t cursor = load<uint32_t>(self + 0x208u);
            const uint32_t mask = count - 1u;
            const uint32_t distances = load<uint32_t>(self + 0x204u);
            const uint32_t fromAt = distances + (previous << 2);
            const uint32_t toAt = distances + ((cursor & mask) << 2);
            const float length = distanceT210(sp, self + 0x1f0u);
            float scale = loadF210(self + 0x164u);
            const uint32_t nextCursor = (cursor + 1u) & mask;
            const float factor = loadF210(self + 0x194u);
            float along = loadF210(fromAt);
            scale = scale * factor;
            const uint32_t unit = load<uint32_t>(self + 0x19cu);
            store<uint32_t>(self + 0x208u, nextCursor);
            store<uint32_t>(self + 0x210u, 1u);
            along = along + ::ga2::fdivS(length, scale);
            storeF210(toAt, along);

            int32_t firing = 0;
            if (unit != 0u && load<uint32_t>(unit + 0x168u) == load<uint32_t>(game() + kGameUnit))
                firing = load<int32_t>(unit + kNodeShots) > 0 ? 1 : 0;
            const int32_t counter = leanT210(self, 0x188u, 0x224u, 0x220u, 0x228u, throttle);
            storeF210(self + 0x21cu, leanScaleT210(counter));

            if (firing == 1)
            {
                const float first = loadF210(self + 0x254u);
                float second = loadF210(self + 0x258u);
                const float grown = first + dt;
                float third = loadF210(self + 0x25cu);
                const float limit = std::bit_cast<float>(0x40199999u);
                second = second + dt;
                third = third + dt;
                storeF210(self + 0x254u, grown);
                storeF210(self + 0x258u, second);
                storeF210(self + 0x25cu, third);
                storeF210(self + 0x254u, limit < grown ? limit : grown);
            }
            else
            {
                float second = loadF210(self + 0x258u);
                if (0.0f < second)
                    storeF210(self + 0x258u, second - dt);
                float third = loadF210(self + 0x25cu);
                float first = loadF210(self + 0x254u);
                third = third - dt;
                storeF210(self + 0x258u, 0.0f);
                first = first - dt;
                storeF210(self + 0x25cu, third);
                storeF210(self + 0x254u, first);
                const float floor = unit != 0u ? 1.5f : 2.0f;
                if (first < floor)
                    storeF210(self + 0x254u, floor);
                else
                    storeF210(self + 0x254u, loadF210(self + 0x254u));
            }
            const float charge = loadF210(self + 0x25cu);
            float clamped = 1.0f;
            float upper;
            if (charge < 1.0f && charge < 0.0f)
            {
                clamped = 0.0f;
                upper = loadF210(self + 0x254u);
            }
            else
            {
                if (charge < clamped)
                    clamped = charge;
                upper = loadF210(self + 0x254u);
            }
            const float width = loadF210(self + 0x21cu);
            storeF210(self + 0x25cu, clamped);
            const float lower = loadF210(self + 0x250u);
            const bool below = width < upper ? width < lower : upper < lower;
            if (below)
                storeF210(self + 0x21cu, lower);
            else
                storeF210(self + 0x21cu, width < upper ? width : upper);
            return true;
        };
        if (update())
        {
            const float rate = loadF210(self + 0x190u);
            const float phase = loadF210(self + 0x218u);
            storeF210(self + 0x218u, phase + rate * dt);
        }
        Game_SetKeyedFloatOfNode9D_C01867(sxT210(self), throttle);
    }
#endif
}

// orig zettai 0x0016cff8, mugen-1 0x001779e8, mugen-2 0x0016ea98, eigou-1 0x0017b6b0, eigou-2 0x00178508; cluster C01902
// CThruster vtable slot 2 (RTTI): the per-frame update with the frame time: keeps the ring of past matrices and the
// distance along it, the lean counter and the flame values, and hands the throttle to the sound node (C01867). The zettai
// family has the older code; mugen-1 and the eigous add the boost values at +0x248..+0x25c. Frame 0x30: the last position
// +0, s0 +0x10, s1 +0x18, ra +0x20, f20 +0x28.
void CThruster_vfn_2(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    store<float>(frame.addr() + 0x28u, ::ga2::g_env.ctx->f[20]);
    updateThruster210(self, dt, frame.addr());
}
GA2_END_DISC_NS
