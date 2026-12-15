#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/ee.h"
#include "ps2_syscalls.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t j3Reg(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }

    uint32_t j3Low(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[index]));
    }

    uint64_t j3Sx(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void j3Set(R5900Context &ctx, unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[index], value);
    }

    void j3SetWord(R5900Context &ctx, unsigned index, uint32_t value)
    {
        j3Set(ctx, index, j3Sx(value));
    }

    void j3CrossBlock(R5900Context *&ctx, uint32_t nextPc)
    {
        ctx = ::ga2::g_env.ctx;
        ctx->in_delay_slot = false;
        ctx->pc = nextPc;
        // This split generated block costs one dispatcher charge. spin(8) both
        // accounts for it and serves a due checkpoint; that checkpoint resumes
        // this native continuation in place. Adding fiberVirtualPass after an
        // event checkpoint charged a second dispatcher pass (event12 +8).
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    }
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001b2298; cluster C02522
// Copies four aligned quadwords from self+0x64's pointed-to record to self+0x70, then stores the shared global word at self+0xb0.
void C02522(::ga2::gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t object = self.addr;
    const uint32_t source = ::ga2::load<uint32_t>(object + 0x64u);
    const bool guestEntry = ctx && ctx->pc == kAddr_C02522;

    if (guestEntry)
    {
        j3SetWord(*ctx, 5u, object + 0x60u); // addiu a1,a0,0x60
        j3SetWord(*ctx, 2u, source);         // lw v0,4(a1)
        ctx->branch_pc = kAddr_C02522 + 8u;
        ctx->in_delay_slot = false;
        j3SetWord(*ctx, 4u, object + 0x70u); // unconditional beqz delay slot
    }

    if (source != 0u)
    {
        for (unsigned i = 0; i < 4u; ++i)
        {
            const uint32_t src = (source + i * 0x10u) & ~0x0fu;
            const __m128i value = ::ga2::load128(src);
            if (ctx && ctx->pc == kAddr_C02522)
                ctx->r[8u + i] = value;
            ::ga2::store128((object + 0x70u + i * 0x10u) & ~0x0fu, value);
        }
    }

    if (guestEntry)
    {
        j3CrossBlock(ctx, kAddr_C02522 + 0x30u); // separate registered block at 0x1b22c8
        ctx = ::ga2::g_env.ctx;
    }

    constexpr uint32_t kGlobalPointer = 0x002f7070u;
    const uint32_t globalObject = ::ga2::load<uint32_t>(kGlobalPointer);
    const uint32_t globalValue = ::ga2::load<uint32_t>(globalObject + 0x4f0u);
    if (ctx && ctx->pc == kAddr_C02522 + 0x30u)
    {
        j3SetWord(*ctx, 2u, 0x002f0000u); // lui v0,0x2f
        j3SetWord(*ctx, 3u, globalObject); // lw v1,0x7070(v0)
        j3SetWord(*ctx, 4u, globalValue); // lw a0,0x4f0(v1)
        ::ga2::store<uint32_t>(j3Low(*ctx, 5u) + 0x50u, globalValue); // jr delay slot
        ctx->branch_pc = kAddr_C02522 + 0x3cu;
        ctx->in_delay_slot = false;
        ctx->pc = j3Low(*ctx, 31u);
    }
    else
    {
        ::ga2::store<uint32_t>(object + 0xb0u, globalValue);
    }
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001effc8; cluster C03266
// Parses one hexadecimal byte. The native follows every registered continuation: the digit, lowercase, uppercase, and
// reject paths cross the same generated block entries and JR delay slots as the stock routine.
uint32_t C03266(uint32_t value, ::ga2::gptr<uint32_t> output)
{
    (void)output; // a1 is already live in the guest context; generated code never rewrites it.
    auto *ctx = ::ga2::g_env.ctx;
    j3SetWord(*ctx, 6u, value - 0x30u); // addiu a2,a0,-0x30
    j3SetWord(*ctx, 2u, value - 0x61u); // addiu v0,a0,-0x61
    j3CrossBlock(ctx, kAddr_C03266 + 8u);
    ctx = ::ga2::g_env.ctx;

    const bool isDigit = j3Reg(*ctx, 6u) < 10u;
    const bool isLower = j3Reg(*ctx, 2u) < 6u;
    j3Set(*ctx, 3u, isDigit ? 1u : 0u); // sltiu v1,a2,10
    j3Set(*ctx, 2u, isLower ? 1u : 0u); // sltiu v0,v0,6 in beq delay slot
    ctx->branch_pc = kAddr_C03266 + 0x0cu;
    ctx->in_delay_slot = false;

    if (isDigit)
    {
        ::ga2::store<uint32_t>(j3Low(*ctx, 5u), j3Low(*ctx, 6u)); // sw at +0x14
        j3CrossBlock(ctx, kAddr_C03266 + 0x18u);
        ctx = ::ga2::g_env.ctx;
        const uint32_t target = j3Low(*ctx, 31u);
        j3SetWord(*ctx, 2u, 1u); // jr delay slot at +0x1c
        ctx->branch_pc = kAddr_C03266 + 0x18u;
        ctx->pc = target;
        ctx->in_delay_slot = false;
        return 1u;
    }

    j3CrossBlock(ctx, kAddr_C03266 + 0x20u); // branch at +0x0c to 0x1effe8
    ctx = ::ga2::g_env.ctx;
    const bool tryUpper = j3Reg(*ctx, 2u) == 0u;
    if (tryUpper)
    {
        j3SetWord(*ctx, 2u, j3Low(*ctx, 4u) - 0x41u); // beql delay slot
        ctx->branch_pc = kAddr_C03266 + 0x20u;
        j3CrossBlock(ctx, kAddr_C03266 + 0x30u); // target 0x1efff8
        ctx = ::ga2::g_env.ctx;
        const bool isUpper = j3Reg(*ctx, 2u) < 6u;
        j3Set(*ctx, 2u, isUpper ? 1u : 0u);
        j3CrossBlock(ctx, kAddr_C03266 + 0x34u); // continuation 0x1efffc
        ctx = ::ga2::g_env.ctx;
        const bool upperValid = j3Reg(*ctx, 2u) != 0u;
        j3SetWord(*ctx, 3u, j3Low(*ctx, 4u) - 0x37u); // beq delay slot
        ctx->branch_pc = kAddr_C03266 + 0x34u;
        if (!upperValid)
        {
            j3CrossBlock(ctx, kAddr_C03266 + 0x48u); // reject exit at 0x1f0010
            ctx = ::ga2::g_env.ctx;
            const uint32_t target = j3Low(*ctx, 31u);
            j3Set(*ctx, 2u, 0u); // jr delay slot
            ctx->branch_pc = kAddr_C03266 + 0x48u;
            ctx->pc = target;
            ctx->in_delay_slot = false;
            return 0u;
        }
    }
    else
    {
        // beql at +0x20 is not taken: its delay slot is annulled, preserving branch_pc from +0x0c.
        j3CrossBlock(ctx, kAddr_C03266 + 0x28u); // lowercase path at 0x1efff0
        ctx = ::ga2::g_env.ctx;
        j3SetWord(*ctx, 3u, j3Low(*ctx, 4u) - 0x57u); // unconditional branch delay slot
        ctx->branch_pc = kAddr_C03266 + 0x28u;
    }

    j3CrossBlock(ctx, kAddr_C03266 + 0x3cu); // join at 0x1f0004
    ctx = ::ga2::g_env.ctx;
    j3SetWord(*ctx, 2u, 1u);
    const uint32_t target = j3Low(*ctx, 31u);
    const uint32_t decoded = j3Low(*ctx, 3u);
    ::ga2::store<uint32_t>(j3Low(*ctx, 5u), decoded); // jr delay slot at +0x44
    ctx->branch_pc = kAddr_C03266 + 0x40u;
    ctx->pc = target;
    ctx->in_delay_slot = false;
    return 1u;
}
#endif

// orig zettai 0x002410e8, mugen-1 0x0025ace8, mugen-2 0x00242b98, eigou-1 0x002679e8, eigou-2 0x0025bd58; cluster C04972
// Applies the two offset-table adjustments to a record, then follows the shared JR continuation and its v0=1 delay slot.
int32_t C04972(uint32_t destination, uint32_t sourceOffset, uint32_t valueOffset, uint32_t correctionOffset)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kGlobals = 0x002cf88cu;
    constexpr uint32_t kBranch = 0x241108u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kGlobals = 0x002ebe8cu;
    constexpr uint32_t kBranch = 0x25ad08u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kGlobals = 0x002d138cu;
    constexpr uint32_t kBranch = 0x242bb8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kGlobals = 0x002f9f8cu;
    constexpr uint32_t kBranch = 0x267a08u;
#else
    constexpr uint32_t kGlobals = 0x002ecf4cu;
    constexpr uint32_t kBranch = 0x25bd78u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t offsetA = ::ga2::load<uint32_t>(kGlobals + 4u);
    const uint32_t offsetB = ::ga2::load<uint32_t>(kGlobals);
    const uint32_t output = ::ga2::load<uint32_t>(sourceOffset + offsetA);
    const uint32_t outAddress = destination + offsetA;
    const uint32_t valueAddress = correctionOffset + offsetB;
    const uint32_t correctionAddress = valueOffset + offsetB;
    uint32_t result = correctionOffset + offsetB;

    if (ctx && ctx->pc == kAddr_C04972)
    {
        j3SetWord(*ctx, 2u, kGlobals - 0x4cu);
        j3SetWord(*ctx, 3u, offsetA);
        j3SetWord(*ctx, 8u, offsetB);
        j3SetWord(*ctx, 5u, sourceOffset + offsetA);
        j3SetWord(*ctx, 4u, outAddress);
        j3SetWord(*ctx, 5u, output);
        j3SetWord(*ctx, 2u, result);
        j3SetWord(*ctx, 3u, correctionAddress);
        ctx->branch_pc = kBranch;
        ctx->in_delay_slot = false;
    }

    if (output != 0u)
    {
        const uint32_t operand = ::ga2::load<uint32_t>(valueAddress);
        const uint32_t correction = ::ga2::load<uint32_t>(correctionAddress);
        result = output - operand;
        const uint32_t adjusted = correction + result;
        ::ga2::store<uint32_t>(outAddress, adjusted);
        if (ctx && ctx->pc == kAddr_C04972)
        {
            j3SetWord(*ctx, 2u, operand);
            j3SetWord(*ctx, 3u, correction);
            j3SetWord(*ctx, 2u, result);
            j3SetWord(*ctx, 3u, adjusted);
        }
    }

    if (ctx && ctx->pc == kAddr_C04972)
    {
        j3CrossBlock(ctx, kAddr_C04972 + 0x3cu);
        ctx = ::ga2::g_env.ctx;
        const uint32_t target = j3Low(*ctx, 31u);
        j3SetWord(*ctx, 2u, 1u); // addiu v0,zero,1 in the JR delay slot
        ctx->branch_pc = kAddr_C04972 + 0x3cu;
        ctx->in_delay_slot = false;
        ctx->pc = target;
    }
    return 1;
}

namespace
{
    void j3CallSema(R5900Context *&ctx, uint32_t entry, uint32_t callOffset, bool waiting)
    {
        auto *runtime = ::ga2::g_env.runtime;
        auto &scheduler = runtime->eeScheduler();
        const bool inFiber = scheduler.fiberBoundaries(ctx);
        const uint64_t epoch = inFiber ? scheduler.fiberEpoch() : 0u;
        j3Set(*ctx, 31u, entry + callOffset + 8u);
        ctx->branch_pc = entry + callOffset;
        ctx->in_delay_slot = false;
        ctx->pc = waiting ? kAddr_WaitSema : kAddr_SignalSema;
        ::ga2::abi::spin(8u);

        ctx = ::ga2::g_env.ctx;
        const uint64_t id = j3Sx(j3Low(*ctx, 4u));
        if (waiting)
            (void)WaitSema(id);
        else
            (void)SignalSema(id);
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + callOffset + 8u;

        if (inFiber && scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    void j3RestoreSemaphoreCaller(R5900Context &ctx, uint32_t entry, uint32_t frame, uint32_t jrOffset)
    {
        j3Set(ctx, 16u, ::ga2::load<uint64_t>(frame));
        j3Set(ctx, 17u, ::ga2::load<uint64_t>(frame + 8u));
        j3Set(ctx, 31u, ::ga2::load<uint64_t>(frame + 0x10u));
        const uint32_t target = j3Low(ctx, 31u);
        ctx.branch_pc = entry + jrOffset;
        ctx.in_delay_slot = false;
        j3SetWord(ctx, 29u, frame + 0x20u);
        ctx.pc = target;
    }
}

// orig zettai 0x00246b40, mugen-1 0x00260740, mugen-2 0x002485f0, eigou-1 0x0026d480, eigou-2 0x002617b0; cluster C05088
// Waits on self+0x40, reads self+0x44 while holding the semaphore, then signals it and returns that saved word.
int32_t C05088(::ga2::gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_C05088;
    const uint32_t frame = j3Low(*ctx, 29u) - 0x20u;
    j3SetWord(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, j3Reg(*ctx, 16u));
    ::ga2::store<uint64_t>(frame + 8u, j3Reg(*ctx, 17u));
    ::ga2::store<uint64_t>(frame + 0x10u, j3Reg(*ctx, 31u));
    j3Set(*ctx, 16u, j3Reg(*ctx, 4u)); // daddu s0,a0,zero copies all 64 bits.

    const uint32_t id = ::ga2::load<uint32_t>(self.addr + 0x40u);
    j3Set(*ctx, 4u, j3Sx(id));
    j3CallSema(ctx, entry, 0x14u, true);
    ctx = ::ga2::g_env.ctx;
    const uint32_t savedValue = ::ga2::load<uint32_t>(j3Low(*ctx, 16u) + 0x44u);
    j3SetWord(*ctx, 17u, savedValue);
    j3Set(*ctx, 4u, j3Sx(::ga2::load<uint32_t>(j3Low(*ctx, 16u) + 0x40u)));
    j3CallSema(ctx, entry, 0x20u, false);
    ctx = ::ga2::g_env.ctx;
    j3Set(*ctx, 2u, j3Reg(*ctx, 17u)); // daddu v0,s1,zero
    const int32_t result = static_cast<int32_t>(j3Low(*ctx, 2u));
    j3RestoreSemaphoreCaller(*ctx, entry, j3Low(*ctx, 29u), 0x38u);
    return result;
}

// orig zettai 0x00246b80, mugen-1 0x00260780, mugen-2 0x00248630, eigou-1 0x0026d4c0, eigou-2 0x002617f0; cluster C05089
// Waits on self+0x40, then combines the signed words at +0x10 and +0x14 as (word0<<10)+word1 before signaling.
int32_t C05089(::ga2::gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_C05089;
    const uint32_t frame = j3Low(*ctx, 29u) - 0x20u;
    j3SetWord(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, j3Reg(*ctx, 16u));
    ::ga2::store<uint64_t>(frame + 8u, j3Reg(*ctx, 17u));
    ::ga2::store<uint64_t>(frame + 0x10u, j3Reg(*ctx, 31u));
    j3Set(*ctx, 16u, j3Reg(*ctx, 4u)); // daddu s0,a0,zero copies all 64 bits.

    j3Set(*ctx, 4u, j3Sx(::ga2::load<uint32_t>(self.addr + 0x40u)));
    j3CallSema(ctx, entry, 0x14u, true);
    ctx = ::ga2::g_env.ctx;
    j3SetWord(*ctx, 17u, ::ga2::load<uint32_t>(j3Low(*ctx, 16u) + 0x10u));
    j3SetWord(*ctx, 2u, ::ga2::load<uint32_t>(j3Low(*ctx, 16u) + 0x14u));
    j3Set(*ctx, 4u, j3Sx(::ga2::load<uint32_t>(j3Low(*ctx, 16u) + 0x40u)));
    j3SetWord(*ctx, 17u, (static_cast<uint32_t>(j3Low(*ctx, 17u)) << 10) + j3Low(*ctx, 2u));
    j3CallSema(ctx, entry, 0x2cu, false);
    ctx = ::ga2::g_env.ctx;
    j3Set(*ctx, 2u, j3Reg(*ctx, 17u));
    const int32_t result = static_cast<int32_t>(j3Low(*ctx, 2u));
    j3RestoreSemaphoreCaller(*ctx, entry, j3Low(*ctx, 29u), 0x44u);
    return result;
}

GA2_END_DISC_NS
