// t182: the ring writers (C05103, C05104, C05049) and the timed ring (C04175).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t182.h"
#include "w_t173_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace w173;

    namespace
    {
        constexpr uint32_t kRing182 = 0x00a00000u, kRingBase182 = 0x00a10000u, kSource182 = 0x00a20000u,
                           kRequest182 = 0x00a30000u, kInput182 = 0x00a31000u;

        void seedRing182(uint32_t ring, int sema, uint32_t blocks, uint32_t block, uint32_t tail, uint32_t offset)
        {
            put32(ring + 0x0u, kRingBase182);
            put32(ring + 0x8u, blocks);
            put32(ring + 0xcu, block);
            put32(ring + 0x10u, tail);
            put32(ring + 0x14u, offset);
            put32(ring + 0x18u, 0x2000u);
            put32(ring + 0x40u, static_cast<uint32_t>(sema));
            put64(ring + 0x48u, 0x100u);
            put32(ring + 0x50u, 0u);
        }
    }

    // ---------------------------------------------------------------- C05103
    int runW182RingTotal()
    {
        const int before = counters().failures;
        const struct
        {
            uint32_t high, low, total;
        } cases[] = {{3u, 0x123u, 0xd23u}, {0xffffffffu, 5u, 0xfffffc05u}};
        for (const auto &c : cases)
            for (const bool guest : {true, false})
            {
                World173 world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    break;
                const int sema = world.semaphore(1);
                put32(kRing182 + 0x10u, c.high);
                put32(kRing182 + 0x14u, c.low);
                put32(kRing182 + 0x40u, static_cast<uint32_t>(sema));
                bool done = false;
                uint64_t result = 0u;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        if (guest)
                        {
                            result = enter<&Common_ForwardRingTotal_C05103>(kAddr_Common_ForwardRingTotal_C05103, ctx, rt,
                                                                            {kRing182});
                            GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp173);
                        }
                        else
                        {
                            // a C++ caller whose a0 register holds something else
                            ::ga2::g_env.ctx = &ctx; // a call by name takes the registers from the environment
                            set(ctx, 4u, 0x00b00000u);
                            set(ctx, 29u, kSp173);
                            result = static_cast<uint32_t>(Common_ForwardRingTotal_C05103(gptr<void>(kRing182)));
                        }
                        done = true;
                    },
                    [](R5900Context &, PS2Runtime &) {});
                GA2T_CHECK(done && static_cast<uint32_t>(result) == c.total && world.count(sema) == 1);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW182RingTotal);

    // ---------------------------------------------------------------- C05104
    int runW182RingPad()
    {
        const int before = counters().failures;
        struct Case
        {
            uint32_t blocks, block, tail, offset, state;
            int result;
            uint32_t at0, size0; // where the bytes go (offset in the ring) and how many of them
        };
        const Case cases[] = {
            {8u, 1u, 2u, 0x10u, 0u, 1, 0xc10u, 4u},    // one span
            {8u, 5u, 2u, 0x3feu, 7u, 1, 0x1ffeu, 2u},  // wraps: two bytes at the end, two at the base
            {5u, 1u, 2u, 0x3fcu, 0u, 1, 0xffcu, 4u},   // room is exactly 4
            {5u, 1u, 2u, 0x3fdu, 0u, 0, 0u, 0u},       // 3
            {4u, 1u, 2u, 0u, 0u, 0, 0u, 0u},           // 0
            {3u, 1u, 2u, 0x10u, 0u, 0, 0u, 0u},        // negative (signed test)
        };
        for (const Case &c : cases)
        {
            World173 world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            const int sema = world.semaphore(1);
            seedRing182(kRing182, sema, c.blocks, c.block, c.tail, c.offset);
            put32(kRing182 + 0x50u, c.state);
            put32(kData_Word_RingPadding_t182, 0x44332211u);
            std::memset(mem(kRingBase182), 0x99, 0x2000u);
            bool done = false;
            uint64_t result = 0u;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    result = enter<&Common_PadRing_C05104>(kAddr_Common_PadRing_C05104, ctx, rt, {kRing182});
                    done = true;
                    GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp173);
                },
                [](R5900Context &, PS2Runtime &) {});
            GA2T_CHECK(done && static_cast<int32_t>(result) == c.result && world.count(sema) == 1);
            if (c.result == 0)
            {
                GA2T_CHECK(get32(kRing182 + 0x14u) == c.offset && get64(kRing182 + 0x48u) == 0x100u &&
                           get32(kRing182 + 0x50u) == c.state && *mem(kRingBase182) == 0x99u);
                continue;
            }
            const uint8_t bytes[4] = {0x11u, 0x22u, 0x33u, 0x44u};
            for (uint32_t i = 0; i < 4u; ++i)
            {
                const uint32_t where = i < c.size0 ? c.at0 + i : i - c.size0;
                GA2T_CHECK(*mem(kRingBase182 + where) == bytes[i]);
            }
            // advanced by 4 and rounded up to the next 0x400
            GA2T_CHECK(get32(kRing182 + 0x14u) == ((c.offset + 4u + 0x3ffu) & ~0x3ffu));
            GA2T_CHECK(get64(kRing182 + 0x48u) == 0x104u && get32(kRing182 + 0x50u) == (c.state == 0u ? 2u : c.state));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW182RingPad);

    // ---------------------------------------------------------------- C05049
    int runW182RingWrite()
    {
        const int before = counters().failures;
        struct Case
        {
            uint32_t block, offset, position, length;
            uint32_t copied;
        };
        // the source is a 0x100 byte circle; the ring span ends 8 bytes after the write position in the wrapped case
        const Case cases[] = {
            {5u, 0x3f8u, 0xf0u, 0x30u, 0x30u}, // source and ring both wrap
            {1u, 0x10u, 0x20u, 0x30u, 0x30u},  // neither wraps
            {1u, 0x10u, 0x20u, 0u, 0u},        // nothing to write
        };
        for (const Case &c : cases)
        {
            World173 world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            const int sema = world.semaphore(1);
            const uint32_t ring = kData_Obj_Ring_t182;
            seedRing182(ring, sema, 8u, c.block, 2u, c.offset);
            std::memset(mem(kRingBase182), 0x99, 0x2000u);
            for (uint32_t i = 0; i < 0x100u; ++i)
                *mem(kSource182 + i) = static_cast<uint8_t>(i + 1u);
            put32(kRequest182 + 8u, kSource182 + c.position);
            put32(kRequest182 + 0xcu, c.length);
            put32(kInput182, kSource182);
            put32(kInput182 + 0xcu, 0x100u);
            bool done = false;
            uint64_t result = 0u;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    result = enter<&Common_RingWritePending_C05049>(kAddr_Common_RingWritePending_C05049, ctx, rt,
                                                                    {0x1234u, kRequest182, kInput182});
                    done = true;
                    GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp173);
                },
                [](R5900Context &, PS2Runtime &) {});
            GA2T_CHECK(done && result == (c.copied != 0u ? 1u : 0u) && world.count(sema) == 1);
            GA2T_CHECK(get32(ring + 0x14u) == c.offset + c.copied && get64(ring + 0x48u) == 0x100u + c.copied);
            const uint32_t position = ((c.block + 2u) << 10) + c.offset; // below the ring size 0x2000
            for (uint32_t i = 0; i < c.copied; ++i)
                GA2T_CHECK(*mem(kRingBase182 + (position + i) % 0x2000u) ==
                           static_cast<uint8_t>((c.position + i) % 0x100u + 1u));
            GA2T_CHECK(*mem(kRingBase182 + (position + c.copied) % 0x2000u) == 0x99u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW182RingWrite);

    // ---------------------------------------------------------------- C04175
    int runW182TimedRing()
    {
        const int before = counters().failures;
        constexpr uint32_t kPacket = 0x00b00000u, kSelf = 0x00c00000u, kBytes = 0x1000u;
        const auto seed = [](Env &env) {
            put32(kData_StateBlock_7f8d20 + 0x68u, kPacket);
            put32(kData_StateBlock_7f8d20 + 0x6cu, kPacket);
            const uint32_t state = kData_AxlBss - 0x2460u;
            put32(state + 8u, 640u);
            put32(state + 0xcu, 448u);
            put16(kData_AxlBss - 0x2cc0u, 0x6c00u);
            put16(kData_AxlBss - 0x2cc0u + 4u, 0x7200u);
            put32(kData_Word_RingFarDistance_t173, 0x7f7fffffu);
            // curve 2, samples 37 and 38
            put16(kData_CurveTable + (200u + 37u) * 2u, 1000u);
            put16(kData_CurveTable + (200u + 38u) * 2u, 3000u);
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            env.ctx.vu0_q = 1.0f;
        };
        const float sample = 2000.0f / 4096.0f; // position 3 / 8 = sample 37.5
        for (const bool guest : {true, false})
            for (const int32_t state : {0, 1, 2, 7, -1, static_cast<int32_t>(0x80000000u)})
            {
                std::vector<uint8_t> got, want;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    seed(env);
                    put32(kSelf + 4u, static_cast<uint32_t>(state));
                    put32(kSelf + 8u, floatBitsOf(3.0f));
                    put32(kSelf + 0xcu, floatBitsOf(8.0f));
                    invoke<&Game_DrawTimedRing_C04175>(env, guest, kAddr_Game_DrawTimedRing_C04175, gptr<void>(kSelf));
                    GA2T_CHECK(!guest || env.preserved());
                    got.assign(mem(kPacket), mem(kPacket) + kBytes);
                }
                {
                    Env env;
                    seed(env);
                    if (state == 0 || state == 1)
                        Game_DrawFadeRing_C04176(0x80000000u, 320.0f, 240.0f, 400.0f, 64.0f,
                                                 state == 0 ? 1.0f - sample : sample);
                    want.assign(mem(kPacket), mem(kPacket) + kBytes);
                }
                GA2T_CHECK(got == want);
                bool drew = false;
                for (const uint8_t b : got)
                    drew = drew || b != 0u;
                GA2T_CHECK(drew == (state == 0 || state == 1));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW182TimedRing);
} // namespace tests
GA2_END_DISC_NS
