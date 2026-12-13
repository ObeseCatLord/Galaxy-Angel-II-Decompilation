#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x265ce0, mugen-1 0x2818e8, mugen-2 0x267790, eigou-1 0x28e668, eigou-2 0x282958; cluster C05628
// Releases surplus pages from the malloc top chunk, or repairs its size after a failed release.
int32_t Libc_TrimTopChunk(::ga2::gptr<void>, uint32_t)
{
    using ::ga2::gptr;
    constexpr uint32_t entry = kAddr_Libc_TrimTopChunk;
    // D01234, with D01242 and D01245 at +0x418 and +0x430 on all five discs.
    constexpr uint32_t allocator[]{0x2d20a8u, 0x2ee6a8u, 0x2d3ba8u, 0x2fc7a8u, 0x2ef768u};
    constexpr uint32_t state = allocator[GA2_DISC], spanBase = state + 0x418u, span = state + 0x430u;
    constexpr uint32_t spanLui = (span + 0x8000u) & 0xffff0000u;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, sp = 29u, ra = 31u;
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
    const auto dispatch = [&](uint32_t site, uint32_t target, bool hasDelayEffect) {
        put(ra, entry + site + 8u);
        if (hasDelayEffect)
            ctx->branch_pc = entry + site;
        ctx->pc = target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    };
    const auto adjustBreak = [&](uint32_t site, bool hasDelayEffect) {
        dispatch(site, kAddr_Libc_SbrkReentrant, hasDelayEffect);
        const auto result = Libc_SbrkReentrant(gptr<void>(addr(a0)), static_cast<int32_t>(addr(a1)));
        ctx = ::ga2::g_env.ctx;
        put(v0, word(result.addr));
    };

    const uint32_t frame = addr(sp) - 0x30u;
    put(sp, word(frame));
    for (unsigned i = 0u; i < 5u; ++i)
        ::ga2::store<uint64_t>(frame + 8u * i, get(s0 + i));
    ::ga2::store<uint64_t>(frame + 0x28u, get(ra));
    put(s1, get(a0));
    put(s0, addr(a1));
    dispatch(0x28u, kAddr_Libc_MallocLock, true);
    Libc_MallocLock(gptr<void>(addr(a0)));
    ctx = ::ga2::g_env.ctx;

    put(a2, word(0xfffffffcu));
    put(s4, word(state));
    put(a0, get(s1));
    put(v1, load(addr(s4) + 8u));
    put(v0, load(addr(v1) + 4u) & get(a2));
    put(s2, addr(v0));
    const uint64_t releasable = (((get(s2) - get(s0) + 0xfefu) >> 12u) - 1u) << 12u;
    put(s0, releasable);
    put(v0, static_cast<int64_t>(releasable) < 0x1000);
    put(a1, 0u);
    ctx->branch_pc = entry + 0x6cu;

    bool released = false;
    if (!get(v0))
    {
        put(a0, get(s1));
        adjustBreak(0x74u, true);
        put(v1, load(addr(s4) + 8u));
        put(a1, word(addr(s2)));
        put(v1, word(addr(v1) + addr(a1)));
        put(a0, get(s1));
        ctx->branch_pc = entry + 0x8cu;
        if (get(v0) == get(v1))
        {
            put(s3, word(addr(s0)));
            put(a1, word(0u - addr(s3)));
            adjustBreak(0xa0u, true);
            put(a0, get(s1));
            put(v1, spanLui);
            put(a2, UINT64_MAX);
            put(a1, 0u);
            put(a3, word(span));
            ctx->branch_pc = entry + 0xb8u;
            if (get(v0) != get(a2))
            {
                put(v1, word(static_cast<uint32_t>((get(s2) - get(s0)) | 1u)));
                put(a1, load(addr(s4) + 8u));
                store(addr(a1) + 4u, get(v1));
                put(v0, word(static_cast<uint32_t>(load(addr(a3))) - addr(s3)));
                store(addr(a3), get(v0));
                released = true;
            }
            else
            {
                adjustBreak(0xc0u, false);
                put(a2, load(addr(s4) + 8u));
                put(a3, get(v0));
                put(s2, word(addr(a3) - addr(a2)));
                put(v0, get(s2) | 1u);
                put(v1, static_cast<int64_t>(get(s2)) < 16);
                put(a1, word(addr(v0)));
                put(a0, get(s1));
                ctx->branch_pc = entry + 0xe8u;
                if (!get(v1))
                {
                    put(v0, spanLui);
                    put(v1, word(addr(a3) - static_cast<uint32_t>(load(spanBase))));
                    store(span, get(v1));
                    store(addr(a2) + 4u, get(a1));
                }
            }
        }
    }

    // The repair/skip call has a NOP delay slot. The success call stores the span in its delay slot.
    dispatch(released ? 0x140u : 0x108u, kAddr_Libc_MallocUnlock, released);
    Libc_MallocUnlock(gptr<void>(addr(a0)));
    ctx = ::ga2::g_env.ctx;
    put(v0, released);
    for (unsigned i = 0u; i < 5u; ++i)
        put(s0 + i, ::ga2::load<uint64_t>(frame + 8u * i));
    put(ra, ::ga2::load<uint64_t>(frame + 0x28u));
    put(sp, word(frame + 0x30u));
    ctx->branch_pc = entry + 0x164u;
    ctx->pc = addr(ra);
    ctx->in_delay_slot = false;
    return released;
}

GA2_END_DISC_NS
