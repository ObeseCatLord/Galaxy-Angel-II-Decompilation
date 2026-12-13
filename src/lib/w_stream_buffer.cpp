#include "ga2gen.h"
#include "ga2/data_addr.h"
#include "w_stdio_addresses.h"

GA2_BEGIN_DISC_NS

void Sce_StoreWord4_GuestEffects_C05630();

// orig zettai 0x266498, mugen-1 0x2820a0, mugen-2 0x267f48, eigou-1 0x28ee20, eigou-2 0x283110; cluster C05634
// Sets up a stream's embedded or allocated buffer using the stock descriptor status checks.
void Libc_SetupStreamBuffer_C05634(::ga2::gptr<void>)
{
    using ::ga2::gptr;
    constexpr uint32_t entry = kAddr_Libc_SetupStreamBuffer_C05634;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, sp = 29u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto word = [&](unsigned reg) { return static_cast<uint32_t>(low(reg)); };
    const auto put = [&](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
    const auto putWord = [&](unsigned reg, uint32_t value) {
        put(reg, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    };
    const auto loadFlags = [&] { return ::ga2::load<uint16_t>(word(s0) + 0xcu); };
    const auto storeFlags = [&] { ::ga2::store<uint16_t>(word(s0) + 0xcu, static_cast<uint16_t>(word(v0))); };
    const auto loadDescriptor = [&](unsigned reg) {
        putWord(reg, static_cast<uint32_t>(::ga2::load<int16_t>(word(s0) + 0xeu)));
    };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        putWord(ra, entry + site + 8u);
        ctx->pc = target;
        ctx->branch_pc = entry + site;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    };

    const uint32_t frame = word(sp) - 0x90u;
    putWord(sp, frame);
    ::ga2::store<uint64_t>(frame + 0x70u, low(s0));
    put(s0, low(a0));
    ::ga2::store<uint64_t>(frame + 0x78u, low(s1));
    ::ga2::store<uint64_t>(frame + 0x80u, low(s2));
    ::ga2::store<uint64_t>(frame + 0x88u, low(ra));
    put(v1, loadFlags());
    const bool embedded = (low(v1) & 2u) != 0u;
    put(v0, 1u);
    if (embedded)
    {
        putWord(v1, word(s0) + 0x43u);
        ::ga2::store<uint32_t>(word(s0) + 0x14u, word(v0));
        ::ga2::store<uint32_t>(word(s0) + 0x10u, word(v1));
        ::ga2::store<uint32_t>(word(s0), word(v1));
    }
    else
    {
        loadDescriptor(a1);
        put(v0, low(v1) | 0x800u);
        bool hasMode = false;
        if (static_cast<int64_t>(low(a1)) >= 0)
        {
            putWord(a0, ::ga2::load<uint32_t>(word(s0) + 0x54u));
            put(a2, low(sp));
            dispatch(0x50u, kAddr_Sce_StoreWord4_ConditionalClear_C05630);
            Sce_StoreWord4_GuestEffects_C05630();
            ctx = ::ga2::g_env.ctx;
            hasMode = static_cast<int64_t>(low(v0)) >= 0;
            putWord(v0, ::ga2::load<uint32_t>(frame + 4u));
            if (!hasMode)
            {
                put(v1, loadFlags());
                put(v0, low(v1) | 0x800u);
            }
        }

        if (!hasMode)
        {
            put(s2, 0u);
            storeFlags();
            put(s1, 0x400u);
        }
        else
        {
            put(a0, 0x8000u);
            put(s1, 0x400u);
            put(v0, low(v0) & 0xf000u);
            put(v1, low(v0) ^ 0x2000u);
            put(s2, low(v1) == 0u);
            bool regularSeek = false;
            if (low(v0) == low(a0))
            {
                putWord(v1, ::ga2::load<uint32_t>(word(s0) + 0x28u));
                putWord(v0, kStdioSeek);
                regularSeek = low(v1) == low(v0);
            }
            put(v0, loadFlags());
            if (regularSeek)
                ::ga2::store<uint32_t>(word(s0) + 0x4cu, word(s1));
            put(v0, low(v0) | (regularSeek ? 0x400u : 0x800u));
            storeFlags();
        }

        putWord(a0, ::ga2::load<uint32_t>(word(s0) + 0x54u));
        put(a1, 0x400u);
        dispatch(0xc0u, kAddr_Libc_MallocReentrant);
        Libc_MallocReentrant(gptr<void>(word(a0)), word(a1));
        ctx = ::ga2::g_env.ctx;
        put(a1, low(v0));
        put(v0, loadFlags());
        if (!low(a1))
        {
            putWord(a0, word(s0) + 0x43u);
            put(v1, 1u);
            ::ga2::store<uint32_t>(word(s0) + 0x10u, word(a0));
            put(v0, low(v0) | 2u);
            ::ga2::store<uint32_t>(word(s0) + 0x14u, word(v1));
            storeFlags();
            ::ga2::store<uint32_t>(word(s0), word(a0));
        }
        else
        {
            putWord(a0, ::ga2::load<uint32_t>(word(s0) + 0x54u));
            putWord(v1, kStdioCleanup);
            put(v0, low(v0) | 0x80u);
            ::ga2::store<uint32_t>(word(s0) + 0x10u, word(a1));
            ::ga2::store<uint32_t>(word(a0) + 0x3cu, word(v1));
            storeFlags();
            ::ga2::store<uint32_t>(word(s0) + 0x14u, word(s1));
            ::ga2::store<uint32_t>(word(s0), word(a1));
            if (low(s2))
            {
                loadDescriptor(a0);
                dispatch(0x120u, kAddr_Sce_ReturnsOne);
                putWord(v0, static_cast<uint32_t>(Sce_ReturnsOne(gptr<void>(word(a0)))));
                ctx->pc = word(ra);
                ctx->branch_pc = kAddr_Sce_ReturnsOne;
                if (low(v0))
                {
                    put(v0, loadFlags() | 1u);
                    storeFlags();
                }
            }
        }
    }

    put(s0, ::ga2::load<uint64_t>(frame + 0x70u));
    put(s1, ::ga2::load<uint64_t>(frame + 0x78u));
    put(s2, ::ga2::load<uint64_t>(frame + 0x80u));
    put(ra, ::ga2::load<uint64_t>(frame + 0x88u));
    putWord(sp, frame + 0x90u);
    ctx->pc = word(ra);
    ctx->branch_pc = entry + 0x14cu;
    ctx->in_delay_slot = false;
}

void Libc_SinitGuestEffects_C05624();

// orig zettai 0x26c438, mugen-1 0x288040, mugen-2 0x26dee8, eigou-1 0x294dc0, eigou-2 0x2890b0; cluster C05694
// Prepares a writable stream and derives its buffer counters from the active buffering mode.
int32_t Libc_SetupStreamWrite_C05694(::ga2::gptr<void>)
{
    using ::ga2::gptr;
    constexpr uint32_t entry = kAddr_Libc_SetupStreamWrite_C05694;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, s0 = 16u, sp = 29u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto word = [&](unsigned reg) { return static_cast<uint32_t>(low(reg)); };
    const auto put = [&](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
    const auto putWord = [&](unsigned reg, uint32_t value) {
        put(reg, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    };
    const auto loadFlags = [&] { return ::ga2::load<uint16_t>(word(s0) + 0xcu); };
    const auto storeFlags = [&] { ::ga2::store<uint16_t>(word(s0) + 0xcu, static_cast<uint16_t>(word(v0))); };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        putWord(ra, entry + site + 8u);
        ctx->pc = target;
        ctx->branch_pc = entry + site;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    };

    const uint32_t frame = word(sp) - 0x10u;
    putWord(sp, frame);
    ::ga2::store<uint64_t>(frame, low(s0));
    put(s0, low(a0));
    ::ga2::store<uint64_t>(frame + 8u, low(ra));

    putWord(v1, ::ga2::load<uint32_t>(word(s0) + 0x54u));
    if (!low(v1))
    {
        putWord(v1, ::ga2::load<uint32_t>(kData_ReentVar));
        ::ga2::store<uint32_t>(word(s0) + 0x54u, word(v1));
    }
    putWord(v0, ::ga2::load<uint32_t>(word(v1) + 0x38u));
    if (!low(v0))
    {
        put(a0, low(v1));
        dispatch(0x38u, kAddr_Libc___sinit_C05624);
        Libc_SinitGuestEffects_C05624();
        ctx = ::ga2::g_env.ctx;
    }
    put(a0, loadFlags());

    put(v0, low(a0) & 8u);
    if (low(v0))
        putWord(a1, ::ga2::load<uint32_t>(word(s0) + 0x10u));
    else
    {
        put(v1, low(a0) & 0x10u);
        putWord(v0, 0xffffffffu);
        if (!low(v1))
            goto finish;

        put(v0, low(a0) & 4u);
        if (low(v0))
        {
            putWord(a1, ::ga2::load<uint32_t>(word(s0) + 0x30u));
            putWord(v0, word(s0) + 0x40u);
            if (low(a1))
            {
                if (low(a1) != low(v0))
                {
                    putWord(a0, ::ga2::load<uint32_t>(word(s0) + 0x54u));
                    dispatch(0x7cu, kAddr_Libc_FreeChunk);
                    Libc_FreeChunk(gptr<void>(word(a0)), gptr<void>(word(a1)));
                    ctx = ::ga2::g_env.ctx;
                    put(a0, loadFlags());
                }
                ::ga2::store<uint32_t>(word(s0) + 0x30u, 0u);
            }
            putWord(a1, ::ga2::load<uint32_t>(word(s0) + 0x10u));
            put(v0, low(a0) & (UINT64_MAX - 0x24u));
            ::ga2::store<uint32_t>(word(s0) + 4u, 0u);
            storeFlags();
            put(a0, low(v0));
            ::ga2::store<uint32_t>(word(s0), word(a1));
        }
        else
            putWord(a1, ::ga2::load<uint32_t>(word(s0) + 0x10u));
        put(v0, low(a0) | 8u);
        storeFlags();
    }

    if (!low(a1))
    {
        put(a0, low(s0));
        dispatch(0xb8u, kAddr_Libc_SetupStreamBuffer_C05634);
        Libc_SetupStreamBuffer_C05634(gptr<void>(word(a0)));
        ctx = ::ga2::g_env.ctx;
    }
    put(v1, loadFlags());
    if (low(v1) & 1u)
    {
        putWord(v0, ::ga2::load<uint32_t>(word(s0) + 0x14u));
        ::ga2::store<uint32_t>(word(s0) + 8u, 0u);
        putWord(v0, 0u - word(v0));
        ::ga2::store<uint32_t>(word(s0) + 0x18u, word(v0));
    }
    else
    {
        putWord(v1, (low(v1) & 2u) ? 0u : ::ga2::load<uint32_t>(word(s0) + 0x14u));
        ::ga2::store<uint32_t>(word(s0) + 8u, word(v1));
    }
    put(v0, 0u);

finish:
    put(s0, ::ga2::load<uint64_t>(frame));
    put(ra, ::ga2::load<uint64_t>(frame + 8u));
    putWord(sp, frame + 0x10u);
    ctx->pc = word(ra);
    ctx->branch_pc = entry + 0x104u;
    ctx->in_delay_slot = false;
    return static_cast<int32_t>(word(v0));
}

// orig zettai 0x26da38, mugen-1 0x289640, mugen-2 0x26f4e8, eigou-1 0x2963c0, eigou-2 0x28a6b0; cluster C05698
// Parses the stdio mode prefix and supplies separate stream and open flags.
int32_t Libc_ParseStreamMode_C05698(::ga2::gptr<void>, ::ga2::gptr<const char>, ::ga2::gptr<uint32_t>)
{
    constexpr uint32_t entry = kAddr_Libc_ParseStreamMode_C05698;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, ra = 31u;
    auto &ctx = *::ga2::g_env.ctx;
    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg])); };
    const auto word = [&](unsigned reg) { return static_cast<uint32_t>(low(reg)); };
    const auto put = [&](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx.r[reg], value); };
    const auto loadByte = [&](uint32_t offset) {
        return static_cast<uint64_t>(static_cast<int64_t>(::ga2::load<int8_t>(word(a1) + offset)));
    };

    const auto first = static_cast<int64_t>(loadByte(0u));
    if (first == 'r')
    {
        put(t0, 4u);
        put(v1, 0u);
        put(a3, 0u);
    }
    else if (first == 'w')
    {
        put(t0, 8u);
        put(v1, 1u);
        put(a3, 0x600u);
    }
    else if (first == 'a')
    {
        put(t0, 0x108u);
        put(v1, 1u);
        put(a3, 0x208u);
    }
    else
    {
        put(t0, first < 's' ? 0x108u : 8u);
        put(v1, 22u);
        put(v0, 0u);
        ::ga2::store<uint32_t>(word(a0), word(v1));
        ctx.pc = word(ra);
        ctx.branch_pc = entry + 0x74u;
        ctx.in_delay_slot = false;
        return 0;
    }

    put(a0, '+');
    put(v0, loadByte(1u));
    if (low(v0))
    {
        if (low(v0) != low(a0))
            put(v0, loadByte(2u));
        if (low(v0) == low(a0))
        {
            put(t0, 0x10u);
            put(v1, 2u);
        }
    }
    put(v1, low(v1) | low(a3));
    put(v0, low(t0));
    ::ga2::store<uint32_t>(word(a2), word(v1));
    ctx.pc = word(ra);
    ctx.branch_pc = entry + 0xb0u;
    ctx.in_delay_slot = false;
    return static_cast<int32_t>(word(v0));
}

GA2_END_DISC_NS
