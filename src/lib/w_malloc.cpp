#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x266b18, mugen-1 0x282720, mugen-2 0x2685c8, eigou-1 0x28f4a0, eigou-2 0x283790; cluster C05640
// Allocates from the shared newlib heap, growing the top chunk when the bins cannot satisfy the request.
::ga2::gptr<void> Libc_MallocReentrant(::ga2::gptr<void>, uint32_t)
{
    using ::ga2::gptr;
    constexpr uint32_t entry = kAddr_Libc_MallocReentrant;
    constexpr uint32_t allocator[]{0x2d20a8u, 0x2ee6a8u, 0x2d3ba8u, 0x2fc7a8u, 0x2ef768u};
    constexpr uint32_t state = allocator[GA2_DISC], remainderBin = state + 8u;
    constexpr uint32_t stateLui = (state + 0x8000u) & 0xffff0000u;
    constexpr uint64_t sizeMask = UINT64_MAX - 3u;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned t0 = 8u, t1 = 9u, t2 = 10u, t3 = 11u, t4 = 12u, t5 = 13u, t6 = 14u, t7 = 15u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, sp = 29u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    const auto word = [](uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); };
    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
    const auto signedReg = [&](unsigned reg) { return static_cast<int64_t>(get(reg)); };
    const auto put = [&](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
    const auto lw = [&](uint32_t address) { return word(::ga2::load<uint32_t>(address)); };
    const auto lwu = [](uint32_t address) { return static_cast<uint64_t>(::ga2::load<uint32_t>(address)); };
    const auto sw = [](uint32_t address, uint64_t value) { ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value)); };
    const auto mark = [&](uint32_t site) { ctx->branch_pc = entry + site; };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        put(ra, entry + site + 8u);
        ctx->pc = target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    };
    const auto backEdge = [&](uint32_t target) {
        ctx->pc = entry + target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(32u);
        ctx = ::ga2::g_env.ctx;
    };
    const auto sizeBin = [&](unsigned size, unsigned result) {
        const uint32_t chunkSize = addr(size), units = chunkSize >> 9;
        put(v1, units);
        put(result, chunkSize >> 3);
        if (units == 0u)
            return;
        if (units < 5u)
        {
            put(v0, chunkSize >> 6);
            put(result, get(v0) + 0x38u);
        }
        else if (units < 0x15u)
        {
            put(v0, 1u);
            put(result, units + 0x5bu);
        }
        else if (units < 0x55u)
        {
            put(v0, chunkSize >> 12);
            put(result, get(v0) + 0x6eu);
        }
        else if (units < 0x155u)
        {
            put(v0, chunkSize >> 15);
            put(result, get(v0) + 0x77u);
        }
        else if (units < 0x555u)
        {
            put(v0, chunkSize >> 18);
            put(result, get(v0) + 0x7cu);
        }
        else
        {
            put(v0, 0u);
            put(result, 0x7eu);
        }
    };
    const auto binDelta = [&] {
        put(v1, addr(s1) - addr(a2));
        put(a3, static_cast<uint64_t>(addr(a2) - addr(s1)) << 32);
        put(v0, get(a2) < get(s1));
        put(t0, get(v0) ? 0u - get(v1) : get(a3) >> 32);
    };
    const auto topDelta = [&] {
        const bool shortTop = get(v1) < get(s1);
        put(v0, shortTop ? addr(s1) - addr(v1) : static_cast<uint64_t>(addr(v1) - addr(s1)) << 32);
        put(t0, shortTop ? 0u - get(v0) : get(v0) >> 32);
    };

    uint32_t wholeChunkDelay = 0x644u;
    const uint32_t frame = addr(sp) - 0x30u;
    put(v1, word(addr(a1) + 0x13u));
    put(sp, word(frame));
    put(v0, get(v1) < 0x1fu);
    ::ga2::store<uint64_t>(frame + 0x18u, get(s3));
    ::ga2::store<uint64_t>(frame, get(s0));
    put(s3, get(a0));
    ::ga2::store<uint64_t>(frame + 0x08u, get(s1));
    ::ga2::store<uint64_t>(frame + 0x10u, get(s2));
    ::ga2::store<uint64_t>(frame + 0x20u, get(s4));
    ::ga2::store<uint64_t>(frame + 0x28u, get(ra));
    if (get(v0))
        put(s1, 0x10u);
    else
    {
        put(v0, word(0xfffffff0u));
        put(s1, get(v1) & get(v0));
    }
    put(a0, get(s3));
    mark(0x03cu);
    dispatch(0x03cu, kAddr_Libc_MallocLock);
    Libc_MallocLock(gptr<void>(addr(a0)));
    ctx = ::ga2::g_env.ctx;

    // Small bins can satisfy the whole request without a search.
    put(v0, get(s1) < 0x1f8u);
    put(v1, addr(s1) >> 9);
    if (get(v0))
    {
        put(t7, stateLui);
        put(v0, word(state));
        put(a0, word(addr(s1) + addr(v0)));
        put(s0, lw(addr(a0) + 0xcu));
        put(t2, addr(s1) >> 3);
        if (get(s0) != get(a0))
        {
            put(v1, lw(addr(s0) + 4u));
            put(v0, sizeMask);
            put(t3, lw(addr(s0) + 0xcu));
            put(a0, get(s3));
            put(a2, get(v1) & get(v0));
            put(t0, lw(addr(s0) + 8u));
            put(v1, word(addr(s0) + addr(a2)));
            put(v0, lw(addr(v1) + 4u));
            sw(addr(t0) + 0xcu, get(t3));
            put(v0, get(v0) | 1u);
            sw(addr(t3) + 8u, get(t0));
            sw(addr(v1) + 4u, get(v0));
            mark(0x098u);
            goto unlock_success;
        }
        put(t2, word(addr(t2) + 2u));
    }
    else
    {
        // In the starting large bin, take a chunk only if its remainder is too small to split.
        sizeBin(s1, t2);
        put(t7, stateLui);
        put(v1, word(addr(t2) << 3));
        put(a0, sizeMask);
        put(v0, word(state));
        put(a1, word(addr(v1) + addr(v0)));
        put(s0, lw(addr(a1) + 0xcu));
        mark(0x128u);
        while (get(s0) != get(a1))
        {
            put(v0, lw(addr(s0) + 4u));
            put(a2, get(v0) & get(a0));
            binDelta();
            // The remainder sign branch always runs its subtraction delay slot.
            mark(0x164u);
            put(v0, signedReg(t0) < 0x10);
            if (!get(v0))
                break;
            backEdge(0x130u);
            put(v1, word(addr(s0) + addr(a2)));
            mark(0x130u);
            if (signedReg(t0) >= 0)
                goto unlink_whole;
            put(s0, lw(addr(s0) + 0xcu));
        }
        put(t2, word(addr(t2) + 1u));
    }

    put(v0, word(remainderBin));
    put(s0, lw(addr(v0) + 8u));
    put(v1, sizeMask);
    if (get(s0) != get(v0))
    {
        put(v0, lw(addr(s0) + 4u));
        put(a2, get(v0) & get(v1));
        put(a0, get(a2) < get(s1));
        if (get(a0))
        {
            put(v0, addr(s1) - addr(a2));
            put(t0, 0u - get(v0));
        }
        else
        {
            put(v0, static_cast<uint64_t>(addr(a2) - addr(s1)) << 32);
            put(t0, get(v0) >> 32);
        }
        put(v0, signedReg(t0) < 0x10);
        if (!get(v0))
            goto split_last_remainder;

        put(a0, word(remainderBin));
        sw(addr(a0) + 0xcu, get(a0));
        sw(addr(a0) + 8u, get(a0));
        if (signedReg(t0) >= 0)
        {
            put(v1, word(addr(s0) + addr(a2)));
            put(a0, get(s3));
            put(v0, lw(addr(v1) + 4u) | 1u);
            sw(addr(v1) + 4u, get(v0));
            mark(0x23cu);
            goto unlock_success;
        }
        // Return the undersized remainder to its regular size bin before scanning other bins.
        put(v0, get(a2) < 0x200u);
        put(v1, addr(a2) >> 9);
        if (get(v0))
        {
            put(a1, addr(a2) >> 3);
            put(a0, word(state));
            put(v1, word(addr(a1) << 3));
            put(a1, addr(a1) >> 2);
            put(t3, word(addr(v1) + addr(a0)));
            put(v1, lw(addr(a0) + 4u));
            put(t0, lw(addr(t3) + 8u));
            put(v0, word(static_cast<uint32_t>(uint64_t{1} << (addr(a1) & 63u))));
            put(v1, get(v1) | get(v0));
            sw(addr(s0) + 0xcu, get(t3));
            sw(addr(s0) + 8u, get(t0));
            sw(addr(a0) + 4u, get(v1));
        }
        else
        {
            sizeBin(a2, a1);
            put(v0, word(remainderBin));
            put(v1, word(addr(a1) << 3));
            put(a3, word(state));
            put(t3, word(addr(v1) + addr(a3)));
            put(t0, lw(addr(t3) + 8u));
            if (get(t0) == get(t3))
            {
                put(a0, word(addr(a1) + 3u));
                put(v1, signedReg(a1) < 0);
                if (get(v1))
                    put(a1, get(a0));
                put(v1, lw(addr(a3) + 4u));
                put(a0, word(static_cast<uint32_t>(static_cast<int32_t>(addr(a1)) >> 2)));
                put(v0, word(static_cast<uint32_t>(uint64_t{1} << (addr(a0) & 63u))));
                put(v1, get(v1) | get(v0));
                sw(addr(a3) + 4u, get(v1));
            }
            else
            {
                put(v0, lw(addr(t0) + 4u));
                put(v1, sizeMask);
                put(v0, get(a2) < (get(v0) & get(v1)));
                while (get(v0))
                {
                    put(t0, lw(addr(t0) + 8u));
                    mark(0x374u);
                    backEdge(0x358u);
                    if (get(t0) == get(t3))
                    {
                        put(t3, lw(addr(t0) + 0xcu));
                        goto link_ordered_remainder;
                    }
                    put(v0, get(a2) < (lw(addr(t0) + 4u) & get(v1)));
                }
                put(t3, lw(addr(t0) + 0xcu));
            }
        link_ordered_remainder:
            sw(addr(s0) + 0xcu, get(t3));
            sw(addr(s0) + 8u, get(t0));
        }
        sw(addr(t3) + 8u, get(s0));
        sw(addr(t0) + 0xcu, get(s0));
    }

    // Find the first nonempty group at or above the starting bin.
    put(v0, signedReg(t2) < 0);
    put(a1, word(addr(t2) + 3u));
    put(a0, get(v0) ? get(a1) : get(t2));
    put(s4, stateLui);
    put(v1, word(state));
    put(a0, word(static_cast<uint32_t>(static_cast<int32_t>(addr(a0)) >> 2)));
    put(a2, lwu(state + 4u));
    put(t1, uint64_t{1} << (addr(a0) & 63u));
    put(v1, get(a2) < get(t1));
    if (get(v1))
    {
        put(a0, word(state));
        goto consider_top;
    }
    put(v0, stateLui);
    if (!(get(t1) & get(a2)))
    {
        put(t1, get(t1) << 1);
        put(v1, get(t1) & get(a2));
        put(t2, word((addr(t2) & 0xfffffffcu) + 4u));
        if (!get(v1))
        {
            put(v1, get(a2));
            do
            {
                put(t1, get(t1) << 1);
                put(v0, get(t1) & get(v1));
                put(t2, word(addr(t2) + 4u));
                mark(0x404u);
                if (!get(v0))
                    backEdge(0x3f0u);
            } while (!get(v0));
        }
        put(v0, stateLui);
    }
    put(t5, word(state));
    put(t6, get(v0));
    put(s2, get(t5));
    put(v0, word(addr(t2) << 3));

scan_group:
    put(t3, get(t2));
    put(a0, word(addr(v0) + addr(t5)));
    put(a1, get(a0));
    put(s0, lw(addr(a1) + 0xcu));
scan_bin:
    put(v0, signedReg(t2) < 0x3f);
    mark(0x430u);
    if (get(s0) != get(a1))
    {
        put(t4, sizeMask);
        put(v0, lw(addr(s0) + 4u));
        for (;;)
        {
            put(a2, get(v0) & get(t4));
            binDelta();
            mark(0x45cu);
            put(v0, signedReg(t0) < 0x10);
            if (!get(v0))
                goto split_scanned_chunk;
            if (signedReg(t0) >= 0)
            {
                put(v1, word(addr(s0) + addr(a2)));
                wholeChunkDelay = 0x6c4u;
                goto unlink_whole;
            }
            put(s0, lw(addr(s0) + 0xcu));
            if (get(s0) == get(a1))
                break;
            put(v0, lw(addr(s0) + 4u));
            mark(0x480u);
            backEdge(0x440u);
        }
        put(v0, signedReg(t2) < 0x3f);
    }
    put(a1, word(addr(a1) + 8u));
    if (get(v0))
    {
        put(a1, word(addr(a1) + 8u));
        put(t2, word(addr(t2) + 1u));
    }
    put(t2, word(addr(t2) + 1u));
    put(v0, addr(t2) & 3u);
    if (get(v0))
    {
        put(s0, lw(addr(a1) + 0xcu));
        mark(0x4a4u);
        backEdge(0x430u);
        goto scan_bin;
    }

    // Clear a bin-map bit if the group proved empty, including the earlier bins.
    put(v0, word(addr(t1)));
    put(a1, word(state));
    put(v1, ~get(v0));
    put(v0, addr(t3) & 3u);
    for (;;)
    {
        const bool hasEarlierBin = get(v0) != 0u;
        put(t3, word(addr(t3) - 1u));
        if (!hasEarlierBin)
        {
            put(v0, lw(addr(a1) + 4u) & get(v1));
            sw(addr(a1) + 4u, get(v0));
            break;
        }
        put(a0, word(addr(a0) - 8u));
        const bool empty = lw(addr(a0) + 8u) == get(a0);
        put(v0, addr(t3) & 3u);
        mark(0x4e4u);
        if (!empty)
            break;
        backEdge(0x4c0u);
    }
    put(v1, lwu(addr(t5) + 4u));
    put(t1, get(t1) << 1);
    put(v0, get(v1) < get(t1));
    if (get(v0))
    {
        put(a0, word(state));
        goto consider_top;
    }
    if (!(get(t1) & get(v1)))
    {
        if (!get(t1))
        {
            put(a0, word(state));
            goto consider_top;
        }
        put(v1, lwu(addr(s2) + 4u));
        do
        {
            put(t1, get(t1) << 1);
            put(v0, get(t1) & get(v1));
            put(t2, word(addr(t2) + 4u));
            mark(0x52cu);
            if (!get(v0))
                backEdge(0x518u);
        } while (!get(v0));
        put(v0, word(addr(t2) << 3));
        mark(0x534u);
    }
    else
    {
        put(v0, word(addr(t2) << 3));
        mark(0x508u);
    }
    backEdge(0x420u);
    goto scan_group;

consider_top:
    put(a1, sizeMask);
    put(v0, lw(addr(a0) + 8u));
    put(v1, lw(addr(v0) + 4u) & get(a1));
    topDelta();
    put(s0, word(state));
    put(s2, sizeMask);
    put(v1, lw(addr(s0) + 8u));
    put(v0, (lw(addr(v1) + 4u) & get(s2)) < get(s1));
    put(a0, get(s3));
    if (!get(v0))
    {
        put(v0, signedReg(t0) < 0x10);
        put(a2, word(state));
        if (!get(v0))
            goto split_top;
    }
    put(a1, get(s1));
    mark(0x5b0u);
    dispatch(0x5b0u, kAddr_Libc_GrowTopChunk);
    Libc_GrowTopChunk(gptr<void>(addr(a0)), addr(a1));
    ctx = ::ga2::g_env.ctx;
    put(v0, lw(addr(s0) + 8u));
    put(v1, lw(addr(v0) + 4u) & get(s2));
    topDelta();
    put(a0, word(state));
    put(a1, sizeMask);
    put(v1, lw(addr(a0) + 8u));
    put(v0, (lw(addr(v1) + 4u) & get(a1)) < get(s1));
    if (!get(v0))
    {
        put(v0, signedReg(t0) < 0x10);
        put(a2, word(state));
        if (!get(v0))
            goto split_top;
    }
    else
        put(v0, signedReg(t0) < 0x10);
    put(a0, get(s3));
    mark(0x618u);
    dispatch(0x618u, kAddr_Libc_MallocUnlock);
    Libc_MallocUnlock(gptr<void>(addr(a0)));
    ctx = ::ga2::g_env.ctx;
    put(v0, 0u);
    goto finish;

unlink_whole:
    put(t3, lw(addr(s0) + 0xcu));
    put(v0, lw(addr(v1) + 4u));
    put(a0, get(s3));
    put(t0, lw(addr(s0) + 8u));
    put(v0, get(v0) | 1u);
    sw(addr(v1) + 4u, get(v0));
    sw(addr(t0) + 0xcu, get(t3));
    sw(addr(t3) + 8u, get(t0));
    // The two whole-chunk branches have identical effects and different delay-slot PCs.
    mark(wholeChunkDelay);
    goto unlock_success;

split_scanned_chunk:
    put(t3, lw(addr(s0) + 0xcu));
    put(t1, word(addr(s0) + addr(s1)));
    put(a3, word(addr(t0)));
    put(v1, word(addr(t0) | 1u));
    put(t0, lw(addr(s0) + 8u));
    put(a1, word(remainderBin));
    put(v0, get(s1) | 1u);
    put(a2, word(addr(t1) + addr(a3)));
    sw(addr(t0) + 0xcu, get(t3));
    put(a0, get(s3));
    sw(addr(t3) + 8u, get(t0));
    sw(addr(s0) + 4u, get(v0));
    sw(addr(a1) + 0xcu, get(t1));
    sw(addr(a1) + 8u, get(t1));
    sw(addr(t1) + 4u, get(v1));
    sw(addr(t1) + 8u, get(a1));
    sw(addr(a2), get(a3));
    sw(addr(t1) + 0xcu, get(a1));
    mark(0x6a0u);
    goto unlock_success;

split_last_remainder:
    put(t1, word(addr(s0) + addr(s1)));
    put(a3, word(addr(t0)));
    put(a1, word(remainderBin));
    put(v0, get(s1) | 1u);
    put(v1, word(addr(t0) | 1u));
    put(a2, word(addr(t1) + addr(a3)));
    sw(addr(s0) + 4u, get(v0));
    put(a0, get(s3));
    sw(addr(a1) + 0xcu, get(t1));
    sw(addr(a1) + 8u, get(t1));
    sw(addr(t1) + 4u, get(v1));
    sw(addr(t1) + 8u, get(a1));
    sw(addr(a2), get(a3));
    sw(addr(t1) + 0xcu, get(a1));
    mark(0x218u);
    goto unlock_success;

split_top:
    put(s0, lw(addr(a2) + 8u));
    put(v0, word(addr(t0) | 1u));
    put(v1, get(s1) | 1u);
    put(a1, word(addr(s0) + addr(s1)));
    sw(addr(s0) + 4u, get(v1));
    sw(addr(a2) + 8u, get(a1));
    put(a0, get(s3));
    sw(addr(a1) + 4u, get(v0));
unlock_success:
    dispatch(0x6fcu, kAddr_Libc_MallocUnlock);
    Libc_MallocUnlock(gptr<void>(addr(a0)));
    ctx = ::ga2::g_env.ctx;
    put(v0, word(addr(s0) + 8u));
finish:
    for (unsigned i = 0; i < 5u; ++i)
        put(s0 + i, ::ga2::load<uint64_t>(frame + i * 8u));
    put(ra, ::ga2::load<uint64_t>(frame + 0x28u));
    put(sp, word(frame + 0x30u));
    mark(0x720u);
    ctx->pc = addr(ra);
    ctx->in_delay_slot = false;
    return gptr<void>(addr(v0));
}

GA2_END_DISC_NS
