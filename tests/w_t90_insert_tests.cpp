// Art-free tests of the wave t90 vector insertions C06618 (0x20 byte records) and C06643 (0x2a byte records), vector::insert(position,
// count, value) (src/game/w_t90_fill_insert.cpp). The vectors are built on the seeded default heap with the real C00022 / C00024 and the
// real copy / fill callees. The expected records are the std::vector result computed here from the listing's semantics; the expected
// heap is the listing's allocation and release on an identical start (the new buffer's own bytes are checked as records).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_wave_t90.h"
#include "ga2/field.h"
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
    using namespace t57env;

    namespace
    {
        uint32_t R32v(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32v(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        constexpr uint32_t kSelf = 0x00800000u, kValue = 0x00c80000u;
        using Record = std::vector<uint8_t>;

        Record makeRecord(uint32_t size, uint32_t k, uint8_t base)
        {
            Record r(size);
            for (uint32_t j = 0; j < size; ++j)
                r[j] = static_cast<uint8_t>(base + 7u * k + 3u * j);
            return r;
        }

        // Builds a vector of `size` records with `room` free slots; returns the begin address (0 for no storage at all).
        uint32_t buildVector(uint32_t recordSize, uint32_t size, uint32_t room)
        {
            const uint32_t slots = size + room;
            const uint32_t begin = slots ? allocate57(slots * recordSize).addr : 0u;
            for (uint32_t k = 0; k < size; ++k)
            {
                const Record r = makeRecord(recordSize, k, 0x10);
                std::memcpy(mem(begin + k * recordSize), r.data(), recordSize);
            }
            for (uint32_t k = size; k < slots; ++k)
                std::memset(mem(begin + k * recordSize), 0xCD, recordSize);
            W32v(kSelf + 4, begin);
            W32v(kSelf + 8, begin + size * recordSize);
            W32v(kSelf + 0xC, begin + slots * recordSize);
            return begin;
        }

        void restoreHeap(const std::vector<uint8_t> &img)
        {
            std::memcpy(mem(kData_Heap_Default - 0x100u), img.data(), 0x300u);
            std::memcpy(mem(kBlock57), img.data() + 0x300u, img.size() - 0x300u);
        }

        // One vector::insert case: `count` copies of the value at `positionIndex` (the value is a copy of the record at `inside` when
        // that is not -1, else the separate record at kValue).
        template <class Insert>
        void insertCase(uint32_t recordSize, uint32_t size, uint32_t room, uint32_t positionIndex, uint64_t count, int inside,
                        uint32_t label, uint32_t file, Insert insert)
        {
            const uint32_t begin = buildVector(recordSize, size, room);
            const Record separate = makeRecord(recordSize, 99, 0xA0);
            std::memcpy(mem(kValue), separate.data(), recordSize);
            const uint32_t valueAddr = inside >= 0 ? begin + static_cast<uint32_t>(inside) * recordSize : kValue;
            const Record value(mem(valueAddr), mem(valueAddr) + recordSize);
            const uint32_t position = begin + positionIndex * recordSize;
            const auto startHeap = heapImage57();
            const uint32_t n = static_cast<uint32_t>(count);
            // the expected records: head, n copies of the value, tail
            std::vector<Record> expected;
            for (uint32_t k = 0; k < positionIndex; ++k)
                expected.push_back(makeRecord(recordSize, k, 0x10));
            for (uint32_t k = 0; k < n; ++k)
                expected.push_back(value);
            for (uint32_t k = positionIndex; k < size; ++k)
                expected.push_back(makeRecord(recordSize, k, 0x10));
            const bool inPlace = count != 0u && static_cast<uint64_t>(room) >= count;
            insert(gptr<void>(kSelf), static_cast<uint64_t>(position), count, gptr<const void>(valueAddr));
            if (count == 0u)
            {
                GA2T_CHECK(heapImage57() == startHeap);
                GA2T_CHECK(R32v(kSelf + 4) == begin && R32v(kSelf + 8) == begin + size * recordSize);
                return;
            }
            const uint32_t newBegin = R32v(kSelf + 4), newEnd = R32v(kSelf + 8), newCap = R32v(kSelf + 0xC);
            GA2T_CHECK(newEnd == newBegin + static_cast<uint32_t>(expected.size()) * recordSize);
            for (uint32_t k = 0; k < expected.size(); ++k)
                GA2T_CHECK(std::memcmp(mem(newBegin + k * recordSize), expected[k].data(), recordSize) == 0);
            if (inPlace)
            {
                GA2T_CHECK(newBegin == begin && newCap == begin + (size + room) * recordSize);
                // nothing else in the heap pool changed
                auto after = heapImage57();
                auto want = startHeap;
                for (uint32_t k = 0; k < expected.size(); ++k)
                    std::memcpy(&want[0x300u + (begin - kBlock57) + k * recordSize], expected[k].data(), recordSize);
                GA2T_CHECK(after == want);
            }
            else
            {
                // size + max(size, count) records, the old block released
                const uint32_t length = size + (static_cast<uint64_t>(size) < count ? n : size);
                GA2T_CHECK(newCap == newBegin + length * recordSize);
                const auto mine = heapImage57();
                restoreHeap(startHeap);
                uint32_t allocated = 0;
                if (length)
                    allocated = C00022(gptr<void>(kData_Heap_2b6420_t90), static_cast<uint64_t>(length) * recordSize, 0x10u,
                                       gptr<const char>(::ga2::at<uint32_t>(label)), gptr<const char>(file), 0x7Bu)
                                    .addr;
                GA2T_CHECK(allocated == newBegin);
                if (begin != 0u)
                    (void)C00024(gptr<void>(kData_Heap_2b6420_t90), gptr<void>(begin), file, 0x86u);
                auto oracle = heapImage57();
                // the new buffer holds the records: take them from the native run
                if (length)
                    std::memcpy(&oracle[0x300u + (newBegin - kBlock57)], &mine[0x300u + (newBegin - kBlock57)], length * recordSize);
                GA2T_CHECK(mine == oracle);
            }
        }
    }

    int runW90VectorFillInsert()
    {
        const int before = counters().failures;
        Env57 env;
        // the generated addresses against the listings' lui / addiu pairs: label word, file string, heap (C06618) and the C06643
        // label and file (the heap is the same)
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Word_2cdb88_t90 == 0x2D0000u - 0x2478u && kData_File_2e6130_t90 == 0x2E0000u + 0x6130u);
        GA2T_CHECK(kData_Ptr_2cdbc8_t85 == 0x2D0000u - 0x2438u && kData_Str_2e6598_t85 == 0x2E0000u + 0x6598u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Word_2cdb88_t90 == 0x2F0000u - 0x5E48u && kData_File_2e6130_t90 == 0x300000u + 0x38C0u);
        GA2T_CHECK(kData_Ptr_2cdbc8_t85 == 0x2F0000u - 0x5E08u && kData_Str_2e6598_t85 == 0x300000u + 0x3D28u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Word_2cdb88_t90 == 0x2D0000u - 0x958u && kData_File_2e6130_t90 == 0x2E0000u + 0x7DD0u);
        GA2T_CHECK(kData_Ptr_2cdbc8_t85 == 0x2D0000u - 0x918u && kData_Str_2e6598_t85 == 0x2F0000u - 0x7DC8u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Word_2cdb88_t90 == 0x300000u - 0x7D48u && kData_File_2e6130_t90 == 0x310000u + 0x2108u);
        GA2T_CHECK(kData_Ptr_2cdbc8_t85 == 0x300000u - 0x7D08u && kData_Str_2e6598_t85 == 0x310000u + 0x2588u);
#else
        GA2T_CHECK(kData_Word_2cdb88_t90 == 0x2F0000u - 0x4D98u && kData_File_2e6130_t90 == 0x300000u + 0x4D48u);
        GA2T_CHECK(kData_Ptr_2cdbc8_t85 == 0x2F0000u - 0x4D58u && kData_Str_2e6598_t85 == 0x300000u + 0x51B8u);
#endif
        const uint64_t counts[] = {0u, 1u, 2u, 3u, 5u, 0x100000002ull, 0x100000000ull};
        for (const uint32_t size : {0u, 2u, 4u})
            for (const uint32_t room : {0u, 1u, 3u, 7u})
                for (const uint32_t positionIndex : {0u, size / 2, size})
                    for (const uint64_t count : counts)
                        for (const int inside : {-1, 0})
                        {
                            if (inside >= 0 && size == 0)
                                continue;
                            for (const int which : {0, 1})
                            {
                                env.reseed();
                                if (which == 0)
                                    insertCase(0x20u, size, room, positionIndex, count, inside, kData_Word_2cdb88_t90, kData_File_2e6130_t90,
                                               Game_VectorFillInsert32_C06618);
                                else
                                    insertCase(0x2Au, size, room, positionIndex, count, inside, kData_Ptr_2cdbc8_t85, kData_Str_2e6598_t85,
                                               Game_VectorFillInsert42_C06643);
                            }
                        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW90VectorFillInsert);
} // namespace tests
GA2_END_DISC_NS
