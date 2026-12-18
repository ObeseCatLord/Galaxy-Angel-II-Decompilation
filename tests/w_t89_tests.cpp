// Art-free tests of the wave t89 natives (compiled once per disc): the record copies C06626 / C06627 / C06628 / C06648
// (src/game/w_t89_copies.cpp), the entry table routines C03893 / C03901 / C03908, the free-list pop C01735, the Hermite basis
// C02001, the page setter C04161 and the keyed update C04411 (src/game/w_t89_game.cpp), and the plane classifier C00073
// (src/common/w_t89_planes.cpp). Expected values come from models written from the dossier listings, not from the sources.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t89.h"
#include "ga2/ee.h"
#include "ga2/vu0.h"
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
        constexpr uint32_t kBase = 0x00B00000u, kSize = 0x6000u;
        constexpr uint32_t kSp89 = 0x01FC0000u;

        struct CtxGuard89
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard89()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        void fillRandom(uint32_t a, uint32_t n, uint32_t seed)
        {
            uint32_t s = seed * 2654435761u + 12345u;
            for (uint32_t i = 0; i != n; ++i)
            {
                s ^= s << 13;
                s ^= s >> 17;
                s ^= s << 5;
                *mem(a + i) = static_cast<uint8_t>(s >> 11);
            }
        }
        // `bytes` from src to dst of an image based at kBase: all loaded, then all stored
        void model(std::vector<uint8_t> &img, uint32_t src, uint32_t dst, uint32_t bytes)
        {
            std::vector<uint8_t> tmp(img.begin() + (src - kBase), img.begin() + (src - kBase) + bytes);
            std::memcpy(img.data() + (dst - kBase), tmp.data(), bytes);
        }
        uint32_t fbits(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
    }

    // ------------------------------------------------------------------------------------------------ C06626 / C06627 / C06628 / C06648
    int runW89Copies()
    {
        CtxGuard89 guard;
        const int before = counters().failures;
        // the 32 byte family: slot k of a range at first is copied from `srcOf(k)`
        struct Case { uint32_t first, slots, src; };
        const Case cases[] = {
            {kBase + 0x800, 1, kBase + 0x2000}, {kBase + 0x800, 3, kBase + 0x2000}, {kBase + 0x800, 0, kBase + 0x2000},
            {kBase + 0x800, 4, kBase + 0x820}, {kBase + 0x808, 2, kBase + 0x2008}, {kBase + 0x801, 3, kBase + 0x2003},
            {kBase + 0x800, 3, kBase + 0x800}, {kBase + 0x800, 3, kBase + 0x800 + 0x20},
        };
        // C06626: every slot copies from the same source
        for (const Case &c : cases)
        {
            installArena();
            fillRandom(kBase, kSize, 0x11u + c.slots);
            auto img = snap(kBase, kSize);
            for (uint32_t k = 0; k != c.slots; ++k)
                model(img, c.src, c.first + 0x20u * k, 0x20);
            Game_FillRecordRange32_C06626(c.first, c.first + 0x20ull * c.slots, gptr<const void>(c.src));
            GA2T_CHECK(snap(kBase, kSize) == img);
        }
        // C06627: slot k copies from first + 0x20 k to dest + 0x20 k; a destination of exactly 0 is skipped (the next one is 0x20)
        for (const Case &c : cases)
        {
            installArena();
            fillRandom(kBase, kSize, 0x21u + c.slots);
            auto img = snap(kBase, kSize);
            for (uint32_t k = 0; k != c.slots; ++k)
                model(img, c.first + 0x20u * k, c.src + 0x20u * k, 0x20);
            Game_CopyRecordRange32_C06627(c.first, c.first + 0x20ull * c.slots, c.src);
            GA2T_CHECK(snap(kBase, kSize) == img);
        }
        {
            installArena();
            fillRandom(kBase, 0x100, 0x31u);
            fillRandom(0, 0x100, 0x32u); // low memory: slot 1 of a destination of 0 lands at 0x20
            auto lowBefore = snap(0, 0x100);
            auto img = snap(kBase, 0x100);
            std::vector<uint8_t> low = lowBefore;
            // slots 1 and 2 are copied to 0x20 and 0x40; slot 0 is skipped
            std::memcpy(low.data() + 0x20, img.data() + 0x20, 0x20);
            std::memcpy(low.data() + 0x40, img.data() + 0x40, 0x20);
            Game_CopyRecordRange32_C06627(kBase, kBase + 0x60, 0u);
            GA2T_CHECK(snap(0, 0x100) == low);
            GA2T_CHECK(snap(kBase, 0x100) == img);
            // a non-canonical destination (not 0 as a register) is used through its low word
            installArena();
            fillRandom(kBase, kSize, 0x33u);
            auto img2 = snap(kBase, kSize);
            model(img2, kBase + 0x800, kBase + 0x1000, 0x20);
            Game_CopyRecordRange32_C06627(kBase + 0x800, kBase + 0x820, 0x1234500000000000ull + kBase + 0x1000);
            GA2T_CHECK(snap(kBase, kSize) == img2);
            // a destination register with only the high half set is not 0 as a register: it is written through its low word,
            // address 0
            installArena();
            fillRandom(kBase, kSize, 0x34u);
            auto lowImg = snap(0, 0x40);
            std::memcpy(lowImg.data(), mem(kBase + 0x800), 0x20);
            Game_CopyRecordRange32_C06627(kBase + 0x800, kBase + 0x820, 0x500000000ull);
            GA2T_CHECK(snap(0, 0x40) == lowImg);
            // equal whole-register cursors write nothing; non-canonical first with the canonical last one slot on
            installArena();
            fillRandom(kBase, kSize, 0x35u);
            const auto still = snap(kBase, kSize);
            Game_CopyRecordRange32_C06627(0x1234500000000000ull + kBase, 0x1234500000000000ull + kBase, kBase + 0x1000);
            Game_FillRecordRange32_C06626(0x1234500000000000ull + kBase, 0x1234500000000000ull + kBase, gptr<const void>(kBase + 0x1000));
            GA2T_CHECK(snap(kBase, kSize) == still);
            auto img3 = still;
            model(img3, kBase + 0x1000, kBase + 0x800, 0x20);
            Game_FillRecordRange32_C06626(0xAAAAAAAA00000000ull + kBase + 0x800, kBase + 0x820, gptr<const void>(kBase + 0x1000));
            GA2T_CHECK(snap(kBase, kSize) == img3);
        }
        // C06628: count slots from dest, the same source; dest 0 skipped; count is a whole register
        for (const Case &c : cases)
        {
            installArena();
            fillRandom(kBase, kSize, 0x41u + c.slots);
            auto img = snap(kBase, kSize);
            for (uint32_t k = 0; k != c.slots; ++k)
                model(img, c.src, c.first + 0x20u * k, 0x20);
            Game_FillRecords32_C06628(c.first, c.slots, gptr<const void>(c.src));
            GA2T_CHECK(snap(kBase, kSize) == img);
        }
        {
            // count 0 as a register: nothing, even with a non-zero upper half it enters (the low word decrements to -1 ... not
            // testable); count 1 with upper bits set runs one slot (the decrement sign-extends the low word 0)
            installArena();
            fillRandom(kBase, kSize, 0x51u);
            auto img = snap(kBase, kSize);
            Game_FillRecords32_C06628(kBase + 0x800, 0u, gptr<const void>(kBase + 0x1000));
            GA2T_CHECK(snap(kBase, kSize) == img);
            model(img, kBase + 0x1000, kBase + 0x800, 0x20);
            Game_FillRecords32_C06628(kBase + 0x800, 0x100000001ull, gptr<const void>(kBase + 0x1000));
            GA2T_CHECK(snap(kBase, kSize) == img);
            model(img, kBase + 0x1000, kBase + 0x1800, 0x20);
            model(img, kBase + 0x1000, kBase + 0x1820, 0x20);
            Game_FillRecords32_C06628(kBase + 0x1800, 0xFFFF000000000002ull, gptr<const void>(kBase + 0x1000));
            GA2T_CHECK(snap(kBase, kSize) == img);
            // dest 0: the first slot is skipped, the second lands at 0x20
            installArena();
            fillRandom(kBase, 0x100, 0x52u);
            fillRandom(0, 0x100, 0x53u);
            auto low = snap(0, 0x100);
            std::memcpy(low.data() + 0x20, mem(kBase + 0x80), 0x20);
            Game_FillRecords32_C06628(0u, 2u, gptr<const void>(kBase + 0x80));
            GA2T_CHECK(snap(0, 0x100) == low);
            // a non-canonical dest register is used through its low word
            installArena();
            fillRandom(kBase, kSize, 0x54u);
            auto img4 = snap(kBase, kSize);
            model(img4, kBase + 0x1000, kBase + 0x900, 0x20);
            Game_FillRecords32_C06628(0xABCD000000000000ull + kBase + 0x900, 1u, gptr<const void>(kBase + 0x1000));
            GA2T_CHECK(snap(kBase, kSize) == img4);
        }
        // C06648: 0x2a byte slots; per slot 32 bytes, then 8 + 2 bytes (each group loaded before stored)
        for (const Case &c : cases)
        {
            installArena();
            fillRandom(kBase, kSize, 0x61u + c.slots);
            auto img = snap(kBase, kSize);
            for (uint32_t k = 0; k != c.slots; ++k)
            {
                const uint32_t to = c.first + 0x2Au * k;
                model(img, c.src, to, 0x20);
                std::vector<uint8_t> tail(img.begin() + (c.src + 0x20 - kBase), img.begin() + (c.src + 0x28 - kBase));
                tail.push_back(img[c.src + 0x28 - kBase]);
                tail.push_back(img[c.src + 0x29 - kBase]);
                // both pieces were loaded before the stores of the tail, but after the head's stores: take them from the image now
                std::memcpy(img.data() + (to + 0x20 - kBase), tail.data(), 8);
                std::memcpy(img.data() + (to + 0x28 - kBase), tail.data() + 8, 2);
            }
            Game_FillRecordRange2A_C06648(c.first, c.first + 0x2Aull * c.slots, gptr<const void>(c.src));
            GA2T_CHECK(snap(kBase, kSize) == img);
        }
        {
            installArena();
            fillRandom(kBase, kSize, 0x71u);
            const auto still = snap(kBase, kSize);
            Game_FillRecordRange2A_C06648(0x7700000000000000ull + kBase, 0x7700000000000000ull + kBase, gptr<const void>(kBase + 0x1000));
            GA2T_CHECK(snap(kBase, kSize) == still);
            auto img = still;
            model(img, kBase + 0x1000, kBase + 0x800, 0x20);
            std::memcpy(img.data() + (kBase + 0x820 - kBase), still.data() + (kBase + 0x1020 - kBase), 8);
            std::memcpy(img.data() + (kBase + 0x828 - kBase), still.data() + (kBase + 0x1028 - kBase), 2);
            Game_FillRecordRange2A_C06648(0x7700000000000000ull + kBase + 0x800, kBase + 0x800 + 0x2A, gptr<const void>(kBase + 0x1000));
            GA2T_CHECK(snap(kBase, kSize) == img);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW89Copies);

    // ------------------------------------------------------------------------------------------------ C03893 / C03901 / C03908
    namespace
    {
        // group g: count word at self + 4 g, entries from self + 0x580 g + 0x10, 0x58 bytes apart
        uint32_t entryAddr(uint32_t self, uint32_t g, uint32_t k) { return self + 0x580u * g + 0x10u + 0x58u * k; }
    }

    int runW89EntryTable()
    {
        CtxGuard89 guard;
        const int before = counters().failures;
        constexpr uint32_t self = kBase + 0x100;
        const int32_t countSets[][4] = {{2, 0, 3, 1}, {0, 0, 0, 0}, {-5, 4, -1, 15}, {1, 1, 1, 1}, {15, 15, 15, 15}};
        // C03893
        for (const auto &counts : countSets)
        {
            installArena();
            fillRandom(kBase, kSize, 0x91u);
            for (uint32_t g = 0; g != 4; ++g)
                W32(self + 4 * g, static_cast<uint32_t>(counts[g]));
            auto img = snap(kBase, kSize);
            for (uint32_t g = 0; g != 4; ++g)
                for (int32_t k = 0; k < counts[g]; ++k)
                {
                    const uint32_t e = entryAddr(self, g, static_cast<uint32_t>(k)) - kBase;
                    uint32_t flags, zero = 0;
                    std::memcpy(&flags, img.data() + e, 4);
                    flags &= ~0xEu;
                    std::memcpy(img.data() + e, &flags, 4);
                    std::memcpy(img.data() + e + 0x54, &zero, 4);
                }
            Game_ClearEntryFlags_C03893(gptr<void>(self));
            GA2T_CHECK(snap(kBase, kSize) == img);
        }
        // C03901 / C03908: keys 1..N spread over the groups
        for (const auto &counts : countSets)
        {
            installArena();
            for (uint32_t g = 0; g != 4; ++g)
            {
                W32(self + 4 * g, static_cast<uint32_t>(counts[g]));
                for (int32_t k = 0; k < 15; ++k)
                {
                    const uint32_t e = entryAddr(self, g, static_cast<uint32_t>(k));
                    W32(e + 4, 0x1000u + g * 0x100u + static_cast<uint32_t>(k)); // key
                    W32(e + 0x14, 0xA0000000u + g * 0x100u + static_cast<uint32_t>(k));
                    W32(e + 0x54, 0xB0000000u + g * 0x100u + static_cast<uint32_t>(k));
                }
            }
            for (uint32_t g = 0; g != 4; ++g)
                for (int32_t k = 0; k < 15; ++k)
                {
                    const int64_t key = 0x1000 + g * 0x100 + k;
                    const bool listed = k < counts[g];
                    const int32_t want14 = listed ? static_cast<int32_t>(0xA0000000u + g * 0x100u + static_cast<uint32_t>(k)) : -1;
                    const int32_t want54 = listed ? static_cast<int32_t>(0xB0000000u + g * 0x100u + static_cast<uint32_t>(k)) : 0;
                    GA2T_CHECK(Game_FindEntryWord14_C03901(gptr<void>(self), key) == want14);
                    GA2T_CHECK(Game_FindEntryWord54_C03908(gptr<void>(self), key) == want54);
                    // the key is a whole register: upper bits make it a different key
                    GA2T_CHECK(Game_FindEntryWord14_C03901(gptr<void>(self), key | 0x100000000ll) == -1);
                    GA2T_CHECK(Game_FindEntryWord54_C03908(gptr<void>(self), key | 0x100000000ll) == 0);
                }
        }
        // duplicate keys: the first in group order wins; key -1 matches the word 0xffffffff, 0xffffffff as 64 bits does not
        installArena();
        const uint32_t counts2[4] = {1, 2, 2, 3};
        for (uint32_t g = 0; g != 4; ++g)
            W32(self + 4 * g, counts2[g]);
        W32(entryAddr(self, 1, 0) + 4, 77u);
        W32(entryAddr(self, 1, 0) + 0x14, 111u);
        W32(entryAddr(self, 1, 0) + 0x54, 112u);
        W32(entryAddr(self, 1, 1) + 4, 77u);
        W32(entryAddr(self, 1, 1) + 0x14, 113u);
        W32(entryAddr(self, 2, 0) + 4, 77u);
        W32(entryAddr(self, 2, 0) + 0x14, 114u);
        W32(entryAddr(self, 3, 2) + 4, 0xFFFFFFFFu);
        W32(entryAddr(self, 3, 2) + 0x14, 0x80000001u);
        W32(entryAddr(self, 3, 2) + 0x54, 0x7FFFFFFFu);
        GA2T_CHECK(Game_FindEntryWord14_C03901(gptr<void>(self), 77) == 111);
        GA2T_CHECK(Game_FindEntryWord54_C03908(gptr<void>(self), 77) == 112);
        GA2T_CHECK(Game_FindEntryWord14_C03901(gptr<void>(self), -1) == static_cast<int32_t>(0x80000001u));
        GA2T_CHECK(Game_FindEntryWord54_C03908(gptr<void>(self), -1) == 0x7FFFFFFF);
        GA2T_CHECK(Game_FindEntryWord14_C03901(gptr<void>(self), 0xFFFFFFFFll) == -1);
        GA2T_CHECK(Game_FindEntryWord54_C03908(gptr<void>(self), 0xFFFFFFFFll) == 0);
        // keys of the all-zero entries are 0: key 0 is found at the first listed entry (group 0 entry 0)
        GA2T_CHECK(Game_FindEntryWord14_C03901(gptr<void>(self), 0) == 0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW89EntryTable);

    // ------------------------------------------------------------------------------------------------ C01735
    int runW89PopFreeNodes()
    {
        CtxGuard89 guard;
        const int before = counters().failures;
        constexpr uint32_t offsets[]{0x814u, 0xCCCu, 0x814u, 0xEB8u, 0xCCCu}; // zettai, mugen-1, mugen-2, eigou-1, eigou-2
        const uint32_t head = offsets[GA2_DISC];
        constexpr uint32_t pool = kBase + 0x100;
        auto node = [](uint32_t i) { return kBase + 0x2000u + 0x100u * i; };
        const int64_t counts[] = {1, 2, 3, 4, 5, 100, 0x100000001ll, 0, -1, -0x100000000ll, static_cast<int64_t>(0x8000000000000000ull)};
        for (const uint32_t length : {0u, 1u, 2u, 3u, 4u})
            for (const int64_t count : counts)
            {
                installArena();
                fillRandom(kBase + 0x2000, 0x1000, 0xA1u);
                W32(pool + head, length ? node(0) : 0u);
                for (uint32_t i = 0; i != length; ++i)
                    W32(node(i) + 0x74, i + 1 < length ? node(i + 1) : 0u);
                const auto img = snap(kBase, 0x3000);
                // model: count <= 0 takes nothing (the first node's link is cut), else min(count, length) nodes are taken
                auto expect = img;
                auto put = [&](uint32_t a, uint32_t v) { std::memcpy(expect.data() + (a - kBase), &v, 4); };
                uint32_t want = 0;
                if (length != 0)
                {
                    want = node(0);
                    if (count <= 0)
                        put(node(0) + 0x74, 0u);
                    else
                    {
                        const uint32_t n = count >= length ? length : static_cast<uint32_t>(count);
                        put(pool + head, n < length ? node(n) : 0u);
                        put(node(n - 1) + 0x74, 0u);
                    }
                }
                const gptr<void> got = Game_PopFreeNodes_C01735(gptr<void>(pool), count);
                GA2T_CHECK(got.addr == want);
                GA2T_CHECK(snap(kBase, 0x3000) == expect);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW89PopFreeNodes);

    // ------------------------------------------------------------------------------------------------ C02001
    int runW89Hermite()
    {
        CtxGuard89 guard;
        const int before = counters().failures;
        constexpr uint32_t out = kBase + 0x40;
        // hand values at t = 0.5: 0.5, 0.5, 0.125, -0.125
        installArena();
        Game_HermiteBasis_C02001(0.5f, 0x123456789ull, gptr<float>(out));
        GA2T_CHECK(R32(out) == fbits(0.5f) && R32(out + 4) == fbits(0.5f) && R32(out + 8) == fbits(0.125f) &&
                   R32(out + 12) == fbits(-0.125f));
        GA2T_CHECK(R32(out + 16) == 0u && R32(out - 4) == 0u);
        const float ts[] = {0.0f, 1.0f, 0.25f, 0.3f, 0.99f, -2.5f, 3.75f, 1.0e10f, -1.0e-20f, 7.0f / 3.0f};
        for (const float t : ts)
        {
            installArena();
            Game_HermiteBasis_C02001(t, 0u, gptr<float>(out));
            // the listing's single precision steps
            const float f1 = t * t, f0 = t * f1, f5 = f1 * fromBits(0x40400000u), f4 = f0 * fromBits(0xC0000000u);
            const float w3 = f0 - f1;
            const float w1 = f4 + f5;
            const float w2 = (f0 - (f1 + f1)) + t;
            const float w0 = ((f0 + f0) - f5) + fromBits(0x3F800000u);
            GA2T_CHECK(R32(out + 12) == fbits(w3));
            GA2T_CHECK(R32(out + 4) == fbits(w1));
            GA2T_CHECK(R32(out + 8) == fbits(w2));
            GA2T_CHECK(R32(out) == fbits(w0));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW89Hermite);

    // ------------------------------------------------------------------------------------------------ C04161
    int runW89ReapplySlotPage()
    {
        CtxGuard89 guard;
        const int before = counters().failures;
        constexpr uint32_t self = kBase + 0x100, objs = kBase + 0x2000;
        for (const int32_t count : {0, 5, 9, 10, 11, 123456789, -1, -20, static_cast<int32_t>(0x80000000), 0x7FFFFFFF})
            for (const int32_t page : {3, 12, -7, 10, 0})
            {
                installArena();
                R5900Context &c = installContext();
                c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp89));
                for (uint32_t off : {0xB4u, 0xB8u, 0xBCu, 0xC4u, 0xC8u})
                    W32(self + off, 0x99999999u);
                W32(self + 0xB4, static_cast<uint32_t>(count));
                W32(self + 0xB8, static_cast<uint32_t>(page));
                const uint32_t flag = count < 10 ? 0u : 1u;
                // C04153 sets bit 30 of the object of record 4 + 28 * flag + 0x68 when +0xb8 >= 10 (clears it otherwise);
                // C04152 (word +0xc0 is 0) hides the objects at +0x4c / +0x50 (clears bit 29 of their word +0x10)
                W32(self + 4u + 28u * flag + 0x68, objs);
                W32(objs + 0x10, 0x40000000u);
                W32(self + 0x4C, objs + 0x2000);
                W32(objs + 0x2000 + 0x10, 0x20000000u);
                Game_ReapplySlotPage_C04161(gptr<void>(self));
                GA2T_CHECK(R32(self + 0xBC) == flag);
                GA2T_CHECK(R32(self + 0xB8) == static_cast<uint32_t>(page));
                GA2T_CHECK(R32(self + 0xB4) == static_cast<uint32_t>(count));
                GA2T_CHECK(R32(self + 0xC8) == 0u && R32(self + 0xC4) == 0u);
                GA2T_CHECK(R32(objs + 0x10) == (page >= 10 ? 0x40000000u : 0u));
                GA2T_CHECK(R32(objs + 0x2000 + 0x10) == 0u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW89ReapplySlotPage);

    // ------------------------------------------------------------------------------------------------ C04411
    int runW89SetEntryValue()
    {
        CtxGuard89 guard;
        const int before = counters().failures;
        constexpr uint32_t table = kBase + 0x1000;
        auto seed = [&](uint32_t count) {
            installArena();
            fillRandom(table, 0x400, 0xC1u);
            W32(kData_TablePtr_C04411_t89, table);
            W16(kData_TableCount_C04411_t89, static_cast<uint16_t>(count));
            for (uint32_t i = 0; i != 20; ++i)
                W32(table + 0x14u * i, 100u + i); // keys
        };
        // null table: -2, nothing written
        installArena();
        fillRandom(table, 0x400, 0xC2u);
        W32(kData_TablePtr_C04411_t89, 0u);
        W16(kData_TableCount_C04411_t89, 5);
        auto img = snap(table, 0x400);
        GA2T_CHECK(Game_SetEntryValueByKey_C04411(7, 100) == -2);
        GA2T_CHECK(snap(table, 0x400) == img);
        // count 0: -1
        seed(0);
        img = snap(table, 0x400);
        GA2T_CHECK(Game_SetEntryValueByKey_C04411(7, 100) == -1);
        GA2T_CHECK(snap(table, 0x400) == img);
        for (const uint32_t count : {1u, 2u, 5u, 20u})
            for (const int32_t value : {0x12345678, -1, 0})
                for (uint32_t k = 0; k != 20; ++k)
                {
                    seed(count);
                    img = snap(table, 0x400);
                    const int32_t result = Game_SetEntryValueByKey_C04411(value, 100 + k);
                    if (k < count)
                    {
                        GA2T_CHECK(result == 0);
                        std::memcpy(img.data() + 0x14u * k + 0xC, &value, 4);
                        img[0x14u * k + 0x10] = 1;
                    }
                    else
                        GA2T_CHECK(result == -1);
                    GA2T_CHECK(snap(table, 0x400) == img);
                }
        // the key is a whole register; the count is the halfword only (the neighbouring halfword is ignored)
        seed(3);
        W16(kData_TableCount_C04411_t89 + 2, 0xFFFF);
        img = snap(table, 0x400);
        GA2T_CHECK(Game_SetEntryValueByKey_C04411(5, 0x100000000ll + 100) == -1);
        GA2T_CHECK(Game_SetEntryValueByKey_C04411(5, 103) == -1);
        GA2T_CHECK(snap(table, 0x400) == img);
        W32(table + 0x14, 0xFFFFFFFFu);
        GA2T_CHECK(Game_SetEntryValueByKey_C04411(5, 0xFFFFFFFFll) == -1);
        GA2T_CHECK(Game_SetEntryValueByKey_C04411(6, -1) == 0);
        GA2T_CHECK(R32(table + 0x14 + 0xC) == 6u && *mem(table + 0x14 + 0x10) == 1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW89SetEntryValue);

    // ------------------------------------------------------------------------------------------------ C00073
    int runW89Classify()
    {
        CtxGuard89 guard;
        const int before = counters().failures;
        constexpr uint32_t planes = kBase + 0x1000, vec = kBase + 0x1100;
        const float v[4] = {1.0f, 2.0f, 3.0f, 0.5f};
        // plane p has the lanes (dots[p], 0, 0, 0): its dot product with v is dots[p] * 1.0 (+ three zero products)
        auto run = [&](const float (&dots)[6], float limit) {
            installArena();
            installContext();
            for (int i = 0; i < 4; ++i)
                std::memcpy(mem(vec + 4u * i), &v[i], 4);
            for (int p = 0; p < 6; ++p)
            {
                const float lanes[4] = {dots[p], 0.0f, 0.0f, 0.0f};
                std::memcpy(mem(planes + 0x10u * p), lanes, 16);
            }
            return Common_ClassifyAgainstSixPlanes_C00073(gptr<float>(planes), gptr<float>(vec), limit);
        };
        // dot products are exactly the lane values (x * 1.0 + 0 + 0 + 0 ... the other lanes of the plane are 0)
        // expected: scan the planes in order: dot > limit -> 0; else dot >= -limit -> 1; after the sixth plane without either -> 2
        auto expectOf = [](const float (&dots)[6], float limit) {
            for (int p = 0; p < 6; ++p)
            {
                if (limit < dots[p] * 1.0f)
                    return 0;
                if (-limit <= dots[p] * 1.0f)
                    return 1;
            }
            return 2;
        };
        const float sets[][6] = {{0, 0, 0, 0, 0, 0},         {5, 0, 0, 0, 0, 0},      {-5, 0, 0, 0, 0, 0},   {-5, -5, -5, -5, -5, -5},
                                 {-5, -5, -5, -5, -5, 5},    {-5, -5, -5, -5, -5, 0}, {-5, -5, -5, -5, 5, 0}, {-5, 0.5f, 9, 9, 9, 9},
                                 {-1, 1, 1, 1, 1, 1},        {1, 1, 1, 1, 1, 1},      {2, 0, 0, 0, 0, 0},    {-2, -2, 0.999f, -2, -2, -2}};
        for (const auto &dots : sets)
            for (const float limit : {1.0f, 0.0f, 2.0f, 0.5f, -1.0f})
            {
                const int32_t got = run(dots, limit);
                GA2T_CHECK(got == expectOf(dots, limit));
            }
        // the stopping plane's values stay in vf4 / vf5
        {
            const float dots[6] = {-5, -5, 7, 0, 0, 0};
            GA2T_CHECK(run(dots, 1.0f) == 0);
            R5900Context *ctx = ::ga2::g_env.ctx;
            float x4, x5;
            std::memcpy(&x4, &ctx->vu0_vf[4], 4);
            std::memcpy(&x5, &ctx->vu0_vf[5], 4);
            GA2T_CHECK(x4 == 7.0f && x5 == 7.0f);
        }
        // NaN: neither test passes, so all six planes are scanned -> 2
        {
            const float nan = fromBits(0x7FC00000u);
            const float dots[6] = {nan, nan, nan, nan, nan, nan};
            GA2T_CHECK(run(dots, 1.0f) == 2);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW89Classify);
} // namespace tests
GA2_END_DISC_NS
