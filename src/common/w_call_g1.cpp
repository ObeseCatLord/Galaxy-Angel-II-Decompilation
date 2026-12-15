// Literal SDK copy routines and AXL selector wrappers recovered from per-disc registered fragments.
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    uint32_t g1lo(unsigned r)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r]));
    }
    uint64_t g1sx(uint32_t v)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
    }
    void g1set(unsigned r, uint64_t v)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r], v);
    }
    uint32_t g1advance(uint32_t v)
    {
        return v + 4u;
    }

    // The original returns to the dispatcher between separately registered blocks.
    void dispatchBlock(R5900Context *ctx, uint32_t pc)
    {
        ctx->pc = pc;
        ctx->in_delay_slot = false;
        auto *rt = ::ga2::g_env.runtime;
        if (!rt) return;
        auto &scheduler = rt->eeScheduler();
        if (scheduler.fiberBoundaries(ctx) && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    int32_t pluginSelector(uint32_t entry, uint32_t selector, gptr<uint32_t> out)
    {
        const uint32_t index = selector - 1u;
        uint32_t targetOffset = 0x60u;
        int32_t result = -1;
        bool tablePath = index < 0x23u;
        if (tablePath)
        {
            switch (index)
            {
            case 0u: targetOffset = 0x30u; result = 0; break;
            case 1u: targetOffset = 0x38u; result = 1; break;
            case 2u: targetOffset = 0x48u; result = 3; break;
            case 17u: targetOffset = 0x40u; result = 2; break;
            case 18u: targetOffset = 0x50u; result = 4; break;
            case 33u: targetOffset = 0x40u; result = 2; break;
            case 34u: targetOffset = 0x58u; result = 5; break;
            default: break;
            }
        }
        ::ga2::field<uint32_t>(out, 0u) = 0x6db0u; // unconditional sw in the branch delay slot
        R5900Context *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
        {
            g1set(4u, g1sx(index));
            g1set(3u, tablePath ? g1sx(entry + targetOffset) : 0u); // lw v1 target; out-of-range skips the table load
            ctx->branch_pc = entry + 0xcu;
            g1set(2u, tablePath ? index * 4u : 0x6db0u);
            if (tablePath && ::ga2::g_env.runtime)
            {
                auto *rt = ::ga2::g_env.runtime;
                ctx->pc = entry + targetOffset;
                if (rt->eeScheduler().fiberBoundaries(ctx))
                    rt->dispatchGuestBranch(::ga2::g_env.rdram, ctx, ctx->pc, entry + 0x24u, 0u,
                                            PS2Runtime::GuestBranchKind::IndirectJump, "JR");
            }
            dispatchBlock(ctx, entry + targetOffset);
            ctx = ::ga2::g_env.ctx;
            ctx->branch_pc = entry + targetOffset;                   // selected target block's jr ra
            ctx->in_delay_slot = false;
            g1set(2u, g1sx(static_cast<uint32_t>(result)));
            ctx->pc = g1lo(31u);
            if (::ga2::g_env.runtime)
                ::ga2::g_env.runtime->observeGuestReturn(ctx, ctx->pc);
        }
        return result;
    }

    uint64_t copyWords(uint32_t entry, gptr<void> dst, gptr<const void> src, uint32_t bytes)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        const bool direct = ctx && ctx->pc == entry;
        uint32_t d = direct ? g1lo(4u) : dst.addr;
        uint32_t s = direct ? g1lo(5u) : src.addr;
        uint32_t n = (direct ? g1lo(6u) : bytes) >> 2u;
        uint32_t i = 0u;
        if (direct)
        {
            g1set(6u, g1sx(n));                 // srl a2,a2,2
            g1set(7u, 0u);                      // beqz delay slot: daddu a3,zero,zero
            ctx->branch_pc = entry + 4u;
            if (n)
                dispatchBlock(ctx, entry + 0x10u);
        }
        if (n != 0u)
        {
            for (;;)
            {
                const uint32_t value = ::ga2::load<uint32_t>(s);
                i += 1u;
                s = g1advance(s);
                if (direct)
                {
                    ctx = ::ga2::g_env.ctx;
                    if (ctx)
                    {
                        g1set(3u, g1sx(value));
                        g1set(7u, g1sx(i));
                        g1set(5u, g1sx(s));
                        g1set(2u, i < n ? 1u : 0u);
                    }
                }
                ::ga2::store<uint32_t>(d, value);
                d = g1advance(d);
                if (direct && ::ga2::g_env.ctx)
                {
                    ctx = ::ga2::g_env.ctx;
                    g1set(4u, g1sx(d));
                }
                if (i >= n)
                    break;
                if (direct && ::ga2::g_env.ctx)
                {
                    ctx = ::ga2::g_env.ctx;
                    ctx->branch_pc = entry + 0x28u;
                    ctx->pc = entry + 0x10u;
                    ::ga2::abi::spin(32u);         // taken bnez back-edge checkpoint
                    ctx = ::ga2::g_env.ctx;
                    if (!ctx)
                        break;
                    d = g1lo(4u); s = g1lo(5u); n = g1lo(6u); i = g1lo(7u);
                }
            }
        }
        if (direct && (ctx = ::ga2::g_env.ctx))
        {
            if (n) ctx->branch_pc = entry + 0x28u;
            dispatchBlock(ctx, entry + 0x30u);
            ctx = ::ga2::g_env.ctx;
            ctx->branch_pc = entry + 0x30u;        // jr ra; its delay slot writes v0=0
            ctx->in_delay_slot = false;
            g1set(2u, 0u);
            ctx->pc = g1lo(31u);
        }
        return 0u;
    }
}

// orig zettai 0x00278e10, mugen-1 0x00294a10, mugen-2 0x0027a8d0, eigou-1 0x002a1790, eigou-2 0x00295a90; cluster C05963
// Copies floor(bytes/4) words forward; byte tail is ignored.
uint64_t Common_KCopy_C05963(gptr<void> dst, gptr<const void> src, uint32_t bytes)
{
    return copyWords(kAddr_Common_KCopy_C05963, dst, src, bytes);
}

// orig zettai 0x00279058, mugen-1 0x00294c58, mugen-2 0x0027ab18, eigou-1 0x002a19d8, eigou-2 0x00295cd8; cluster C05972
// Copies floor(bytes/4) words forward; byte tail is ignored.
uint64_t Common_KCopy_C05972(gptr<void> dst, gptr<const void> src, uint32_t bytes)
{
    return copyWords(kAddr_Common_KCopy_C05972, dst, src, bytes);
}

// orig zettai 0x00279478, mugen-1 0x00295078, mugen-2 0x0027af38, eigou-1 0x002a1df8, eigou-2 0x002960f8; cluster C05986
// Copies floor(bytes/4) words forward; byte tail is ignored.
uint64_t Common_KCopy_C05986(gptr<void> dst, gptr<const void> src, uint32_t bytes)
{
    return copyWords(kAddr_Common_KCopy_C05986, dst, src, bytes);
}

// orig zettai 0x0027b288, mugen-1 0x00296e88, mugen-2 0x0027cd48, eigou-1 0x002a3c08, eigou-2 0x00297f08; cluster C06045
// Copies floor(bytes/4) words forward; byte tail is ignored.
uint64_t Common_KCopy_C06045(gptr<void> dst, gptr<const void> src, uint32_t bytes)
{
    return copyWords(kAddr_Common_KCopy_C06045, dst, src, bytes);
}

// orig zettai 0x0023f0f8, mugen-1 0x00258d18, mugen-2 0x00240ba8, eigou-1 0x00265a18, eigou-2 0x00259d88; cluster C04936
// Stores the fixed plugin-table size and returns the selector's table result.
int32_t Axl_MapPluginSelector_C04936(int32_t selector, gptr<uint32_t> size)
{
    return pluginSelector(kAddr_Axl_MapPluginSelector_C04936, selector, size);
}

// orig zettai 0x00240328, mugen-1 0x00259f98, mugen-2 0x00241dd8, eigou-1 0x00266c98, eigou-2 0x0025b008; cluster C04956
// Stores the fixed plugin-table size and returns the selector's table result.
int32_t Axl_MapPluginSelector_C04956(int32_t selector, gptr<uint32_t> size)
{
    return pluginSelector(kAddr_Axl_MapPluginSelector_C04956, selector, size);
}

// orig zettai 0x00241cb0, mugen-1 0x0025b8b0, mugen-2 0x00243760, eigou-1 0x002685b0, eigou-2 0x0025c920; cluster C04980
// Stores the fixed plugin-table size and returns the selector's table result.
int32_t Axl_MapPluginSelector_C04980(int32_t selector, gptr<uint32_t> size)
{
    return pluginSelector(kAddr_Axl_MapPluginSelector_C04980, selector, size);
}

GA2_END_DISC_NS
