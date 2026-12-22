// t155: art-free tests of C06225 (Common_VectorFillInsert20_C06225, mugen-1, eigou-1, eigou-2). The expected element sequence is built with
// an ordinary array model of fill-insert; the allocator state after a reallocation is compared with C00022 then C00024 run alone.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t155.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;
    using ::t127test::Range;
    using ::t127test::grab;
    using ::t127test::restore;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kBlock = 0x00a00000u, kBlockSize = 0x10000u, kValue = 0x00910000u, kName = 0x00920000u;
        using Element = std::array<uint32_t, 5>;
        Element element(uint32_t tag) { return {tag, tag + 1u, ~tag, 0x3f800000u + tag, tag * 3u}; }
        void put(uint32_t at, const Element &e)
        {
            for (uint32_t i = 0; i < 5u; ++i)
                put32(at + 4u * i, e[i]);
        }
        Element get(uint32_t at) { return {get32(at), get32(at + 4u), get32(at + 8u), get32(at + 12u), get32(at + 16u)}; }

        std::vector<Range> heapRanges() { return {{kData_Heap_C06225_t155 - 0xA0u, 0x140u}}; }

        // size elements of capacity `capacity`, value count inserted before index `pos`; aliasIndex >= 0 takes the value from the vector
        void insertCase(uint32_t size, uint32_t capacity, uint32_t pos, uint64_t count, int aliasIndex, bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            seedHeap(kData_Heap_C06225_t155, kBlock, kBlockSize);
            put32(kData_Ptr_C06225_Name_t155, kName);
            uint32_t begin = 0u;
            env.prepare();
            if (capacity != 0u)
                begin = C00022(gptr<void>(kData_Heap_C06225_t155), capacity * 20u, 0x10u, gptr<const char>(kName),
                               gptr<const char>(kData_Str_C06225_File_t155), 1u)
                            .addr;
            GA2T_CHECK(capacity == 0u || begin != 0u);
            std::vector<Element> model;
            for (uint32_t i = 0; i < capacity; ++i)
                put(begin + 20u * i, element(0x1000u + 0x10u * i));
            for (uint32_t i = 0; i < size; ++i)
                model.push_back(element(0x1000u + 0x10u * i));
            put32(kSelf, 0x5a5a5a5au);
            put32(kSelf + 4u, begin);
            put32(kSelf + 8u, begin + 20u * size);
            put32(kSelf + 0xCu, begin + 20u * capacity);
            const uint32_t valueAt = aliasIndex < 0 ? kValue : begin + 20u * static_cast<uint32_t>(aliasIndex);
            put(kValue, element(0x777000u));
            const Element value = get(valueAt);

            const bool grows = static_cast<uint64_t>(capacity - size) < count;
            const uint32_t low = static_cast<uint32_t>(count);
            const uint32_t length = size + (size < count ? low : size);
            const std::vector<Range> rs = heapRanges();
            const std::vector<Range> blockRange = {{kBlock, kBlockSize}};
            const std::vector<uint8_t> heapStart = grab(rs), blockStart = grab(blockRange);
            uint32_t wantBlock = begin;
            std::vector<uint8_t> wantHeap = heapStart;
            if (count != 0u && grows)
            {
                env.prepare();
                wantBlock = length == 0u ? 0u
                                         : C00022(gptr<void>(kData_Heap_C06225_t155), length * 20u, 0x10u, gptr<const char>(kName),
                                                  gptr<const char>(kData_Str_C06225_File_t155), 0x7Bu)
                                               .addr;
                GA2T_CHECK(length == 0u || wantBlock != 0u);
                if (begin != 0u)
                    (void)C00024(gptr<void>(kData_Heap_C06225_t155), gptr<void>(begin), kData_Str_C06225_File_t155, 0x86u);
                wantHeap = grab(rs);
                restore(rs, heapStart);
                restore(blockRange, blockStart);
            }
            if (count != 0u)
                model.insert(model.begin() + pos, low, value);

            env.prepare();
            invoke<&Common_VectorFillInsert20_C06225>(env, guest, kAddr_Common_VectorFillInsert20_C06225, gptr<void>(kSelf),
                                                      gptr<void>(begin + 20u * pos), count, gptr<const void>(valueAt));
            const uint32_t newBegin = get32(kSelf + 4u);
            const uint32_t newFinish = get32(kSelf + 8u);
            GA2T_CHECK(newBegin == wantBlock);
            GA2T_CHECK(newFinish == wantBlock + 20u * static_cast<uint32_t>(model.size()));
            const uint32_t wantCapacity = count != 0u && grows ? wantBlock + 20u * length : begin + 20u * capacity;
            GA2T_CHECK(get32(kSelf + 0xCu) == wantCapacity);
            for (size_t i = 0; i < model.size(); ++i)
                GA2T_CHECK(get(newBegin + 20u * static_cast<uint32_t>(i)) == model[i]);
            if (count != 0u && !grows)
                for (uint32_t i = static_cast<uint32_t>(model.size()); i < capacity; ++i)
                    GA2T_CHECK(get(begin + 20u * i) == element(0x1000u + 0x10u * i));
            GA2T_CHECK(grab(rs) == wantHeap);
            GA2T_CHECK(get32(kSelf) == 0x5a5a5a5au);
            GA2T_CHECK(get64(kStack - 0x50u) == pattern(16) && get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(static_cast<uint32_t>(get32(kStack - 0x90u)) == low);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW155VectorInsert20()
    {
        EnvGuard guard;
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            insertCase(4u, 8u, 1u, 0u, -1, guest);   // nothing
            insertCase(6u, 12u, 1u, 2u, -1, guest);  // fewer than the elements after pos
            insertCase(6u, 12u, 0u, 3u, 1, guest);   // value taken from the vector itself
            insertCase(6u, 12u, 4u, 2u, -1, guest);  // exactly the elements after pos
            insertCase(6u, 12u, 4u, 5u, 4, guest);   // more than the elements after pos
            insertCase(6u, 12u, 6u, 3u, -1, guest);  // at the end
            insertCase(6u, 8u, 2u, 2u, -1, guest);   // exactly the free capacity
            insertCase(6u, 8u, 2u, 3u, -1, guest);   // one more: reallocation, size + size
            insertCase(3u, 3u, 1u, 7u, 2, guest);    // reallocation, size + count
            insertCase(0u, 0u, 0u, 4u, -1, guest);   // empty vector without a block
            insertCase(4u, 8u, 2u, 0x100000000ull, -1, guest); // the whole register: low word 0, still a reallocation
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW155VectorInsert20);
}
GA2_END_DISC_NS
#endif
