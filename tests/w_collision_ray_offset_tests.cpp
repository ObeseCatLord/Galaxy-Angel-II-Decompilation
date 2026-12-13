#include "ga2gen.h"

#include "ga2/data_addr_wave_t29.h"
#include "ga2/vu0.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

#include <cstring>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    int runCollisionRayOffset()
    {
        using ::ga2::load;
        using ::ga2::store;
        constexpr uint32_t self = 0x00724000u, owner = 0x00725000u, game = 0x00726000u;
        constexpr uint32_t object = 0x00727000u, ray = 0x00728000u, transform = 0x00729000u, matrix = 0x0072a000u;
        constexpr uint32_t records = 0x0072b000u, entries = 0x0072c000u, selected = 0x0072d000u;
        constexpr uint32_t table = 0x0072e000u, record = 0x0072f000u, payload = 0x00730000u, value = 0x00731000u;
        constexpr uint32_t sp = 0x01fe0000u, ra = 0x00100200u, frame = sp - 0x50u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t gameIndex = 0x5fcu, gameMode = 0x4f0u, state = 0x14u;
        constexpr uint32_t directRadius = 0x7c0u, recordHandle = 0x76cu, radiusScale = 0x964u;
#else
        constexpr uint32_t gameIndex = 0x554u, gameMode = 0x450u, state = 0xau;
        constexpr uint32_t directRadius = 0x6e0u, recordHandle = 0x68cu, radiusScale = 0x85cu;
#endif
        const int before = counters().failures;
        installArena();
        PS2Runtime runtime;
        const auto vector = [](uint32_t address, float x, float y, float z, float w)
        {
            ::ga2::vu0::sqc2(address, _mm_setr_ps(x, y, z, w));
        };

        store<uint32_t>(kData_GameObjectPtr_C02874_2cca6c, game);
        store<uint32_t>(self + 0x2cu, owner);
        store<uint32_t>(self + 0x34u, transform);
        store<uint32_t>(transform + 8u, matrix);
        store<uint32_t>(game + gameIndex, 7u);
        store<uint32_t>(object + recordHandle, records);
        store<uint32_t>(records + 0x44u, entries);
        store<uint32_t>(records + 0x50u, 1u);
        store<uint32_t>(entries + 4u, selected);
        store<uint32_t>(selected, 2u);
        store<uint32_t>(records + 0x24u, table);
        store<uint32_t>(table + 8u, record);
        store<uint32_t>(record + 4u, payload);
        store<uint32_t>(payload + 0x20u, value);
        store<float>(object + directRadius, 1.f);
        store<float>(value + 0x24u, 1.f);
        store<float>(object + radiusScale, 2.f);
        vector(ray, 0.f, 0.f, 0.f, 5.f);
        vector(ray + 0x10u, 8.f, 0.f, 0.f, 1.f);
        store<float>(ray + 0x60u, -2.f);
        vector(matrix, 1.f, 0.f, 0.f, 0.f);
        vector(matrix + 0x10u, 0.f, 1.f, 0.f, 0.f);
        vector(matrix + 0x20u, 2.f, 3.f, 4.f, 9.f);
        vector(matrix + 0x30u, 40.f, 50.f, 60.f, 1.f);
        store<float>(self + 0xcu, 10.f);
        store<float>(self + 0x10u, 20.f);
        store<float>(self + 0x14u, 30.f);

        for (unsigned test = 0; test < 3; ++test)
        {
            const bool matrixPath = test == 0;
            const bool hit = test == 1;
            store<uint32_t>(owner + 0x168u, hit ? 8u : 7u);
            store<uint32_t>(game + gameMode, test == 2 ? 4u : 5u);
            store<uint32_t>(object + 0x16cu, hit ? state : 0u);
            vector(object + 0x190u, 5.f, hit ? 0.f : 3.f, 0.f, 0.f);
            store<float>(self + 0x18u, 81.f);
            store<float>(self + 0x1cu, 82.f);
            store<float>(self + 0x20u, 83.f);
            store<uint32_t>(self + 0x3cu, 99u);
            store<float>(frame, -123.f);

            R5900Context ctx{};
            ctx.pc = kAddr_Game_UpdateRaySphereOffset_C03092;
            ctx.r[4] = _mm_set_epi64x(4, self);
            ctx.r[5] = _mm_set_epi64x(5, object);
            ctx.r[6] = _mm_set_epi64x(6, ray);
            ctx.r[16] = _mm_set_epi64x(16, 123u);
            ctx.r[17] = _mm_set_epi64x(17, 456u);
            ctx.r[18] = _mm_set_epi64x(18, 789u);
            ctx.r[29] = _mm_set_epi64x(29, sp);
            ctx.r[31] = _mm_set_epi64x(31, ra);
            ctx.vu0_vf[0] = _mm_setr_ps(0.f, 0.f, 0.f, 1.f);
            const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&Game_UpdateRaySphereOffset_C03092, 0u>(::ga2::g_arena, &ctx, &runtime);

            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == (matrixPath ? 0u : hit ? 16u : 24u));
            GA2T_CHECK(ctx.pc == ra && ctx.branch_pc == kAddr_Game_UpdateRaySphereOffset_C03092 + 0x184u &&
                       !ctx.in_delay_slot);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == (matrixPath ? frame + 0x20u : hit ? 1u : 0u));
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[29]) == sp && _mm_cvtsi128_si64(ctx.r[31]) == ra);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[16]) == 123 && _mm_cvtsi128_si64(ctx.r[17]) == 456 &&
                       _mm_cvtsi128_si64(ctx.r[18]) == 789);
            GA2T_CHECK(load<uint32_t>(self + 0x3cu) == 0u);
            GA2T_CHECK(load<float>(self + 0x18u) == (matrixPath ? 6.f : hit ? 3.f : 81.f));
            GA2T_CHECK(load<float>(self + 0x1cu) == (matrixPath ? 14.f : hit ? 0.f : 82.f));
            GA2T_CHECK(load<float>(self + 0x20u) == (matrixPath ? 22.f : hit ? 0.f : 83.f));
            GA2T_CHECK(ctx.f[0] == (matrixPath ? 22.f : hit ? 3.f : -123.f));
            if (matrixPath)
            {
                GA2T_CHECK(::ga2::vu0::lane<::ga2::vu0::w>(ctx.vu0_vf[9]) == 9.f);
                GA2T_CHECK(::ga2::vu0::lane<::ga2::vu0::x>(ctx.vu0_acc) == 2.f);
            }
            else
            {
                GA2T_CHECK(ctx.f[12] == 4.f && ctx.vu0_q == 1.f);
                GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == (hit ? owner : value));
            }
        }
        return counters().failures - before;
    }
#if GA2_DISC_IS(EIGOU_1)
    int runCollisionRayOffsetC03180()
    {
        using ::ga2::load;
        using ::ga2::store;
        constexpr uint32_t self = 0x00724000u, owner = 0x00725000u, game = 0x00726000u;
        constexpr uint32_t collisionObject = 0x00727000u, ray = 0x00728000u;
        constexpr uint32_t matrix = 0x0072a000u;
        constexpr uint32_t records = 0x0072b000u, entries = 0x0072c000u, selected = 0x0072d000u;
        constexpr uint32_t table = 0x0072e000u, record = 0x0072f000u, payload = 0x00730000u, value = 0x00731000u;
        constexpr uint32_t sp = 0x01fe0000u, ra = 0x00100200u, frame = sp - 0x50u;
        constexpr uint32_t gameIndex = 0x5fcu, gameMode = 0x4f0u, state = 0x14u;
        constexpr uint32_t kOutputBase = collisionObject + 0x190u;
        const int before = counters().failures;
        installArena();
        PS2Runtime runtime;
        const auto high64 = [](const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8)));
        };
        const auto vector = [](uint32_t address, float x, float y, float z, float w)
        {
            ::ga2::vu0::sqc2(address, _mm_setr_ps(x, y, z, w));
        };

        store<uint32_t>(kData_GameObjectPtr_C02874_2cca6c, game);
        store<uint32_t>(self + 0x30u, owner);
        store<uint32_t>(self + 0x34u, matrix);
        store<uint32_t>(game + gameIndex, 7u);
        store<uint32_t>(owner + 0x168u, 7u);
        store<uint32_t>(collisionObject + 0x16cu, state);
        store<float>(collisionObject + 0x7c0u, 1.f);
        store<float>(collisionObject + 0x964u, 2.f);
        vector(ray, 0.f, 0.f, 0.f, 5.f);
        vector(ray + 0x10u, 8.f, 0.f, 0.f, 1.f);
        store<float>(ray + 0x60u, -2.f);
        vector(matrix, 1.f, 0.f, 0.f, 0.f);
        vector(matrix + 0x10u, 0.f, 1.f, 0.f, 0.f);
        vector(matrix + 0x20u, 2.f, 3.f, 4.f, 9.f);
        vector(matrix + 0x30u, 40.f, 50.f, 60.f, 1.f);
        store<float>(self + 0x10u, 10.f);
        store<float>(self + 0x14u, 20.f);
        store<float>(self + 0x18u, 30.f);

        // Prepare C02220's non-state lookup path too: handle -> table record -> value object.
        store<uint32_t>(collisionObject + 0x76cu, records);
        store<uint32_t>(records + 0x44u, entries);
        store<uint32_t>(records + 0x50u, 1u);
        store<uint32_t>(entries + 4u, selected);
        store<uint32_t>(selected, 2u);
        store<uint32_t>(records + 0x24u, table);
        store<uint32_t>(table + 8u, record);
        store<uint32_t>(record + 4u, payload);
        store<uint32_t>(payload + 0x20u, value);
        store<float>(value + 0x24u, 1.f);

        for (unsigned test = 0; test < 5; ++test)
        {
            const bool matrixPath = test == 0;
            const bool lookupRadius = test == 4;
            const bool hit = test == 1 || test == 3 || lookupRadius;
            const bool ownerMismatch = test == 3;
            const bool rayMiss = test == 2;
            store<uint32_t>(owner + 0x168u, ownerMismatch ? 8u : 7u);
            store<uint32_t>(game + gameMode, matrixPath ? 5u : 4u);
            store<uint32_t>(collisionObject + 0x16cu, lookupRadius ? 0u : state);
            vector(collisionObject + 0x190u, 5.f, rayMiss ? 3.f : 0.f, 0.f, 0.f);
            store<float>(self + 0x1cu, 81.f);
            store<float>(self + 0x20u, 82.f);
            store<float>(self + 0x24u, 83.f);
            store<uint32_t>(self + 0x40u, 99u);
            std::memset(mem(frame), 0xa5, 0x50u);

            R5900Context ctx{};
            for (unsigned reg = 1u; reg < 32u; ++reg)
                ctx.r[reg] = _mm_set_epi64x(0x1234000000000000ll + reg, 0x5678000000000000ll + reg);
            ctx.pc = kAddr_Game_UpdateRaySphereOffset_C03180;
            ::ga2::abi::setScalarReg(ctx.r[4], self);
            ::ga2::abi::setScalarReg(ctx.r[5], collisionObject);
            ::ga2::abi::setScalarReg(ctx.r[6], ray);
            ::ga2::abi::setScalarReg(ctx.r[16], 0x1111u);
            ::ga2::abi::setScalarReg(ctx.r[17], 0x2222u);
            ::ga2::abi::setScalarReg(ctx.r[18], 0x3333u);
            ::ga2::abi::setScalarReg(ctx.r[29], sp);
            ::ga2::abi::setScalarReg(ctx.r[31], ra);
            ctx.vu0_vf[0] = _mm_setr_ps(0.f, 0.f, 0.f, 1.f);
            const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&Game_UpdateRaySphereOffset_C03180, 0u>(::ga2::g_arena, &ctx, &runtime);
            const uint32_t result = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[2]));
            const uint64_t charged = runtime.eeScheduler().eeCycleCount() - cycles;

            GA2T_CHECK(charged == (matrixPath ? 0u : lookupRadius ? 24u : 16u));
            GA2T_CHECK(ctx.pc == ra && ctx.branch_pc == kAddr_Game_UpdateRaySphereOffset_C03180 + 0x180u &&
                       !ctx.in_delay_slot);
            GA2T_CHECK(result == (matrixPath ? frame + 0x20u : hit ? 1u : 0u));
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == result);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[29]) == sp && _mm_cvtsi128_si64(ctx.r[31]) == ra);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[16]) == 0x1111u && _mm_cvtsi128_si64(ctx.r[17]) == 0x2222u &&
                       _mm_cvtsi128_si64(ctx.r[18]) == 0x3333u);
            for (unsigned reg = 1u; reg < 32u; ++reg)
                if (matrixPath || reg != 25u) // C00070 writes both T9 lanes only on the ray path.
                    GA2T_CHECK(high64(ctx, reg) == 0x1234000000000000ull + reg);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[4]) == (matrixPath ? collisionObject : frame));
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[5]) == (matrixPath ? 7u : kOutputBase));
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[6]) == ray);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[7]) == (matrixPath ? game : frame + 0x10u));
            GA2T_CHECK(load<uint32_t>(self + 0x40u) == 0u);
            GA2T_CHECK(load<float>(self + 0x1cu) == (matrixPath ? 6.f : hit ? 3.f : 81.f));
            GA2T_CHECK(load<float>(self + 0x20u) == (matrixPath ? 14.f : hit ? 0.f : 82.f));
            GA2T_CHECK(load<float>(self + 0x24u) == (matrixPath ? 22.f : hit ? 0.f : 83.f));
            GA2T_CHECK(load<uint64_t>(frame + 0x30u) == 0x1111u && load<uint64_t>(frame + 0x38u) == 0x2222u &&
                       load<uint64_t>(frame + 0x40u) == 0x3333u && load<uint64_t>(frame + 0x48u) == ra);
            if (matrixPath)
            {
                GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[1]) == 0x3f800000u);
                GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == matrix);
                GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[25]) == -1073741824ll);
                GA2T_CHECK(load<float>(frame + 0x20u) == -4.f && load<float>(frame + 0x24u) == -6.f &&
                           load<float>(frame + 0x28u) == -8.f);
            }
            else if (hit)
            {
                GA2T_CHECK(load<float>(self + 0x1cu) == 3.f && load<float>(self + 0x20u) == 0.f &&
                           load<float>(self + 0x24u) == 0.f);
            }
            else if (rayMiss)
                GA2T_CHECK(load<float>(ray + 0x10u) == 8.f && load<float>(ray + 0x14u) == 0.f);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runCollisionRayOffsetC03180);
#endif

    GA2T_REGISTER(runCollisionRayOffset);
}
GA2_END_DISC_NS
#endif
