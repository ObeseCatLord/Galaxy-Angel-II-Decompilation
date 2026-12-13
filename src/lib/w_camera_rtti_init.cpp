#include "ga2gen.h"

#include "ga2/data_addr_wave_t22.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    inline uint64_t reg64(unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    inline void setReg(unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
    }

    inline uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kEntry = 0x00283b40u;
    constexpr uint32_t kObjectLui = 0x004e0000u;
    constexpr uint32_t kObject = 0x004e64f8u;
    constexpr uint32_t kName = 0x002da088u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kEntry = 0x0029f8d8u;
    constexpr uint32_t kObjectLui = 0x00500000u;
    constexpr uint32_t kObject = 0x00504078u;
    constexpr uint32_t kName = 0x002f6898u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kEntry = 0x00285600u;
    constexpr uint32_t kObjectLui = 0x004f0000u;
    constexpr uint32_t kObject = 0x004e8178u;
    constexpr uint32_t kName = 0x002dbc08u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kEntry = 0x002ac658u;
    constexpr uint32_t kObjectLui = 0x00510000u;
    constexpr uint32_t kObject = 0x005128f8u;
    constexpr uint32_t kName = 0x00304b18u;
#else
    constexpr uint32_t kEntry = 0x002a0958u;
    constexpr uint32_t kObjectLui = 0x00500000u;
    constexpr uint32_t kObject = 0x005054f8u;
    constexpr uint32_t kName = 0x002f7998u;
#endif
}

// orig zettai 0x00283b40, mugen-1 0x0029f8d8, mugen-2 0x00285600, eigou-1 0x002ac658, eigou-2 0x002a0958; cluster C06188
// RTTI name hint __tf7CCamera: lazily construct the one-time __user_type_info object, then return its guest address.
::ga2::gptr<void> __tf7CCamera_C06188()
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint64_t entrySp = reg64(29);
    const uint32_t frameSp = static_cast<uint32_t>(entrySp - 0x10u);
    const uint32_t entry = kEntry;

    // Model the stock ADDIU to SP as a scalar 32-bit write: it changes the low
    // lane while retaining the SIMD upper lane. GuestFrame intentionally does not.
    setReg(29, sign32(frameSp));
    ::ga2::store<uint64_t>(frameSp, reg64(16));
    setReg(2, sign32(kObjectLui)); // LUI v0, object high half
    setReg(16, sign32(kObject));
    const int32_t guard = ::ga2::load<int32_t>(kObject);
    setReg(3, sign32(static_cast<uint32_t>(guard))); // lw v1,0(s0)
    setReg(4, sign32(kObject));                     // daddu a0,s0,zero
    ::ga2::store<uint64_t>(frameSp + 8u, reg64(31)); // bnez delay-slot sd ra,8(sp)

    if (guard == 0)
    {
        setReg(5, sign32(kName));
        setReg(31, entry + 0x2cu);
        ctx->pc = kAddr___user_type_info___user_type_info;
        ctx->branch_pc = entry + 0x24u;
        ctx->in_delay_slot = false;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(8u);
        // Resume from the live checkpoint context. The guest callee receives
        // its current a0/a1, which may have been updated while parked.
        __user_type_info___user_type_info(reg64(4), static_cast<uint32_t>(reg64(5)));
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
        // The taken guard branch executes sd ra in its delay slot and resumes at +0x2c.
        ctx->pc = entry + 0x2cu;
        ctx->branch_pc = entry + 0x18u;
        ctx->in_delay_slot = false;
    }

    ctx = ::ga2::g_env.ctx;
    const uint64_t liveSp = reg64(29);
    const uint32_t liveFrameSp = static_cast<uint32_t>(liveSp);
    const uint64_t liveRa = ::ga2::load<uint64_t>(liveFrameSp + 8u);
    const uint64_t liveS0 = reg64(16);
    setReg(2, liveS0); // daddu v0,s0,zero
    setReg(16, ::ga2::load<uint64_t>(liveFrameSp));
    setReg(31, liveRa);
    setReg(29, sign32(static_cast<uint32_t>(liveFrameSp + 0x10u)));
    ctx->pc = static_cast<uint32_t>(liveRa);
    ctx->branch_pc = entry + 0x38u;
    ctx->in_delay_slot = false;
    return ::ga2::gptr<void>(static_cast<uint32_t>(liveS0));
}

GA2_END_DISC_NS
