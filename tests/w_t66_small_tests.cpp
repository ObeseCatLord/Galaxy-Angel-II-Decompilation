// Art-free tests of the wave t66 small natives (compiled once per disc): the heap block carve (C00010), the image pixel getter and
// setter (C00982, C00983), the record fill (C06197), the word getter (C07339) and the fde merge (C05554). Expected values are worked
// out from the instruction listings (dossiers) by models written in this file in a different shape from the natives.
#include "ga2gen.h"

#include "test_support.h"

#include <cstdint>
#include <algorithm>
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
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        void putWord(std::vector<uint8_t> &image, uint32_t base, uint32_t offset, uint32_t v) { std::memcpy(&image[offset - base], &v, 4); }
    }

    // ------------------------------------------------------------------------------------------------ C00010
    namespace
    {
        constexpr uint32_t kHeap = 0x00c00000u, kHeapSpan = 0x3000u;
        void setupHeap(uint32_t limit, uint32_t w8, uint32_t endOffset)
        {
            std::memset(mem(kHeap), 0x5a, kHeapSpan);
            W32(kHeap + 0, 0x11111111u);
            W32(kHeap + 4, limit);
            W32(kHeap + 8, w8);
            W32(kHeap + 0xC, endOffset);
        }
        // the model in signed 64 bit arithmetic; returns the block (0 when it declines)
        uint32_t modelCarve(std::vector<uint8_t> &img, uint64_t size)
        {
            auto rd = [&](uint32_t a) { uint32_t v; std::memcpy(&v, &img[a - kHeap], 4); return v; };
            auto wr = [&](uint32_t a, uint32_t v) { std::memcpy(&img[a - kHeap], &v, 4); };
            const int64_t limit = static_cast<int32_t>(rd(kHeap + 4));
            if (!(size < static_cast<uint64_t>(limit)))
                return 0u;
            const int64_t rounded = (static_cast<int64_t>(size & 0xffffffffu) + 15) / 16 * 16;
            const int64_t first = rd(kHeap + 8) & 0xfffff0;
            const int64_t endOffset = rd(kHeap + 0xC);
            const int64_t start = static_cast<int64_t>(kHeap) + first + 0x10;
            const int64_t tail = static_cast<int64_t>(kHeap) + endOffset + 0x10;
            const int64_t block = start + rounded;
            const uint32_t room = static_cast<uint32_t>(tail - start);
            if (room < static_cast<uint32_t>(rounded + 0x20))
                return 0u;
            const uint32_t offset = static_cast<uint32_t>(block - kHeap - 0x10);
            wr(static_cast<uint32_t>(block), offset);
            wr(static_cast<uint32_t>(block) + 8, 3u);
            wr(static_cast<uint32_t>(block) + 0xC, endOffset - offset - 0x10u);
            wr(kHeap + 0xC, offset);
            wr(kHeap + 4, static_cast<uint32_t>(size));
            if (first != 0)
                std::memmove(&img[static_cast<uint32_t>(kHeap + first) - kHeap], &img[0], 16);
            wr(static_cast<uint32_t>(tail), rd(static_cast<uint32_t>(block) + 0xC));
            return static_cast<uint32_t>(block);
        }
    }

    int runW66HeapCarve()
    {
        installArena();
        const int before = counters().failures;
        // a hand worked case: header word 0xAB000040, end offset 0x800, size 0x35 -> rounded 0x40, block at heap + 0x90
        setupHeap(0x1000u, 0xAB000040u, 0x800u);
        GA2T_CHECK(Common_HeapCarveBlock_C00010(gptr<void>(kHeap), 0x35u).addr == kHeap + 0x90u);
        GA2T_CHECK(R32(kHeap + 0x90) == 0x80u && R32(kHeap + 0x98) == 3u && R32(kHeap + 0x9C) == 0x770u && R32(kHeap + 0x94) == 0x5a5a5a5au);
        GA2T_CHECK(R32(kHeap + 4) == 0x35u && R32(kHeap + 0xC) == 0x80u && R32(kHeap + 8) == 0xAB000040u && R32(kHeap) == 0x11111111u);
        GA2T_CHECK(R32(kHeap + 0x40) == 0x11111111u && R32(kHeap + 0x44) == 0x35u && R32(kHeap + 0x48) == 0xAB000040u && R32(kHeap + 0x4C) == 0x80u);
        GA2T_CHECK(R32(kHeap + 0x810) == 0x770u);
        // no header word (the low 24 bits are 0): no copy; block at heap + 0x50
        setupHeap(0x1000u, 0xAB000000u, 0x800u);
        auto start = snap(kHeap, kHeapSpan);
        GA2T_CHECK(Common_HeapCarveBlock_C00010(gptr<void>(kHeap), 0x35u).addr == kHeap + 0x50u);
        GA2T_CHECK(R32(kHeap + 0x50) == 0x40u && R32(kHeap + 0x58) == 3u && R32(kHeap + 0x5C) == 0x7B0u && R32(kHeap + 0x810) == 0x7B0u);
        GA2T_CHECK(R32(kHeap + 0xC) == 0x40u && R32(kHeap + 4) == 0x35u);
        {
            auto expected = start;
            putWord(expected, kHeap, kHeap + 0x50, 0x40u);
            putWord(expected, kHeap, kHeap + 0x58, 3u);
            putWord(expected, kHeap, kHeap + 0x5C, 0x7B0u);
            putWord(expected, kHeap, kHeap + 0xC, 0x40u);
            putWord(expected, kHeap, kHeap + 4, 0x35u);
            putWord(expected, kHeap, kHeap + 0x810, 0x7B0u);
            GA2T_CHECK(snap(kHeap, kHeapSpan) == expected);
        }
        // declines: size not below the word (equal), a whole register with upper bits, room one block short
        struct Decline
        {
            uint64_t size;
            uint32_t limit;
        };
        for (const Decline &d : {Decline{0x1000u, 0x1000u}, Decline{0x1001u, 0x1000u}, Decline{0x100000035ull, 0x1000u},
                                 Decline{0xffffffff00000035ull, 0x1000u}, Decline{0x7A1u, 0x1000u}})
        {
            setupHeap(d.limit, 0xAB000040u, 0x800u);
            start = snap(kHeap, kHeapSpan);
            GA2T_CHECK(Common_HeapCarveBlock_C00010(gptr<void>(kHeap), d.size).addr == 0u);
            GA2T_CHECK(snap(kHeap, kHeapSpan) == start);
        }
        // the room exactly the needed size: carved (0x79f rounds to 0x7a0, needed 0x7c0, room 0x7c0)
        setupHeap(0x1000u, 0xAB000040u, 0x800u);
        GA2T_CHECK(Common_HeapCarveBlock_C00010(gptr<void>(kHeap), 0x79Fu).addr == kHeap + 0x50u + 0x7A0u);
        // the models: sizes, limits, header words and end offsets (a negative room is a huge unsigned number: carved)
        for (uint32_t limit : {0x1000u, 0x80000000u, 0x7ffffff0u})
            for (uint32_t w8 : {0xAB000040u, 0x00000000u, 0x12000010u, 0x01000FF0u})
                for (uint32_t endOffset : {0x800u, 0x10u, 0x40u, 0xFF0u, 0x7C0u})
                    for (uint64_t size : {0ull, 1ull, 0x10ull, 0x35ull, 0x79Full, 0x7A0ull, 0x7B1ull, 0xFFFull, 0x1000ull, 0x100000010ull})
                    {
                        setupHeap(limit, w8, endOffset);
                        auto img = snap(kHeap, kHeapSpan);
                        const uint32_t expectedBlock = modelCarve(img, size);
                        GA2T_CHECK(Common_HeapCarveBlock_C00010(gptr<void>(kHeap), size).addr == expectedBlock);
                        GA2T_CHECK(snap(kHeap, kHeapSpan) == img);
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW66HeapCarve);

    // ------------------------------------------------------------------------------------------------ C00982, C00983
    namespace
    {
        constexpr uint32_t kImg = 0x00c10000u, kPix = 0x00c11000u, kPixSpan = 0x200u;
        constexpr int32_t kWidth = 5, kHeight = 4;
        void setupImage(uint32_t format)
        {
            W32(kImg + 0, kPix);
            W32(kImg + 4, format);
            W32(kImg + 8, static_cast<uint32_t>(kWidth));
            W32(kImg + 0xC, static_cast<uint32_t>(kHeight));
            for (uint32_t i = 0; i < kPixSpan; ++i)
                *mem(kPix + i) = static_cast<uint8_t>(i * 7u + 3u);
        }
        const uint32_t kFormats[] = {0u, 1u, 2u, 3u, 0x12u, 0x13u, 0x14u, 0x15u, 0x80u, 0xFDu, 0xFEu, 0xFFu, 0x100u, 0xFFFFFFFFu, 0x80000000u, 0x7FFFFFFFu};
        const int64_t kXs[] = {0, 1, 4, 5, 6, -1, -5, 0x100000000ll, 0x100000001ll, -0x100000000ll, 0x7fffffffffffffffll, INT64_MIN};
        const int64_t kYs[] = {0, 1, 3, 4, 5, -1, 0x100000000ll, 0x100000002ll, -0x100000000ll, INT64_MIN, 0x7fffffffffffffffll};
    }

    int runW66ImagePixels()
    {
        installArena();
        const int before = counters().failures;
        for (uint32_t format : kFormats)
            for (int64_t x : kXs)
                for (int64_t y : kYs)
                {
                    setupImage(format);
                    const bool inRange = x >= 0 && x < kWidth && y >= 0 && y < kHeight;
                    const uint32_t index = static_cast<uint32_t>(y * kWidth + x);
                    uint32_t expected;
                    if (!inRange)
                        expected = format < 2u ? 0x80000000u : 0u;
                    else if (format == 0u || format == 0xFEu)
                        expected = R32(kPix + index * 4u);
                    else if (format == 1u)
                        expected = (*mem(kPix + index * 3u) | (*mem(kPix + index * 3u + 1u) << 8) | (*mem(kPix + index * 3u + 2u) << 16)) | 0x80000000u;
                    else if (format == 0x13u || format == 0xFFu)
                        expected = *mem(kPix + index);
                    else
                        expected = 0u;
                    GA2T_CHECK(Common_GetImagePixel_C00982(gptr<void>(kImg), x, y) == expected);
                    // the setter: the same pixel, the value 0xA1B2C3D4
                    setupImage(format);
                    auto image = snap(kPix, kPixSpan);
                    const uint32_t value = 0xA1B2C3D4u;
                    if (inRange)
                    {
                        if (format == 0u || format == 0xFEu)
                            std::memcpy(&image[index * 4u], &value, 4);
                        else if (format == 1u)
                        {
                            image[index * 3u] = 0xD4;
                            image[index * 3u + 1u] = 0xC3;
                            image[index * 3u + 2u] = 0xB2;
                        }
                        else if (format == 0x13u)
                            image[index] = 0xD4;
                        else if (format == 0xFFu)
                            image[index] = 0x04;
                    }
                    Common_SetImagePixel_C00983(gptr<void>(kImg), x, y, value);
                    GA2T_CHECK(snap(kPix, kPixSpan) == image);
                    GA2T_CHECK(R32(kImg) == kPix && R32(kImg + 4) == format);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW66ImagePixels);

    // ------------------------------------------------------------------------------------------------ C06197
    int runW66FillRecords()
    {
        installArena();
        const int before = counters().failures;
        constexpr uint32_t kRec = 0x00c20000u, kDst = 0x00c30000u, kSpan = 0x1000u;
        // the record: 0x11c bytes at an aligned and at an unaligned address; the destination likewise
        for (uint32_t recOff : {0u, 4u, 1u})
            for (uint32_t dstOff : {0u, 8u, 3u})
                for (uint32_t count : {0u, 1u, 2u, 3u})
                {
                    for (uint32_t i = 0; i < kSpan; ++i)
                    {
                        *mem(kRec + i) = static_cast<uint8_t>(i * 13u + 5u);
                        *mem(kDst + i) = 0xCC;
                    }
                    const auto recBefore = snap(kRec, 0x200);
                    const uint32_t record = kRec + recOff, first = kDst + dstOff, last = first + 0x11Cu * count;
                    auto expected = snap(kDst, kSpan);
                    for (uint32_t c = 0; c < count; ++c)
                        std::memcpy(&expected[dstOff + 0x11Cu * c], mem(record), 0x11C);
                    Common_FillRecords11C_C06197(first, last, gptr<const void>(record));
                    GA2T_CHECK(snap(kDst, kSpan) == expected);
                    GA2T_CHECK(snap(kRec, 0x200) == recBefore);
                }
        // the cursors are whole registers: a first with upper bits is not equal to last, the loop steps it to the canonical value
        {
            for (uint32_t i = 0; i < kSpan; ++i)
            {
                *mem(kRec + i) = static_cast<uint8_t>(i * 3u + 1u);
                *mem(kDst + i) = 0xCC;
            }
            auto expected = snap(kDst, kSpan);
            for (uint32_t c = 0; c < 2; ++c)
                std::memcpy(&expected[0x11Cu * c], mem(kRec), 0x11C);
            Common_FillRecords11C_C06197(kDst | (1ull << 40), kDst + 2u * 0x11Cu, gptr<const void>(kRec));
            GA2T_CHECK(snap(kDst, kSpan) == expected);
            // equal cursors: nothing
            for (uint32_t i = 0; i < kSpan; ++i)
                *mem(kDst + i) = 0xCC;
            auto idle = snap(kDst, kSpan);
            Common_FillRecords11C_C06197(kDst, kDst, gptr<const void>(kRec));
            GA2T_CHECK(snap(kDst, kSpan) == idle);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW66FillRecords);

    // ------------------------------------------------------------------------------------------------ C07339
    int runW66WordGetter()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        installArena();
        constexpr uint32_t kObj = 0x00c40000u;
        for (uint32_t v : {0u, 1u, 0x80000000u, 0xdeadbeefu, 0xffffffffu})
        {
            W32(kObj + 0xA8C, v);
            W32(kObj + 0xA88, 0x11111111u);
            W32(kObj + 0xA90, 0x22222222u);
            GA2T_CHECK(Game_GetWordA8C_C07339(gptr<const void>(kObj)) == v);
        }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW66WordGetter);

    // ------------------------------------------------------------------------------------------------ C05554
    namespace
    {
        constexpr uint32_t kVec1 = 0x00c50000u, kVec2 = 0x00c50010u, kArr1 = 0x00c51000u, kArr2 = 0x00c52000u, kNodes = 0x00c53000u;
        // entries are nodes of 0x20 bytes: +0 the tag, +8 the key
        void build(const std::vector<uint32_t> &keys1, const std::vector<uint32_t> &keys2, std::vector<uint32_t> &nodes1, std::vector<uint32_t> &nodes2)
        {
            std::memset(mem(kArr1), 0xEE, 0x400);
            std::memset(mem(kArr2), 0xEE, 0x400);
            uint32_t next = 0;
            auto node = [&](uint32_t key) {
                const uint32_t n = kNodes + 0x20u * next++;
                W32(n, 0x1000u + next);
                W32(n + 8, key);
                return n;
            };
            nodes1.clear();
            nodes2.clear();
            for (uint32_t k : keys1)
                nodes1.push_back(node(k));
            for (uint32_t k : keys2)
                nodes2.push_back(node(k));
            W32(kVec1, kArr1);
            W32(kVec1 + 4, static_cast<uint32_t>(nodes1.size()));
            W32(kVec2, kArr2);
            W32(kVec2 + 4, static_cast<uint32_t>(nodes2.size()));
            for (size_t i = 0; i < nodes1.size(); ++i)
                W32(kArr1 + 4 * i, nodes1[i]);
            for (size_t i = 0; i < nodes2.size(); ++i)
                W32(kArr2 + 4 * i, nodes2[i]);
        }
        // forward merge: the second vector's element goes first only when the first's key minus its key is positive (32 bit)
        std::vector<uint32_t> forwardMerge(const std::vector<uint32_t> &a, const std::vector<uint32_t> &b, const std::vector<uint32_t> &keysA,
                                           const std::vector<uint32_t> &keysB)
        {
            std::vector<uint32_t> out;
            size_t i = 0, j = 0;
            while (i < a.size() || j < b.size())
            {
                if (j == b.size())
                    out.push_back(a[i++]);
                else if (i == a.size())
                    out.push_back(b[j++]);
                else if (static_cast<int32_t>(keysA[i] - keysB[j]) > 0)
                    out.push_back(b[j++]);
                else
                    out.push_back(a[i++]);
            }
            return out;
        }
        void runMerge(const std::vector<uint32_t> &keys1, const std::vector<uint32_t> &keys2, bool compareWithModel)
        {
            std::vector<uint32_t> n1, n2;
            build(keys1, keys2, n1, n2);
            const auto second = snap(kVec2, 8);
            const auto arr2 = snap(kArr2, 0x400);
            Libgcc_fde_merge(gptr<void>(kVec1), gptr<void>(kVec2));
            GA2T_CHECK(R32(kVec1) == kArr1);
            GA2T_CHECK(R32(kVec1 + 4) == keys1.size() + keys2.size());
            GA2T_CHECK(snap(kVec2, 8) == second && snap(kArr2, 0x400) == arr2);
            if (compareWithModel)
            {
                const auto expected = forwardMerge(n1, n2, keys1, keys2);
                for (size_t i = 0; i < expected.size(); ++i)
                    GA2T_CHECK(R32(kArr1 + 4 * i) == expected[i]);
                GA2T_CHECK(R32(kArr1 + 4 * expected.size()) == 0xEEEEEEEEu);
            }
        }
    }

    int runW66FdeMerge()
    {
        installArena();
        const int before = counters().failures;
        // hand worked: v1 keys 10 30 50, v2 keys 20 30 60 -> 10 20(v2) 30(v1) 30(v2) 50 60(v2): ties keep the first vector's element first
        {
            std::vector<uint32_t> n1, n2;
            build({10, 30, 50}, {20, 30, 60}, n1, n2);
            Libgcc_fde_merge(gptr<void>(kVec1), gptr<void>(kVec2));
            const uint32_t expected[] = {n1[0], n2[0], n1[1], n2[1], n1[2], n2[2]};
            for (size_t i = 0; i < 6; ++i)
                GA2T_CHECK(R32(kArr1 + 4 * i) == expected[i]);
            GA2T_CHECK(R32(kVec1 + 4) == 6u);
        }
        // empty second vector: nothing is written (the count stays, an untouched sentinel stays)
        {
            std::vector<uint32_t> n1, n2;
            build({1, 2, 3}, {}, n1, n2);
            const auto img = snap(kArr1, 0x400);
            Libgcc_fde_merge(gptr<void>(kVec1), gptr<void>(kVec2));
            GA2T_CHECK(snap(kArr1, 0x400) == img && R32(kVec1 + 4) == 3u);
        }
        // empty first vector: the second is copied
        {
            std::vector<uint32_t> n1, n2;
            build({}, {5, 6, 7}, n1, n2);
            Libgcc_fde_merge(gptr<void>(kVec1), gptr<void>(kVec2));
            for (size_t i = 0; i < 3; ++i)
                GA2T_CHECK(R32(kArr1 + 4 * i) == n2[i]);
            GA2T_CHECK(R32(kVec1 + 4) == 3u);
        }
        // the comparison is the 32 bit signed difference: key 0xfffffff0 minus 0x10 is negative (no move), 0x10 minus 0xfffffff0 positive
        {
            std::vector<uint32_t> n1, n2;
            build({0xFFFFFFF0u}, {0x10u}, n1, n2);
            Libgcc_fde_merge(gptr<void>(kVec1), gptr<void>(kVec2));
            GA2T_CHECK(R32(kArr1) == n1[0] && R32(kArr1 + 4) == n2[0]);
            build({0x10u}, {0xFFFFFFF0u}, n1, n2);
            Libgcc_fde_merge(gptr<void>(kVec1), gptr<void>(kVec2));
            GA2T_CHECK(R32(kArr1) == n2[0] && R32(kArr1 + 4) == n1[0]);
        }
        // random sorted vectors (keys within +-2^30: the difference never wraps)
        Rng rng(66);
        for (uint32_t round = 0; round < 300; ++round)
        {
            std::vector<uint32_t> k1(rng.below(9)), k2(rng.below(9));
            for (auto *k : {&k1, &k2})
            {
                for (auto &v : *k)
                    v = static_cast<uint32_t>(static_cast<int32_t>(rng.below(24)) * 40000000 - 480000000);
                std::sort(k->begin(), k->end(), [](uint32_t a, uint32_t b) { return static_cast<int32_t>(a) < static_cast<int32_t>(b); });
            }
            runMerge(k1, k2, true);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW66FdeMerge);
} // namespace tests
GA2_END_DISC_NS
