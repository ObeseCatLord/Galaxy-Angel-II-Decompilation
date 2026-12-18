// Art-free test of the 0x2a byte record vector assignment C06642 (src/common/w_t85_vector_assign.cpp), compiled once per disc.
// The model is written as a plain std::vector assignment (what the three listing paths amount to) followed by the heap calls the
// listing makes (C00022 for the new block, C00024 for the old one); the native's run is compared with it byte for byte over the
// heap image (the blocks live in the seeded default heap) and the vector objects.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/field.h"
#include "test_support.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <array>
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
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        using Record = std::array<uint8_t, 42>;
    }

    int runW85AssignRecordVector()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        constexpr uint32_t kDst = 0x00800000u, kSrc = 0x00800040u, kSelfBits = 0x7788000000000000ull >> 32;
        (void)kSelfBits;
        struct Case
        {
            unsigned dstCount, dstCapacity, srcCount, srcCapacity;
        };
        const Case cases[] = {
            {0, 0, 0, 0},   // nothing at all
            {0, 0, 3, 3},   // grows from an empty vector (no old block to release)
            {2, 2, 5, 5},   // capacity too small: new block, old one released
            {3, 3, 3, 3},   // exactly as many records: overwrite
            {5, 8, 2, 2},   // more records than needed: overwrite two, destroy three
            {2, 8, 5, 6},   // fewer records than needed but enough room: overwrite two, copy three behind them
            {0, 4, 3, 3},   // empty but with room: all three copied behind
            {4, 4, 0, 0},   // assigning an empty vector: all records destroyed
            {1, 1, 1, 1},
            {6, 6, 7, 9},   // one more than the capacity
            {7, 7, 6, 6},
        };
        Rng rng(0x6642u);
        for (const Case &c : cases)
            for (const unsigned mode : {0u, 1u, 2u})
            {
                // mode 0: assign src to dst; mode 1: dst is passed with upper register bits set; mode 2: self assignment through a
                // register that differs in the upper bits (a different whole register, the same vector)
                std::vector<Record> srcRecords(c.srcCount), dstRecords(c.dstCount);
                for (auto &record : srcRecords)
                    for (auto &b : record)
                        b = static_cast<uint8_t>(rng.next());
                for (auto &record : dstRecords)
                    for (auto &b : record)
                        b = static_cast<uint8_t>(rng.next());
                const auto build = [&]() {
                    env.reseed();
                    std::memset(mem(kDst), 0x77, 0x80);
                    W32(kData_Ptr_2cdbc8_t85, 0u);
                    uint32_t dstBlock = 0, srcBlock = 0;
                    if (c.dstCapacity != 0)
                    {
                        dstBlock = t57env::allocate57(c.dstCapacity * 42u).addr;
                        std::memset(mem(dstBlock), 0x99, c.dstCapacity * 42u);
                        for (unsigned i = 0; i < c.dstCount; ++i)
                            std::memcpy(mem(dstBlock + i * 42u), dstRecords[i].data(), 42);
                    }
                    if (c.srcCapacity != 0)
                    {
                        srcBlock = t57env::allocate57(c.srcCapacity * 42u).addr;
                        for (unsigned i = 0; i < c.srcCount; ++i)
                            std::memcpy(mem(srcBlock + i * 42u), srcRecords[i].data(), 42);
                    }
                    W32(kDst + 4, dstBlock);
                    W32(kDst + 8, dstBlock + c.dstCount * 42u);
                    W32(kDst + 0xC, dstBlock + c.dstCapacity * 42u);
                    W32(kSrc + 4, srcBlock);
                    W32(kSrc + 8, srcBlock + c.srcCount * 42u);
                    W32(kSrc + 0xC, srcBlock + c.srcCapacity * 42u);
                    return std::pair<uint32_t, uint32_t>(dstBlock, srcBlock);
                };
                const uint64_t selfRegister = mode == 1 ? (0x5566000000000000ull | kDst) : kDst;
                const uint64_t otherRegister = mode == 2 ? (0x1234500000000000ull | kDst) : kSrc;
                build();
                const uint64_t result = Common_AssignRecordVector42_C06642(selfRegister, otherRegister);
                const auto nativeHeap = t57env::heapImage57();
                const auto nativeObjects = std::vector<uint8_t>(mem(kDst), mem(kDst) + 0x80);
                GA2T_CHECK(result == selfRegister);

                // the model
                const auto blocks = build();
                if (mode != 2)
                {
                    const unsigned n = c.srcCount;
                    uint32_t begin = blocks.first;
                    uint32_t capacityEnd = R32(kDst + 0xC);
                    if (c.dstCapacity < n)
                    {
                        const uint32_t fresh = n == 0 ? 0u : t57env::allocate57(n * 42u).addr;
                        for (unsigned i = 0; i < n; ++i)
                            std::memcpy(mem(fresh + i * 42u), srcRecords[i].data(), 42);
                        if (blocks.first != 0u)
                            (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(blocks.first), kData_Str_2e6598_t85, 0x86u);
                        begin = fresh;
                        capacityEnd = fresh + n * 42u;
                    }
                    else
                    {
                        for (unsigned i = 0; i < n; ++i)
                            std::memcpy(mem(begin + i * 42u), srcRecords[i].data(), 42);
                    }
                    W32(kDst + 4, begin);
                    W32(kDst + 8, begin + n * 42u);
                    W32(kDst + 0xC, capacityEnd);
                }
                GA2T_CHECK(t57env::heapImage57() == nativeHeap);
                GA2T_CHECK(std::vector<uint8_t>(mem(kDst), mem(kDst) + 0x80) == nativeObjects);
            }
        // the same register: nothing is touched, the register comes back
        {
            env.reseed();
            std::memset(mem(kDst), 0x77, 0x80);
            const auto image = t57env::heapImage57();
            const auto objects = std::vector<uint8_t>(mem(kDst), mem(kDst) + 0x80);
            GA2T_CHECK(Common_AssignRecordVector42_C06642(0x1100000000000000ull | kDst, 0x1100000000000000ull | kDst) ==
                       (0x1100000000000000ull | kDst));
            GA2T_CHECK(t57env::heapImage57() == image);
            GA2T_CHECK(std::vector<uint8_t>(mem(kDst), mem(kDst) + 0x80) == objects);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW85AssignRecordVector);
}
GA2_END_DISC_NS
