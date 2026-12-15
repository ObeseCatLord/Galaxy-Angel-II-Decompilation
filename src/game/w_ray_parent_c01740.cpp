#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t reg64(unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    void setReg64(unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
    }

    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void setS32(unsigned index, uint32_t value)
    {
        setReg64(index, sign32(value));
    }
}

// orig zettai 0x00169f00, mugen-1 0x00174930, mugen-2 0x0016b9a0, eigou-1 0x001785f0, eigou-2 0x00175450; cluster C01833
// Stores f12 at object+0x184 and v0=1 at object+0x164 in the JR delay slot.
uint32_t Game_C01833(gptr<void> object, float value)
{
    auto *const ctx = ::ga2::g_env.ctx;
    ctx->pc = kAddr_Game_C01833;
    uint32_t valueBits = 0u;
    std::memcpy(&valueBits, &value, sizeof(valueBits)); // SWC1 stores the raw single-precision lane.
    field<uint32_t>(object, 0x184u) = valueBits;

    setS32(2u, 1u); // addiu v0,zero,1
    field<uint32_t>(object, 0x164u) = 1u; // sw v0,0x164(a0), the jr ra delay slot.
    ctx->branch_pc = kAddr_Game_C01833 + 0x08u;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(reg64(31u));
    return 1u;
}

// orig zettai 0x00165c18, mugen-1 0x00170218, mugen-2 0x001676b8, eigou-1 0x00173ee8, eigou-2 0x00170d38; cluster C01740
// Loads the child object in the JAL delay slot, charges its eight-cycle dispatch edge, then restores RA and SP.
uint32_t Game_C01740(gptr<void> self, float value)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Game_C01740;
    ctx->pc = entry;
    ctx->f[12] = value; // The typed native call carries the original live f12 argument.
    const uint64_t entryRa = reg64(31u);
    const uint32_t entrySp = static_cast<uint32_t>(reg64(29u));
    const uint32_t frameSp = entrySp - 0x10u;

    // addiu sp,sp,-0x10; sd ra,0(sp)
    setS32(29u, frameSp);
    ::ga2::at<uint64_t>(frameSp) = entryRa;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t childOffset = 0x6fcu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t childOffset = 0xba0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t childOffset = 0xd8cu;
#endif

    // The emitted JAL writes RA before its delay slot loads a0. Its target is the native C01833 body.
    setS32(31u, entry + 0x10u);
    const uint32_t childObject = field<uint32_t>(self, childOffset);
    setS32(4u, childObject); // lw a0,disc-specific offset(self), with sign extension.
    ctx->branch_pc = entry + 0x08u;
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Game_C01833;
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const auto epoch = scheduler.fiberEpoch();
    ::ga2::abi::spin(8u); // generated JAL dispatch charge / checkpoint.

    // The checkpoint may park and resume this native frame; reacquire its live environment and lanes.
    ctx = ::ga2::g_env.ctx;
    const uint32_t liveChildObject = static_cast<uint32_t>(reg64(4u));
    const float liveValue = ctx->f[12];
    const uint32_t result = Game_C01833(gptr<void>(liveChildObject), liveValue);

    // A suspended JAL resumes through the dispatcher at the parent epilogue.
    ctx = ::ga2::g_env.ctx;
    if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
    {
        scheduler.fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }

    // ld ra,0(sp); jr ra; addiu sp,sp,0x10 in the return delay slot.
    ctx = ::ga2::g_env.ctx;
    const uint32_t liveSp = static_cast<uint32_t>(reg64(29u));
    setReg64(31u, ::ga2::at<uint64_t>(liveSp));
    const uint32_t returnPc = static_cast<uint32_t>(reg64(31u));
    setS32(29u, liveSp + 0x10u);
    ctx->branch_pc = entry + 0x14u;
    ctx->in_delay_slot = false;
    ctx->pc = returnPc;
    return result;
}
GA2_END_DISC_NS
