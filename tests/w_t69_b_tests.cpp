// Art-free synthetic tests for wave t69, part 2: the routines that reach the default heap (C00413, C00495, C04488, C00733,
// C00027) and the masked scaled length (C00866). The heap routines are checked against the real allocator and the callees'
// own effects: the expected state is that of the listing's callee calls in the listing's order on the restored state; the
// plain facts (fields, return values, what is released) are written out by hand next to it.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t47.h"
#include "ga2/data_addr_wave_t69.h"
#include "w_t57_env.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    using namespace t57env;

    namespace
    {
        uint32_t fbits69(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        void putText(uint32_t at, const std::string &text) { std::memcpy(mem(at), text.c_str(), text.size() + 1); }
        void restoreHeap(const std::vector<uint8_t> &image)
        {
            std::memcpy(mem(kData_Heap_Default - 0x100u), image.data(), 0x300);
            std::memcpy(mem(kBlock57), image.data() + 0x300, kBlockSize57 + 0x40u);
        }
        uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    }

    // C00866
    int runW69MaskedLength()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t object = 0x00d00000u, holder = 0x00d01000u, self = 0x00d03000u, aVector = 0x00d04000u, other = 0x00d07000u;
        struct V4
        {
            float v[4];
        };
        auto putVec = [&](uint32_t at, const V4 &v) {
            for (int i = 0; i < 4; ++i)
                put32(at + 4u * i, fbits69(v.v[i]));
        };
        const V4 a = {{1, 2, 3, 10}}, q = {{1, 2, 3, 20}};
        const V4 bs[] = {{{4, 6, 15, 7}}, {{0.1f, 0.2f, 0.3f, 0.4f}}, {{-3, 8, 1.5f, 100}}};
        const V4 rs[] = {{{1, 2, 3, 3}}, {{0.7f, -0.3f, 0.35f, 0.9f}}, {{5, -2, 1.25f, -3}}};
        const uint32_t floats[] = {0x00000000u, 0x80000000u, 0x3f800000u, 0x40200000u, 0xc0400000u, 0x4e6e6b28u, 0xce6e6b28u, 0x30a8c9d2u,
                                   0x7fc00000u, 0x7f7fffffu, 0xff7fffffu, 0x00000001u, 0x3dcccccdu, 0xbf000000u};
        const uint32_t masks[] = {0xFFFFFFFFu, 0x0000FFFFu, 0x80000001u, 0u, 0x0F0F00FFu};
        for (int i = 0; i < 3; ++i)
            for (const uint32_t fWord : floats)
                for (const uint32_t mask : masks)
                {
                    env.reseed();
                    put32(kData_Ptr_C00866, object);
                    put32(object + 4u, holder);
                    put32(object + 0x1cu, mask);
                    putVec(holder, q);
                    put32(holder + 0x24u, 0u);
                    putVec(holder + 0x10u, rs[i]);
                    putVec(aVector, a);
                    put32(self + 0x10u, aVector);
                    put32(self + 0x24u, 0u);
                    putVec(self + 0x40u, bs[i]);
                    put32(other + 0x1cu, fWord);
                    // the length of B - R over four lanes (the squares are added x, y, z, w), as the t47 test works it out
                    const float dx = bs[i].v[0] - rs[i].v[0], dy = bs[i].v[1] - rs[i].v[1], dz = bs[i].v[2] - rs[i].v[2],
                                dw = bs[i].v[3] - rs[i].v[3];
                    float sum = dx * dx;
                    sum = sum + dy * dy;
                    sum = sum + dz * dz;
                    sum = sum + dw * dw;
                    const float length = std::sqrt(sum);
                    float f;
                    std::memcpy(&f, &fWord, 4);
                    int32_t amount = 0;
                    if (!(f == 0.0f))
                    {
                        const float product = (-length) * f;
                        if (product != product || product >= 2147483648.0f)
                            amount = INT32_MAX;
                        else if (product <= -2147483648.0f)
                            amount = INT32_MIN;
                        else
                            amount = static_cast<int32_t>(product);
                    }
                    const uint32_t expected = static_cast<uint32_t>(amount) & mask;
                    GA2T_CHECK(Common_MaskedNegScaledLength_C00866(gptr<void>(self), gptr<void>(other)) == expected);
                }
        // a hand worked case: B - R = (3, 4, 12, 4): length sqrt(185); f = 1.0 gives -13 (truncated toward zero), and the mask
        // keeps the low byte: 0xf3
        env.reseed();
        put32(kData_Ptr_C00866, object);
        put32(object + 4u, holder);
        put32(object + 0x1cu, 0xFFu);
        putVec(holder, q);
        put32(holder + 0x24u, 0u);
        putVec(holder + 0x10u, rs[0]);
        putVec(aVector, a);
        put32(self + 0x10u, aVector);
        put32(self + 0x24u, 0u);
        putVec(self + 0x40u, bs[0]);
        put32(other + 0x1cu, 0x3f800000u);
        GA2T_CHECK(Common_MaskedNegScaledLength_C00866(gptr<void>(self), gptr<void>(other)) == 0xF3u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69MaskedLength);

    // C00413
    int runW69DisplaylistDtor()
    {
        Env57 env;
        const int before = counters().failures;
        const uint64_t flagsList[] = {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0xFFFFFFFFu, 0x100000000ull, 0x100000001ull, 0xFFFFFFFF00000000ull};
        for (const uint64_t flags : flagsList)
            for (int hasBuffer = 0; hasBuffer < 2; ++hasBuffer)
            {
                env.reseed();
                const uint32_t self = allocate57(0x40).addr;
                const uint32_t buffer = allocate57(0x30).addr;
                std::memset(mem(self), 0x5A, 0x40);
                put32(self + 0x1cu, 0x11111111u);
                put32(self + 0x20u, hasBuffer ? buffer : 0u);
                const auto start = heapImage57();
                const uint64_t result = CDisplaylistObj_vfn_1(gptr<void>(self), flags);
                const auto mine = heapImage57();
                restoreHeap(start);
                put32(self + 0x1cu, kData_Vtbl_CDisplaylistObj_C00413);
                if (hasBuffer)
                    (void)C00060(gptr<void>(buffer));
                put32(self + 0x1cu, kData_Vtbl_CDrawObj_C00413);
                if (flags & 1u)
                    (void)C00060(gptr<void>(self));
                GA2T_CHECK(mine == heapImage57());
                if (!(flags & 1u))
                {
                    GA2T_CHECK(result == kData_Vtbl_CDrawObj_C00413);
                    GA2T_CHECK(get32(self + 0x1cu) == kData_Vtbl_CDrawObj_C00413);
                    GA2T_CHECK(get32(self + 0x20u) == (hasBuffer ? buffer : 0u)); // the pointer word itself is not cleared
                }
                if (hasBuffer || (flags & 1u))
                    GA2T_CHECK(mine != start);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69DisplaylistDtor);

    // C00495
    int runW69AsmSeqDtor()
    {
        Env57 env;
        const int before = counters().failures;
        const uint64_t flagsList[] = {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0xFFFFFFFFu, 0x100000000ull, 0x100000001ull};
        for (const uint64_t flags : flagsList)
            for (int hasBuffer = 0; hasBuffer < 2; ++hasBuffer)
            {
                env.reseed();
                const uint32_t self = allocate57(0x20).addr;
                const uint32_t inner = allocate57(0x20).addr;
                const uint32_t buffer = allocate57(0x40).addr;
                std::memset(mem(self), 0x5A, 0x20);
                std::memset(mem(inner), 0x3C, 0x20);
                put32(self, inner);
                put32(self + 4u, 0x11111111u);
                put32(inner + 4u, hasBuffer ? buffer : 0u);
                const auto start = heapImage57();
                const uint64_t result = CAsmSeqManager_vfn_1(gptr<void>(self), flags);
                const auto mine = heapImage57();
                restoreHeap(start);
                put32(self + 4u, kData_Vtbl_CAsmSeqManager_C00495);
                if (hasBuffer)
                    (void)C00024(gptr<void>(kData_Heap_C00495), gptr<void>(buffer), kData_File_C00495, 0x60u);
                (void)C00060(gptr<void>(get32(self)));
                if (flags & 1u)
                    (void)C00060(gptr<void>(self));
                GA2T_CHECK(mine == heapImage57());
                if (!(flags & 1u))
                {
                    GA2T_CHECK(result == 0u);
                    GA2T_CHECK(get32(self + 4u) == kData_Vtbl_CAsmSeqManager_C00495);
                    GA2T_CHECK(get32(self) == inner);
                }
                GA2T_CHECK(mine != start);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69AsmSeqDtor);

    // C04488
    int runW69StrDup()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t source = 0x00b00000u;
        const std::string texts[] = {"", "a", std::string(15, 'q'), std::string(16, 'r'), std::string(17, 's'), std::string(100, 't') + "u",
                                     "hello world"};
        for (const std::string &text : texts)
        {
            env.reseed();
            putText(source, text);
            put32(kData_Count_C04488, 5u);
            const auto start = heapImage57();
            const uint32_t block = Asn_StrDup_C04488(gptr<const char>(source)).addr;
            const auto mine = heapImage57();
            GA2T_CHECK(block != 0u && block != source);
            GA2T_CHECK(std::memcmp(mem(block), text.c_str(), text.size() + 1) == 0);
            GA2T_CHECK(get32(kData_Count_C04488) == 6u);
            GA2T_CHECK(std::memcmp(mem(source), text.c_str(), text.size() + 1) == 0);
            restoreHeap(start);
            const uint32_t expectedBlock = C00022(gptr<void>(kData_Heap_C04488), text.size() + 1, 0x10u, gptr<const char>(kData_Name_C04488),
                                                  gptr<const char>(kData_File_C04488), 0x22u).addr;
            GA2T_CHECK(expectedBlock == block && (block & 0xFu) == 0u);
            std::memcpy(mem(expectedBlock), text.c_str(), text.size() + 1);
            GA2T_CHECK(mine == heapImage57());
        }
        // two duplicates in a row count twice and land one after the other
        env.reseed();
        putText(source, "twice");
        put32(kData_Count_C04488, 0xFFFFFFFFu);
        const uint32_t first = Asn_StrDup_C04488(gptr<const char>(source)).addr;
        const uint32_t second = Asn_StrDup_C04488(gptr<const char>(source)).addr;
        GA2T_CHECK(first != 0u && second != 0u && first != second && get32(kData_Count_C04488) == 1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69StrDup);

    // C00733
    int runW69InitFileCache()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t heap2 = 0x00c00400u, block2 = 0x00c10000u, size2 = 0x4000u;
        auto images = [&]() {
            std::vector<uint8_t> v = heapImage57();
            const uint8_t *h = mem(heap2 - 0x100u);
            v.insert(v.end(), h, h + 0x300);
            const uint8_t *b = mem(block2);
            v.insert(v.end(), b, b + size2 + 0x40u);
            return v;
        };
        auto restoreAll = [&](const std::vector<uint8_t> &v) {
            restoreHeap(v);
            const size_t used = 0x300 + kBlockSize57 + 0x40u;
            std::memcpy(mem(heap2 - 0x100u), v.data() + used, 0x300);
            std::memcpy(mem(block2), v.data() + used + 0x300, size2 + 0x40u);
        };
        const uint64_t heaps[] = {0u, kData_Heap_Default, heap2, heap2 | 0x100000000ull, 0x100000000ull + kData_Heap_Default, 0xFFFFFFFF00000000ull | heap2};
        const uint64_t sizes[] = {0x100u, 0x230u, 0x1000u};
        for (const uint64_t heapArg : heaps)
            for (const uint64_t size : sizes)
            {
                env.reseed();
                seedHeap(heap2, block2, size2);
                const uint32_t self = allocate57(0x100).addr;
                std::memset(mem(self), 0x5A, 0x100);
                const auto start = images();
                Common_InitFileCache_C00733(gptr<void>(self), size, heapArg);
                const auto mine = images();
                const uint32_t usedHeap = heapArg == 0u ? kData_Heap_Default : static_cast<uint32_t>(heapArg);
                const uint32_t block = get32(self + 0x70u);
                GA2T_CHECK(get32(self + 0x80u) == 0u);
                GA2T_CHECK(get32(self + 0x74u) == usedHeap);
                GA2T_CHECK(get32(self + 0x78u) == self + 0x78u && get32(self + 0x7cu) == self + 0x78u);
                const bool inSecond = usedHeap == heap2;
                if (inSecond)
                    GA2T_CHECK(block >= block2 && block + size <= block2 + size2 + 0x40u);
                else
                    GA2T_CHECK(block >= kBlock57 && block + size <= kBlock57 + kBlockSize57 + 0x40u);
                GA2T_CHECK(get32(self + 0x84u) == 0x5A5A5A5Au); // nothing beyond +0x80
                // the listing's calls in its order on the restored state
                restoreAll(start);
                put32(self + 0x80u, 0u);
                uint64_t reg = heapArg == 0u ? static_cast<uint64_t>(kData_Heap_Default) : heapArg;
                put32(self + 0x74u, static_cast<uint32_t>(reg));
                const gptr<void> expectedBlock = C00022(gptr<void>(static_cast<uint32_t>(reg)), size, 0x10u, gptr<const char>(kData_Name_C00733),
                                                        gptr<const char>(kData_File_C00733), 0x217u);
                put32(self + 0x70u, expectedBlock.addr);
                Common_HeapInit_C00012(gptr<void>(self), expectedBlock.addr, static_cast<uint32_t>(size), kData_Name_C00733);
                put32(self + 0x78u, self + 0x78u);
                put32(self + 0x7cu, self + 0x78u);
                GA2T_CHECK(expectedBlock.addr == block);
                GA2T_CHECK(mine == images());
                GA2T_CHECK(mine != start);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69InitFileCache);

    // C00027
    int runW69HeapShrink()
    {
        Env57 env;
        const int before = counters().failures;
        const uint64_t sizes[] = {0x10u, 0x80u, 0x100u, 0x1F0u, 0x1000u, 0x1FF0u, 0x1FD0u, 0x1FB0u, 0x2000u, 0x3000u, 0u, 0x100000080ull, 0x100000000ull, 0xFFFFFFFF00000080ull};
        const uint32_t flagWords[] = {0u, 1u, 0x80000000u};
        int succeeded = 0, flagMatters = 0;
        for (const int aligned : {0, 1})
            for (const uint64_t size : sizes)
            {
                std::vector<uint8_t> unflagged;
                for (const uint32_t flag : flagWords)
                {
                    // C00005 sweeps long fills through the uncached alias, which the test arena does not map: the debug word is
                    // only set where the carved block is below 0x40 bytes (end offset 0x1ff0 - size - 0x10)
                    if (flag != 0u && !(size == 0x1FD0u || size == 0x1FB0u))
                        continue;
                    env.reseed();
                    const uint32_t payload = allocate57(0x2000).addr;
                    std::memset(mem(payload), 0x5A, 0x2000);
                    // an aligned allocation: the word at -8 holds the distance (low 24 bits) back to the real payload
                    const uint32_t given = aligned ? payload + 0x40u : payload;
                    if (aligned)
                        put32(given - 8u, 0x03000040u);
                    put32(kData_Flag_C00027, flag);
                    const uint32_t blockAddr = payload - 0x10u;
                    // the block header as C00010 reads a heap: size word +4, first block word +8, end offset +0xC
                    put32(blockAddr + 4u, 0x2000u);
                    put32(blockAddr + 8u, 3u);
                    put32(blockAddr + 0xCu, 0x1FF0u);
                    const uint32_t savedSize = get32(blockAddr + 4u);
                    const auto start = heapImage57();
                    Common_HeapShrinkBlock_C00027(gptr<void>(kData_Heap_Default), gptr<void>(given), size);
                    const auto mine = heapImage57();
                    // the listing's calls in its order on the restored state
                    restoreHeap(start);
                    const uint32_t a3 = given - 0x10u;
                    const uint32_t distance = get32(a3 + 8u) & 0x00FFFFF0u;
                    const uint32_t s1 = distance != 0u ? (given - distance) - 0x10u : a3;
                    GA2T_CHECK(s1 == blockAddr);
                    const uint32_t s3 = get32(s1 + 4u);
                    GA2T_CHECK(s3 == savedSize);
                    const uint32_t carved = Common_HeapCarveBlock_C00010(gptr<void>(s1), size).addr;
                    if (carved != 0u)
                    {
                        if (get32(kData_Flag_C00027) != 0u)
                            Game_FillMemoryWithCacheSweep(sext(carved + 0x10u), 0xFFFFFFFFDDDDDDDDull, sext(get32(carved + 0xCu)));
                        Common_SizeTreeInsert(gptr<void>(kData_Heap_Default), gptr<void>(carved));
                        const uint32_t now = get32(s1 + 4u);
                        if (s3 != now)
                            put32(kData_Heap_Default + 0x30u, get32(kData_Heap_Default + 0x30u) - (s3 - now));
                    }
                    GA2T_CHECK(mine == heapImage57());
                    if (carved != 0u)
                    {
                        ++succeeded;
                        GA2T_CHECK(mine != start);
                        GA2T_CHECK(get32(blockAddr + 4u) == static_cast<uint32_t>(size)); // C00010 stores the new size at +4
                        if (flag == 0u)
                            unflagged = mine;
                        else if (!unflagged.empty() && unflagged != mine)
                            ++flagMatters;
                    }
                    else
                        GA2T_CHECK(mine == start);
                }
            }
        GA2T_CHECK(succeeded > 0);
        GA2T_CHECK(flagMatters > 0);
        // sizes at or above the block's own size word, and any size with upper bits, are declined without a change
        env.reseed();
        const uint32_t payload = allocate57(0x2000).addr;
        put32(payload - 0x10u + 4u, 0x2000u);
        put32(payload - 0x10u + 8u, 3u);
        put32(payload - 0x10u + 0xCu, 0x1FF0u);
        const auto start = heapImage57();
        Common_HeapShrinkBlock_C00027(gptr<void>(kData_Heap_Default), gptr<void>(payload), 0x100000080ull);
        GA2T_CHECK(heapImage57() == start);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69HeapShrink);
}
GA2_END_DISC_NS
