// Art-free tests of the wave t82 natives (compiled once per disc): the memory card ECC C05367, the record fills C06567 / C06603
// and the placement copy C06368 (eigou-1), the tree find C06599, the active slot count C01695 (not zettai, mugen-2), the tree
// walks C02348 / C04115 / C04541, the list release C06382 and the deleting destructor C00692 (src/game/w_t82_game.cpp,
// src/sdk/w_t82_sce.cpp, src/common/w_t82_common.cpp). Expected values are worked out from the instruction listings
// (dossiers), not from the sources under test; the heap routines are compared with the listing's callee calls in the
// listing's order on the restored heap image (the t74 / t77 pattern). C05339 (IPU_CTRL spin) is in t82.difficult.tsv.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t76.h"
#include "ga2/data_addr_wave_t82.h"
#include "test_support.h"
#include "w_t57_env.h"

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
        struct CtxGuard82
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard82()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        [[maybe_unused]] uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        [[maybe_unused]] void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        [[maybe_unused]] std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        [[maybe_unused]] void put(uint32_t a, const std::vector<uint8_t> &bytes) { std::memcpy(mem(a), bytes.data(), bytes.size()); }
        // xorshift: the test patterns
        struct Rng82
        {
            uint32_t s;
            uint32_t next()
            {
                s ^= s << 13;
                s ^= s >> 17;
                s ^= s << 5;
                return s;
            }
        };
        [[maybe_unused]] void fillRandom(uint32_t a, uint32_t n, uint32_t seed)
        {
            Rng82 r{seed};
            for (uint32_t i = 0; i != n; ++i)
                *mem(a + i) = static_cast<uint8_t>(r.next() >> 11);
        }
        [[maybe_unused]] uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        // 32 bytes from src to dst of an image based at `base`: all loaded, then all stored
        [[maybe_unused]] void modelChunk(std::vector<uint8_t> &img, uint32_t base, uint32_t src, uint32_t dst, uint32_t bytes = 32u)
        {
            std::vector<uint8_t> tmp(img.begin() + (src - base), img.begin() + (src - base) + bytes);
            std::memcpy(img.data() + (dst - base), tmp.data(), bytes);
        }
        constexpr uint32_t kRegion = 0x00B00000u, kRegionSize = 0x4000u;
    }

    // ------------------------------------------------------------------------------------------------ addresses
    // The lui / addiu pairs of the listings against the generated constants (order: zettai, mugen-1, mugen-2, eigou-1, eigou-2).
    int runW82Addresses()
    {
        const int before = counters().failures;
        constexpr uint32_t d = GA2_DISC;
        constexpr uint32_t table[]{0x2D0000u + 0x1BE0u, 0x2F0000u - 0x1E20u, 0x2D0000u + 0x36E0u, 0x300000u - 0x3D20u, 0x2F0000u - 0xD60u};
        constexpr uint32_t file[]{0x2E0000u + 0x140u, 0x300000u - 0x2BD0u, 0x2E0000u + 0x1DE0u, 0x310000u - 0x45A0u, 0x300000u - 0x17A0u};
        constexpr uint32_t heap[]{0x2B0000u + 0x6420u, 0x2D0000u + 0x2920u, 0x2B0000u + 0x7F20u, 0x2E0000u + 0x9A0u, 0x2D0000u + 0x39A0u};
        GA2T_CHECK(kData_Table_C05367_t82 == table[d]);
        GA2T_CHECK(kData_File_C06382_t82 == file[d]);
        GA2T_CHECK(kData_Heap_Default == heap[d]);
#if GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Holder_t76 == 0x2F0000u - 0x7044u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Holder_t76 == 0x2F0000u + 0x7070u);
#elif GA2_DISC_IS(EIGOU_2)
        GA2T_CHECK(kData_Holder_t76 == 0x2F0000u - 0x5F94u);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW82Addresses);

    // ------------------------------------------------------------------------------------------------ C05367
    int runW82McEncEcc()
    {
        CtxGuard82 guard;
        const int before = counters().failures;
        constexpr uint32_t kData = 0x00900000u, kOut = 0x00901000u;
        for (uint32_t variant = 0; variant != 6; ++variant)
        {
            installArena();
            fillRandom(kData_Table_C05367_t82, 256, 0x1234u + variant);
            if (variant == 4)
                for (uint32_t i = 0; i != 256; ++i)
                    *mem(kData_Table_C05367_t82 + i) |= 0x80; // every byte selects a line: 128 terms
            if (variant == 5)
                for (uint32_t i = 0; i != 256; ++i)
                    *mem(kData_Table_C05367_t82 + i) &= 0x7F; // none does
            fillRandom(kData, 0x100, 0x9876u + variant);
            if (variant == 3)
                std::memset(mem(kData), 0, 0x80);
            std::memset(mem(kOut - 4), 0xA5, 16);
            // independent formulation: a = xor of the table entries; with S the indices whose entry has bit 7, c = xor of the
            // indices of S and b = xor of their complements = c, inverted when |S| is odd
            uint32_t a = 0, c = 0, count = 0;
            for (uint32_t i = 0; i != 0x80; ++i)
            {
                const uint32_t e = *mem(kData_Table_C05367_t82 + *mem(kData + i));
                a ^= e;
                if (e & 0x80)
                {
                    c ^= i;
                    ++count;
                }
            }
            const uint32_t b = c ^ ((count & 1u) ? 0xFFFFFFFFu : 0u);
            const auto dataBefore = snap(kData, 0x100);
            Sce_mceEncEcc_C05367(gptr<const uint8_t>(kData), gptr<uint8_t>(kOut));
            GA2T_CHECK(*mem(kOut) == (~a & 0x77u));
            GA2T_CHECK(*mem(kOut + 1) == (~b & 0x7Fu));
            GA2T_CHECK(*mem(kOut + 2) == (~c & 0x7Fu));
            GA2T_CHECK(*mem(kOut - 1) == 0xA5 && *mem(kOut + 3) == 0xA5 && *mem(kOut - 4) == 0xA5 && *mem(kOut + 7) == 0xA5);
            GA2T_CHECK(snap(kData, 0x100) == dataBefore); // only the first 0x80 bytes are read, nothing is written
        }
        // the bytes beyond the 128th do not matter
        installArena();
        fillRandom(kData_Table_C05367_t82, 256, 77u);
        fillRandom(kData, 0x100, 5u);
        Sce_mceEncEcc_C05367(gptr<const uint8_t>(kData), gptr<uint8_t>(kOut));
        const uint8_t first[3] = {*mem(kOut), *mem(kOut + 1), *mem(kOut + 2)};
        for (uint32_t i = 0x80; i != 0x100; ++i)
            *mem(kData + i) ^= 0xFF;
        Sce_mceEncEcc_C05367(gptr<const uint8_t>(kData), gptr<uint8_t>(kOut));
        GA2T_CHECK(first[0] == *mem(kOut) && first[1] == *mem(kOut + 1) && first[2] == *mem(kOut + 2));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW82McEncEcc);

    // ------------------------------------------------------------------------------------------------ C06567 / C06603
    int runW82FillRecords()
    {
        CtxGuard82 guard;
        const int before = counters().failures;
        struct Shape { uint32_t stride; bool big; };
        for (const Shape shape : {Shape{0x100u, true}, Shape{0x60u, false}})
        {
            auto fill = [&](uint64_t first, uint64_t last, uint32_t src) {
                if (shape.big)
                    Game_FillRecordRange100_C06567(first, last, gptr<const void>(src));
                else
                    Game_FillRecordRange60_C06603(first, last, gptr<const void>(src));
            };
            const uint32_t stride = shape.stride;
            // a model of the listing: per slot the source restarts, per 32-byte piece four loads then four stores
            auto model = [&](std::vector<uint8_t> &img, uint32_t first, uint32_t slots, uint32_t src) {
                for (uint32_t s = 0; s != slots; ++s)
                    for (uint32_t p = 0; p != stride / 0x20u; ++p)
                        modelChunk(img, kRegion, src + 0x20u * p, first + stride * s + 0x20u * p);
            };
            struct Case { uint32_t first, slots, src; };
            const Case cases[] = {
                {kRegion + 0x800, 1, kRegion + 0x2000}, {kRegion + 0x800, 3, kRegion + 0x2000}, {kRegion + 0x800, 0, kRegion + 0x2000},
                {kRegion + 0x800, 4, kRegion + 0x800 + 0x20}, // the source inside the range (shifted by one piece)
                {kRegion + 0x800, 3, kRegion + 0x800 + stride}, // the source is the second slot
                {kRegion + 0x800, 3, kRegion + 0x800}, // the source is the first slot
                {kRegion + 0x808, 2, kRegion + 0x2008},
            };
            for (const Case &c : cases)
            {
                installArena();
                fillRandom(kRegion, kRegionSize, 0x777u + c.slots + stride);
                auto img = snap(kRegion, kRegionSize);
                model(img, c.first, c.slots, c.src);
                fill(c.first, c.first + static_cast<uint64_t>(stride) * c.slots, c.src);
                GA2T_CHECK(snap(kRegion, kRegionSize) == img);
            }
            // whole registers: equal non-canonical cursors write nothing
            {
                installArena();
                fillRandom(kRegion, kRegionSize, 0x55u);
                const auto img = snap(kRegion, kRegionSize);
                fill(0x1234500000000000ull + kRegion + 0x800, 0x1234500000000000ull + kRegion + 0x800, kRegion + 0x2000);
                fill(0xFFFFFFFF00000000ull, 0xFFFFFFFF00000000ull, kRegion + 0x2000);
                GA2T_CHECK(snap(kRegion, kRegionSize) == img);
            }
            // a non-canonical first with the canonical last one record on: the address is the low word, the cursor after the
            // step is the sign-extended sum, which equals last
            {
                installArena();
                fillRandom(kRegion, kRegionSize, 0x56u);
                auto img = snap(kRegion, kRegionSize);
                model(img, kRegion + 0x800, 1, kRegion + 0x2000);
                fill(0xAAAAAAAA00000000ull + kRegion + 0x800, kRegion + 0x800 + stride, kRegion + 0x2000);
                GA2T_CHECK(snap(kRegion, kRegionSize) == img);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW82FillRecords);

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C06368
    int runW82UninitCopy28()
    {
        CtxGuard82 guard;
        const int before = counters().failures;
        // the listing per record (dst != 0): four 8-byte loads, four stores, then the piece at +0x20; the cursors advance by
        // 0x28 either way (ADDIU: the sign-extended 32-bit sum)
        auto model = [&](std::vector<uint8_t> &img, uint64_t first, uint64_t last, uint64_t dest) -> uint64_t {
            uint64_t src = first, dst = dest;
            while (src != last)
            {
                if (dst != 0)
                {
                    const uint32_t s = static_cast<uint32_t>(src), d = static_cast<uint32_t>(dst);
                    if (s >= kRegion && s + 0x28 <= kRegion + kRegionSize && d >= kRegion && d + 0x28 <= kRegion + kRegionSize)
                    {
                        modelChunk(img, kRegion, s, d);
                        modelChunk(img, kRegion, s + 0x20, d + 0x20, 8);
                    }
                    else
                        return ~0ull; // the case writes outside the region: handled by the caller
                }
                src = sext(static_cast<uint32_t>(src) + 0x28u);
                dst = sext(static_cast<uint32_t>(dst) + 0x28u);
            }
            return dst;
        };
        struct Case { uint64_t first; uint32_t records; uint64_t dest; };
        const Case cases[] = {
            {kRegion + 0x100, 0, kRegion + 0x1000},
            {kRegion + 0x100, 1, kRegion + 0x1000},
            {kRegion + 0x100, 4, kRegion + 0x1000},
            {kRegion + 0x101, 3, kRegion + 0x1003}, // unaligned loads and stores
            {kRegion + 0x100, 3, kRegion + 0x108}, // overlapping, moving up
            {kRegion + 0x108, 3, kRegion + 0x100}, // overlapping, moving down
            {kRegion + 0x100, 3, kRegion + 0x100}, // onto itself
            {kRegion + 0x100, 2, 0xFFFFFFFF00000000ull + kRegion + 0x1000}, // upper bits set: the address is the low word
            {0xABCD000000000000ull + kRegion + 0x100, 2, kRegion + 0x1000}, // first with upper bits, last likewise one step on
        };
        for (const Case &c : cases)
        {
            installArena();
            fillRandom(kRegion, kRegionSize, 0x4242u + c.records);
            auto img = snap(kRegion, kRegionSize);
            uint64_t last = c.first;
            for (uint32_t i = 0; i != c.records; ++i)
                last = sext(static_cast<uint32_t>(last) + 0x28u);
            const uint64_t expectedResult = model(img, c.first, last, c.dest);
            const uint64_t got = Game_UninitCopy28_C06368(c.first, last, c.dest);
            GA2T_CHECK(got == expectedResult);
            GA2T_CHECK(snap(kRegion, kRegionSize) == img);
            if (c.records == 0)
                GA2T_CHECK(got == c.dest); // v0 is the raw destination register
        }
        // a destination register of 0: that record is skipped, the cursor goes on to 0x28 (not zero) and the second record is
        // written there; the 0x28 record at 0 and the next at 0x28 are in low memory
        {
            installArena();
            fillRandom(kRegion, kRegionSize, 0x99u);
            fillRandom(0x100, 0x100, 0x31u);
            const auto lowBefore = snap(0, 0x100);
            const auto srcImage = snap(kRegion + 0x200, 0x78);
            const uint64_t got = Game_UninitCopy28_C06368(kRegion + 0x200, kRegion + 0x200 + 0x78, 0);
            GA2T_CHECK(got == 0x78u);
            GA2T_CHECK(std::memcmp(mem(0x28), srcImage.data() + 0x28, 0x28) == 0);
            GA2T_CHECK(std::memcmp(mem(0x50), srcImage.data() + 0x50, 0x28) == 0);
            GA2T_CHECK(std::memcmp(mem(0), lowBefore.data(), 0x28) == 0);
        }
        // a destination whose upper bits alone are set is not zero: the first record goes to address 0
        {
            installArena();
            fillRandom(kRegion, kRegionSize, 0x98u);
            const auto srcImage = snap(kRegion + 0x200, 0x28);
            const uint64_t got = Game_UninitCopy28_C06368(kRegion + 0x200, kRegion + 0x228, 0x100000000ull);
            GA2T_CHECK(got == 0x28u);
            GA2T_CHECK(std::memcmp(mem(0), srcImage.data(), 0x28) == 0);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW82UninitCopy28);
#endif

    // ------------------------------------------------------------------------------------------------ C06599
    namespace
    {
        struct TreeBuilder82
        {
            uint32_t next = 0x00C00000u;
            std::vector<std::pair<int32_t, uint32_t>> nodes; // key, address
            // a balanced search tree of the sorted keys
            uint32_t build(const std::vector<int32_t> &keys, size_t lo, size_t hi)
            {
                if (lo >= hi)
                    return 0u;
                const size_t mid = lo + (hi - lo) / 2;
                const uint32_t node = next;
                next += 0x40u;
                std::memset(mem(node), 0xEE, 0x40);
                W32(node + 0x10, static_cast<uint32_t>(keys[mid]));
                nodes.emplace_back(keys[mid], node);
                const uint32_t left = build(keys, lo, mid);
                const uint32_t right = build(keys, mid + 1, hi);
                W32(node + 8, left);
                W32(node + 0xC, right);
                return node;
            }
        };
    }
    int runW82IntMapFind()
    {
        CtxGuard82 guard;
        const int before = counters().failures;
        constexpr uint32_t kTree = 0x00C20000u, kHeader = 0x00C21000u, kKey = 0x00C22000u;
        const std::vector<std::vector<int32_t>> sets = {
            {}, {5}, {-3, 4}, {INT32_MIN, 0, INT32_MAX}, {INT32_MIN, -100, -1, 0, 1, 7, 100, INT32_MAX},
            {-9, -7, -5, -3, -1, 1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21}};
        const int32_t probes[] = {INT32_MIN, INT32_MIN + 1, -100, -99, -9, -8, -7, -5, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13,
                                  15, 17, 19, 20, 21, 22, 99, 100, 101, INT32_MAX - 1, INT32_MAX};
        for (const auto &keys : sets)
        {
            installArena();
            std::memset(mem(kTree), 0xEE, 0x2000);
            TreeBuilder82 b;
            const uint32_t root = b.build(keys, 0, keys.size());
            W32(kTree + 4, kHeader);
            W32(kHeader + 4, root);
            const auto image = snap(0x00C00000u, 0x22000);
            for (int32_t probe : probes)
            {
                W32(kKey, static_cast<uint32_t>(probe));
                uint32_t expected = kHeader;
                for (const auto &[key, address] : b.nodes)
                    if (key == probe)
                        expected = address;
                const auto got = Game_IntMapFindNode_C06599(gptr<void>(kTree), gptr<const int32_t>(kKey));
                GA2T_CHECK(got.addr == expected);
            }
            GA2T_CHECK(snap(0x00C00000u, 0x22000) == image); // the tree is only read
        }
        // equal keys: left on equal, so the deepest left-descending node wins; the header is the answer when the candidate is it
        {
            installArena();
            const uint32_t root = 0x00C00000u, left = 0x00C00040u, right = 0x00C00080u, leftleft = 0x00C000C0u;
            std::memset(mem(root), 0, 0x100);
            W32(kTree + 4, kHeader);
            W32(kHeader + 4, root);
            W32(root + 0x10, 5);
            W32(root + 8, left);
            W32(root + 0xC, right);
            W32(left + 0x10, 5);
            W32(left + 8, leftleft);
            W32(leftleft + 0x10, 5);
            W32(right + 0x10, 5);
            W32(kKey, 5);
            GA2T_CHECK(Game_IntMapFindNode_C06599(gptr<void>(kTree), gptr<const int32_t>(kKey)).addr == leftleft);
            W32(kKey, 6); // the descent goes right of the root (5 < 6), then right of that: nothing found
            GA2T_CHECK(Game_IntMapFindNode_C06599(gptr<void>(kTree), gptr<const int32_t>(kKey)).addr == kHeader);
            W32(kKey, 4); // candidate: the last node on the left path (key 5), but 4 < 5
            GA2T_CHECK(Game_IntMapFindNode_C06599(gptr<void>(kTree), gptr<const int32_t>(kKey)).addr == kHeader);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW82IntMapFind);

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C01695
    int runW82CountActiveSlots()
    {
        CtxGuard82 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEntries = 100u, kUsed = 0x3ECu, kCount = 0x208u, kOtherUsed = 0x3BCu, kOtherCount = 0x204u;
#else
        constexpr uint32_t kEntries = 80u, kUsed = 0x3BCu, kCount = 0x204u, kOtherUsed = 0x3ECu, kOtherCount = 0x208u;
#endif
        constexpr uint32_t kHolder = 0x00900000u, kRecords = 0x00920000u;
        auto setup = [&]() {
            installArena();
            std::memset(mem(kHolder), 0x11, 0x1000);
            std::memset(mem(kRecords), 0, 0x40000);
            W32(kData_Holder_t76, kHolder);
        };
        // a record: used word, count word, busy word (+0x174), and decoys at the other variant's offsets
        auto record = [&](uint32_t index, uint32_t used, uint32_t count, uint32_t busy) {
            const uint32_t at = kRecords + 0x800u * index;
            W32(at + kUsed, used);
            W32(at + kCount, count);
            W32(at + 0x174, busy);
            W32(at + kOtherUsed, used ? 0u : 1u); // decoys: the opposite of what the function would need
            W32(at + kOtherCount, count ? 0u : 5u);
            W32(kHolder + 0x178 + 4 * index, at);
            return at;
        };
        // all null entries
        setup();
        std::memset(mem(kHolder + 0x178), 0, 4 * (kEntries + 4));
        GA2T_CHECK(Game_CountActiveSlots_C01695() == 0);
        // every entry active
        setup();
        std::memset(mem(kHolder + 0x178), 0, 4 * (kEntries + 4));
        for (uint32_t i = 0; i != kEntries; ++i)
            record(i, 1, 1, 0);
        GA2T_CHECK(Game_CountActiveSlots_C01695() == static_cast<int32_t>(kEntries));
        // a mix of the conditions
        setup();
        std::memset(mem(kHolder + 0x178), 0, 4 * (kEntries + 4));
        int expected = 0;
        const uint32_t usedValues[] = {0u, 1u, 0x80000000u};
        const uint32_t countValues[] = {0u, 1u, 0x7FFFFFFFu, 0x80000000u, 0xFFFFFFFFu, 100u};
        const uint32_t busyValues[] = {0u, 1u, 0x80000000u};
        uint32_t index = 0;
        for (uint32_t u : usedValues)
            for (uint32_t c : countValues)
                for (uint32_t bz : busyValues)
                {
                    if (index >= kEntries)
                        break;
                    if (index % 7 == 3)
                    {
                        ++index; // a null entry between
                        continue;
                    }
                    record(index, u, c, bz);
                    if (u != 0 && static_cast<int32_t>(c) > 0 && bz == 0)
                        ++expected;
                    ++index;
                }
        GA2T_CHECK(index >= 40u);
        GA2T_CHECK(Game_CountActiveSlots_C01695() == expected);
        // an active entry one past the count is not looked at (nor one at +0x174 of the holder)
        setup();
        std::memset(mem(kHolder + 0x178), 0, 4 * (kEntries + 4));
        record(kEntries, 1, 1, 0);
        record(0, 1, 1, 0);
        GA2T_CHECK(Game_CountActiveSlots_C01695() == 1);
        // the last entry counts
        setup();
        std::memset(mem(kHolder + 0x178), 0, 4 * (kEntries + 4));
        record(kEntries - 1, 1, 1, 0);
        GA2T_CHECK(Game_CountActiveSlots_C01695() == 1);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW82CountActiveSlots);
#endif

    // ------------------------------------------------------------------------------------------------ C02348
    int runW82ClearTree()
    {
        CtxGuard82 guard;
        const int before = counters().failures;
        constexpr uint32_t kBase = 0x00D00000u;
        auto node = [&](uint32_t i) { return kBase + 0x100u * i; };
        auto link = [&](uint32_t from, uint32_t child, uint32_t sibling) {
            W32(node(from) + 0x28, child ? node(child) : 0u);
            W32(node(from) + 0x2C, sibling ? node(sibling) : 0u);
        };
        installArena();
        fillRandom(kBase, 0x4000, 0x1337u);
        for (uint32_t i = 0; i != 20; ++i)
        {
            W32(node(i) + 0x8C, 0xDEADBEEFu);
            link(i, 0, 0);
        }
        // 0 = parent P (child R=1), R (child A=2, sibling S=9), A (child A1=5, sibling B=3), B (child B1=7, sibling C=4), C, A1 (sibling A2=6),
        // A2, B1, S
        link(0, 1, 0);
        link(1, 2, 9);
        link(2, 5, 3);
        link(3, 7, 4);
        link(5, 0, 6);
        auto image = snap(kBase, 0x4000);
        Game_ClearWord8CTree_C02348(0xFFFFFFFF12345678ull, gptr<void>(node(1)));
        for (uint32_t i : {1u, 2u, 3u, 4u, 5u, 6u, 7u})
        {
            GA2T_CHECK(R32(node(i) + 0x8C) == 0u);
            std::memset(image.data() + 0x100 * i + 0x8C, 0, 4);
        }
        GA2T_CHECK(snap(kBase, 0x4000) == image); // nothing else changed: the parent and the sibling S keep their words
        GA2T_CHECK(R32(node(0) + 0x8C) == 0xDEADBEEFu && R32(node(9) + 0x8C) == 0xDEADBEEFu);
        // a leaf
        Game_ClearWord8CTree_C02348(0u, gptr<void>(node(12)));
        GA2T_CHECK(R32(node(12) + 0x8C) == 0u && R32(node(13) + 0x8C) == 0xDEADBEEFu);
        // a long chain of first children (the recursion goes deep)
        installArena();
        constexpr uint32_t kDepth = 400;
        for (uint32_t i = 0; i != kDepth; ++i)
        {
            const uint32_t n = kBase + 0x100u * i;
            std::memset(mem(n), 0x5A, 0x100);
            W32(n + 0x28, i + 1 != kDepth ? n + 0x100u : 0u);
            W32(n + 0x2C, 0u);
            W32(n + 0x8C, 0xCAFEBABEu);
        }
        Game_ClearWord8CTree_C02348(7u, gptr<void>(kBase));
        for (uint32_t i = 0; i != kDepth; ++i)
            GA2T_CHECK(R32(kBase + 0x100u * i + 0x8C) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW82ClearTree);

    // ------------------------------------------------------------------------------------------------ C04115
    // The original never stores (only the frame below sp): the checks are that the walk ends and writes nothing.
    int runW82VisitTypedTree()
    {
        CtxGuard82 guard;
        const int before = counters().failures;
        constexpr uint32_t kBase = 0x00D00000u;
        installArena();
        fillRandom(kBase, 0x40000, 0x2468u);
        // a sibling chain of 3000 nodes of the types 2 and 3 each with a child that is a leaf of type 2 or a node of another type
        constexpr uint32_t kChain = 3000;
        for (uint32_t i = 0; i != kChain; ++i)
        {
            const uint32_t n = kBase + 0x10u * i;
            W32(n, 2u + (i & 1u));
            const uint32_t child = kBase + 0x20000u + 0x10u * i;
            W32(n + 4, (i % 3u) == 0 ? 0u : child);
            W32(n + 8, i + 1 != kChain ? n + 0x10u : 0u);
            const uint32_t types[] = {2u, 3u, 1u, 4u, 0u, 0x80000002u, 0xFFFFFFFFu};
            W32(child, types[i % 7u]);
            W32(child + 4, kBase + 0x3F000u); // never walked when the type is wrong
            W32(child + 8, 0u);
        }
        W32(kBase + 0x3F000u, 7u);
        auto image = snap(kBase, 0x40000);
        Game_VisitTypedTree_C04115(gptr<void>(kBase));
        GA2T_CHECK(snap(kBase, 0x40000) == image);
        // a node of another type ends at once (its children and siblings are left alone), also the types around 2 and 3
        for (uint32_t type : {0u, 1u, 4u, 5u, 0xFFFFFFFFu, 0x80000002u, 0x80000003u})
        {
            W32(kBase, type);
            image = snap(kBase, 0x40000);
            Game_VisitTypedTree_C04115(gptr<void>(kBase));
            GA2T_CHECK(snap(kBase, 0x40000) == image);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW82VisitTypedTree);

    // ------------------------------------------------------------------------------------------------ C04541
    // No stores either. The delay loop of a depth > 0 counts down by one and ends for every depth (start depths of both parities;
    // the children are walked at the next depth). No depth with a big low word: the original's delay would take a while.
    int runW82WalkChildList()
    {
        CtxGuard82 guard;
        const int before = counters().failures;
        constexpr uint32_t kBase = 0x00D00000u;
        auto node = [&](uint32_t i) { return kBase + 0x100u * i; };
        // the circular child list of node p: the sentinel is p + 0x10 (first word = first child, the children's first word = next)
        auto setChildren = [&](uint32_t p, std::vector<uint32_t> children, uint16_t flags) {
            W16(node(p) + 8, flags);
            uint32_t at = node(p) + 0x10;
            for (uint32_t c : children)
            {
                W32(at, node(c));
                at = node(c);
            }
            W32(at, node(p) + 0x10);
        };
        installArena();
        fillRandom(kBase, 0x4000, 0x6789u);
        // 0 -> (1, 2, 3); 1 -> (4, 5); 4 -> (6); the leaves have the flag clear or an empty list
        setChildren(0, {1, 2, 3}, 0x0002);
        setChildren(1, {4, 5}, 0xFFFF);
        setChildren(4, {6}, 0x0003);
        setChildren(2, {}, 0x0002);
        setChildren(3, {}, 0x0001);
        setChildren(5, {}, 0x0000);
        setChildren(6, {}, 0x0002);
        const auto image = snap(kBase, 0x4000);
        for (int64_t depth : {-2ll, -5ll, -0x100000002ll, -0x80000000ll, 0ll, 1ll, 2ll, 3ll, 8ll})
        {
            Game_WalkChildList_C04541(gptr<void>(node(0)), depth);
            GA2T_CHECK(snap(kBase, 0x4000) == image);
        }
        // the leaves at the delay-loop depths: small ones of both parities, big ones whose low word is small, 0 and the
        // negative ones (the delay loop is skipped for depth <= 0, a whole register test)
        const int64_t leafDepths[] = {1, 2, 3, 4, 5, 0x7F, 0x80, 0x100000001ll, 0x100000002ll, 0x100000003ll, 0, -1, -0x100000000ll, INT64_MIN};
        for (const int64_t depth : leafDepths)
        {
            Game_WalkChildList_C04541(gptr<void>(node(5)), depth); // flag clear
            Game_WalkChildList_C04541(gptr<void>(node(3)), depth); // bit 1 clear
            Game_WalkChildList_C04541(gptr<void>(node(2)), depth); // empty list
            GA2T_CHECK(snap(kBase, 0x4000) == image);
        }
        // depth 0: the delay loop is skipped, the children are walked at depth 1 (their lists are empty or flag-less)
        setChildren(0, {2, 3, 5}, 0x0002);
        const auto image2 = snap(kBase, 0x4000);
        Game_WalkChildList_C04541(gptr<void>(node(0)), 0);
        GA2T_CHECK(snap(kBase, 0x4000) == image2);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW82WalkChildList);

    // ------------------------------------------------------------------------------------------------ C06382 and C00692
    namespace
    {
        void restoreHeap82(const std::vector<uint8_t> &image)
        {
            std::memcpy(mem(kData_Heap_Default - 0x100u), image.data(), 0x300);
            std::memcpy(mem(t57env::kBlock57), image.data() + 0x300, t57env::kBlockSize57 + 0x40u);
        }
    }

    int runW82ReleaseListNodes()
    {
        CtxGuard82 guard;
        const int before = counters().failures;
        using namespace t57env;
        constexpr uint32_t kSelf = 0x00800000u;
        for (uint32_t count : {0u, 1u, 2u, 5u})
        {
            Env57 env;
            std::memset(mem(kSelf), 0x33, 0x40);
            const uint32_t header = allocate57(0x20u).addr;
            std::vector<uint32_t> nodes;
            for (uint32_t i = 0; i != count; ++i)
                nodes.push_back(allocate57(0x40u + 0x10u * i).addr);
            // the circular list: header, nodes..., back to the header
            uint32_t at = header;
            for (uint32_t n : nodes)
            {
                W32(at, n);
                W32(n + 4, at);
                at = n;
            }
            W32(at, header);
            W32(header + 4, at);
            W32(kSelf + 4, header);
            const auto start = heapImage57();
            const auto selfBefore = snapshot57(kSelf, 0x40);
            Game_ReleaseListNodes_C06382(gptr<void>(kSelf));
            const auto mine = heapImage57();
            GA2T_CHECK(R32(header) == header && R32(header + 4) == header);
            GA2T_CHECK(snapshot57(kSelf, 0x40) == selfBefore);
            restoreHeap82(start);
            // the listing: C00024(heap, node, file, 0x86) for every node, then the header words
            for (uint32_t n : nodes)
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(n), kData_File_C06382_t82, 0x86u);
            W32(header + 4, header);
            W32(header, header);
            GA2T_CHECK(mine == heapImage57());
            if (count != 0)
                GA2T_CHECK(mine != start);
            else
                GA2T_CHECK(mine == start); // an empty list changes nothing
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW82ReleaseListNodes);

    int runW82DeleteBgmTable()
    {
        CtxGuard82 guard;
        const int before = counters().failures;
        using namespace t57env;
        // the record count and the second table offset of C00693 per disc
        constexpr uint32_t counts[]{0x60u, 0x89u, 0x69u, 0xADu, 0x89u};
        constexpr uint32_t seconds[]{0x3C0Cu, 0x55ACu, 0x41ACu, 0x6C2Cu, 0x55ACu};
        const uint32_t count = counts[GA2_DISC], second = seconds[GA2_DISC];
        const uint64_t flagsList[] = {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0xFFFFFFFFu, 0x100000000ull, 0x100000001ull, 0xFFFFFFFF00000000ull};
        for (const uint64_t flags : flagsList)
            for (int hasBuffer = 0; hasBuffer < 2; ++hasBuffer)
            {
                Env57 env;
                const uint32_t self = allocate57(0xE000u).addr;
                const uint32_t buffer = hasBuffer ? allocate57(0x40u).addr : 0u;
                std::memset(mem(self), 0, 0xE000);
                for (uint32_t i = 0; i != count; ++i)
                {
                    W32(self + 0xA0u * i + 0xCu + 0x9Cu, 0x5A5Au);
                    W32(self + 0xA0u * i + second + 0x9Cu, 0x6B6Bu);
                }
                W32(self + 4, buffer);
                const auto start = heapImage57();
                Common_DeleteBgmTable_C00692(gptr<void>(self), flags);
                const auto mine = heapImage57();
                restoreHeap82(start);
                // the listing: C00693(self), then C00060(self) when bit 0 of the flags is set
                Common_TeardownBgmTable_C00693(gptr<void>(self));
                if (flags & 1u)
                    (void)C00060(gptr<void>(self));
                GA2T_CHECK(mine == heapImage57());
                if (!(flags & 1u))
                {
                    // the table is cleared in place: every record word, and the buffer pointer
                    for (uint32_t i = 0; i != count; ++i)
                        GA2T_CHECK(R32(self + 0xA0u * i + 0xCu + 0x9Cu) == 0u && R32(self + 0xA0u * i + second + 0x9Cu) == 0u);
                    GA2T_CHECK(R32(self + 4) == 0u);
                }
                if (hasBuffer || (flags & 1u))
                    GA2T_CHECK(mine != start);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW82DeleteBgmTable);
} // namespace tests
GA2_END_DISC_NS
