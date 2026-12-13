#include "ga2gen.h"
#include "ga2/field.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x159af0, mugen-2 0x15b590; cluster C06787
// Clears the header and initializes two arrays of 32 halfwords.
void Game_InitPostEffectSaveRecord_C06787(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Game_InitPostEffectSaveRecord_C06787;
    if (ctx && ctx->pc == entry)
    {
        const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
        const auto put = [&](unsigned reg, uint64_t value) {
            const __m128i old = ctx->r[reg];
            ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
        };
        const auto word = [](uint32_t value) { return static_cast<int64_t>(static_cast<int32_t>(value)); };
        const uint32_t stack = static_cast<uint32_t>(low(29u)) - 0x10u;
        put(29u, word(stack));
        ::ga2::store<uint64_t>(stack, low(16u));
        put(16u, low(4u));
        ::ga2::store<uint64_t>(stack + 8u, low(31u));

        const auto clear = [&](uint32_t offset, uint32_t start, uint32_t bytes, auto delay) {
            const uint32_t site = entry + offset;
            put(4u, word(self.addr + start));
            put(5u, 0u);
            put(31u, site + 8u);
            ctx->branch_pc = site;
            ctx->pc = site + 4u;
            ctx->in_delay_slot = true;
            delay();
            ctx->in_delay_slot = false;
            ctx->pc = kAddr_Libc_memset;
            ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
            Libc_memset(gptr<void>(self.addr + start), 0, bytes);
            ctx = ::ga2::g_env.ctx;
        };

        field<uint32_t>(self, 0u) = 0u;
        put(6u, 0x20u);
        clear(0x20u, 8u, 0x20u, [&] { field<uint32_t>(self, 4u) = 0u; });
        clear(0x30u, 0x28u, 0x0cu, [&] { put(6u, 0x0cu); });
        clear(0x40u, 0x34u, 0x80u, [&] { put(6u, 0x80u); });

        uint32_t cursor = self.addr + 0xf4u;
        put(3u, 0u);
        put(4u, 1u);
        for (uint32_t i = 1u; i <= 32u; ++i)
        {
            put(3u, i);
            ::ga2::store<uint16_t>(cursor - 0x40u, 1u);
            put(2u, i < 32u);
            ::ga2::store<uint16_t>(cursor, 0u);
            cursor += 2u;
            put(16u, word(cursor));
            if (i < 32u)
            {
                ctx->branch_pc = entry + 0x6cu;
                ctx->pc = entry + 0x58u;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(32u);
                ctx = ::ga2::g_env.ctx;
            }
        }
        const uint64_t ret = ::ga2::load<uint64_t>(stack + 8u);
        put(16u, ::ga2::load<uint64_t>(stack));
        put(31u, ret);
        put(29u, word(stack + 0x10u));
        ctx->branch_pc = entry + 0x7cu;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(ret);
        return;
    }
#endif
    field<uint32_t>(self, 0u) = 0u;
    field<uint32_t>(self, 4u) = 0u;
    Libc_memset(gptr<void>(self.addr + 8u), 0, 0x20u);
    Libc_memset(gptr<void>(self.addr + 0x28u), 0, 0x0cu);
    Libc_memset(gptr<void>(self.addr + 0x34u), 0, 0x80u);
    for (uint32_t offset = 0u; offset < 0x40u; offset += 2u)
    {
        field<uint16_t>(self, 0xb4u + offset) = 1u;
        field<uint16_t>(self, 0xf4u + offset) = 0u;
    }
}

GA2_END_DISC_NS
#endif
