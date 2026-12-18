// Art-free tests of the wave t109 slot mask routines C03903 and C03904 (src/game/w_t109_slotmask.cpp). The expected masks are built
// from the listing's rules with the remainder done by hand (truncating division), on records written into synthetic memory.
#include "ga2gen.h"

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
        constexpr uint32_t kBase = 0x00800000u;

        void put(uint32_t addr, uint32_t value) { std::memcpy(mem(addr), &value, 4); }

        // 1 << (remainder & 31) where the remainder keeps the sign of the dividend (what div / mfhi gives)
        uint32_t bitModel(int32_t key)
        {
            const int64_t k = key;
            const int64_t quotient = k / 100; // C++ truncates toward zero, as the hardware does
            const int64_t remainder = k - quotient * 100;
            return static_cast<uint32_t>(1ull << (static_cast<uint64_t>(remainder) & 31u));
        }

        struct Rec
        {
            uint32_t flags;
            int32_t key;
        };

        // lay the records of group idx out as the listing indexes them and give the neighbouring groups decoy records
        void layout(int32_t idx, int32_t count, const std::vector<Rec> &recs)
        {
            std::memset(mem(kBase), 0, 0x4000);
            for (uint32_t g = 0; g < 4; ++g)
                put(kBase + 4u * g, 0x7777u); // counts of the other groups (never read for the group under test)
            put(kBase + 4u * static_cast<uint32_t>(idx), static_cast<uint32_t>(count));
            for (size_t i = 0; i < recs.size(); ++i)
            {
                const uint32_t a = kBase + 0x580u * static_cast<uint32_t>(idx) + 0x10u + 0x58u * static_cast<uint32_t>(i);
                put(a, recs[i].flags);
                put(a + 4u, static_cast<uint32_t>(recs[i].key));
                put(a + 8u, 0xFFFFFFFFu); // the rest of the record is not read
            }
        }

        const int32_t kKeys[] = {0, 1, 5, 31, 32, 99, 100, 101, 131, 163, 250, 1000, 2147483647, -1, -31, -32, -99, -100, -101, -131,
                                 -250, static_cast<int32_t>(0x80000000u), -2147483647};
    } // namespace

    int runW109SlotMask2Or4()
    {
        installArena();
        const int before = counters().failures;
        Rng rng(0x3903u);
        for (int32_t idx = 0; idx < 3; ++idx)
        {
            for (uint32_t round = 0; round < 60; ++round)
            {
                const int32_t count = round < 4 ? static_cast<int32_t>(round) - 1 : static_cast<int32_t>(1 + rng.below(8)); // -1, 0, 1, 2 first
                std::vector<Rec> recs;
                for (int32_t i = 0; i < 10; ++i)
                    recs.push_back({rng.next() & 0xFu, kKeys[rng.below(sizeof(kKeys) / sizeof(kKeys[0]))]});
                layout(idx, count, recs);
                uint32_t expected = 0;
                for (int32_t i = 0; i < count && i < 10; ++i)
                {
                    const uint32_t f = recs[static_cast<size_t>(i)].flags;
                    // bit 1, or the field of bits 2..3 equal to 1
                    if ((f & 2u) != 0 || ((f >> 2) & 3u) == 1u)
                        expected |= bitModel(recs[static_cast<size_t>(i)].key);
                }
                std::vector<uint8_t> image(mem(kBase), mem(kBase) + 0x4000);
                const uint32_t got = Game_KeyMaskOfSlotsWithFlag2Or4_C03903(gptr<void>(kBase), idx);
                GA2T_CHECK(got == expected);
                GA2T_CHECK(std::memcmp(image.data(), mem(kBase), 0x4000) == 0); // read only
            }
        }
        // every flag combination, one record, key 7 and key -1
        for (uint32_t flags = 0; flags < 16; ++flags)
            for (const int32_t key : {7, -1, 99, 131})
            {
                layout(1, 1, {{flags, key}});
                const bool use = (flags & 2u) != 0 || (flags & 0xCu) == 4u;
                GA2T_CHECK(Game_KeyMaskOfSlotsWithFlag2Or4_C03903(gptr<void>(kBase), 1) == (use ? bitModel(key) : 0u));
            }
        // bit 31 is a sign extended word
        layout(0, 1, {{2u, 31}});
        GA2T_CHECK(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(Game_KeyMaskOfSlotsWithFlag2Or4_C03903(gptr<void>(kBase), 0)))) == 0xFFFFFFFF80000000ull);
        // flag bits above the low nibble do not matter
        layout(0, 2, {{0xFFFFFFF0u, 3}, {0xFFFFFFF6u, 4}});
        GA2T_CHECK(Game_KeyMaskOfSlotsWithFlag2Or4_C03903(gptr<void>(kBase), 0) == (1u << 4));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW109SlotMask2Or4);

    int runW109SlotMask8()
    {
        installArena();
        const int before = counters().failures;
        Rng rng(0x3904u);
        for (int32_t idx = 0; idx < 3; ++idx)
        {
            for (uint32_t round = 0; round < 60; ++round)
            {
                const int32_t count = round < 4 ? static_cast<int32_t>(round) - 1 : static_cast<int32_t>(1 + rng.below(8));
                std::vector<Rec> recs;
                for (int32_t i = 0; i < 10; ++i)
                    recs.push_back({rng.next(), kKeys[rng.below(sizeof(kKeys) / sizeof(kKeys[0]))]});
                layout(idx, count, recs);
                uint32_t expected = 0;
                for (int32_t i = 0; i < count && i < 10; ++i)
                    if ((recs[static_cast<size_t>(i)].flags >> 3) & 1u)
                        expected |= bitModel(recs[static_cast<size_t>(i)].key);
                std::vector<uint8_t> image(mem(kBase), mem(kBase) + 0x4000);
                GA2T_CHECK(Game_KeyMaskOfSlotsWithFlag8_C03904(gptr<void>(kBase), idx) == expected);
                GA2T_CHECK(std::memcmp(image.data(), mem(kBase), 0x4000) == 0);
            }
        }
        layout(2, 3, {{8u, 31}, {0u, 1}, {0xFFFFFFF7u, 2}});
        GA2T_CHECK(Game_KeyMaskOfSlotsWithFlag8_C03904(gptr<void>(kBase), 2) == 0x80000000u);
        layout(2, 3, {{8u, 31}, {0u, 1}, {0xFFFFFFFFu, -2}});
        GA2T_CHECK(Game_KeyMaskOfSlotsWithFlag8_C03904(gptr<void>(kBase), 2) == (0x80000000u | (1u << 30)));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW109SlotMask8);
} // namespace tests
GA2_END_DISC_NS
