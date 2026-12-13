#include "ga2gen.h"
#include "w_stdio_addresses.h"

#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
namespace
{
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, sp = 29u, ra = 31u;

    uint64_t low(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint32_t address(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint32_t>(low(ctx, reg));
    }

    void put(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    void putWord(R5900Context &ctx, unsigned reg, uint32_t value)
    {
        put(ctx, reg, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }

    R5900Context *dispatch(R5900Context &ctx, uint32_t site, uint32_t target, bool hasDelayInstruction = true)
    {
        putWord(ctx, ra, site + 8u);
        ctx.pc = target;
        if (hasDelayInstruction)
            ctx.branch_pc = site;
        ctx.in_delay_slot = false;
        ::ga2::abi::spin(8u);
        return ::ga2::g_env.ctx;
    }

    R5900Context *checkpoint(R5900Context &ctx, uint32_t target)
    {
        ctx.pc = target;
        ctx.in_delay_slot = false;
        ::ga2::abi::spin(32u);
        return ::ga2::g_env.ctx;
    }
}

// orig zettai 0x2656a0, mugen-1 0x2812a8, mugen-2 0x267150, eigou-1 0x28e028, eigou-2 0x282318; cluster C05621
// Allocates a record table with a 12-byte header followed by zeroed 88-byte records.
::ga2::gptr<void> Libc_AllocRecordTable_C05621(::ga2::gptr<void>, uint32_t)
{
    using ::ga2::gptr;
    constexpr uint32_t entry = kAddr_Libc_AllocRecordTable_C05621;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = address(*ctx, sp) - 0x20u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, s2));
    put(*ctx, s2, low(*ctx, a1));
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    putWord(*ctx, s0, address(*ctx, s2) * 3u);
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, s1));
    putWord(*ctx, s0, address(*ctx, s0) << 2);
    ::ga2::store<uint64_t>(frame + 0x18u, low(*ctx, ra));
    putWord(*ctx, s0, (address(*ctx, s0) - address(*ctx, s2)) << 3);
    put(*ctx, ra, entry + 0x34u);
    ctx->pc = entry + 0x30u;
    ctx->branch_pc = entry + 0x2cu;
    ctx->in_delay_slot = true;
    putWord(*ctx, a1, address(*ctx, s0) + 0xcu); // JAL delay slot
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Libc_MallocReentrant;
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    Libc_MallocReentrant(gptr<void>(address(*ctx, a0)), address(*ctx, a1));
    ctx = ::ga2::g_env.ctx;

    put(*ctx, a1, 0u);
    put(*ctx, s1, low(*ctx, v0));
    put(*ctx, a2, low(*ctx, s0));
    putWord(*ctx, v1, address(*ctx, s1) + 0xcu);
    put(*ctx, a0, low(*ctx, v1));
    if (low(*ctx, s1))
    {
        ::ga2::store<uint32_t>(address(*ctx, s1) + 4u, address(*ctx, s2));
        ::ga2::store<uint32_t>(address(*ctx, s1), 0u);
        put(*ctx, ra, entry + 0x5cu);
        ctx->pc = entry + 0x58u;
        ctx->branch_pc = entry + 0x54u;
        ctx->in_delay_slot = true;
        ::ga2::store<uint32_t>(address(*ctx, s1) + 8u, address(*ctx, v1)); // JAL delay slot
        ctx->in_delay_slot = false;
        ctx->pc = kAddr_Libc_memset;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        Libc_memset(gptr<void>(address(*ctx, a0)),
                    static_cast<int32_t>(low(*ctx, a1)),
                    static_cast<uint32_t>(low(*ctx, a2)));
        ctx = ::ga2::g_env.ctx;
    }

    put(*ctx, v0, low(*ctx, s1));
    const uint32_t liveFrame = address(*ctx, sp);
    put(*ctx, s0, ::ga2::load<uint64_t>(liveFrame));
    put(*ctx, s1, ::ga2::load<uint64_t>(liveFrame + 8u));
    put(*ctx, s2, ::ga2::load<uint64_t>(liveFrame + 0x10u));
    put(*ctx, ra, ::ga2::load<uint64_t>(liveFrame + 0x18u));
    putWord(*ctx, sp, liveFrame + 0x20u);
    ctx->branch_pc = entry + 0x70u;
    ctx->in_delay_slot = false;
    ctx->pc = address(*ctx, ra);
    return gptr<void>(address(*ctx, v0));
}

void Libc_StdGuestEffects();

// C05624 with its guest frame and all three C05620 call boundaries.
void Libc_SinitGuestEffects_C05624()
{
    constexpr uint32_t entry = kAddr_Libc___sinit_C05624;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned s0 = 16u, s1 = 17u, sp = 29u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto word = [&](unsigned reg) { return static_cast<uint32_t>(low(reg)); };
    const auto put = [&](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
    const auto putWord = [&](unsigned reg, uint32_t value) {
        put(reg, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    };
    const uint32_t frame = word(sp) - 0x20u;
    putWord(sp, frame);
    ::ga2::store<uint64_t>(frame, low(s0));
    put(s0, low(a0));
    putWord(v0, kStdioCleanup);
    put(v1, 1u);
    ::ga2::store<uint64_t>(frame + 8u, low(s1));
    putWord(s1, word(s0) + 0x1e4u);
    ::ga2::store<uint64_t>(frame + 0x10u, low(ra));

    put(a0, low(s1));
    ::ga2::store<uint32_t>(word(s0) + 0x3cu, word(v0));
    put(a3, low(s0));
    ::ga2::store<uint32_t>(word(s0) + 0x38u, word(v1));
    put(a1, 4u);
    const auto initialize = [&](uint32_t site, uint32_t descriptor) {
        putWord(ra, entry + site + 8u);
        put(a2, descriptor);
        ctx->branch_pc = entry + site;
        ctx->pc = kAddr_Libc_std;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        Libc_StdGuestEffects();
        ctx = ::ga2::g_env.ctx;
    };
    initialize(0x38u, 0u);
    putWord(a0, word(s0) + 0x23cu);
    put(a3, low(s0));
    put(a1, 9u);
    initialize(0x4cu, 1u);
    putWord(a0, word(s0) + 0x294u);
    put(a3, low(s0));
    put(a1, 10u);
    initialize(0x60u, 2u);

    ::ga2::store<uint32_t>(word(s0) + 0x1d8u, 0u);
    put(v0, 3u);
    ::ga2::store<uint32_t>(word(s0) + 0x1e0u, word(s1));
    ::ga2::store<uint32_t>(word(s0) + 0x1dcu, word(v0));
    put(s1, ::ga2::load<uint64_t>(frame + 8u));
    put(s0, ::ga2::load<uint64_t>(frame));
    put(ra, ::ga2::load<uint64_t>(frame + 0x10u));
    putWord(sp, frame + 0x20u);
    ctx->pc = word(ra);
    ctx->branch_pc = entry + 0x84u;
    ctx->in_delay_slot = false;
}

// orig zettai 0x265718, mugen-1 0x281320, mugen-2 0x2671c8, eigou-1 0x28e0a0, eigou-2 0x282390; cluster C05622
// Reserves an unused stream record, extending the linked tables by four records if needed.
::ga2::gptr<void> Libc_ReserveStreamRecord_C05622(::ga2::gptr<void>)
{
    using ::ga2::gptr;
    constexpr uint32_t entry = kAddr_Libc_ReserveStreamRecord_C05622;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = address(*ctx, sp) - 0x20u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, s1));
    put(*ctx, s1, low(*ctx, a0));
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, s2));
    ::ga2::store<uint64_t>(frame + 0x18u, low(*ctx, ra));
    putWord(*ctx, v0, ::ga2::load<uint32_t>(address(*ctx, s1) + 0x38u));
    putWord(*ctx, s0, address(*ctx, s1) + 0x1d8u);
    ctx->branch_pc = entry + 0x1cu;
    if (!low(*ctx, v0))
    {
        ctx = dispatch(*ctx, entry + 0x24u, kAddr_Libc___sinit_C05624, false);
        Libc_SinitGuestEffects_C05624();
        ctx = ::ga2::g_env.ctx;
    }

    put(*ctx, s2, 12u);
    for (;;)
    {
        putWord(*ctx, v1, ::ga2::load<uint32_t>(address(*ctx, s0) + 4u) - 1u);
        putWord(*ctx, a0, ::ga2::load<uint32_t>(address(*ctx, s0) + 8u));
        ctx->branch_pc = entry + 0x38u;
        if (static_cast<int64_t>(low(*ctx, v1)) >= 0)
        {
            for (;;)
            {
                putWord(*ctx, v0, static_cast<uint32_t>(::ga2::load<int16_t>(address(*ctx, a0) + 0xcu)));
                putWord(*ctx, v1, address(*ctx, v1) - 1u);
                if (!low(*ctx, v0))
                    goto claim_record;
                putWord(*ctx, a0, address(*ctx, a0) + 0x58u);
                ctx->branch_pc = entry + 0x5cu;
                if (static_cast<int64_t>(low(*ctx, v1)) < 0)
                    break;
                ctx = checkpoint(*ctx, entry + 0x40u);
            }
        }

        putWord(*ctx, a0, ::ga2::load<uint32_t>(address(*ctx, s0)));
        if (low(*ctx, a0))
        {
            put(*ctx, s0, low(*ctx, a0));
            ctx->branch_pc = entry + 0x6cu;
        }
        else
        {
            put(*ctx, a0, low(*ctx, s1));
            put(*ctx, a1, 4u);
            ctx = dispatch(*ctx, entry + 0x78u, kAddr_Libc_AllocRecordTable_C05621);
            Libc_AllocRecordTable_C05621(gptr<void>(address(*ctx, a0)), address(*ctx, a1));
            ctx = ::ga2::g_env.ctx;
            put(*ctx, v1, low(*ctx, v0));
            ::ga2::store<uint32_t>(address(*ctx, s0), address(*ctx, v1));
            put(*ctx, a0, low(*ctx, v1));
            if (!low(*ctx, v1))
            {
                ::ga2::store<uint32_t>(address(*ctx, s1), address(*ctx, s2));
                goto finish;
            }
            put(*ctx, s0, low(*ctx, a0));
            ctx->branch_pc = entry + 0x98u;
        }
        ctx = checkpoint(*ctx, entry + 0x30u);
    }

claim_record:
    putWord(*ctx, v1, 0xffffffffu);
    put(*ctx, v0, 1u);
    ::ga2::store<uint16_t>(address(*ctx, a0) + 0xeu, 0xffffu);
    ::ga2::store<uint32_t>(address(*ctx, a0) + 0x54u, address(*ctx, s1));
    for (uint32_t offset : {0u, 8u, 4u, 0x10u, 0x14u, 0x18u, 0x30u, 0x34u, 0x44u, 0x48u})
        ::ga2::store<uint32_t>(address(*ctx, a0) + offset, 0u);
    ::ga2::store<uint16_t>(address(*ctx, a0) + 0xcu, 1u);
    put(*ctx, v0, low(*ctx, a0));

finish:
    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    put(*ctx, s1, ::ga2::load<uint64_t>(frame + 8u));
    put(*ctx, s2, ::ga2::load<uint64_t>(frame + 0x10u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x18u));
    putWord(*ctx, sp, frame + 0x20u);
    ctx->pc = address(*ctx, ra);
    ctx->branch_pc = entry + 0xf0u;
    ctx->in_delay_slot = false;
    return gptr<void>(address(*ctx, v0));
}

GA2_END_DISC_NS
