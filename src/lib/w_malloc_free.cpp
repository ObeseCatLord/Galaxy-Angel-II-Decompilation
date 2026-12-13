#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x2659e8, mugen-1 0x2815f0, mugen-2 0x267498, eigou-1 0x28e370, eigou-2 0x282660; cluster C05627
// Free a newlib chunk, coalescing free neighbors before assigning the new top or linking into a bin.
void Libc_FreeChunk(::ga2::gptr<void>, ::ga2::gptr<void>)
{
    using ::ga2::gptr;
    constexpr uint32_t entry = kAddr_Libc_FreeChunk;
    // D01234, with the bin map, top, trim threshold and padding at the same offsets on every disc.
    constexpr uint32_t allocator[]{0x2d20a8u, 0x2ee6a8u, 0x2d3ba8u, 0x2fc7a8u, 0x2ef768u};
    constexpr uint32_t state = allocator[GA2_DISC], sentinel = state + 8u;
    constexpr uint32_t trimThreshold = state + 0x408u, trimPadding = state + 0x410u;
    constexpr uint32_t stateLui = (state + 0x8000u) & 0xffff0000u;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned t0 = 8u, t1 = 9u, t2 = 10u, t3 = 11u, t4 = 12u, s0 = 16u, s1 = 17u, sp = 29u, ra = 31u;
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
    const auto checkpoint = [&](uint32_t site, uint32_t target, uint32_t cycles, bool markBranch) {
        if (markBranch)
            ctx->branch_pc = entry + site;
        ctx->pc = target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(cycles);
        ctx = ::ga2::g_env.ctx;
    };
    const auto dispatch = [&](uint32_t site, uint32_t target, bool delayEffect) {
        put(ra, entry + site + 8u);
        checkpoint(site, target, 8u, delayEffect);
    };
    const auto unlink = [&] {
        store(addr(a2) + 0xcu, get(a3));
        store(addr(a3) + 8u, get(a2));
    };
    const auto mergePrevious = [&] {
        put(t1, word(addr(t1) - addr(v1)));
        put(t0, word(addr(t0) + addr(v1)));
    };
    const auto setBinMap = [&](unsigned base, uint32_t group) {
        put(v0, word(static_cast<uint32_t>(1ull << (group & 63u))));
        put(v1, load(addr(base) + 4u) | get(v0));
        store(addr(base) + 4u, get(v1));
    };

    const uint32_t frame = addr(sp) - 0x20u;
    put(sp, word(frame));
    ::ga2::store<uint64_t>(frame, get(s0));
    put(s0, get(a1));
    ::ga2::store<uint64_t>(frame + 8u, get(s1));
    put(s1, get(a0));
    ::ga2::store<uint64_t>(frame + 0x10u, get(ra));
    ctx->branch_pc = entry + 0x14u;
    uint32_t tail{};
    if (get(s0))
    {
        // The lock call has a NOP delay slot and inherits the branch metadata.
        dispatch(0x1cu, kAddr_Libc_MallocLock, false);
        Libc_MallocLock(gptr<void>(addr(a0)));
        ctx = ::ga2::g_env.ctx;
        put(t1, word(addr(s0) - 8u));
        put(a2, load(addr(t1) + 4u));
        put(t4, stateLui);
        put(t0, get(a2) & word(0xfffffffeu));
        put(t2, state);
        put(a1, word(addr(t1) + addr(t0)));
        put(v1, load(addr(t2) + 8u));
        put(v0, load(addr(a1) + 4u));
        put(a0, get(v0) & word(0xfffffffcu));
        if (get(a1) == get(v1))
        {
            // Coalesce with the top, optionally unlinking the preceding free chunk.
            put(v0, get(a2) & 1u);
            put(t0, word(addr(t0) + addr(a0)));
            if (!get(v0))
            {
                put(v1, load(addr(t1)));
                mergePrevious();
                put(a3, load(addr(t1) + 0xcu));
                put(a2, load(addr(t1) + 8u));
                unlink();
            }
            put(v1, get(t0) | 1u);
            store(addr(t2) + 8u, get(t1));
            store(addr(t1) + 4u, get(v1));
            put(v1, ::ga2::load<uint64_t>(trimThreshold));
            put(v0, addr(t0) < get(v1));
            put(a0, get(s1));
            if (!get(v0))
            {
                put(v0, (trimPadding + 0x8000u) & 0xffff0000u);
                put(a1, load(trimPadding));
                dispatch(0xa8u, kAddr_Libc_TrimTopChunk, true);
                const auto result = Libc_TrimTopChunk(gptr<void>(addr(a0)), addr(a1));
                ctx = ::ga2::g_env.ctx;
                put(v0, word(static_cast<uint32_t>(result)));
            }
            tail = 0xc0u;
        }
        else
        {
            put(v0, get(a2) & 1u);
            store(addr(a1) + 4u, get(a0));
            put(t3, 0u);
            if (!get(v0))
            {
                put(v1, load(addr(t1)));
                put(v0, sentinel);
                mergePrevious();
                put(v1, load(addr(t1) + 8u));
                if (get(v1) == get(v0))
                    put(t3, 1u);
                else
                {
                    put(a3, load(addr(t1) + 0xcu));
                    put(a2, get(v1));
                    unlink();
                }
            }
            put(v1, word(addr(a1) + addr(a0)));
            put(v0, load(addr(v1) + 4u) & 1u);
            const bool nextInUse = get(v0) != 0u;
            put(v0, get(t0) | 1u);
            if (!nextInUse)
            {
                put(t0, word(addr(t0) + addr(a0)));
                put(v1, load(addr(a1) + 8u));
                if (!get(t3))
                    put(v0, sentinel);
                if (!get(t3) && get(v1) == get(v0))
                {
                    // Keep the designated remainder in its existing two-way sentinel link.
                    store(addr(v1) + 0xcu, get(t1));
                    put(t3, 1u);
                    store(addr(v1) + 8u, get(t1));
                    store(addr(t1) + 8u, get(v1));
                    store(addr(t1) + 0xcu, get(v1));
                }
                else
                {
                    put(a3, load(addr(a1) + 0xcu));
                    put(a2, get(v1));
                    unlink();
                }
                put(v0, get(t0) | 1u);
            }
            put(v1, word(addr(t1) + addr(t0)));
            store(addr(t1) + 4u, get(v0));
            store(addr(v1), get(t0));

            if (!get(t3))
            {
                const uint32_t size = addr(t0);
                put(v0, get(t0) < 0x200u);
                if (get(v0))
                {
                    const uint32_t index = size >> 3u;
                    put(a0, state);
                    put(a1, index >> 2u);
                    put(a3, word(state + index * 8u));
                    put(v1, load(addr(a0) + 4u));
                    put(a2, load(addr(a3) + 8u));
                    put(v0, word(static_cast<uint32_t>(1ull << (addr(a1) & 63u))));
                    put(v1, get(v1) | get(v0));
                    store(addr(t1) + 0xcu, get(a3));
                    store(addr(t1) + 8u, get(a2));
                    store(addr(a0) + 4u, get(v1));
                }
                else
                {
                    // Large bins use progressively coarser size groups, sorted down by chunk size.
                    const uint32_t pages = size >> 9u;
                    uint32_t index = size >> 3u;
                    if (pages != 0u)
                    {
                        if (pages < 5u)
                            index = (size >> 6u) + 0x38u;
                        else if (pages < 0x15u)
                            index = pages + 0x5bu;
                        else if (pages < 0x55u)
                            index = (size >> 12u) + 0x6eu;
                        else if (pages < 0x155u)
                            index = (size >> 15u) + 0x77u;
                        else if (pages < 0x555u)
                            index = (size >> 18u) + 0x7cu;
                        else
                            index = 0x7eu;
                    }
                    put(a1, index);
                    put(t2, state);
                    put(a3, word(state + index * 8u));
                    put(a2, load(addr(a3) + 8u));
                    if (get(a2) == get(a3))
                    {
                        put(a0, index >> 2u);
                        setBinMap(t2, addr(a0));
                    }
                    else
                    {
                        put(v0, load(addr(a2) + 4u));
                        put(v1, word(0xfffffffcu));
                        while (get(a2) != get(a3))
                        {
                            put(v0, get(t0) < (get(v0) & get(v1)));
                            if (!get(v0))
                                break;
                            put(a2, load(addr(a2) + 8u));
                            checkpoint(0x2acu, entry + 0x290u, 32u, true);
                            if (get(a2) != get(a3))
                                put(v0, load(addr(a2) + 4u));
                        }
                    }
                    put(a3, load(addr(a2) + 0xcu));
                    store(addr(t1) + 0xcu, get(a3));
                    store(addr(t1) + 8u, get(a2));
                }
                store(addr(a3) + 8u, get(t1));
                store(addr(a2) + 0xcu, get(t1));
            }
            tail = 0x2d8u;
        }
        put(a0, get(s1));
    }

    put(s0, ::ga2::load<uint64_t>(frame));
    put(s1, ::ga2::load<uint64_t>(frame + 8u));
    put(ra, ::ga2::load<uint64_t>(frame + 0x10u));
    put(sp, word(frame + 0x20u));
    ctx->branch_pc = entry + (tail ? tail : 0x2ecu);
    ctx->in_delay_slot = false;
    if (tail)
    {
        ctx->pc = kAddr_Libc_MallocUnlock;
        Libc_MallocUnlock(gptr<void>(addr(a0)));
    }
    else
        ctx->pc = addr(ra);
}

GA2_END_DISC_NS
