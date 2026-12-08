// Art-free tests of wave t22 (compiled once per disc): word accessors, the offset relocation, the slot exchange, the RTTI
// constructors and the stdio file init, the uninitialized_copy loops, the red-black tree lookups, the two-segment copy and the
// FixString30 fill, on synthetic guest memory. Expected values are written out from the instruction listings or computed by
// small models in this file (not by calling the function twice); the per-disc data addresses are the ones the listings of
// each disc compute (lui/addiu pairs), independent of the generated headers, which they also check.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t22.h"
#include "test_support.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00c00000u;
        constexpr uint32_t kBuf = 0x00c10000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint32_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint32_t v) { uint16_t h = static_cast<uint16_t>(v); std::memcpy(mem(a), &h, 2); }

        // Data addresses as the listings of each disc compute them (lui/addiu pairs), independent of the generated headers.
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t ePair = 0x2ce250u, eFlags = 0x7fea00u, eSlot = 0x2cf990u, eVtbl30 = 0x2d5be0u;
        constexpr uint32_t eVtblCls = 0x2d6680u, eVtblUser = 0x2d66e0u;
        constexpr uint32_t eFn[4] = {0x268868u, 0x2688d0u, 0x268950u, 0x2689b8u};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t ePair = 0x2ea850u, eFlags = 0x51c540u, eSlot = 0x2ebf90u, eVtbl30 = 0x2f23f8u;
        constexpr uint32_t eVtblCls = 0x2f2e98u, eVtblUser = 0x2f2ef8u;
        constexpr uint32_t eFn[4] = {0x284470u, 0x2844d8u, 0x284558u, 0x2845c0u};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t ePair = 0x2cfd50u, eFlags = 0x800680u, eSlot = 0x2d1490u, eVtbl30 = 0x2d7728u;
        constexpr uint32_t eVtblCls = 0x2d81c8u, eVtblUser = 0x2d8228u;
        constexpr uint32_t eFn[4] = {0x26a318u, 0x26a380u, 0x26a400u, 0x26a468u};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t ePair = 0x2f8950u, eFlags = 0x52adc0u, eSlot = 0x2fa090u, eVtbl30 = 0x300638u;
        constexpr uint32_t eVtblCls = 0x3010d8u, eVtblUser = 0x301138u;
        constexpr uint32_t eFn[4] = {0x2911f0u, 0x291258u, 0x2912d8u, 0x291340u};
#else // EIGOU_2
        constexpr uint32_t ePair = 0x2eb910u, eFlags = 0x51d9c0u, eSlot = 0x2ed050u, eVtbl30 = 0x2f34b8u;
        constexpr uint32_t eVtblCls = 0x2f3f58u, eVtblUser = 0x2f3fb8u;
        constexpr uint32_t eFn[4] = {0x2854e0u, 0x285548u, 0x2855c8u, 0x285630u};
#endif

        void fillRandom(uint32_t a, uint32_t n, Rng &rng)
        {
            for (uint32_t i = 0; i < n; ++i)
                *mem(a + i) = static_cast<uint8_t>(rng.next());
        }

        // ------------------------------------------------------------------------------------------------ copies

        struct Spec
        {
            gptr<void> (*fn)(uint64_t, uint64_t, uint64_t);
            uint32_t stride;
            uint32_t blocks; // 32-byte blocks (four 8-byte loads, then four stores)
            uint32_t tail;   // bytes after the blocks (all loaded before the stores)
        };

        // The model: memory is two windows (the low page and the buffer); an element is copied block by block, each block
        // read completely before it is written.
        struct Model
        {
            std::vector<uint8_t> lo = std::vector<uint8_t>(0x4000);
            std::vector<uint8_t> hi = std::vector<uint8_t>(0x8000);
            uint8_t &at(uint32_t a)
            {
                if (a < 0x4000u)
                    return lo[a];
                return hi[a - kBuf];
            }
            void snapshot()
            {
                std::memcpy(lo.data(), mem(0), lo.size());
                std::memcpy(hi.data(), mem(kBuf), hi.size());
            }
            void piece(uint32_t s, uint32_t d, uint32_t n)
            {
                std::vector<uint8_t> t(n);
                for (uint32_t i = 0; i < n; ++i)
                    t[i] = at(s + i);
                for (uint32_t i = 0; i < n; ++i)
                    at(d + i) = t[i];
            }
            bool same() const
            {
                return std::memcmp(lo.data(), mem(0), lo.size()) == 0 && std::memcmp(hi.data(), mem(kBuf), hi.size()) == 0;
            }
        };

        void copyCase(const Spec &sp, uint32_t src, uint32_t n, uint64_t dest)
        {
            Model m;
            m.snapshot();
            const uint32_t dlow = static_cast<uint32_t>(dest);
            // the destination cursor is a 64-bit register: a record is skipped only while it is 0 (the first one when
            // dest is 0); after a step the cursor is the sign-extended 32-bit sum
            uint64_t cursor = dest;
            for (uint32_t e = 0; e < n; ++e)
            {
                const uint32_t s = src + e * sp.stride, d = static_cast<uint32_t>(cursor);
                if (cursor != 0)
                {
                    for (uint32_t b = 0; b < sp.blocks; ++b)
                        m.piece(s + b * 32, d + b * 32, 32);
                    if (sp.tail)
                        m.piece(s + sp.blocks * 32, d + sp.blocks * 32, sp.tail);
                }
                cursor = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(cursor) + sp.stride)));
            }
            const gptr<void> r = sp.fn(src, src + n * sp.stride, dest);
            GA2T_CHECK(m.same());
            GA2T_CHECK(r.addr == static_cast<uint32_t>(dlow + n * sp.stride));
        }

        void testCopy(const Spec &sp, uint64_t seed)
        {
            Rng rng(seed);
            installArena();
            fillRandom(0, 0x4000, rng);
            fillRandom(kBuf, 0x8000, rng);
            copyCase(sp, kBuf + 0x100, 3, kBuf + 0x2000);        // plain, aligned
            copyCase(sp, kBuf + 0x103, 2, kBuf + 0x3001);        // unaligned
            copyCase(sp, kBuf + 0x100, 1, kBuf + 0x100 + 4);     // overlapping inside an element
            copyCase(sp, kBuf + 0x200, 2, kBuf + 0x200 + 8);     // overlapping, two elements
            copyCase(sp, kBuf + 0x100, 3, 0);                    // destination 0: the first record is skipped, the cursor advances
            copyCase(sp, kBuf + 0x100, 1, 0);                    // destination 0, one record: nothing written
            copyCase(sp, kBuf + 0x100, 0, kBuf + 0x2000);        // empty range
            copyCase(sp, kBuf + 0x100, 2, 0x100000000ull);       // 64-bit destination with a zero low half: not skipped
            copyCase(sp, kBuf + 0x100, 0, 0x100000000ull);       // empty range returns the low half of the cursor
        }

        // ------------------------------------------------------------------------------------------------ trees

        struct Tree
        {
            uint32_t header, tree;
            std::vector<std::pair<std::string, uint32_t>> nodes; // sorted key, node address
        };

        // Builds a balanced tree over the sorted keys: node = left +8, right +0xc, key +0x10 (string or int word).
        uint32_t build(const std::vector<std::string> &keys, int lo, int hi, uint32_t &next, bool ints, Tree &t)
        {
            if (lo > hi)
                return 0;
            const int mid = (lo + hi) / 2;
            const uint32_t node = next;
            next += 0x40;
            const uint32_t l = build(keys, lo, mid - 1, next, ints, t);
            const uint32_t r = build(keys, mid + 1, hi, next, ints, t);
            W32(node + 8, l);
            W32(node + 0xc, r);
            if (ints)
                W32(node + 0x10, static_cast<uint32_t>(std::stoi(keys[mid])));
            else
                std::memcpy(mem(node + 0x10), keys[mid].c_str(), keys[mid].size() + 1);
            t.nodes.push_back({keys[mid], node});
            return node;
        }

        Tree makeTree(const std::vector<std::string> &keys, bool ints)
        {
            Tree t;
            t.tree = kObj + 0x100;
            t.header = kObj + 0x200;
            uint32_t next = kObj + 0x1000;
            const uint32_t root = build(keys, 0, static_cast<int>(keys.size()) - 1, next, ints, t);
            W32(t.tree + 4, t.header);
            W32(t.header + 4, root);
            return t;
        }

        // The node the lower bound is: the first key (in order) not less than the wanted one, else the header.
        uint32_t expectLower(const Tree &t, const std::string &want, bool ints)
        {
            std::vector<std::pair<std::string, uint32_t>> sorted = t.nodes;
            std::sort(sorted.begin(), sorted.end(), [&](const std::pair<std::string, uint32_t> &x,
                                                        const std::pair<std::string, uint32_t> &y) {
                return ints ? std::stoi(x.first) < std::stoi(y.first) : x.first < y.first;
            });
            for (const auto &n : sorted)
            {
                const bool less = ints ? std::stoi(n.first) < std::stoi(want) : n.first < want;
                if (!less)
                    return n.second;
            }
            return t.header;
        }
    }

    int runW22Small()
    {
        installArena();
        const int before = counters().failures;

        // C04319
        W32(kObj + 8, 0x80000001u);
        W32(kObj + 4, 0x11111111u);
        W32(kObj + 12, 0x22222222u);
        GA2T_CHECK(Common_GetWord8(gptr<void>(kObj)) == 0x80000001u);

        // C04348: the table word at index idx (the index shifted left 2 in 32 bits), nothing else changes
        W32(ePair, 0x1u);
        W32(ePair + 4, 0x2u);
        W32(ePair + 0x14, 0x3u);
        Common_SetPairTab250Word(0, 0xdeadbeefu);
        Common_SetPairTab250Word(5, 0x12345678u);
        Common_SetPairTab250Word(0x40000001u, 0x77u); // 0x40000001 << 2 = 4 in 32 bits
        GA2T_CHECK(R32(ePair) == 0xdeadbeefu && R32(ePair + 4) == 0x77u && R32(ePair + 0x14) == 0x12345678u);
        GA2T_CHECK(R32(ePair - 4) == 0u && R32(ePair + 8) == 0u);

        // C04450
        W32(kObj + 0x9c, 0xffffffffu);
        W32(kObj + 0x98, 0x5u);
        W32(kObj + 0xa0, 0x6u);
        Common_ClearWord9C(gptr<void>(kObj));
        GA2T_CHECK(R32(kObj + 0x9c) == 0u && R32(kObj + 0x98) == 5u && R32(kObj + 0xa0) == 6u);

        // C04456
        const uint32_t base = kObj + 0x400;
        W32(base + 0x24, 0x10u);
        W32(base + 0x2c, 0x20u);
        W32(base + 0x34, 0xfffffff0u);
        W32(base + 0x3c, 0u);
        W32(base + 0x28, 0x99u);
        W32(base + 0x30, 0x98u);
        W32(base + 0x38, 0x97u);
        gptr<void> r = Common_RelocateOffsets(gptr<void>(base));
        GA2T_CHECK(r.addr == base);
        GA2T_CHECK(R32(base + 0x24) == base + 0x10u && R32(base + 0x2c) == base + 0x20u);
        GA2T_CHECK(R32(base + 0x34) == base - 0x10u && R32(base + 0x3c) == base);
        GA2T_CHECK(R32(base + 0x28) == 0x99u && R32(base + 0x30) == 0x98u && R32(base + 0x38) == 0x97u);

        // C06208
        GA2T_CHECK(CSpaceSoundSourceControlKeepBase_vfn_6(gptr<void>(kObj)) == 1u);
        GA2T_CHECK(CSpaceSoundSourceControlKeepBase_vfn_6(gptr<void>(0)) == 1u);

        return counters().failures - before;
    }
    GA2T_REGISTER(runW22Small);
    int runW22Small2()
    {
        installArena();
        const int before = counters().failures;
        Rng rng(22);

        // C05106: the bytes of src1 followed by src2 land in the logical buffer dst1[size1] + dst2[size2]
        const uint32_t d1 = kBuf + 0x1000, d2 = kBuf + 0x2000, s1 = kBuf + 0x3000, s2 = kBuf + 0x4000;
        struct Case { int32_t size1, size2, len1, len2; };
        const Case cases[] = {{16, 16, 4, 4},  {16, 16, 4, 12}, {16, 16, 4, 13}, {16, 16, 16, 5}, {16, 16, 20, 12},
                              {16, 16, 20, 13}, {16, 16, 0, 0},  {16, 16, 0, 32}, {16, 16, 16, 0}, {16, 16, 32, 0},
                              {16, 16, 33, 0},  {8, 0, 8, 1},    {8, 0, 3, 5},    {8, 0, 3, 6},   {0, 16, 0, 16}};
        for (const Case &c : cases)
        {
            fillRandom(kBuf, 0x6000, rng);
            std::vector<uint8_t> d1b(mem(d1), mem(d1) + 0x100), d2b(mem(d2), mem(d2) + 0x100);
            std::vector<uint8_t> stream;
            for (int i = 0; i < c.len1; ++i) stream.push_back(*mem(s1 + i));
            for (int i = 0; i < c.len2; ++i) stream.push_back(*mem(s2 + i));
            const int32_t want = (c.len1 + c.len2 > c.size1 + c.size2) ? 0 : c.len1 + c.len2;
            if (want != 0)
                for (int i = 0; i < want; ++i)
                {
                    if (i < c.size1) d1b[i] = stream[i];
                    else d2b[i - c.size1] = stream[i];
                }
            const int32_t got = Common_CopyTwoPartsToSplitBuffer_C05106(gptr<void>(d1), c.size1, gptr<void>(d2), c.size2,
                                                                       gptr<const void>(s1), c.len1, gptr<const void>(s2), c.len2);
            GA2T_CHECK(got == want);
            GA2T_CHECK(std::memcmp(d1b.data(), mem(d1), 0x100) == 0 && std::memcmp(d2b.data(), mem(d2), 0x100) == 0);
        }
        // len2 negative as a 64-bit register (bits above 32 set): slt takes the whole register, so len2 < rest and the
        // second piece goes entirely to dst1 (8 bytes, 2 past the 6 free bytes), nothing to dst2
        {
            fillRandom(kBuf, 0x6000, rng);
            std::vector<uint8_t> d1b(mem(d1), mem(d1) + 0x100), d2b(mem(d2), mem(d2) + 0x100);
            for (int i = 0; i < 2; ++i) d1b[i] = *mem(s1 + i);
            for (int i = 0; i < 8; ++i) d1b[2 + i] = *mem(s2 + i);
            const int32_t got = Common_CopyTwoPartsToSplitBuffer_C05106(
                gptr<void>(d1), 8, gptr<void>(d2), 8, gptr<const void>(s1), 2, gptr<const void>(s2),
                static_cast<int64_t>(0xffffffff00000008ull));
            GA2T_CHECK(got == 10);
            GA2T_CHECK(std::memcmp(d1b.data(), mem(d1), 0x100) == 0 && std::memcmp(d2b.data(), mem(d2), 0x100) == 0);
        }

        // C06537: three records of 0x28 bytes from one source record (length halfword at +0x20, string at +0)
        {
            fillRandom(kBuf, 0x6000, rng);
            const uint32_t src = kBuf + 0x100, dst = kBuf + 0x1000;
            W16(src + 0x20, 9);
            std::vector<uint8_t> before(mem(dst), mem(dst) + 0x200);
            const gptr<void> e = Common_FixString30_FillN28(dst, 3, gptr<const void>(src));
            GA2T_CHECK(e.addr == dst + 3 * 0x28);
            for (uint32_t i = 0; i < 3; ++i)
            {
                const uint32_t d = dst + i * 0x28;
                GA2T_CHECK(std::memcmp(mem(d), mem(src), 10) == 0);
                GA2T_CHECK(std::memcmp(mem(d + 10), before.data() + i * 0x28 + 10, 0x20 - 10) == 0);
                GA2T_CHECK(R16(d + 0x20) == 9 && R32(d + 0x24) == eVtbl30);
                GA2T_CHECK(R16(d + 0x22) == (before[i * 0x28 + 0x22] | (before[i * 0x28 + 0x23] << 8)));
            }
            GA2T_CHECK(std::memcmp(mem(dst + 0x78), before.data() + 0x78, 0x88) == 0);
            // count 0 changes nothing and returns dest; destination 0 skips only the first record
            GA2T_CHECK(Common_FixString30_FillN28(dst, 0, gptr<const void>(src)).addr == dst);
            fillRandom(0, 0x100, rng);
            std::vector<uint8_t> low(mem(0), mem(0) + 0x100);
            GA2T_CHECK(Common_FixString30_FillN28(0, 1, gptr<const void>(src)).addr == 0x28u);
            GA2T_CHECK(std::memcmp(low.data(), mem(0), 0x100) == 0);
            // two records: the first (destination 0) is skipped, the second goes to 0x28
            GA2T_CHECK(Common_FixString30_FillN28(0, 2, gptr<const void>(src)).addr == 0x50u);
            GA2T_CHECK(std::memcmp(low.data(), mem(0), 0x28) == 0 && R32(0x28 + 0x24) == eVtbl30 && R16(0x28 + 0x20) == 9 &&
                       std::memcmp(mem(0x28), mem(src), 10) == 0);
            // a 64-bit destination with a zero low half writes at address 0
            GA2T_CHECK(Common_FixString30_FillN28(0x100000000ull, 1, gptr<const void>(src)).addr == 0x28u);
            GA2T_CHECK(R32(0x24) == eVtbl30 && R16(0x20) == 9 && std::memcmp(mem(0), mem(src), 10) == 0);
            // a length of 0: one byte copied
            W16(src + 0x20, 0);
            fillRandom(dst, 0x28, rng);
            std::vector<uint8_t> o(mem(dst), mem(dst) + 0x28);
            Common_FixString30_FillN28(dst, 1, gptr<const void>(src));
            GA2T_CHECK(*mem(dst) == *mem(src) && std::memcmp(mem(dst + 1), o.data() + 1, 0x1f) == 0 && R32(dst + 0x24) == eVtbl30);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW22Small2);

    int runW22Axl()
    {
        installArena();
        const int before = counters().failures;
        Rng rng(23);
        for (int iter = 0; iter < 50; ++iter)
        {
            uint32_t flags[8], table[8];
            for (uint32_t i = 0; i < 8; ++i)
            {
                flags[i] = rng.below(3) == 0 ? 0u : rng.next() | 1u;
                table[i] = rng.next();
                W32(eFlags + i * 4, flags[i]);
                W32(eSlot + i * 4, table[i]);
            }
            W32(eSlot - 4, 0xa5a5a5a5u);
            W32(eSlot + 32, 0x5a5a5a5au);
            for (uint64_t a = 0; a < 4; ++a)
                for (uint64_t b = 0; b < 6; ++b)
                {
                    uint32_t want = 0;
                    uint32_t expect[8];
                    std::memcpy(expect, table, sizeof(table));
                    const uint32_t value = rng.next();
                    if (a < 2 && b < 4 && flags[a * 4 + b] != 0)
                    {
                        want = table[a * 4 + b];
                        expect[a * 4 + b] = value;
                    }
                    GA2T_CHECK(Axl_ExchangeSlotValue(a, b, value) == want);
                    for (uint32_t i = 0; i < 8; ++i)
                    {
                        GA2T_CHECK(R32(eSlot + i * 4) == expect[i]);
                        table[i] = expect[i];
                        GA2T_CHECK(R32(eFlags + i * 4) == flags[i]);
                    }
                    GA2T_CHECK(R32(eSlot - 4) == 0xa5a5a5a5u && R32(eSlot + 32) == 0x5a5a5a5au);
                }
            // the registers are whole 64-bit values: bits above 32 make the unsigned compare fail
            const uint32_t v = 0x1234u;
            GA2T_CHECK(Axl_ExchangeSlotValue(0x100000000ull, 0, v) == 0u);
            GA2T_CHECK(Axl_ExchangeSlotValue(0, 0x100000000ull, v) == 0u);
            GA2T_CHECK(Axl_ExchangeSlotValue(0xffffffffffffffffull, 1, v) == 0u);
            GA2T_CHECK(Axl_ExchangeSlotValue(1, 0xffffffffffffffffull, v) == 0u);
            for (uint32_t i = 0; i < 8; ++i)
                GA2T_CHECK(R32(eSlot + i * 4) == table[i]);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW22Axl);

    int runW22Lib()
    {
        installArena();
        const int before = counters().failures;
        Rng rng(24);
        // __class_type_info constructor
        fillRandom(kObj, 0x40, rng);
        std::vector<uint8_t> o(mem(kObj), mem(kObj) + 0x40);
        __class_type_info___class_type_info(kObj + 0x10, 0x11u, 0x22u, 0x33u);
        GA2T_CHECK(R32(kObj + 0x10) == 0x11u && R32(kObj + 0x14) == eVtblCls && R32(kObj + 0x18) == 0x22u &&
                   R32(kObj + 0x1c) == 0x33u);
        GA2T_CHECK(std::memcmp(mem(kObj), o.data(), 0x10) == 0 && std::memcmp(mem(kObj + 0x20), o.data() + 0x20, 0x20) == 0);
        fillRandom(0, 0x40, rng);
        std::vector<uint8_t> low(mem(0), mem(0) + 0x40);
        __class_type_info___class_type_info(0, 1, 2, 3);
        GA2T_CHECK(std::memcmp(low.data(), mem(0), 0x40) == 0);
        __class_type_info___class_type_info(0x100000000ull, 0xa1u, 0xa2u, 0xa3u); // the whole register is not 0
        GA2T_CHECK(R32(0) == 0xa1u && R32(4) == eVtblCls && R32(8) == 0xa2u && R32(0xc) == 0xa3u);
        // __user_type_info constructor
        fillRandom(kObj, 0x40, rng);
        std::vector<uint8_t> p(mem(kObj), mem(kObj) + 0x40);
        __user_type_info___user_type_info(kObj + 0x10, 0x44u);
        GA2T_CHECK(R32(kObj + 0x10) == 0x44u && R32(kObj + 0x14) == eVtblUser);
        GA2T_CHECK(std::memcmp(mem(kObj), p.data(), 0x10) == 0 && std::memcmp(mem(kObj + 0x18), p.data() + 0x18, 0x28) == 0);
        fillRandom(0, 0x40, rng);
        std::vector<uint8_t> low2(mem(0), mem(0) + 0x40);
        __user_type_info___user_type_info(0, 1);
        GA2T_CHECK(std::memcmp(low2.data(), mem(0), 0x40) == 0);
        __user_type_info___user_type_info(0x100000000ull, 0xb1u);
        GA2T_CHECK(R32(0) == 0xb1u && R32(4) == eVtblUser);
        // std: the file record
        fillRandom(kObj, 0x80, rng);
        std::vector<uint8_t> q(mem(kObj), mem(kObj) + 0x80);
        Libc_std(gptr<void>(kObj), 0x12345, -2, 0xcafef00du);
        GA2T_CHECK(R32(kObj + 0x54) == 0xcafef00du && R16(kObj + 0xc) == 0x2345u && R16(kObj + 0xe) == 0xfffeu);
        for (uint32_t i = 0; i < 4; ++i)
            GA2T_CHECK(R32(kObj + 0x20 + i * 4) == eFn[i]);
        const uint32_t zero[] = {0x0, 0x4, 0x8, 0x10, 0x14, 0x18};
        for (uint32_t z : zero)
            GA2T_CHECK(R32(kObj + z) == 0u);
        GA2T_CHECK(R32(kObj + 0x1c) == kObj);
        for (uint32_t i = 0x30; i < 0x80; ++i)
            if (i < 0x54 || i >= 0x58)
                GA2T_CHECK(*mem(kObj + i) == q[i]);
        // the generated headers agree with the listings
        GA2T_CHECK(kData_SlotTable_2cf990 == eSlot && kData_VtblClassTypeInfo_2d6680 == eVtblCls &&
                   kData_VtblUserTypeInfo_2d66e0 == eVtblUser && kData_SlotFlags_7fea00 == eFlags &&
                   kData_PairTab250 == ePair && kData_VtblFixString30 == eVtbl30);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW22Lib);

    int runW22Copy()
    {
        const int before = counters().failures;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t s66[3] = {0x48, 2, 8}, s67[3] = {0x7c, 3, 0x1c};
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t s66[3] = {0x8c, 4, 0xc}, s67[3] = {0x80, 4, 0};
#else
        constexpr uint32_t s66[3] = {0x94, 4, 0x14}, s67[3] = {0x80, 4, 0};
#endif
        const Spec specs[] = {
            {Common_UninitCopy11C_C06198, 0x11c, 8, 0x1c},
            {Game_UninitCopy14_C06228, 0x14, 0, 0x14},
            {Game_UninitCopy14_C06429, 0x14, 0, 0x14},
            {Game_UninitCopy8_C06231, 8, 0, 8},
            {Game_UninitCopy8_C06532, 8, 0, 8},
            {Game_UninitCopy18_C06441, 0x18, 0, 0x18},
            {Game_UninitCopy100_C06568, 0x100, 8, 0},
            {Game_UninitCopy60_C06604, 0x60, 3, 0},
            {Game_UninitCopyRecords_C06366, s66[0], s66[1], s66[2]},
            {Game_UninitCopyRecords_C06367, s67[0], s67[1], s67[2]},
        };
        uint64_t seed = 100;
        for (const Spec &sp : specs)
            testCopy(sp, seed++);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW22Copy);

    int runW22Trees()
    {
        const int before = counters().failures;
        // string keys
        {
            installArena();
            const std::vector<std::string> keys = {"alpha", "bravo", "charlie", "delta", "echo", "foxtrot", "golf", "hotel", "india"};
            Tree t = makeTree(keys, false);
            const uint32_t keyAddr = kObj + 0x80, out = kObj + 0x90;
            const std::vector<std::string> wants = {"", "a", "alpha", "alphb", "bravo", "bravn", "charlie", "dz", "echo", "golf",
                                                    "hotel", "india", "indiaa", "zulu"};
            for (const std::string &w : wants)
            {
                std::memcpy(mem(keyAddr), w.c_str(), w.size() + 1);
                const uint32_t lower = expectLower(t, w, false);
                uint32_t found = t.header;
                for (const auto &n : t.nodes)
                    if (n.first == w)
                        found = n.second;
                W32(out, 0xdeadbeefu);
                GA2T_CHECK(Game_StrMapLowerBound_C06341(gptr<void>(out), gptr<void>(t.tree), gptr<const char>(keyAddr)).addr == out);
                GA2T_CHECK(R32(out) == lower);
                W32(out, 0xdeadbeefu);
                GA2T_CHECK(Game_StrMapLowerBound_C06374(gptr<void>(out), gptr<void>(t.tree), gptr<const char>(keyAddr)).addr == out);
                GA2T_CHECK(R32(out) == lower);
                W32(out, 0xdeadbeefu);
                GA2T_CHECK(Game_StrMapFind_C06336(gptr<void>(out), gptr<void>(t.tree), gptr<const char>(keyAddr)).addr == out);
                GA2T_CHECK(R32(out) == found);
            }
            // an empty tree: the root word is 0
            W32(t.header + 4, 0);
            std::memcpy(mem(keyAddr), "echo", 5);
            W32(out, 1);
            GA2T_CHECK(Game_StrMapLowerBound_C06341(gptr<void>(out), gptr<void>(t.tree), gptr<const char>(keyAddr)).addr == out);
            GA2T_CHECK(R32(out) == t.header);
            W32(out, 1);
            GA2T_CHECK(Game_StrMapFind_C06336(gptr<void>(out), gptr<void>(t.tree), gptr<const char>(keyAddr)).addr == out);
            GA2T_CHECK(R32(out) == t.header);
        }
        // int keys (signed compare)
        {
            installArena();
            const std::vector<std::string> keys = {"-2147483648", "-100", "-1", "0", "1", "7", "100", "65536", "2147483647"};
            Tree t = makeTree(keys, true);
            const uint32_t keyAddr = kObj + 0x80, out = kObj + 0x90;
            const int32_t wants[] = {static_cast<int32_t>(0x80000000u), -2000000000, -100, -99, -1, 0, 1, 2, 7, 8, 100, 65535, 65536,
                                     65537, 2147483647};
            for (int32_t w : wants)
            {
                W32(keyAddr, static_cast<uint32_t>(w));
                W32(out, 0xdeadbeefu);
                GA2T_CHECK(Game_IntMapLowerBound_C06362(gptr<void>(out), gptr<void>(t.tree), gptr<const int32_t>(keyAddr)).addr == out);
                GA2T_CHECK(R32(out) == expectLower(t, std::to_string(w), true));
            }
            W32(t.header + 4, 0); // empty tree: the header is stored
            W32(out, 1);
            GA2T_CHECK(Game_IntMapLowerBound_C06362(gptr<void>(out), gptr<void>(t.tree), gptr<const int32_t>(keyAddr)).addr == out);
            GA2T_CHECK(R32(out) == t.header);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW22Trees);
} // namespace tests
GA2_END_DISC_NS
