#include "ga2gen.h"
#include "ga2/data_addr_wave_t22.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        struct TypeEntry
        {
            uint32_t address;
            PS2Runtime::RecompiledFunction invoke;
        };
        constexpr TypeEntry taskTypes[]{
            {kAddr_Common_GameFrameTypeInfo_C06130, &::ga2::abi::callin<&Common_GameFrameTypeInfo_C06130, 0u>},
            {kAddr_Common_TaskTypeInfo_C06086, &::ga2::abi::callin<&Common_TaskTypeInfo_C06086, 0u>},
            {kAddr_Common_TaskTypeInfo_C06246, &::ga2::abi::callin<&Common_TaskTypeInfo_C06246, 0u>},
            {kAddr_Common_TaskTypeInfo_C06261, &::ga2::abi::callin<&Common_TaskTypeInfo_C06261, 0u>},
            {kAddr_Common_TaskTypeInfo_C06279, &::ga2::abi::callin<&Common_TaskTypeInfo_C06279, 0u>},
            {kAddr_Common_TaskTypeInfo_C06283, &::ga2::abi::callin<&Common_TaskTypeInfo_C06283, 0u>},
            {kAddr_Common_TaskTypeInfo_C06285, &::ga2::abi::callin<&Common_TaskTypeInfo_C06285, 0u>},
            {kAddr_Common_TaskTypeInfo_C06307, &::ga2::abi::callin<&Common_TaskTypeInfo_C06307, 0u>},
            {kAddr_Common_TaskTypeInfo_C06309, &::ga2::abi::callin<&Common_TaskTypeInfo_C06309, 0u>},
            {kAddr_Common_TaskTypeInfo_C06310, &::ga2::abi::callin<&Common_TaskTypeInfo_C06310, 0u>},
            {kAddr_Common_TaskTypeInfo_C06311, &::ga2::abi::callin<&Common_TaskTypeInfo_C06311, 0u>},
            {kAddr_Common_TaskTypeInfo_C06447, &::ga2::abi::callin<&Common_TaskTypeInfo_C06447, 0u>},
            {kAddr_Common_TaskTypeInfo_C06516, &::ga2::abi::callin<&Common_TaskTypeInfo_C06516, 0u>},
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            {kAddr_Common_TaskTypeInfo_C06517, &::ga2::abi::callin<&Common_TaskTypeInfo_C06517, 0u>},
#endif
            {kAddr_Common_TaskTypeInfo_C06554, &::ga2::abi::callin<&Common_TaskTypeInfo_C06554, 0u>},
            {kAddr_Common_TaskTypeInfo_C06555, &::ga2::abi::callin<&Common_TaskTypeInfo_C06555, 0u>},
            {kAddr_Common_TaskTypeInfo_C06556, &::ga2::abi::callin<&Common_TaskTypeInfo_C06556, 0u>},
            {kAddr_Common_TaskTypeInfo_C06558, &::ga2::abi::callin<&Common_TaskTypeInfo_C06558, 0u>},
            {kAddr_Common_TaskTypeInfo_C06561, &::ga2::abi::callin<&Common_TaskTypeInfo_C06561, 0u>},
            {kAddr_Common_TaskTypeInfo_C06564, &::ga2::abi::callin<&Common_TaskTypeInfo_C06564, 0u>},
            {kAddr_Common_TaskTypeInfo_C06578, &::ga2::abi::callin<&Common_TaskTypeInfo_C06578, 0u>},
            {kAddr_Common_TaskTypeInfo_C06579, &::ga2::abi::callin<&Common_TaskTypeInfo_C06579, 0u>},
            {kAddr_Common_TaskTypeInfo_C06581, &::ga2::abi::callin<&Common_TaskTypeInfo_C06581, 0u>},
            {kAddr_Common_TaskTypeInfo_C06582, &::ga2::abi::callin<&Common_TaskTypeInfo_C06582, 0u>},
            {kAddr_Common_TaskTypeInfo_C06583, &::ga2::abi::callin<&Common_TaskTypeInfo_C06583, 0u>},
            {kAddr_Common_TaskTypeInfo_C06584, &::ga2::abi::callin<&Common_TaskTypeInfo_C06584, 0u>},
            {kAddr_Common_TaskTypeInfo_C06585, &::ga2::abi::callin<&Common_TaskTypeInfo_C06585, 0u>},
            {kAddr_Common_TaskTypeInfo_C06589, &::ga2::abi::callin<&Common_TaskTypeInfo_C06589, 0u>},
            {kAddr_Common_TaskTypeInfo_C06593, &::ga2::abi::callin<&Common_TaskTypeInfo_C06593, 0u>},
            {kAddr_Common_TaskTypeInfo_C06608, &::ga2::abi::callin<&Common_TaskTypeInfo_C06608, 0u>},
            {kAddr_Common_TaskTypeInfo_C06614, &::ga2::abi::callin<&Common_TaskTypeInfo_C06614, 0u>},
            {kAddr_Common_TaskTypeInfo_C06616, &::ga2::abi::callin<&Common_TaskTypeInfo_C06616, 0u>},
            {kAddr_Common_TaskTypeInfo_C06620, &::ga2::abi::callin<&Common_TaskTypeInfo_C06620, 0u>},
            {kAddr_Common_TaskTypeInfo_C06635, &::ga2::abi::callin<&Common_TaskTypeInfo_C06635, 0u>},
            {kAddr_Common_TaskTypeInfo_C06636, &::ga2::abi::callin<&Common_TaskTypeInfo_C06636, 0u>},
            {kAddr_Common_TaskTypeInfo_C06637, &::ga2::abi::callin<&Common_TaskTypeInfo_C06637, 0u>},
            {kAddr_Common_TaskTypeInfo_C06651, &::ga2::abi::callin<&Common_TaskTypeInfo_C06651, 0u>},
            {kAddr_Common_TaskTypeInfo_C06308, &::ga2::abi::callin<&Common_TaskTypeInfo_C06308, 0u>},
            {kAddr_Common_TaskTypeInfo_C06349, &::ga2::abi::callin<&Common_TaskTypeInfo_C06349, 0u>},
            {kAddr_Common_TaskTypeInfo_C06359, &::ga2::abi::callin<&Common_TaskTypeInfo_C06359, 0u>},
            {kAddr_Common_TaskTypeInfo_C06380, &::ga2::abi::callin<&Common_TaskTypeInfo_C06380, 0u>},
            {kAddr_Common_TaskTypeInfo_C06424, &::ga2::abi::callin<&Common_TaskTypeInfo_C06424, 0u>},
            {kAddr_Common_TaskTypeInfo_C06430, &::ga2::abi::callin<&Common_TaskTypeInfo_C06430, 0u>},
            {kAddr_Common_TaskTypeInfo_C06431, &::ga2::abi::callin<&Common_TaskTypeInfo_C06431, 0u>},
            {kAddr_Common_TaskTypeInfo_C06432, &::ga2::abi::callin<&Common_TaskTypeInfo_C06432, 0u>},
            {kAddr_Common_TaskTypeInfo_C06486, &::ga2::abi::callin<&Common_TaskTypeInfo_C06486, 0u>},
            {kAddr_Common_TaskTypeInfo_C06634, &::ga2::abi::callin<&Common_TaskTypeInfo_C06634, 0u>},
            {kAddr_Common_TaskTypeInfo_C06442, &::ga2::abi::callin<&Common_TaskTypeInfo_C06442, 0u>},
            {kAddr_Common_TaskTypeInfo_C06458, &::ga2::abi::callin<&Common_TaskTypeInfo_C06458, 0u>},
            {kAddr_Common_TaskTypeInfo_C06459, &::ga2::abi::callin<&Common_TaskTypeInfo_C06459, 0u>},
            {kAddr_Common_TaskTypeInfo_C06444, &::ga2::abi::callin<&Common_TaskTypeInfo_C06444, 0u>},
            {kAddr_Common_TaskTypeInfo_C06446, &::ga2::abi::callin<&Common_TaskTypeInfo_C06446, 0u>},
            {kAddr_Common_TaskTypeInfo_C06449, &::ga2::abi::callin<&Common_TaskTypeInfo_C06449, 0u>},
            {kAddr_Common_TaskTypeInfo_C06452, &::ga2::abi::callin<&Common_TaskTypeInfo_C06452, 0u>},
            {kAddr_Common_TaskTypeInfo_C06453, &::ga2::abi::callin<&Common_TaskTypeInfo_C06453, 0u>},
            {kAddr_Common_TaskTypeInfo_C06455, &::ga2::abi::callin<&Common_TaskTypeInfo_C06455, 0u>},
            {kAddr_Common_TaskTypeInfo_C06457, &::ga2::abi::callin<&Common_TaskTypeInfo_C06457, 0u>},
        };
    }

    int runTaskTypes()
    {
        const int before = counters().failures;
        installArena();
        PS2Runtime runtime;
        for (const auto &type : taskTypes)
        {
            R5900Context ctx{};
            constexpr uint32_t stack = 0x1f00000u;
            constexpr uint32_t halt = 0x101000u;
            ::ga2::abi::setScalarReg(ctx.r[29], stack);
            ::ga2::abi::setScalarReg(ctx.r[31], halt);
            ctx.pc = type.address;
            runtime.eeScheduler().reset(::ga2::g_arena, ctx);
            type.invoke(::ga2::g_arena, &ctx, &runtime);
            const uint32_t object = static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[2]));
            GA2T_CHECK(ctx.pc == halt && !ctx.in_delay_slot);
            GA2T_CHECK(_mm_cvtsi128_si32(ctx.r[29]) == stack);
            GA2T_CHECK(object >= 0x400000u && object < 0x900000u);
            if (object < 0x400000u || object >= 0x900000u)
                continue;
            const bool gameFrame = type.address == kAddr_Common_GameFrameTypeInfo_C06130;
            const auto name = ::ga2::load<uint32_t>(object);
            GA2T_CHECK(name != 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(object + 4u) ==
                       (gameFrame ? kData_VtblUserTypeInfo_2d66e0 : kData_VtblClassTypeInfo_2d6680));
            if (!gameFrame)
            {
                GA2T_CHECK(::ga2::load<uint32_t>(object + 8u) != 0u);
                GA2T_CHECK(::ga2::load<uint32_t>(object + 12u) == 1u);
            }
            // A nonzero guard leaves the existing descriptor untouched.
            ::ga2::store<uint32_t>(object, 0x80000001u);
            const auto cycles = runtime.eeScheduler().eeCycleCount();
            ctx.pc = type.address;
            type.invoke(::ga2::g_arena, &ctx, &runtime);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == cycles);
            GA2T_CHECK(::ga2::load<uint32_t>(object) == 0x80000001u);
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[2])) == object);
            GA2T_CHECK(ctx.branch_pc == type.address + (gameFrame ? 0x38u : 0x4cu));
            ::ga2::store<uint32_t>(object, name);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runTaskTypes);
}
GA2_END_DISC_NS
