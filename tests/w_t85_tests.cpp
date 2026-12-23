// Art-free tests of the wave t85 natives (compiled once per disc): the dropped-counter chain walk C00117, the flagged child list
// walk C04538, the shrink of the other counts C02347, PowerOffCB C05204 and mceDecEcc C05368 (src/common/w_t85_small.cpp,
// src/game/w_t85_game.cpp, src/sdk/w_t85_sce.cpp). Expected values are worked out from the instruction listings (dossiers) with
// models written in a different shape from the natives; the callees run for real.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t81.h"
#include "ga2/data_addr_wave_t82.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "test_support.h"
#include "w_t36_support.h"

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
        struct CtxGuard85
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard85()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        R5900Context &beginCtx()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
            c.r[31] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00123450u));
            return c;
        }
        uint64_t reg(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
    }

    // ------------------------------------------------------------------------------------------------ C00117
    // The counter of C06108 is the first word of this function's own 0x20 byte frame (sp - 0x20 .. sp - 0x10): zeroed first, so
    // a stale word there (the guard pattern) must not leak into the count.
    int runW85CountChainDiscard()
    {
        CtxGuard85 guard;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00800000u, kObjects = 0x00810000u, kSp = 0x00F00000u;
        const int lengths[7] = {2, 3, 0, 1, 4, 0, 2};
        struct Case
        {
            int64_t first, last;
        };
        const Case cases[] = {{0, 6}, {-1, 6}, {2, 5}, {4, 4}, {5, 2}, {-1, 0}, {3, 4},
                              {0x100000001ll, 3}};  // greater than last as whole registers: nothing runs
        for (const Case &c : cases)
        {
            R5900Context &cpu = beginCtx();
            uint32_t next = kObjects;
            for (int e = 0; e < 7; ++e)
            {
                uint32_t first = 0, previous = 0;
                for (int k = 0; k < lengths[e]; ++k)
                {
                    const uint32_t object = next;
                    next += 0x100u;
                    if (previous != 0u)
                        W32(previous + 0x1c, object + 0x1c);
                    else
                        first = object;
                    previous = object;
                }
                W32(kSelf + 0x30u + static_cast<uint32_t>(e - 1) * 0xCu, first == 0u ? 0u : first + 0x1cu);
            }
            std::memset(mem(kSp - 0x40u), 0xa5, 0x40);
            int total = 0;
            for (int64_t i = c.first; i < c.last; ++i)
                total += lengths[i + 1];
            const auto selfImage = snap(kSelf, 0x100);
            const auto objectImage = snap(kObjects, 0x1000);
            Common_CountChainObjectsDiscard_C00117(gptr<void>(kSelf), c.first, c.last);
            GA2T_CHECK(R32(kSp - 0x20u) == static_cast<uint32_t>(total));
            GA2T_CHECK(snap(kSelf, 0x100) == selfImage);
            GA2T_CHECK(snap(kObjects, 0x1000) == objectImage);
            GA2T_CHECK(reg(cpu, 29) == kSp); // the frame is given back
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW85CountChainDiscard);

    // ------------------------------------------------------------------------------------------------ C04538
    // The walk has no effect of its own (C04541 only reads): the cases check that a flagged node's lists terminate with the
    // memory unchanged, and that an unflagged node is not walked at all (its list is a trap that would never end).
    int runW85WalkChildListFlagged()
    {
        CtxGuard85 guard;
        const int before = counters().failures;
        beginCtx();
        constexpr uint32_t kRoot = 0x00800000u, kChild = 0x00801000u;
        // flagged root with 3 children; the second child is flagged too (with no children)
        auto build = [&](uint16_t rootFlags) {
            installArena();
            W32(kRoot + 8, rootFlags);
            const uint32_t children[3] = {kChild, kChild + 0x100u, kChild + 0x200u};
            W32(kRoot + 0x10u, children[0]);
            W32(children[0], children[1]);
            W32(children[1], children[2]);
            W32(children[2], kRoot + 0x10u);
            for (const uint32_t c : children)
                W32(c + 8, 0u);
            W32(children[1] + 8, 2u);
            const uint32_t grand = kChild + 0x400u;          // flagged child with a child of its own, walked at depth 2, and one below
            W32(children[1] + 0x10u, grand);                 // that, walked at depth 3
            W32(grand, children[1] + 0x10u);
            W32(grand + 8, 2u);
            W32(grand + 0x10u, grand + 0x100u);
            W32(grand + 0x100u, grand + 0x10u);
            W32(grand + 0x108u, 0u);
            W32(children[0] + 0x10u, children[0] + 0x10u);
            W32(children[2] + 0x10u, 0x00700000u);           // unflagged child: its list is not looked at
        };
        for (const uint16_t flags : {static_cast<uint16_t>(2), static_cast<uint16_t>(0xffff), static_cast<uint16_t>(0x0102)})
        {
            build(flags);
            const auto image = snap(0x00800000u, 0x4000);
            Game_WalkChildListFlagged_C04538(gptr<void>(kRoot));
            GA2T_CHECK(snap(0x00800000u, 0x4000) == image);
        }
        for (const uint16_t flags : {static_cast<uint16_t>(0), static_cast<uint16_t>(1), static_cast<uint16_t>(0xfffd)})
        {
            build(flags);
            W32(kRoot + 0x10u, kChild + 0x300u);   // a child that points at itself and is not the sentinel: never ends if walked
            W32(kChild + 0x300u, kChild + 0x300u);
            W32(kChild + 0x308u, 2u);
            const auto image = snap(0x00800000u, 0x4000);
            Game_WalkChildListFlagged_C04538(gptr<void>(kRoot));
            GA2T_CHECK(snap(0x00800000u, 0x4000) == image);
        }
        // an empty list
        build(2u);
        W32(kRoot + 0x10u, kRoot + 0x10u);
        const auto image = snap(0x00800000u, 0x4000);
        Game_WalkChildListFlagged_C04538(gptr<void>(kRoot));
        GA2T_CHECK(snap(0x00800000u, 0x4000) == image);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW85WalkChildListFlagged);

    // ------------------------------------------------------------------------------------------------ C02347
    int runW85ShrinkOtherCounts()
    {
        CtxGuard85 guard;
        const int before = counters().failures;
        constexpr uint32_t kCtxObj = 0x00800000u, kArray = 0x00801000u, kNodes = 0x00810000u, kStride = 0x200u;
        const auto node = [&](unsigned i) { return kNodes + i * kStride; };
        // model: ((count * 2) as a 32 bit value) / 3 with the C truncation, 1 when that is 0; only positive counts change
        const auto model = [](int32_t count) -> int32_t {
            if (count <= 0)
                return count;
            const int64_t doubled = static_cast<int32_t>(static_cast<uint32_t>(count) * 2u);
            const int64_t third = doubled / 3;
            return static_cast<int32_t>(third == 0 ? 1 : third);
        };
        const int32_t counts[] = {5, 1, 2, 3, 0, -4, 0x40000000, 0x7fffffff, 1000, 4, static_cast<int32_t>(0x80000000u), 1};
        constexpr unsigned kMembers = sizeof(counts) / sizeof(counts[0]);
        struct Case
        {
            int32_t selfCount;
            uint32_t selfFlag;   // word +0x88
            bool selfInVector;
            bool emptyVector;
        };
        const Case cases[] = {
            {0, 1, true, false},          // listing path: every other member shrinks, self (count 0) is skipped by the compare
            {-7, 0x80000000u, false, false},  // self not in the vector
            {static_cast<int32_t>(0x80000000u), 5, true, false},
            {0, 1, true, true},           // empty vector: nothing
            {0, 1, false, true},
        };
        for (const Case &c : cases)
        {
            for (const uint64_t upper : {uint64_t{0}, uint64_t{0x100000000ull}})
            {
                R5900Context &cpu = beginCtx();
                (void)cpu;
                std::memset(mem(0x00800000u), 0x5a, 0x20000);
                const unsigned self = 20u;
                W32(node(self) + 0x8c, static_cast<uint32_t>(c.selfCount));
                W32(node(self) + 0x88, c.selfFlag);
                std::vector<uint32_t> members;
                for (unsigned i = 0; i < kMembers; ++i)
                {
                    W32(node(i) + 0x8c, static_cast<uint32_t>(counts[i]));
                    members.push_back(node(i));
                    if (c.selfInVector && i == 6)
                        members.push_back(node(self));
                }
                members.push_back(node(3));   // a duplicate member shrinks twice
                for (unsigned i = 0; i < members.size(); ++i)
                    W32(kArray + i * 4u, members[i]);
                W32(kCtxObj + 8, kArray);
                W32(kCtxObj + 0xc, kArray + (c.emptyVector ? 0u : static_cast<uint32_t>(members.size()) * 4u));
                auto expected = snap(0x00800000u, 0x20000);
                const auto put = [&](uint32_t address, int32_t v) { std::memcpy(&expected[address - 0x00800000u], &v, 4); };
                if (!c.emptyVector)
                {
                    std::vector<int32_t> now(kMembers);
                    for (unsigned i = 0; i < kMembers; ++i)
                        now[i] = counts[i];
                    for (const uint32_t m : members)
                    {
                        if (m == node(self))
                            continue;
                        const unsigned i = (m - kNodes) / kStride;
                        now[i] = model(now[i]);
                    }
                    for (unsigned i = 0; i < kMembers; ++i)
                        put(node(i) + 0x8c, now[i]);
                }
                Game_ShrinkOtherCounts_C02347(0x1234567800000000ull | kCtxObj, upper | node(self));
                GA2T_CHECK(snap(0x00800000u, 0x20000) == expected);
            }
        }
        // a positive count of the node leaves everything alone (even with the flag word clear: the tree is not cleared)
        for (const uint32_t flag : {0u, 1u})
        {
            beginCtx();
            std::memset(mem(0x00800000u), 0x5a, 0x20000);
            W32(node(0) + 0x8c, 1u);
            W32(node(0) + 0x88, flag);
            W32(node(1) + 0x8c, 9u);
            W32(node(0) + 0x28, node(1));
            W32(kCtxObj + 8, kArray);
            W32(kCtxObj + 0xc, kArray + 4u);
            W32(kArray, node(1));
            const auto image = snap(0x00800000u, 0x20000);
            Game_ShrinkOtherCounts_C02347(kCtxObj, node(0));
            GA2T_CHECK(snap(0x00800000u, 0x20000) == image);
        }
        // a count that is not positive with the flag word zero clears the tree below the node (word +0x8c of every node, children
        // at +0x28, siblings at +0x2c) and does not look at the vector
        for (const int32_t count : {0, -1, static_cast<int32_t>(0x80000000u)})
        {
            beginCtx();
            std::memset(mem(0x00800000u), 0x5a, 0x20000);
            W32(node(0) + 0x8c, static_cast<uint32_t>(count));
            W32(node(0) + 0x88, 0u);
            W32(node(0) + 0x28, node(1));
            W32(node(1) + 0x2c, node(2));
            W32(node(2) + 0x2c, 0u);
            W32(node(1) + 0x28, node(3));
            W32(node(3) + 0x28, 0u);
            W32(node(3) + 0x2c, 0u);
            W32(node(2) + 0x28, 0u);
            W32(node(1) + 0x2c, node(2));
            W32(node(4) + 0x8c, 77u);       // not in the tree
            W32(kCtxObj + 8, kArray);
            W32(kCtxObj + 0xc, kArray + 4u);
            W32(kArray, node(4));
            auto expected = snap(0x00800000u, 0x20000);
            for (const unsigned i : {0u, 1u, 2u, 3u})
            {
                const uint32_t zero = 0;
                std::memcpy(&expected[node(i) + 0x8c - 0x00800000u], &zero, 4);
            }
            Game_ShrinkOtherCounts_C02347(0xfeedface00000000ull | kCtxObj, node(0));
            GA2T_CHECK(snap(0x00800000u, 0x20000) == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW85ShrinkOtherCounts);

    // ------------------------------------------------------------------------------------------------ C05204
    int runW85PowerOffCB()
    {
        CtxGuard85 guard;
        const int before = counters().failures;
        constexpr uint32_t kEie = 0x10000u, kSys = 0x00900000u, kUser = 0x00901000u, kGp = 0x007a1234u;
        for (const bool interrupts : {true, false})
        {
            installArena();
            R5900Context &cpu = installContext();
            cpu.r[28] = _mm_cvtsi64_si128(static_cast<int64_t>(kGp));
            cpu.cop0_status = interrupts ? (cpu.cop0_status | kEie) : (cpu.cop0_status & ~kEie);
            ::ga2::at<uint32_t>(kData_SifCmdTableSys_t81) = kSys;
            ::ga2::at<uint32_t>(kData_SifCmdTableUser_t81) = kUser;
            std::memset(mem(kSys - 0x100u), 0x5a, 0x400);
            std::memset(mem(kUser - 0x100u), 0x5a, 0x200);
            W32(kData_Word_2cfda4_t85, 0x13572468u);
            W32(kData_Word_2cfdc8_t85, 0x2468ace0u);
            auto image = snap(kSys - 0x100u, 0x400);
            const auto userImage = snap(kUser - 0x100u, 0x200);
            const auto words = snap(kData_Word_2cfda4_t85 & ~0xffu, 0x100);
            const int32_t result = PowerOffCB();
            GA2T_CHECK(result == 1);
            // command 0x80000012 is entry 0x12 of the system table: handler, data 0, the caller's gp
            const uint32_t entry = kSys + 0x12u * 12u;
            const auto put = [&](uint32_t address, uint32_t v) { std::memcpy(&image[address - (kSys - 0x100u)], &v, 4); };
            put(entry, kAddr_PowerOffCB - 0x58u);
            put(entry + 4, 0u);
            put(entry + 8, kGp);
            GA2T_CHECK(snap(kSys - 0x100u, 0x400) == image);
            GA2T_CHECK(snap(kUser - 0x100u, 0x200) == userImage);
            GA2T_CHECK(R32(kData_Word_2cfda4_t85) == 0u);
            GA2T_CHECK(R32(kData_Word_2cfdc8_t85) == 1u);
            // nothing else of the data page around the two words moved
            auto wantWords = words;
            const uint32_t zero = 0u, one = 1u;
            std::memcpy(&wantWords[kData_Word_2cfda4_t85 & 0xffu], &zero, 4);
            std::memcpy(&wantWords[kData_Word_2cfdc8_t85 & 0xffu], &one, 4);
            GA2T_CHECK(snap(kData_Word_2cfda4_t85 & ~0xffu, 0x100) == wantWords);
            // interrupts: disabled by DIntr and enabled again by EIntr only when they were on
            GA2T_CHECK(((cpu.cop0_status & kEie) != 0u) == interrupts);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW85PowerOffCB);

    // ------------------------------------------------------------------------------------------------ C05368
    namespace
    {
        // The listing's decision on the three differences d0, d1, d2 (stored xor recomputed) and the byte index it may flip.
        struct EccOutcome
        {
            int32_t result;
            int flipIndex;     // data byte to xor, -1 when none
            uint32_t flipMask;
        };
        EccOutcome eccModel(uint32_t d0, uint32_t d1, uint32_t d2)
        {
            const uint32_t t1 = d0, a1 = d1, v1 = d2;
            const uint32_t t2 = t1 >> 4, t0 = (t1 & 0xf) ^ t2;
            uint32_t a3 = v1 ^ a1;
            if (v1 == 0 && a1 == 0 && t1 == 0)
                return {0, -1, 0};
            if (a3 == 0x7f && t0 == 7)
                return {-1, static_cast<int>(v1), 1u << t2};
            uint32_t a0 = 0;
            for (int v = 7; v >= 0; --v)
            {
                a0 += a3 & 1u;
                a3 >>= 1;
            }
            // second loop (25a6b0..25a6c4), entered at its increment with v1 = 0, a2 = t0 & 1, a1 = t0 >> 1: four passes add
            // bit 0, 1, 2 and 3 of t0
            uint32_t a1b = t0 >> 1, a2 = t0 & 1u, v1b = 0;
            for (;;)
            {
                v1b += 1;
                a0 += a2;
                if (!(v1b < 4))
                    break;
                a2 = a1b & 1u;
                a1b >>= 1;
            }
            return {(a0 ^ 1u) != 0u ? -3 : -2, -1, 0};
        }
    }

    namespace
    {
        // The ECC table of C05367 (256 bytes at its data address): bit 7 is the parity of the byte (it selects the byte index into
        // the line parities), bits 0..2 the parities of the bit positions whose index has bit x clear, bits 4..6 of those whose index
        // has bit x set (the standard 3 byte SmartMedia Hamming code), so that one flipped bit shows as d1 ^ d2 = 0x7f and
        // (d0 & 0xf) ^ (d0 >> 4) = 7 with d0 >> 4 the bit index and d2 the byte index.
        void seedEccTable()
        {
            const auto parity = [](uint32_t v) { return static_cast<uint32_t>(__builtin_parity(v)); };
            for (uint32_t b = 0; b < 256u; ++b)
            {
                uint32_t entry = parity(b) << 7;
                for (uint32_t x = 0; x < 3u; ++x)
                {
                    uint32_t ones = 0, zeros = 0;
                    for (uint32_t k = 0; k < 8u; ++k)
                        ((k >> x) & 1u ? ones : zeros) |= 1u << k;
                    entry |= parity(b & ones) << (4u + x);
                    entry |= parity(b & zeros) << x;
                }
                *mem(kData_Table_C05367_t82 + b) = static_cast<uint8_t>(entry);
            }
        }
    }

    int runW85DecEcc()
    {
        CtxGuard85 guard;
        const int before = counters().failures;
        constexpr uint32_t kData = 0x00800000u, kEcc = 0x00800400u, kSp = 0x00F00000u;
        beginCtx();
        seedEccTable();
        Rng rng(85u);
        // 1. the three outcome classes of a real ECC: intact, one bad data bit (fixed), one bad stored ECC bit (-2)
        for (unsigned round = 0; round < 6; ++round)
        {
            beginCtx();
            seedEccTable();
            std::vector<uint8_t> original(128);
            for (auto &b : original)
                b = static_cast<uint8_t>(rng.next());
            std::memcpy(mem(kData), original.data(), 128);
            Sce_mceEncEcc_C05367(gptr<const uint8_t>(kData), gptr<uint8_t>(kEcc));
            const uint8_t ecc[3] = {*mem(kEcc), *mem(kEcc + 1), *mem(kEcc + 2)};
            // intact
            GA2T_CHECK(Sce_mceDecEcc_C05368(gptr<uint8_t>(kData), gptr<const uint8_t>(kEcc)) == 0);
            GA2T_CHECK(snap(kData, 128) == original);
            // every single bit of the data flipped: found and flipped back
            for (unsigned bit = 0; bit < 1024u; bit += 7u)
            {
                std::memcpy(mem(kData), original.data(), 128);
                mem(kData)[bit / 8u] ^= static_cast<uint8_t>(1u << (bit % 8u));
                std::memcpy(mem(kEcc), ecc, 3);
                const int32_t result = Sce_mceDecEcc_C05368(gptr<uint8_t>(kData), gptr<const uint8_t>(kEcc));
                GA2T_CHECK(result == -1);
                GA2T_CHECK(snap(kData, 128) == original);
                GA2T_CHECK(std::memcmp(mem(kEcc), ecc, 3) == 0); // the stored ECC is never written
            }
            // every single bit of the stored ECC flipped: -2, data untouched
            for (unsigned bit = 0; bit < 24u; ++bit)
            {
                std::memcpy(mem(kData), original.data(), 128);
                std::memcpy(mem(kEcc), ecc, 3);
                mem(kEcc)[bit / 8u] ^= static_cast<uint8_t>(1u << (bit % 8u));
                const int32_t result = Sce_mceDecEcc_C05368(gptr<uint8_t>(kData), gptr<const uint8_t>(kEcc));
                const EccOutcome want = eccModel(ecc[0] ^ mem(kEcc)[0], ecc[1] ^ mem(kEcc)[1], ecc[2] ^ mem(kEcc)[2]);
                GA2T_CHECK(result == want.result);
                GA2T_CHECK(result == -2);   // one bit of the stored ECC is wrong: exactly one difference bit
                GA2T_CHECK(snap(kData, 128) == original);
            }
        }
        // 2. arbitrary stored bytes against the listing's decision tree (data bytes of the corrected position land in the
        // 128 byte block or beyond it: the model gives the index, which reaches up to 255 here)
        beginCtx();
        seedEccTable();
        for (unsigned round = 0; round < 3000u; ++round)
        {
            std::vector<uint8_t> data(0x200);
            for (auto &b : data)
                b = static_cast<uint8_t>(rng.next());
            std::memcpy(mem(kData), data.data(), data.size());
            Sce_mceEncEcc_C05367(gptr<const uint8_t>(kData), gptr<uint8_t>(kEcc));
            uint8_t good[3] = {*mem(kEcc), *mem(kEcc + 1), *mem(kEcc + 2)};
            uint8_t stored[3];
            const unsigned kind = round % 5u;
            for (unsigned i = 0; i < 3u; ++i)
                stored[i] = static_cast<uint8_t>(kind == 0 ? rng.next() : good[i]);
            if (kind == 1)  // the corrected-bit signature: m = 0x7f, n = 7 for assorted d2 and high nibbles
            {
                const uint32_t d2 = rng.below(256), high = rng.below(16);
                const uint32_t d1 = d2 ^ 0x7fu, d0 = (high << 4) | (high ^ 7u);
                stored[0] = static_cast<uint8_t>(good[0] ^ d0);
                stored[1] = static_cast<uint8_t>(good[1] ^ d1);
                stored[2] = static_cast<uint8_t>(good[2] ^ d2);
            }
            else if (kind == 2)  // one or two bits off
            {
                stored[rng.below(3)] ^= static_cast<uint8_t>(1u << rng.below(8));
                if (rng.below(2) != 0u)
                    stored[rng.below(3)] ^= static_cast<uint8_t>(1u << rng.below(8));
            }
            else if (kind == 3)  // only the first byte differs
                stored[0] ^= static_cast<uint8_t>(1u + rng.below(255));
            std::memcpy(mem(kEcc), stored, 3);
            const EccOutcome want = eccModel(stored[0] ^ good[0], stored[1] ^ good[1], stored[2] ^ good[2]);
            std::vector<uint8_t> expected = data;
            if (want.flipIndex >= 0)
                expected[static_cast<size_t>(want.flipIndex)] ^= static_cast<uint8_t>(want.flipMask);
            const int32_t result = Sce_mceDecEcc_C05368(gptr<uint8_t>(kData), gptr<const uint8_t>(kEcc));
            GA2T_CHECK(result == want.result);
            GA2T_CHECK(snap(kData, 0x200) == expected);
            GA2T_CHECK(std::memcmp(mem(kEcc), stored, 3) == 0);
            GA2T_CHECK(reg(*::ga2::g_env.ctx, 29) == kSp);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW85DecEcc);
}
GA2_END_DISC_NS
