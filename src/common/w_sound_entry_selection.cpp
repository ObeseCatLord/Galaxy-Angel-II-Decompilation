// The vector length leaf and its call-closed keyed-entry wrapper.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::gptr;

    uint64_t scalar(unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[reg]));
    }
    void setScalar(unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], value);
    }
    uint64_t signWord(uint32_t bits)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(bits)));
    }
}

// orig zettai 0x0012beb0, mugen-1 0x0012c728, mugen-2 0x0012c570, eigou-1 0x0012c888, eigou-2 0x0012c728; cluster C00762
// Returns the four-component Euclidean distance between two vectors, retaining the listing's VU and stack operations.
float Common_DistanceBetweenVec4_C00762(gptr<const void> first, gptr<const void> second)
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entrySp = static_cast<uint32_t>(scalar(29));
    const uint32_t frameSp = entrySp - 0x30u;
    setScalar(29, signWord(frameSp)); // addiu sp,sp,-0x30
    setScalar(2, signWord(frameSp + 0x20u)); // addiu v0,sp,0x20

    vu::set(4, vu::lqc2(first.addr));
    vu::set(5, vu::lqc2(second.addr));
    vu::set(4, vu::sub<vu::XYZW>(vu::reg(4), vu::reg(4), vu::reg(5)));
    vu::sqc2(frameSp + 0x20u, vu::reg(4));

    const uint64_t lowVector = ::ga2::load<uint64_t>(frameSp + 0x20u);
    const uint64_t highVector = ::ga2::load<uint64_t>(frameSp + 0x28u);
    setScalar(4, lowVector); // ld a0,0x20(sp)
    setScalar(3, signWord(frameSp + 0x10u)); // addiu v1,sp,0x10
    setScalar(2, highVector); // ld v0,0x28(sp)
    ::ga2::store<uint64_t>(frameSp + 0x10u, lowVector);
    ::ga2::store<uint64_t>(frameSp + 0x18u, highVector);

    ctx->r[25] = ::ga2::vu0::qmfc2(vu::lqc2(frameSp + 0x10u)); // lq t9,0(v1)
    ::ga2::store128(frameSp, ctx->r[25]); // sq t9,0(sp)

    ctx->f[0] = ::ga2::load<float>(frameSp + 0x00u);
    ctx->f[3] = ::ga2::load<float>(frameSp + 0x04u);
    ctx->f[0] = ctx->f[0] * ctx->f[0];
    ctx->f[2] = ::ga2::load<float>(frameSp + 0x08u);
    ctx->f[3] = ctx->f[3] * ctx->f[3];
    ctx->f[1] = ::ga2::load<float>(frameSp + 0x0cu);
    ctx->f[2] = ctx->f[2] * ctx->f[2];
    ctx->f[1] = ctx->f[1] * ctx->f[1];
    ctx->f[0] = ctx->f[0] + ctx->f[3];
    ctx->f[0] = ctx->f[0] + ctx->f[2];
    ctx->f[0] = ctx->f[0] + ctx->f[1];
    ctx->f[0] = vu::sqrt(ctx->f[0]); // Generated C1 sqrt.s uses the EE FPU helper.

    setScalar(29, signWord(entrySp)); // addiu sp,sp,0x30 in the jr delay slot
    ctx->branch_pc = kAddr_Common_DistanceBetweenVec4_C00762 + 0x64u;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
    return ctx->f[0];
}

// orig zettai 0x00132538, mugen-1 0x00132eb8, mugen-2 0x00132bf8, eigou-1 0x00133018, eigou-2 0x00132eb8; cluster C00906
// Loads the first vector from self+0x10 and the second from D08124+4, then tail-calls the vector distance leaf.
float Common_DistanceToKeyedEntry_C00906(gptr<void> self)
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Common_DistanceToKeyedEntry_C00906;
    const uint32_t entrySp = static_cast<uint32_t>(scalar(29));
    const uint32_t frameSp = entrySp - 0x10u;
    const uint64_t entryRa = scalar(31);
    const uint64_t entryS0 = scalar(16);
    setScalar(29, signWord(frameSp)); // addiu sp,sp,-0x10
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    setScalar(2, 0x002c0000u); // lui v0,0x2c
#elif GA2_DISC_IS(MUGEN_1)
    setScalar(2, 0x002d0000u); // lui v0,0x2d
#else
    setScalar(2, 0x002e0000u); // lui v0,0x2e
#endif
    ::ga2::store<uint64_t>(frameSp + 8u, entryRa); // sd ra,8(sp)
    ::ga2::store<uint64_t>(frameSp, entryS0); // sd s0,0(sp)
    const uint32_t table = ::ga2::load<uint32_t>(kData_KeyedEntryTablePtr);
    const int32_t tableSigned = static_cast<int32_t>(table);
    setScalar(3, static_cast<uint64_t>(static_cast<int64_t>(tableSigned))); // lw v1, global pointer
    const int32_t firstBits = ::ga2::load<int32_t>(self.addr + 0x10u);
    setScalar(16, static_cast<uint64_t>(static_cast<int64_t>(firstBits))); // lw s0,0x10(a0)
    setScalar(31, entry + 0x20u); // jal continuation
    ctx->pc = entry + 0x1cu;
    ctx->branch_pc = entry + 0x18u;
    ctx->in_delay_slot = true;
    const int32_t secondBits = ::ga2::load<int32_t>(table + 4u);
    setScalar(4, static_cast<uint64_t>(static_cast<int64_t>(secondBits))); // lw a0,4(v1) in JAL delay slot
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Common_ReturnArg0;
    auto *runtime = ::ga2::g_env.runtime;
    const bool hasRuntime = runtime != nullptr;
    const uint64_t epoch = hasRuntime ? runtime->eeScheduler().fiberEpoch() : 0u;
    ::ga2::abi::spin(8u); // The generated JAL dispatches C00915 at an 8-cycle checkpoint.

    R5900Context *live = ::ga2::g_env.ctx;
    const uint64_t childValue = Common_ReturnArg0(scalar(4)); // JR delay slot copies the live a0 to v0.
    setScalar(2, childValue);
    ctx = live;
    ctx->branch_pc = kAddr_Common_ReturnArg0;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(scalar(31)); // JR $ra returns to the live JAL link.
    if (hasRuntime) {
        auto &scheduler = runtime->eeScheduler();
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx)) {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        ctx = ::ga2::g_env.ctx;
    }

    // Execute the continuation from live GPRs and the live stack after any
    // scheduler pass. The generated tail jump consumes v0 and restores s0/ra.
    const uint32_t liveSp = static_cast<uint32_t>(scalar(29));
    setScalar(4, scalar(16)); // daddu a0,s0,zero
    setScalar(31, ::ga2::load<uint64_t>(liveSp + 8u)); // ld ra,8(sp)
    setScalar(5, scalar(2)); // daddu a1,v0,zero
    setScalar(16, ::ga2::load<uint64_t>(liveSp)); // ld s0,0(sp)
    setScalar(29, signWord(liveSp + 0x10u)); // addiu sp,sp,0x10 in tail-jump delay slot
    ctx->pc = kAddr_Common_DistanceBetweenVec4_C00762;
    ctx->branch_pc = entry + 0x30u;
    ctx->in_delay_slot = false;

    return Common_DistanceBetweenVec4_C00762(gptr<const void>(static_cast<uint32_t>(scalar(4))),
                                             gptr<const void>(static_cast<uint32_t>(scalar(5))));
}

GA2_END_DISC_NS
