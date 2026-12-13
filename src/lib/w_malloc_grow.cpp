#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x2668c0, mugen-1 0x2824c8, mugen-2 0x268370, eigou-1 0x28f248, eigou-2 0x283538; cluster C05639
// Extends the allocator top, fencing and freeing the old top when the new break is noncontiguous.
void Libc_GrowTopChunk(::ga2::gptr<void>, uint32_t)
{
    using ::ga2::gptr;
    constexpr uint32_t entry = kAddr_Libc_GrowTopChunk;
    // D01234 through D01245 have the same relative layout on the five discs.
    constexpr uint32_t allocator[]{0x2d20a8u, 0x2ee6a8u, 0x2d3ba8u, 0x2fc7a8u, 0x2ef768u};
    constexpr uint32_t state = allocator[GA2_DISC], heapBase = state + 0x418u, span = state + 0x430u;
    constexpr uint32_t stateLui = (state + 0x8000u) & 0xffff0000u, spanLui = (span + 0x8000u) & 0xffff0000u;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, s5 = 21u, s6 = 22u, s7 = 23u;
    constexpr unsigned sp = 29u, fp = 30u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    const auto word = [](uint32_t value) {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    };
    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
    const auto put = [&](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
    const auto load = [&](uint32_t address) { return word(::ga2::load<uint32_t>(address)); };
    const auto store = [](uint32_t address, uint64_t value) {
        ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        put(ra, entry + site + 8u);
        ctx->branch_pc = entry + site;
        ctx->pc = target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    };
    const auto adjustBreak = [&](uint32_t site) {
        dispatch(site, kAddr_Libc_SbrkReentrant);
        const auto result = Libc_SbrkReentrant(gptr<void>(addr(a0)), static_cast<int32_t>(addr(a1)));
        ctx = ::ga2::g_env.ctx;
        put(v0, word(result.addr));
    };

    const uint32_t frame = addr(sp) - 0x60u;
    put(sp, word(frame));
    for (unsigned i = 0u; i < 8u; ++i)
        ::ga2::store<uint64_t>(frame + 0x10u + i * 8u, get(s0 + i));
    ::ga2::store<uint64_t>(frame + 0x50u, get(fp));
    ::ga2::store<uint64_t>(frame + 0x58u, get(ra));
    store(frame, get(a0));
    put(s7, word(state));
    put(s6, word(heapBase));
    put(s5, UINT64_MAX);
    put(s4, load(state + 8u));
    put(a2, load(addr(s4) + 4u));
    put(s3, get(a2) & word(0xfffffffcu));
    put(s0, word(addr(s4) + addr(s3)));
    put(s2, word(addr(a1) + static_cast<uint32_t>(::ga2::load<uint64_t>(state + 0x410u)) + 0x10u));

    put(v0, word(0xfffffffcu));
    put(v1, load(addr(s6)));
    if (get(v1) != get(s5))
    {
        put(v1, word(0xfffff000u));
        put(v0, (static_cast<uint64_t>(addr(s2)) + 0xfffu) & get(v1));
        put(s2, word(addr(v0)));
    }
    put(a1, get(s2));
    adjustBreak(0x9cu);
    put(s1, get(v0));
    put(v0, get(s1) < get(s0));
    if (get(s1) != get(s5) && (!get(v0) || get(s4) == get(s7)))
    {
        put(fp, spanLui);
        put(a0, word(span));
        put(v1, word(static_cast<uint32_t>(load(span)) + addr(s2)));
        store(addr(a0), get(v1));
        bool updateHighWater = true;
        if (get(s1) == get(s0))
        {
            put(a0, word(addr(s2) + addr(s3)));
            put(v1, load(addr(s7) + 8u));
            put(v0, get(a0) | 1u);
            store(addr(v1) + 4u, get(v0));
        }
        else
        {
            const bool firstAllocation = load(addr(s6)) == get(s5);
            put(v0, word(addr(s1) - addr(s0)));
            if (firstAllocation)
                store(addr(s6), get(s1));
            else
            {
                put(v0, word(addr(v1) + addr(v0)));
                store(addr(a0), get(v0));
            }

            const uint32_t payloadOffset = (addr(s1) + 8u) & 0xfu;
            const uint32_t alignment = payloadOffset ? 0x10u - payloadOffset : 0u;
            put(s1, word(addr(s1) + alignment));
            put(v0, (addr(s1) + addr(s2)) & 0xfffu);
            put(v1, word(0x1000u - addr(v0)));
            put(s0, word(alignment + addr(v1)));
            put(a0, load(frame));
            put(a1, get(s0));
            adjustBreak(0x154u);

            put(a0, word(addr(v0) - addr(s1)));
            updateHighWater = get(v0) != get(s5);
            put(v0, word(0xffffffffu));
            if (updateHighWater)
            {
                put(a1, word(span));
                put(v0, load(span));
                put(a0, word(addr(a0) + addr(s0)) | 1u);
                put(a2, stateLui);
                put(v1, word(state));
                put(v0, word(addr(v0) + addr(s0)));
                store(addr(a1), get(v0));
                store(addr(v1) + 8u, get(s1));
                store(addr(s1) + 4u, get(a0));

                if (get(s4) != get(v1))
                {
                    put(v0, get(s3) < 0x10u);
                    if (get(v0))
                    {
                        put(v1, get(s1));
                        put(v0, 1u);
                        store(addr(v1) + 4u, get(v0));
                        // The tiny-old-top branch jumps straight to the epilogue.
                        updateHighWater = false;
                    }
                    else
                    {
                        put(v0, load(addr(s4) + 4u));
                        put(a1, 5u);
                        put(s3, word((addr(s3) - 0xcu) & 0xfffffff0u));
                        put(v1, word(addr(s4) + addr(s3)));
                        put(v0, (get(v0) & 1u) | get(s3));
                        put(a0, get(s3) < 0x10u);
                        store(addr(s4) + 4u, get(v0));
                        store(addr(v1) + 8u, get(a1));
                        store(addr(v1) + 4u, get(a1));
                        if (!get(a0))
                        {
                            put(a0, load(frame));
                            put(a1, word(addr(s4) + 8u));
                            dispatch(0x1ecu, kAddr_Libc_FreeChunk);
                            Libc_FreeChunk(gptr<void>(addr(a0)), gptr<void>(addr(a1)));
                            ctx = ::ga2::g_env.ctx;
                        }
                    }
                }
            }
        }
        if (updateHighWater)
        {
            put(a1, load(span));
            for (const uint32_t mark : {state + 0x420u, state + 0x428u})
            {
                put(v1, word(mark));
                put(v0, ::ga2::load<uint64_t>(addr(v1)) < get(a1));
                if (get(v0))
                    ::ga2::store<uint64_t>(addr(v1), get(a1));
            }
        }
    }

    for (unsigned i = 0u; i < 8u; ++i)
        put(s0 + i, ::ga2::load<uint64_t>(frame + 0x10u + i * 8u));
    put(fp, ::ga2::load<uint64_t>(frame + 0x50u));
    put(ra, ::ga2::load<uint64_t>(frame + 0x58u));
    put(sp, word(frame + 0x60u));
    ctx->branch_pc = entry + 0x250u;
    ctx->pc = addr(ra);
    ctx->in_delay_slot = false;
}

GA2_END_DISC_NS
