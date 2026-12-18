// Art-free tests of the wave t83 natives that need no heap (compiled once per disc): the strchr forwarder C05633, the identity
// matrix initialiser C00774, the task group record assignment C06122, the corner setter C04802, the three word comparison
// C05895, sceSifRemoveRpc C05879, the table entry allocator C05863 and sceGsSetDefStoreImage C05124 (src/lib, src/common,
// src/game, src/axl, src/sdk w_t83_*.cpp). Expected values are worked out from the instruction listings (dossiers) with
// different arithmetic from the natives. Callees (Libc_strchr, Libc_memcmp, DIntr, EIntr, Game_AssignTaskGroupTree_C06113)
// run for real.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t83.h"
#include "ga2/ee.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        struct CtxGuard83
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard83()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        uint32_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint32_t v) { const uint16_t x = static_cast<uint16_t>(v); std::memcpy(mem(a), &x, 2); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        uint64_t widen64(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }
        R5900Context &begin()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000));
            return c;
        }
        constexpr uint32_t kObj = 0x00c00000u;
    }

    // ---------------------------------------------------------------------------------------------------- C05633
    int runW83StrchrForward()
    {
        CtxGuard83 guard;
        const int before = counters().failures;
        begin();
        const uint32_t s = kObj;
        std::memcpy(mem(s), "hello world\0\xe9tail", 17);
        std::memcpy(mem(s + 0x20), "ab\xe9" "cd", 6);
        struct Case { uint32_t base; int32_t c; uint32_t offset; bool found; };
        const Case cases[] = {
            {s, 'h', 0, true},       {s, 'o', 4, true},   {s, 'w', 6, true},   {s, 'd', 10, true},   {s, 0, 11, true},
            {s, 'z', 0, false},      {s, 'H', 0, false},  {s, 0x16c, 2, true}, // c & 0xff = 'l'
            {s, -1, 0, false},       {s + 3, 'l', 0, true}, {s + 0x20, -23, 2, true}, // 0xffffffe9: the byte 0xe9
            {s + 0x20, 0xe9, 2, true}, {s + 0x20, 0x1e9, 2, true}, {s + 0x20, 0, 5, true},
        };
        for (const Case &c : cases)
        {
            const gptr<char> got = Libc_StrchrForward_C05633(gptr<const char>(c.base), c.c);
            GA2T_CHECK(got.addr == (c.found ? c.base + c.offset : 0u));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW83StrchrForward);

    // ---------------------------------------------------------------------------------------------------- C00774
    int runW83IdentityClear()
    {
        CtxGuard83 guard;
        const int before = counters().failures;
        struct Case { float x, y, z, w; };
        const Case cases[] = {{0.0f, 0.0f, 0.0f, 1.0f}, {7.0f, 8.0f, 9.0f, 2.0f}, {-1.5f, 3.0f, 0.25f, -4.0f}};
        for (const Case &c : cases)
        {
            R5900Context &ctx = begin();
            ctx.vu0_vf[0] = _mm_set_ps(c.w, c.z, c.y, c.x);
            for (unsigned i = 4; i < 8; ++i)
                ctx.vu0_vf[i] = _mm_set1_ps(100.0f + static_cast<float>(i));
            const __m128 vf0 = ctx.vu0_vf[0];
            std::memset(mem(kObj), 0xA5, 0xC0);
            Common_InitIdentityMatrixAndClear_C00774(gptr<void>(kObj));
            // row r of the identity (scaled by vf0.w) is at +0x10 * r
            for (uint32_t r = 0; r < 4; ++r)
                for (uint32_t col = 0; col < 4; ++col)
                {
                    const float want = r == col ? c.w : 0.0f;
                    uint32_t wantBits;
                    std::memcpy(&wantBits, &want, 4);
                    GA2T_CHECK(R32(kObj + 0x10u * r + 4u * col) == wantBits);
                }
            for (uint32_t o = 0x40; o < 0x80; ++o)
                GA2T_CHECK(*mem(kObj + o) == 0xA5);
            for (uint32_t o = 0x80; o < 0x9c; o += 4)
                GA2T_CHECK(R32(kObj + o) == 0u);
            for (uint32_t o = 0x9c; o < 0xC0; ++o)
                GA2T_CHECK(*mem(kObj + o) == 0xA5);
            // vf4 = (0, 0, 0, w), vf5 = (0, 0, w, 0), vf6 = (0, w, 0, 0), vf7 = (w, 0, 0, 0); vf0 is not changed
            const __m128 expected[4] = {_mm_set_ps(c.w, 0.0f, 0.0f, 0.0f), _mm_set_ps(0.0f, c.w, 0.0f, 0.0f),
                                        _mm_set_ps(0.0f, 0.0f, c.w, 0.0f), _mm_set_ps(0.0f, 0.0f, 0.0f, c.w)};
            for (unsigned i = 0; i < 4; ++i)
                GA2T_CHECK(std::memcmp(&ctx.vu0_vf[4 + i], &expected[i], 16) == 0);
            GA2T_CHECK(std::memcmp(&ctx.vu0_vf[0], &vf0, 16) == 0);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW83IdentityClear);

    // ---------------------------------------------------------------------------------------------------- C06122
    int runW83AssignRecords()
    {
        CtxGuard83 guard;
        const int before = counters().failures;
        constexpr uint32_t kRecs = 0x00c10000u, kHeaders = 0x00c11000u, kSrcHeader = 0x00c12000u;
        auto header = [&](uint32_t i) { return kHeaders + 0x20u * i; };
        auto setup = [&]() {
            begin();
            std::memset(mem(kRecs), 0x77, 0x200);
            std::memset(mem(kHeaders), 0xEE, 0x400);
            std::memset(mem(kSrcHeader), 0x55, 0x20);
            for (uint32_t i = 0; i < 8; ++i)
            {
                const uint32_t rec = kRecs + 0x10u * i;
                W32(rec + 0, 0x1000u + i);
                W32(rec + 4, header(i));
                W32(rec + 8, 0u);                  // an empty destination: no tree to release
                *mem(rec + 0xC) = static_cast<uint8_t>(0x10 + i);
                W32(header(i) + 4, 0x4444u);      // reset to 0 by the assignment
            }
        };
        // `other` is the record 3 of the array (an empty tree: root word 0 behind its header): every other record in range takes
        // its byte at +0xC and gets an empty header; record 3 itself is skipped by the assignment (self == other)
        constexpr uint32_t kOther = kRecs + 0x30u;
        for (uint32_t from = 0; from <= 8; ++from)
            for (uint32_t to = from; to <= 8; ++to)
            {
                setup();
                *mem(kOther + 0xC) = 0x7E;
                W32(kOther + 4, kSrcHeader);
                W32(kSrcHeader + 4, 0u); // the root word of the source's header: empty tree
                Game_AssignTaskGroupRecords_C06122(kRecs + 0x10u * from, kRecs + 0x10u * to, kOther);
                // record 3 keeps its own fields (the early return of the callee); the header words of the source stay
                for (uint32_t i = 0; i < 8; ++i)
                {
                    const uint32_t rec = kRecs + 0x10u * i;
                    if (rec == kOther)
                        continue;
                    const bool inRange = i >= from && i < to;
                    GA2T_CHECK(*mem(rec + 0xC) == (inRange ? 0x7E : 0x10 + i));
                    GA2T_CHECK(R32(rec + 4) == header(i) && R32(rec + 8) == 0u && R32(rec) == 0x1000u + i);
                    if (inRange)
                        GA2T_CHECK(R32(header(i) + 4) == 0u && R32(header(i) + 8) == header(i) && R32(header(i) + 0xC) == header(i));
                    else
                        GA2T_CHECK(R32(header(i) + 4) == 0x4444u && R32(header(i) + 8) == 0xEEEEEEEEu);
                }
                GA2T_CHECK(*mem(kOther + 0xC) == 0x7E && R32(kOther + 4) == kSrcHeader && R32(kSrcHeader + 8) == 0x55555555u);
            }
        // the start register keeps its upper bits for the first call; the cursor is sign-extended afterwards, so a non-canonical
        // first record ends the loop at the canonical `last`
        {
            setup();
            *mem(kOther + 0xC) = 0x7E;
            W32(kOther + 4, kSrcHeader);
            W32(kSrcHeader + 4, 0u);
            Game_AssignTaskGroupRecords_C06122(0x0000000100000000ull + kRecs, kRecs + 0x20u, kOther);
            GA2T_CHECK(*mem(kRecs + 0xC) == 0x7E && *mem(kRecs + 0x1C) == 0x7E && *mem(kRecs + 0x2C) == 0x12);
            GA2T_CHECK(R32(header(0) + 8) == header(0) && R32(header(1) + 8) == header(1) && R32(header(2) + 8) == 0xEEEEEEEEu);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW83AssignRecords);

    // ---------------------------------------------------------------------------------------------------- C04802
    int runW83RecordCorners()
    {
        CtxGuard83 guard;
        const int before = counters().failures;
        const float values[] = {0.0f, 1.0f, -1.0f, 0.99f, -0.99f, 12.5f, -300.25f, 4095.9f, 1.0e10f, -1.0e10f, 0.03f};
        const uint32_t bases[] = {0x0000u, 0x0123u, 0x8000u, 0xFFF0u};
        const uint32_t words[] = {0u, 0x89ABCDEFu, 0xFFFFFFFFu};
        auto trunc16 = [](float v) -> int64_t {
            // v * 16 in single precision, truncated toward zero and saturated to the int32 range
            const double scaled = static_cast<double>(v * 16.0f);
            if (scaled >= 2147483648.0)
                return 0x7fffffff;
            if (scaled <= -2147483648.0)
                return static_cast<int64_t>(-2147483647 - 1);
            return static_cast<int64_t>(scaled);
        };
        int n = 0;
        for (uint32_t baseX : bases)
            for (uint32_t baseY : {0x0000u, 0x7FFFu, 0xFFFFu})
                for (float v : values)
                {
                    begin();
                    const uint32_t rec = kData_Pkt_2cf4e0;
                    std::memset(mem(rec), 0x3C, 0x40);
                    W16(kData_Half_2cf368, baseX);
                    W16(kData_Half_2cf36c, baseY);
                    const float f12 = v, f13 = values[(n + 3) % 11], f14 = values[(n + 5) % 11], f15 = values[(n + 7) % 11];
                    const uint32_t a0 = words[n % 3];
                    ++n;
                    Axl_SetRecordCorners4_2cf4e0(a0, f12, f13, f14, f15);
                    auto half = [&](uint32_t base, float f) { return static_cast<uint16_t>(base + static_cast<uint32_t>(trunc16(f))); };
                    GA2T_CHECK(R16(rec + 0x20) == half(baseX, f12));
                    GA2T_CHECK(R16(rec + 0x22) == half(baseY, f13));
                    GA2T_CHECK(R16(rec + 0x28) == half(baseX, f14));
                    GA2T_CHECK(R16(rec + 0x2A) == half(baseY, f15));
                    GA2T_CHECK(R32(rec + 0x2C) == a0);
                    // everything else in the record and the two base halfwords are untouched
                    for (uint32_t o = 0; o < 0x40; ++o)
                    {
                        const bool written = (o >= 0x20 && o < 0x24) || (o >= 0x28 && o < 0x30);
                        if (!written)
                            GA2T_CHECK(*mem(rec + o) == 0x3C);
                    }
                    GA2T_CHECK(R16(kData_Half_2cf368) == baseX && R16(kData_Half_2cf36c) == baseY);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW83RecordCorners);

    // ---------------------------------------------------------------------------------------------------- C05895
    int runW83ThreeWords()
    {
        CtxGuard83 guard;
        const int before = counters().failures;
        constexpr uint32_t kTarget = 0x00c30000u;
        const uint32_t v[4] = {0x11223344u, 0x11223345u, 0x01223344u, 0x11A23344u};
        for (uint32_t ia = 0; ia < 4; ++ia)
            for (uint32_t ib = 0; ib < 4; ++ib)
                for (uint32_t it = 0; it < 4; ++it)
                {
                    begin();
                    W32(kData_Word_833ba8_t83, v[ia]);
                    W32(kData_Word_2d2518_t83, v[ib]);
                    W32(kData_Ptr_2d25d0_t83, kTarget);
                    W32(kTarget, v[it]);
                    W32(kTarget + 4, 0xDEADBEEFu);
                    // 1 only when no two of the three words are equal (the 4 bytes at each address)
                    const int32_t expected = (ia != ib && ia != it && ib != it) ? 1 : 0;
                    GA2T_CHECK(Sce_ThreeWordsAllDiff_C05895() == expected);
                    GA2T_CHECK(R32(kData_Word_833ba8_t83) == v[ia] && R32(kData_Word_2d2518_t83) == v[ib] && R32(kTarget) == v[it]);
                }
        // only 4 bytes are compared: a difference in the fifth byte of the areas does not count
        begin();
        W32(kData_Word_833ba8_t83, 1u);
        W32(kData_Word_833ba8_t83 + 4, 0x10u);
        W32(kData_Word_2d2518_t83, 1u);
        W32(kData_Word_2d2518_t83 + 4, 0x20u);
        W32(kData_Ptr_2d25d0_t83, kTarget);
        W32(kTarget, 1u);
        W32(kTarget + 4, 0x30u);
        GA2T_CHECK(Sce_ThreeWordsAllDiff_C05895() == 0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW83ThreeWords);

    // ---------------------------------------------------------------------------------------------------- C05879
    int runW83SifRemoveRpc()
    {
        CtxGuard83 guard;
        const int before = counters().failures;
        constexpr uint32_t kQd = 0x00c40000u, kNodes = 0x00c41000u, kOutside = 0x00c42000u;
        auto node = [&](uint32_t i) { return kNodes + 0x100u * i; };
        for (uint32_t n = 0; n <= 4; ++n)
            for (uint32_t pick = 0; pick <= n + 1; ++pick) // pick == n: a node outside the chain; pick == n + 1: a non canonical sd
            {
                R5900Context &ctx = begin();
                ctx.cop0_status = 0x00000001u; // EIE clear: EIntr must set it
                std::memset(mem(kQd), 0x66, 0x10);
                std::memset(mem(kNodes), 0x99, 0x600);
                std::memset(mem(kOutside), 0x88, 0x100);
                W32(kQd + 8, n ? node(0) : 0u);
                for (uint32_t i = 0; i < n; ++i)
                    W32(node(i) + 0x38, i + 1 < n ? node(i + 1) : 0u);
                W32(kOutside + 0x38, 0xCAFE0000u);
                const std::vector<uint8_t> nodesBefore = snap(kNodes, 0x600), outsideBefore = snap(kOutside, 0x100);
                uint64_t sd;
                if (pick < n)
                    sd = node(pick);
                else if (pick == n)
                    sd = kOutside;
                else
                    sd = 0x0000000100000000ull + (n ? node(0) : kOutside); // the same low address, but not the same register
                const gptr<void> got = sceSifRemoveRpc(sd, gptr<void>(kQd));
                GA2T_CHECK((ctx.cop0_status & 0x10000u) != 0u);
                // the chain without the removed node
                std::vector<uint32_t> chain;
                for (uint32_t i = 0; i < n; ++i)
                    if (i != pick)
                        chain.push_back(node(i));
                std::vector<uint32_t> walked;
                for (uint32_t p = R32(kQd + 8); p != 0u && walked.size() < 8; p = R32(p + 0x38))
                    walked.push_back(p);
                GA2T_CHECK(walked == chain);
                if (pick < n)
                {
                    // the result: the predecessor, or the node itself for the head; the removed node keeps its own link
                    GA2T_CHECK(got.addr == (pick == 0 ? node(0) : node(pick - 1)));
                    GA2T_CHECK(R32(node(pick) + 0x38) == (pick + 1 < n ? node(pick + 1) : 0u));
                }
                else
                {
                    GA2T_CHECK(got.addr == 0u);
                    GA2T_CHECK(snap(kNodes, 0x600) == nodesBefore && R32(kQd + 8) == (n ? node(0) : 0u));
                }
                GA2T_CHECK(snap(kOutside, 0x100) == outsideBefore);
                GA2T_CHECK(*mem(kQd) == 0x66 && R32(kQd + 4) == 0x66666666u && R32(kQd + 0xC) == 0x66666666u);
            }
        // sd = 0: the register is not a chain member; a one-node chain whose link is 0 "matches" it and takes the word at address 0x38
        {
            R5900Context &ctx = begin();
            ctx.cop0_status = 0x00000001u;
            W32(kQd + 8, node(0));
            W32(node(0) + 0x38, 0u);
            W32(0x38u, 0xABCD0000u);
            const gptr<void> got = sceSifRemoveRpc(0u, gptr<void>(kQd));
            GA2T_CHECK(got.addr == node(0) && R32(node(0) + 0x38) == 0xABCD0000u && R32(kQd + 8) == node(0));
            GA2T_CHECK((ctx.cop0_status & 0x10000u) != 0u);
            // an empty queue: sd == 0 is the head (s0 == s1): the queue word takes the word at 0x38 and 0 comes back
            W32(kQd + 8, 0u);
            GA2T_CHECK(sceSifRemoveRpc(0u, gptr<void>(kQd)).addr == 0u && R32(kQd + 8) == 0xABCD0000u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW83SifRemoveRpc);

    // ---------------------------------------------------------------------------------------------------- C05863
    int runW83AllocTableEntry()
    {
        CtxGuard83 guard;
        const int before = counters().failures;
        constexpr uint32_t kTable = 0x00c50000u, kEntries = 0x00c51000u;
        const uint32_t counters83[] = {0u, 1u, 2u, 0x7FFFFFFFu, 0xFFFFFFFEu, 0xFFFFFFFFu};
        const uint32_t counts[] = {0u, 1u, 3u, 5u, 0x80000000u, 0xFFFFFFFFu};
        for (uint32_t counter : counters83)
            for (uint32_t count : counts)
                for (uint32_t used = 0; used < 8; ++used) // bit i: entry i is in use (bit 0 of its flag word set)
                {
                    R5900Context &ctx = begin();
                    ctx.cop0_status = 0x00000001u;
                    std::memset(mem(kTable), 0x66, 0x40);
                    std::memset(mem(kEntries), 0x99, 0x400);
                    W32(kTable + 0, counter);
                    W32(kTable + 4, kEntries);
                    W32(kTable + 8, count);
                    for (uint32_t i = 0; i < 5; ++i)
                        W32(kEntries + 0x40u * i + 0x10, (used >> (i % 3) & 1u) ? 0xFFFFFFFFu : 0xFFFFFFFEu);
                    const auto entriesBefore = snap(kEntries, 0x400);
                    const gptr<void> got = Sce_AllocTableEntry_C05863(gptr<void>(kTable));
                    GA2T_CHECK((ctx.cop0_status & 0x10000u) != 0u);
                    GA2T_CHECK(R32(kTable + 4) == kEntries && R32(kTable + 8) == count);
                    // model: the search runs over index < count (signed) of the entries
                    const int32_t signedCount = static_cast<int32_t>(count);
                    int32_t found = -1;
                    for (int32_t i = 0; i < signedCount && i < 5; ++i)
                        if (!(used >> (i % 3) & 1u))
                        {
                            found = i;
                            break;
                        }
                    if (found < 0)
                    {
                        GA2T_CHECK(got.addr == 0u && R32(kTable) == counter && snap(kEntries, 0x400) == entriesBefore);
                        continue;
                    }
                    const uint32_t entry = kEntries + 0x40u * static_cast<uint32_t>(found);
                    const uint32_t idNext = counter + 1u;
                    const uint32_t id = idNext;                                   // a counter that becomes 1 also gives id 1
                    const uint32_t counterAfter = idNext == 1u ? counter + 2u : idNext;
                    const uint32_t flag = (static_cast<uint32_t>(found) << 16) | 5u;
                    GA2T_CHECK(got.addr == entry);
                    GA2T_CHECK(R32(kTable) == counterAfter);
                    GA2T_CHECK(R32(entry + 0x10) == flag && R32(entry + 0x14) == entry && R32(entry + 0x18) == id);
                    // nothing else in the table of entries changed
                    auto expected = entriesBefore;
                    const uint32_t off = 0x40u * static_cast<uint32_t>(found);
                    std::memcpy(&expected[off + 0x10], &flag, 4);
                    std::memcpy(&expected[off + 0x14], &entry, 4);
                    std::memcpy(&expected[off + 0x18], &id, 4);
                    GA2T_CHECK(snap(kEntries, 0x400) == expected);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW83AllocTableEntry);

    // ---------------------------------------------------------------------------------------------------- C05124
    int runW83StoreImage()
    {
        CtxGuard83 guard;
        const int before = counters().failures;
        constexpr uint32_t kPkt = 0x00c60000u;
        const int16_t values[] = {0, 1, -1, 0x7FFF, -0x8000, 0x1234, -0x1234, 0x0100, 3, 639};
        int n = 0;
        for (int round = 0; round < 60; ++round)
        {
            int16_t a[7];
            for (int i = 0; i < 7; ++i)
                a[i] = values[(n * 7 + i * 3 + round / 7) % 10];
            ++n;
            if (round < 10)
                for (int i = 0; i < 7; ++i)
                    a[i] = values[round]; // every argument the same boundary value
            begin();
            std::memset(mem(kPkt - 0x10), 0x5A, 0x100);
            const int32_t result = sceGsSetDefStoreImage(gptr<void>(kPkt), a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
            GA2T_CHECK(result == 7);
            // BITBLTBUF: sbp | sbw << 16 | spsm << 24 (each sign-extended, so a negative field sets every bit above it), TRXPOS: x |
            // y << 16, TRXREG: w | h << 32; products stand in for the shifts of the listing
            const uint64_t sbp = static_cast<uint64_t>(static_cast<int64_t>(a[0]));
            const uint64_t sbw = static_cast<uint64_t>(static_cast<int64_t>(a[1]) * 65536);
            const uint64_t spsm = static_cast<uint64_t>(static_cast<int64_t>(a[2]) * (1 << 24));
            const uint64_t x = static_cast<uint64_t>(static_cast<int64_t>(a[3]));
            const uint64_t y = static_cast<uint64_t>(static_cast<int64_t>(a[4]) * 65536);
            const uint64_t w = static_cast<uint64_t>(static_cast<int64_t>(a[5]));
            const uint64_t h = static_cast<uint64_t>(static_cast<int64_t>(a[6]) * 4294967296ll);
            std::vector<uint8_t> expected(0x100, 0x5A);
            auto put32 = [&](uint32_t off, uint32_t v) { std::memcpy(&expected[0x10 + off], &v, 4); };
            auto put64 = [&](uint32_t off, uint64_t v) { std::memcpy(&expected[0x10 + off], &v, 8); };
            put32(0x00, 0u);
            put32(0x04, 0x06008000u);
            put32(0x08, 0x13000000u);
            put32(0x0C, 0x50000006u);
            put64(0x10, 0x1000000000008005ull);
            put64(0x18, 0xEull);
            put64(0x20, sbp | sbw | spsm);
            put64(0x28, 0x50ull);
            put64(0x30, x | y);
            put64(0x38, 0x51ull);
            put64(0x40, w | h);
            put64(0x48, 0x52ull);
            put64(0x50, 0ull);
            put64(0x58, 0x61ull);
            put64(0x60, 1ull);
            put64(0x68, 0x53ull);
            GA2T_CHECK(snap(kPkt - 0x10, 0x100) == expected);
            GA2T_CHECK(R64(kPkt + 0x20) == (sbp | sbw | spsm));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW83StoreImage);
} // namespace tests
GA2_END_DISC_NS
