// Art-free tests of wave t88 (compiled once per disc): the 0x2a byte record copy C06649 and fill C06650, the aligned block layout
// C05013, the scaled table pair C04349, add_fdes C05562, _copyRefImage C05310 and the slot walk C06821 (zettai, mugen-2). Expected
// values are worked out from the instruction listings (dossiers) with models written in a different shape from the natives; the
// per-disc addresses are the literals of each disc's listing (lui + immediate), checked against the generated header below.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t81.h"
#include "ga2/data_addr_wave_t88.h"
#include "ga2/field.h"
#include "test_support.h"

#include <algorithm>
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
        // The addresses the listings compute (lui << 16 plus the sign-extended immediate), one row per disc.
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kBlock = 0x2cfa28u, kTab190 = 0x2ce190u, kTab1f0 = 0x2ce1f0u, kTab3d0 = 0x2ce3d0u, kTab3d8 = 0x2ce3d8u,
                           kOut1 = 0x7edde8u;
        constexpr uint32_t kMulOffset = 0x60u, kWordOffsets[3] = {0x54u, 0x58u, 0x5cu};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kBlock = 0x2ec028u, kTab190 = 0x2ea790u, kTab1f0 = 0x2ea7f0u, kTab3d0 = 0x2ea9d0u, kTab3d8 = 0x2ea9d8u,
                           kOut1 = 0x50b928u;
        constexpr uint32_t kMulOffset = 0x60u, kWordOffsets[3] = {0x54u, 0x58u, 0x5cu};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kBlock = 0x2d1528u, kTab190 = 0x2cfc90u, kTab1f0 = 0x2cfcf0u, kTab3d0 = 0x2cfed0u, kTab3d8 = 0x2cfed8u,
                           kOut1 = 0x7efa68u;
        constexpr uint32_t kMulOffset = 0x60u, kWordOffsets[3] = {0x54u, 0x58u, 0x5cu};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBlock = 0x2fa128u, kTab190 = 0x2f8890u, kTab1f0 = 0x2f88f0u, kTab3d0 = 0x2f8ad0u, kTab3d8 = 0x2f8ad8u,
                           kOut1 = 0x51a1a8u;
        constexpr uint32_t kMulOffset = 0x64u, kWordOffsets[3] = {0x58u, 0x5cu, 0x60u};
#else
        constexpr uint32_t kBlock = 0x2ed0e8u, kTab190 = 0x2eb850u, kTab1f0 = 0x2eb8b0u, kTab3d0 = 0x2eba90u, kTab3d8 = 0x2eba98u,
                           kOut1 = 0x50cda8u;
        constexpr uint32_t kMulOffset = 0x60u, kWordOffsets[3] = {0x54u, 0x58u, 0x5cu};
#endif
        static_assert(kData_Word_2cfa28_t88 == kBlock);
        static_assert(kData_Word_2cfa78_t88 == kBlock + 0x50u);
        static_assert(kData_Word_2cfa7c_t88 == kBlock + kWordOffsets[0]);
        static_assert(kData_Word_2cfa80_t88 == kBlock + kWordOffsets[1]);
        static_assert(kData_Word_2cfa84_t88 == kBlock + kWordOffsets[2]);
        static_assert(kData_Word_2cfa88_t88 == kBlock + kMulOffset);
        static_assert(kData_Word_2cfbec_t88 == kBlock + 0x1c4u);
        static_assert(kData_Word_2cfbf0_t88 == kBlock + 0x1c8u);
        static_assert(kData_Table_2ce190_t88 == kTab190 && kData_Table_2ce1f0_t88 == kTab1f0);
        static_assert(kData_Table_2ce3d0_t88 == kTab3d0 && kData_Table_2ce3d8_t88 == kTab3d8);
        static_assert(kData_Word_7edde8_t88 == kOut1 && kData_Word_7eddec_t88 == kOut1 + 4u);

        struct CtxGuard88
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard88()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        uint64_t sext64(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }
        R5900Context &beginCtx()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
            c.r[31] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00123450u));
            return c;
        }
        void randomise(uint32_t address, uint32_t size, uint32_t seed)
        {
            Rng rng(seed);
            for (uint32_t i = 0; i < size; ++i)
                *mem(address + i) = static_cast<uint8_t>(rng.next());
        }
        // The record move of the listings on a byte image: 32 bytes read then written, then 8 + 2 bytes read then written.
        void moveRecord(std::vector<uint8_t> &image, uint32_t base, uint32_t to, uint32_t from)
        {
            std::vector<uint8_t> head(image.begin() + (from - base), image.begin() + (from - base) + 0x20);
            std::copy(head.begin(), head.end(), image.begin() + (to - base));
            std::vector<uint8_t> tail(image.begin() + (from - base) + 0x20, image.begin() + (from - base) + 0x2A);
            std::copy(tail.begin(), tail.end(), image.begin() + (to - base) + 0x20);
        }
    }

    // ------------------------------------------------------------------------------------------------ C06649
    int runW88CopyRecords()
    {
        CtxGuard88 guard;
        const int before = counters().failures;
        constexpr uint32_t kBase = 0x00800000u, kSize = 0x1000u;
        beginCtx();
        struct Case
        {
            uint64_t first;
            uint32_t count;
            uint64_t dest;
        };
        const Case cases[] = {
            {kBase + 0x100u, 3, kBase + 0x400u},
            {kBase + 0x100u, 2, kBase + 0x110u},        // the destination overlaps the source of the second record
            {kBase + 0x100u, 2, kBase + 0x0F0u},
            {kBase + 0x101u, 2, kBase + 0x503u},        // unaligned
            {kBase + 0x100u, 0, kBase + 0x400u},        // nothing to copy
            {kBase + 0x100u, 0, 0xAAAABBBB00800400ull}, // dest comes back unchanged, upper bits included
            {kBase + 0x100u, 0, 0u},
            {kBase + 0x100u, 1, 0u},                    // a destination of exactly 0 is skipped but still advances
            {kBase + 0x100u, 1, 0x100800400ull},        // upper bits only: not null, the low word addresses
        };
        for (const Case &c : cases)
        {
            installArena();
            randomise(kBase, kSize, 0x6649u + c.count);
            std::vector<uint8_t> ref = snap(kBase, kSize);
            const auto low = snap(0, 0x200);
            uint64_t cursor = c.dest;
            uint32_t src = static_cast<uint32_t>(c.first);
            for (uint32_t i = 0; i < c.count; ++i)
            {
                if (cursor != 0)
                    moveRecord(ref, kBase, static_cast<uint32_t>(cursor), src);
                cursor = sext64(static_cast<uint32_t>(cursor) + 0x2Au);
                src += 0x2Au;
            }
            const uint64_t expectedReturn = c.count == 0 ? c.dest : cursor;
            const uint64_t last = c.first + 0x2Au * c.count;
            GA2T_CHECK(Common_UninitCopyRecords42_C06649(c.first, last, c.dest) == expectedReturn);
            GA2T_CHECK(snap(kBase, kSize) == ref);
            GA2T_CHECK(snap(0, 0x200) == low);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW88CopyRecords);

    // ------------------------------------------------------------------------------------------------ C06650
    int runW88FillRecords()
    {
        CtxGuard88 guard;
        const int before = counters().failures;
        constexpr uint32_t kBase = 0x00800000u, kSize = 0x1000u;
        beginCtx();
        struct Case
        {
            uint64_t dest;
            uint64_t count;
            uint32_t src;
        };
        const Case cases[] = {
            {kBase + 0x400u, 3, kBase + 0x100u},
            {kBase + 0x400u, 1, kBase + 0x100u},
            {kBase + 0x120u, 3, kBase + 0x100u},          // the destination overlaps the source: it is read again for every record
            {kBase + 0x0F0u, 3, kBase + 0x100u},
            {kBase + 0x503u, 2, kBase + 0x101u},          // unaligned
            {kBase + 0x400u, 0, kBase + 0x100u},          // nothing to fill
            {0xAAAABBBB00800400ull, 0, kBase + 0x100u},   // dest comes back unchanged, upper bits included
            {0u, 0, kBase + 0x100u},
            {0u, 1, kBase + 0x100u},                      // a destination of exactly 0 is skipped but still advances
            {0x100800400ull, 2, kBase + 0x100u},          // upper bits only: not null, the low word addresses
            {kBase + 0x400u, 0x100000001ull, kBase + 0x100u}, // the count is tested whole before, 32 bit after the decrement: one record
        };
        for (const Case &c : cases)
        {
            installArena();
            randomise(kBase, kSize, 0x6650u + static_cast<uint32_t>(c.count));
            std::vector<uint8_t> ref = snap(kBase, kSize);
            const auto low = snap(0, 0x200);
            uint64_t cursor = c.dest;
            const uint32_t records = c.count == 0 ? 0u : 1u + (static_cast<uint32_t>(c.count) > 1u ? static_cast<uint32_t>(c.count) - 1u : 0u);
            for (uint32_t i = 0; i < records; ++i)
            {
                if (cursor != 0)
                    moveRecord(ref, kBase, static_cast<uint32_t>(cursor), c.src);
                cursor = sext64(static_cast<uint32_t>(cursor) + 0x2Au);
            }
            const uint64_t expectedReturn = c.count == 0 ? c.dest : cursor;
            GA2T_CHECK(Common_FillRecords42_C06650(c.dest, c.count, gptr<const void>(c.src)) == expectedReturn);
            GA2T_CHECK(snap(kBase, kSize) == ref);
            GA2T_CHECK(snap(0, 0x200) == low);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW88FillRecords);

    // ------------------------------------------------------------------------------------------------ C05013
    int runW88LayoutAlignedBlock()
    {
        CtxGuard88 guard;
        const int before = counters().failures;
        beginCtx();
        const int32_t sizes[] = {0, 1, 0x3F, 0x40, 0x41, 0x7E, 0x7F, -1, -0x3F, -0x40, -0x41, -0x7E, 0x1234567, 0x7FFFFFC0, 0x7FFFFFBF,
                                 0x7FFFFFFF, INT32_MIN, INT32_MIN + 0x40};
        struct Factors
        {
            uint32_t f1c4, f1c8, f60;
        };
        const Factors factors[] = {{0x1000u, 0x20u, 3u}, {0x80000000u, 7u, 5u}, {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu}, {0u, 5u, 9u},
                                   {0x12345678u, 0x9ABCDEF1u, 0x0F0F0F0Fu}};
        for (const int32_t size : sizes)
            for (const Factors &f : factors)
            {
                installArena();
                randomise(kBlock, 0x300, 0x5013u);
                W32(kBlock + 0x1c4u, f.f1c4);
                W32(kBlock + 0x1c8u, f.f1c8);
                W32(kBlock + kMulOffset, f.f60);
                auto image = snap(kBlock, 0x300);
                auto put = [&](uint32_t offset, uint32_t v) { std::memcpy(&image[offset], &v, 4); };
                // the listing's rounding: x = v + 0x3f (32 bit); a negative x is replaced by v + 0x7e; the result is x >> 6 << 6
                // (arithmetic shift: the floor of x / 64, times 64)
                auto floorTo64 = [](uint32_t v) {
                    int32_t x = static_cast<int32_t>(v + 0x3Fu);
                    if (x < 0)
                        x = static_cast<int32_t>(v + 0x7Eu);
                    int64_t q = x / 64;
                    if (x % 64 != 0 && x < 0)
                        --q;
                    return static_cast<uint32_t>(q * 64);
                };
                const uint32_t aligned = floorTo64(static_cast<uint32_t>(size));
                const uint32_t p1 = (f.f1c4 >> 4) * f.f1c8;
                const uint32_t p2 = (p1 >> 4) * f.f60;
                const uint32_t end = floorTo64(aligned + (p2 << 10));
                put(0u, 2u);
                put(kWordOffsets[0], aligned);
                put(kWordOffsets[1], aligned);
                put(kWordOffsets[2], aligned);
                put(0x50u, end);
                GA2T_CHECK(Common_LayoutAlignedBlock_C05013(size) == static_cast<int32_t>(end));
                GA2T_CHECK(snap(kBlock, 0x300) == image);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW88LayoutAlignedBlock);

    // ------------------------------------------------------------------------------------------------ C04349
    int runW88ScaledTablePair()
    {
        CtxGuard88 guard;
        const int before = counters().failures;
        beginCtx();
        constexpr uint32_t kTabSpan = kTab3d8 + 0x300u - (kTab190 - 0x300u);
        const int32_t packeds[] = {0x00010000, 0x00020000, 0x00050000 | 0xFFFF, 0x00030007, 0x00000000, static_cast<int32_t>(0xFFFF0000u),
                                   static_cast<int32_t>(0x80010000u), 0x7FFF1234};
        const int32_t slots[] = {0, 1, 3, 7, 12, -1};
        for (const int32_t packed : packeds)
            for (const int32_t slot : slots)
            {
                installArena();
                randomise(kTab190 - 0x300u, kTabSpan, 0x4349u);
                // index into the tables of the high half (2 bytes per entry) and of the slot, 32 bit arithmetic
                const uint32_t i = static_cast<uint32_t>(((packed >> 16) - 1) * 2);
                const uint32_t j = static_cast<uint32_t>(slot * 2);
                auto half = [](uint32_t a) { int16_t v; std::memcpy(&v, mem(a), 2); return static_cast<int32_t>(v); };
                const int32_t r1 = Common_ScaleMirrored15(half(kTab3d0 + i), half(kTab190 + j));
                const int32_t r2 = Common_ScaleMirrored15(half(kTab3d8 + i), half(kTab1f0 + j));
                const auto tables = snap(kTab190 - 0x300u, kTabSpan);
                GA2T_CHECK(Common_StoreScaledTablePair_C04349(packed, slot) == r2);
                GA2T_CHECK(R32(kOut1) == static_cast<uint32_t>(r1));
                GA2T_CHECK(R32(kOut1 + 4u) == static_cast<uint32_t>(r2));
                GA2T_CHECK(snap(kTab190 - 0x300u, kTabSpan) == tables);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW88ScaledTablePair);

    // ------------------------------------------------------------------------------------------------ C05562
    int runW88AddFdes()
    {
        CtxGuard88 guard;
        const int before = counters().failures;
        beginCtx();
        constexpr uint32_t kList = 0x00800000u, kArray = 0x00810000u, kTable = 0x00820000u, kBegin = 0x00830000u, kEnd = 0x00830010u;
        struct Rec
        {
            uint32_t length, cie, pc, range;
        };
        struct Case
        {
            std::vector<Rec> records;
            bool useTable;
            uint32_t count;
            uint32_t begin, end;
        };
        const Rec zero{0, 0, 0, 0};
        const Case cases[] = {
            {{{0x14, 1, 0x1000, 0x100}, {0x14, 1, 0x800, 0x40}, {0x14, 1, 0x2000, 0x10}, zero}, true, 2u, 0xFFFFFFF0u, 0u},
            {{{0x14, 1, 0x1000, 0x100}, {0x14, 1, 0x800, 0x40}, zero}, false, 0u, 0xFFFFFFF0u, 0u},
            {{{0x14, 0, 0x1000, 0x100}, {0x14, 1, 0, 0x40}, {0x18, 1, 0x3000, 0x20}, zero}, true, 0u, 0x5000u, 0x10u},   // CIE 0 and pc 0 are skipped
            {{{0x14, 1, 0x80000000u, 0x10}, {0x14, 1, 0x7FFFFFFFu, 0x10}, zero}, true, 5u, 0x80000001u, 0x7FFFFFFFu},      // unsigned compares
            {{{0x14, 1, 0xFFFFFFF0u, 0x20}, zero}, true, 1u, 0xFFFFFFFFu, 5u},                                             // pc + range wraps
            {{{0x14, 1, 0x4000, 0x20}, {0x14, 1, 0x4000, 0x20}, zero}, true, 0u, 0x4000u, 0x4020u},                       // equal values keep both
            {{zero}, true, 3u, 0x1234u, 0x5678u},                                                                          // an empty list
            {{{0x14, 1, 0x4000, 0x20}, zero}, false, 0u, 0x10u, 0x5000u},                                                   // nothing below / above
        };
        for (const Case &c : cases)
        {
            installArena();
            randomise(kTable, 0x100, 0xFDEu);
            // the list: each record is length + 4 bytes (cie at +4, pc at +8, range at +0xc, filler)
            uint32_t at = kList;
            for (const Rec &r : c.records)
            {
                W32(at, r.length);
                if (r.length == 0)
                    break;
                W32(at + 4, r.cie);
                W32(at + 8, r.pc);
                W32(at + 0xC, r.range);
                at += r.length + 4;
            }
            W32(kArray, c.useTable ? kTable : 0u);
            W32(kArray + 4, c.count);
            W32(kBegin, c.begin);
            W32(kEnd, c.end);
            // the reference: the plain walk of unwind-dw2-fde.c add_fdes
            uint32_t lo = c.begin, hi = c.end, count = c.count;
            std::vector<uint32_t> table(0x40, 0u);
            std::vector<uint32_t> appended;
            uint32_t p = kList;
            for (const Rec &r : c.records)
            {
                if (r.length == 0)
                    break;
                if (r.cie != 0 && r.pc != 0)
                {
                    if (c.useTable)
                    {
                        appended.push_back(p);
                        ++count;
                    }
                    lo = std::min(lo, r.pc);
                    hi = std::max(hi, static_cast<uint32_t>(r.pc + r.range));
                }
                p += r.length + 4;
            }
            auto tableBefore = snap(kTable, 0x100);
            for (size_t k = 0; k < appended.size(); ++k)
                std::memcpy(&tableBefore[(c.count + k) * 4], &appended[k], 4);
            Libgcc_add_fdes_C05562(gptr<void>(kList), gptr<void>(kArray), gptr<uint32_t>(kBegin), gptr<uint32_t>(kEnd));
            GA2T_CHECK(R32(kBegin) == lo);
            GA2T_CHECK(R32(kEnd) == hi);
            GA2T_CHECK(R32(kArray) == (c.useTable ? kTable : 0u));
            GA2T_CHECK(R32(kArray + 4) == (c.useTable ? count : c.count));
            GA2T_CHECK(snap(kTable, 0x100) == tableBefore);
        }
        // the pointer table overlaps the length word of the record just appended: the store changes the length, which is read
        // again before the walk moves on (the length is then 0x00800000 and the next record is 0x00800000 + 4 bytes further)
        installArena();
        W32(kList, 0x14);
        W32(kList + 4, 1);
        W32(kList + 8, 0x1000);
        W32(kList + 0xC, 0x10);
        W32(kList + 0x18, 0x14); // never reached
        W32(kList + 0x1C, 1);
        W32(kList + 0x20, 0x10);
        W32(kList + 0x24, 0x10);
        W32(kList + 0x00800004u, 0u); // the word the walk reads at kList + 0x800000 + 4... (zero: ends the list)
        W32(kArray, kList - 4u * 3u); // table[3] is the length word of the record
        W32(kArray + 4, 3u);
        W32(kBegin, 0xFFFFFFFFu);
        W32(kEnd, 0u);
        Libgcc_add_fdes_C05562(gptr<void>(kList), gptr<void>(kArray), gptr<uint32_t>(kBegin), gptr<uint32_t>(kEnd));
        GA2T_CHECK(R32(kList) == kList);       // the record's own address replaced its length
        GA2T_CHECK(R32(kArray + 4) == 4u);
        GA2T_CHECK(R32(kBegin) == 0x1000u);
        GA2T_CHECK(R32(kEnd) == 0x1010u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW88AddFdes);

    // ------------------------------------------------------------------------------------------------ C05310
    int runW88CopyRefImage()
    {
        CtxGuard88 guard;
        const int before = counters().failures;
        beginCtx();
        constexpr uint32_t kSrc = 0x00800000u, kDst = 0x00840000u;
        const uint32_t maskAddress = kAddr_Sce_copyRefImage_C05310 + 0xA8u;
        struct Case
        {
            uint32_t src, dst;
            uint16_t mask;
        };
        const Case cases[] = {
            {kSrc, kDst, 0x00FFu},
            {kSrc + 8u, kDst + 4u, 0x00FFu},   // LQ / SQ ignore the low four address bits
            {kSrc, kSrc + 0x40u, 0x00FFu},     // the destination overlaps the source of later turns
            {kSrc + 0x100u, kSrc, 0x00FFu},
            {kSrc, kDst, 0x007Fu},             // the mask is read from the guest memory
        };
        for (const Case &c : cases)
        {
            installArena();
            randomise(kSrc, 0x400, 0x5310u + c.mask);
            randomise(kDst, 0x200, 0x5311u);
            // the mask words of all eight lanes and some saturating halfwords (negative, above 255, exactly at the limits)
            for (uint32_t lane = 0; lane < 8; ++lane)
                std::memcpy(mem(maskAddress + lane * 2), &c.mask, 2);
            const int16_t specials[] = {0, -1, 255, 256, 127, 128, -32768, 32767, 0x7F, 0x80};
            for (uint32_t k = 0; k < 10; ++k)
                std::memcpy(mem(kSrc + k * 14u), &specials[k], 2);
            // the reference per turn: 64 halfwords of the aligned source clamped to [0, mask] and stored as bytes; all reads of a turn
            // come before its writes. The window covers the source and the destination (one byte image).
            constexpr uint32_t kWindow = 0x41000u;
            std::vector<uint8_t> ram(mem(kSrc), mem(kSrc) + kWindow);
            uint32_t from = (c.src & ~0xFu) - kSrc, to = (c.dst & ~0xFu) - kSrc;
            for (uint32_t turn = 0; turn < 6; ++turn)
            {
                uint8_t bytes[64];
                for (uint32_t k = 0; k < 64; ++k)
                {
                    int16_t v;
                    std::memcpy(&v, &ram[from + k * 2], 2);
                    int32_t clamped = std::min<int32_t>(v, static_cast<int16_t>(c.mask));
                    clamped = std::max<int32_t>(clamped, 0);
                    bytes[k] = static_cast<uint8_t>(clamped);
                }
                std::memcpy(&ram[to], bytes, 64);
                from += 0x80u;
                to += 0x40u;
            }
            const auto beforeLow = snap(0, 0x100);
            GA2T_CHECK(Sce_copyRefImage_C05310(gptr<void>(c.dst), gptr<const void>(c.src)) == 0);
            GA2T_CHECK(std::memcmp(mem(kSrc), ram.data(), kWindow) == 0);
            GA2T_CHECK(snap(0, 0x100) == beforeLow);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW88CopyRefImage);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C06821
    int runW88SlotWalk()
    {
        CtxGuard88 guard;
        const int before = counters().failures;
        constexpr uint32_t kGame = 0x00810000u, kRecord = 0x00820000u, kObjects = 0x00830000u;
        beginCtx();
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kGamePtr = 0x2cca6cu;
#else
        constexpr uint32_t kGamePtr = 0x2ce58cu;
#endif
        static_assert(kData_Game_Ptr_C06900_t81 == kGamePtr);
        struct Obj
        {
            bool present;
            uint32_t w364, w338;
            uint32_t kind; // +0x168 (anything but 3 leaves the game table alone)
        };
        struct Case
        {
            Obj slots[5];
            uint32_t phase;
        };
        const Obj on{true, 1u, 0u, 2u}, offA{true, 0u, 0u, 2u}, offB{true, 1u, 5u, 2u}, absent{false, 0u, 0u, 0u};
        const Case cases[] = {
            {{on, on, on, on, on}, 1u},
            {{absent, on, offA, offB, on}, 1u},
            {{offB, offA, absent, absent, absent}, 1u},
            {{on, absent, on, absent, on}, 0x80000001u},
            {{absent, absent, absent, absent, on}, 1u},
        };
        for (const Case &c : cases)
        {
            installArena();
            ::ga2::at<uint32_t>(kGamePtr) = kGame;
            W32(kGame + 0x544, 5u);
            W32(kGame + 0x174u + 5u * 4u, kRecord);
            std::memset(mem(kRecord), 0x88, 0x1000);
            for (uint32_t slot = 0; slot < 5; ++slot)
            {
                const uint32_t object = kObjects + slot * 0x800u;
                std::memset(mem(object), 0x77, 0x800);
                if (!c.slots[slot].present)
                {
                    W32(kGame + 0x174u + (slot + 1) * 4u, 0u);
                    continue;
                }
                W32(kGame + 0x174u + (slot + 1) * 4u, object);
                W32(object + 0x364, c.slots[slot].w364);
                W32(object + 0x338, c.slots[slot].w338);
                W32(object + 0x168, c.slots[slot].kind);
                const float own = 10.0f + static_cast<float>(slot);
                std::memcpy(mem(object + 0x184), &own, 4);
            }
            std::vector<std::vector<uint8_t>> expect;
            for (uint32_t slot = 0; slot < 5; ++slot)
                expect.push_back(snap(kObjects + slot * 0x800u, 0x800));
            const auto recordImage = snap(kRecord, 0x1000);
            const auto low = snap(0, 0x1000);
            const float x = 1.5f, z = -7.25f;
            for (uint32_t slot = 0; slot < 5; ++slot)
            {
                const Obj &o = c.slots[slot];
                if (!(o.present && o.w364 != 0 && o.w338 == 0))
                    continue;
                // C06900: phase word, the three floats (f12, the object's float +0x184, f13), four zeroed words; then the phase
                // 1 state word of C06889
                auto put = [&](uint32_t off, uint32_t v) { std::memcpy(&expect[slot][off], &v, 4); };
                put(0x2F8, c.phase);
                put(0x310, ::ga2::bitsOfFloat(x));
                put(0x314, ::ga2::bitsOfFloat(10.0f + static_cast<float>(slot)));
                put(0x318, ::ga2::bitsOfFloat(z));
                put(0x5EC, 0u);
                put(0x1FC, 0u);
                put(0x304, 0u);
                put(0x2FC, 0u);
                if (c.phase == 1u)
                    put(0x2F4, 1u);
            }
            Game_SetPhaseAndVectorOnSlots_C06821(0xAAAABBBBCCCCDDDDull, c.phase, x, z);
            for (uint32_t slot = 0; slot < 5; ++slot)
                GA2T_CHECK(snap(kObjects + slot * 0x800u, 0x800) == expect[slot]);
            GA2T_CHECK(snap(kRecord, 0x1000) == recordImage);
            GA2T_CHECK(snap(0, 0x1000) == low);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW88SlotWalk);
#endif
}
GA2_END_DISC_NS
