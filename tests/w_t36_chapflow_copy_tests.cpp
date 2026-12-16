// Art-free tests of the t36 ChapFlowData record copies (C06544 uninitialized_copy, C06548 uninitialized_fill_n). A record
// is 0x38 bytes: words at +0 and +4, then three vectors of 0x24 byte elements at +0xc, +0x1c and +0x2c (begin, end,
// capacity); the copy reallocates each vector from the heap and copies its elements.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "w_t36_support.h"
#include <cstdio>

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    namespace
    {
        constexpr uint32_t src = 0x00900000u, dst = 0x00904000u, elems = 0x00910000u, block = 0x00a00000u,
                           stack = 0x01fc0000u;
        constexpr uint64_t returnAddress = 0xabcdef0012345000ull;
        constexpr uint32_t vectorOffset[3] = {0xcu, 0x1cu, 0x2cu};

        // a source record i with vectors of the given element counts
        void makeSource(uint32_t record, unsigned i, const unsigned (&counts)[3])
        {
            put32(record, 0x11110000u + i);
            put32(record + 4u, 0x22220000u + i);
            uint32_t next = elems + i * 0x1000u;
            for (unsigned v = 0; v < 3; ++v)
            {
                const uint32_t begin = counts[v] ? next : 0u;
                for (unsigned e = 0; e < counts[v]; ++e)
                    for (unsigned w = 0; w < 9; ++w)
                        put32(next + e * 0x24u + w * 4u, 0x33000000u + (i << 16) + (v << 12) + e * 0x10u + w);
                put32(record + vectorOffset[v], begin);
                put32(record + vectorOffset[v] + 4u, begin + counts[v] * 0x24u);
                put32(record + vectorOffset[v] + 8u, begin + counts[v] * 0x24u + 0x48u); // spare capacity: not copied
                next += 0x400u;
            }
        }

        void checkCopy(uint32_t from, uint32_t to, const unsigned (&counts)[3])
        {
            GA2T_CHECK(get32(to) == get32(from) && get32(to + 4u) == get32(from + 4u));
            for (unsigned v = 0; v < 3; ++v)
            {
                const uint32_t b = get32(to + vectorOffset[v]), e = get32(to + vectorOffset[v] + 4u),
                               c = get32(to + vectorOffset[v] + 8u);
                const uint32_t sb = get32(from + vectorOffset[v]);
                if (counts[v] == 0)
                {
                    GA2T_CHECK(b == 0u && e == 0u && c == 0u);
                    continue;
                }
                GA2T_CHECK(b >= block && b < block + 0x4000u && b != sb);
                GA2T_CHECK(e == b + counts[v] * 0x24u && c == b + counts[v] * 0x24u);
                GA2T_CHECK(std::memcmp(mem(b), mem(sb), counts[v] * 0x24u) == 0);
            }
        }

        void prepare(R5900Context &ctx, bool guest, uint32_t entry)
        {
            installArena();
            seedHeap(kData_Heap_Default, block, 0x4000u);
            ctx = R5900Context{};
            set(ctx, 29u, stack);
            set(ctx, 31u, returnAddress);
            for (unsigned r = 16; r <= 23; ++r)
                set(ctx, r, 0x1111000000000000ull * (r - 15) + 0x0123456789abcdefull * r);
            set(ctx, 30u, 0x7777777700000001ull);
            ctx.pc = guest ? entry : 0u;
            ctx.branch_pc = 0x123456u;
            ::ga2::g_env.ctx = &ctx;
        }

        void checkExit(const R5900Context &ctx, uint32_t entry, uint32_t jr, uint32_t result)
        {
            for (unsigned r = 16; r <= 23; ++r)
                GA2T_CHECK(get(ctx, r) == 0x1111000000000000ull * (r - 15) + 0x0123456789abcdefull * r);
            GA2T_CHECK(get(ctx, 30u) == 0x7777777700000001ull && get(ctx, 29u) == stack && get(ctx, 31u) == returnAddress);
            GA2T_CHECK(get(ctx, 2u) == sx(result));
            GA2T_CHECK(ctx.pc == static_cast<uint32_t>(returnAddress) && ctx.branch_pc == entry + jr && !ctx.in_delay_slot);
        }
    }

    int runWT36ChapFlowCopyTests()
    {
        std::fprintf(stderr, "[t36] runWT36ChapFlowCopyTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        const unsigned shapes[3][3] = {{2, 0, 3}, {1, 4, 0}, {0, 0, 0}};
        for (const bool guest : {false, true})
        {
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                continue;
            // C06544: copy the records [first, last)
            prepare(ctx, guest, kAddr_Game_ChapFlowDataUninitCopy_C06544);
            for (unsigned i = 0; i < 3; ++i)
                makeSource(src + i * 0x38u, i, shapes[i]);
            set(ctx, 4u, src); set(ctx, 5u, src + 3u * 0x38u); set(ctx, 6u, dst);
            gptr<void> end = Game_ChapFlowDataUninitCopy_C06544(src, src + 3u * 0x38u, dst);
            GA2T_CHECK(end.addr == dst + 3u * 0x38u);
            for (unsigned i = 0; i < 3; ++i)
                checkCopy(src + i * 0x38u, dst + i * 0x38u, shapes[i]);
            if (guest)
                checkExit(ctx, kAddr_Game_ChapFlowDataUninitCopy_C06544, 0x25cu, end.addr);
            // an empty range returns the destination unchanged
            prepare(ctx, guest, kAddr_Game_ChapFlowDataUninitCopy_C06544);
            set(ctx, 4u, src); set(ctx, 5u, src); set(ctx, 6u, dst);
            end = Game_ChapFlowDataUninitCopy_C06544(src, src, dst);
            GA2T_CHECK(end.addr == dst);
            if (guest)
                checkExit(ctx, kAddr_Game_ChapFlowDataUninitCopy_C06544, 0x25cu, dst);

            // C06548: count copies of one record
            prepare(ctx, guest, kAddr_Game_ChapFlowDataUninitFill_C06548);
            makeSource(src, 7, shapes[0]);
            set(ctx, 4u, dst); set(ctx, 5u, 3u); set(ctx, 6u, src);
            end = Game_ChapFlowDataUninitFill_C06548(dst, 3, gptr<const void>(src));
            GA2T_CHECK(end.addr == dst + 3u * 0x38u);
            for (unsigned i = 0; i < 3; ++i)
                checkCopy(src, dst + i * 0x38u, shapes[0]);
            GA2T_CHECK(get32(dst + 0xcu) != get32(dst + 0x38u + 0xcu));
            if (guest)
                checkExit(ctx, kAddr_Game_ChapFlowDataUninitFill_C06548, 0x388u, end.addr);
            prepare(ctx, guest, kAddr_Game_ChapFlowDataUninitFill_C06548);
            set(ctx, 4u, dst); set(ctx, 5u, 0u); set(ctx, 6u, src);
            end = Game_ChapFlowDataUninitFill_C06548(dst, 0, gptr<const void>(src));
            GA2T_CHECK(end.addr == dst);
            if (guest)
                checkExit(ctx, kAddr_Game_ChapFlowDataUninitFill_C06548, 0x388u, dst);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT36ChapFlowCopyTests);
}
GA2_END_DISC_NS
