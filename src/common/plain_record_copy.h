#pragma once

#include "heap_words.h"

#include <array>

namespace ga2
{
    inline uint64_t recordWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    inline gptr<void> copyPlainRecordRange(uint32_t entry, uint64_t first, uint64_t end, uint64_t destination,
                                           uint32_t stride)
    {
        const bool extended = stride == 0x24u;
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc != entry)
            ctx = nullptr;
        const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
        const auto put = [&](unsigned reg, uint64_t value) {
            if (ctx)
                ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
        };
        uint64_t from = ctx ? get(4u) : first;
        const uint64_t limit = ctx ? get(5u) : end;
        uint64_t to = ctx ? get(6u) : destination;
        put(2u, to);
        uint32_t lastBranch = entry;
        while (from != limit)
        {
            const uint32_t src = static_cast<uint32_t>(from);
            const uint32_t dst = static_cast<uint32_t>(to);
            if (to)
            {
                constexpr unsigned lanes[]{3u, 6u, 7u, 8u};
                std::array<uint64_t, 4> fragment{};
                for (unsigned i = 0; i < fragment.size(); ++i)
                {
                    fragment[i] = ::ga2::loadHeapWord(src + 8u * i);
                    put(lanes[i], fragment[i]);
                }
                for (unsigned i = 0; i < fragment.size(); ++i)
                    ::ga2::storeHeapWord(dst + 8u * i, fragment[i]);
                if (extended)
                {
                    const uint32_t tail = ::ga2::load<uint32_t>(src + 0x20u);
                    put(3u, recordWord(tail));
                    ::ga2::store<uint32_t>(dst + 0x20u, tail);
                }
            }
            from = recordWord(src + stride);
            to = recordWord(dst + stride);
            put(4u, from);
            put(2u, to);
            lastBranch = entry + (extended ? 0x64u : 0x5cu);
            if (ctx && from != limit)
            {
                ctx->branch_pc = lastBranch;
                ctx->pc = entry + 8u;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(32u);
                ctx = ::ga2::g_env.ctx;
                from = get(4u);
                to = get(2u);
            }
        }
        if (ctx)
        {
            ctx->branch_pc = lastBranch;
            ctx->pc = static_cast<uint32_t>(get(31u));
            ctx->in_delay_slot = false;
        }
        return gptr<void>(static_cast<uint32_t>(to));
    }
}
