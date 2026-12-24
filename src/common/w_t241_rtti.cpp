// t241: the RTTI initializer of CLight (name from the executable's RTTI symbol __tf6CLight), the same code as
// __tf7CCamera (w_camera_rtti_init.cpp) with its own object and name.
#include "ga2gen.h"

#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t reg241(unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index])); }
    void setReg241(unsigned index, uint64_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value); }
    uint64_t sign241(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kLightObject = 0x004e64f0u, kLightName = 0x002da080u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kLightObject = 0x00504070u, kLightName = 0x002f6890u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kLightObject = 0x004e8170u, kLightName = 0x002dbc00u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLightObject = 0x005128f0u, kLightName = 0x00304b10u;
#else
    constexpr uint32_t kLightObject = 0x005054f0u, kLightName = 0x002f7990u;
#endif
}

// orig zettai 0x00283ad8, mugen-1 0x0029f870, mugen-2 0x00285598, eigou-1 0x002ac5f0, eigou-2 0x002a08f0; cluster C06187
// RTTI name __tf6CLight: constructs the __user_type_info object once (guard: its first word) and returns its address.
// Frame 0x10: s0 +0, ra +8. The accessor leaves behind it in the cluster are other entries.
::ga2::gptr<void> __tf6CLight()
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr___tf6CLight;
    const uint32_t frameSp = static_cast<uint32_t>(reg241(29) - 0x10u);
    setReg241(29, sign241(frameSp));
    ::ga2::store<uint64_t>(frameSp, reg241(16));
    setReg241(2, sign241((kLightObject + 0x8000u) & 0xffff0000u));
    setReg241(16, sign241(kLightObject));
    const int32_t guard = ::ga2::load<int32_t>(kLightObject);
    setReg241(3, sign241(static_cast<uint32_t>(guard)));
    setReg241(4, sign241(kLightObject));
    ::ga2::store<uint64_t>(frameSp + 8u, reg241(31)); // delay slot of the bnez

    if (guard == 0)
    {
        setReg241(5, sign241(kLightName));
        setReg241(31, entry + 0x2cu);
        ctx->pc = kAddr___user_type_info___user_type_info;
        ctx->branch_pc = entry + 0x24u;
        ctx->in_delay_slot = false;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(8u);
        // the callee gets the live a0 / a1, which may have changed while parked
        __user_type_info___user_type_info(reg241(4), static_cast<uint32_t>(reg241(5)));
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + 0x2cu;
        ctx->branch_pc = kAddr___user_type_info___user_type_info;
        ctx->in_delay_slot = false;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
    else
    {
        ctx->pc = entry + 0x2cu;
        ctx->branch_pc = entry + 0x18u;
        ctx->in_delay_slot = false;
    }

    ctx = ::ga2::g_env.ctx;
    const uint32_t liveSp = static_cast<uint32_t>(reg241(29));
    const uint64_t ra = ::ga2::load<uint64_t>(liveSp + 8u);
    const uint64_t object = reg241(16);
    setReg241(2, object);
    setReg241(16, ::ga2::load<uint64_t>(liveSp));
    setReg241(31, ra);
    setReg241(29, sign241(liveSp + 0x10u));
    ctx->pc = static_cast<uint32_t>(ra);
    ctx->branch_pc = entry + 0x38u;
    ctx->in_delay_slot = false;
    return ::ga2::gptr<void>(static_cast<uint32_t>(object));
}
GA2_END_DISC_NS
