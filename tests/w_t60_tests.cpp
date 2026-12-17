// Art-free tests of the t60 natives: C06439 (yaw basis), C05670 (strchr), C05566 (extract_cie_info) and the later groups.
// Expected values come from the instruction listings (independent models written in this file).
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "ga2/ee.h"
#include "test_support.h"
#include "w_t36_support.h"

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
        uint32_t fbits(float f) { uint32_t v; std::memcpy(&v, &f, 4); return v; }
        float bitsf(uint32_t v) { float f; std::memcpy(&f, &v, 4); return f; }
        void begin()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00f00000));
        }
        void putStr(uint32_t a, const char *s) { std::memcpy(mem(a), s, std::strlen(s) + 1); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
    } // namespace

    // C06439: mugen-1, eigou-1, eigou-2
    int runW60YawBasis()
    {
        const int before = counters().failures;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kMat = 0x870u;
#else
        constexpr uint32_t kMat = 0x780u;
#endif
        constexpr uint32_t kObj = 0x00c00000u, kRef = 0x00c10000u;
        const float angles[] = {0.0f, 0.25f, -0.5f, 0.7f, -0.0f, 1.5f};
        for (float angle : angles)
        {
            begin();
            std::memset(mem(kObj), 0x5a, 0x1000);
            const float rows[16] = {1.0f, 0.5f, 0.0f, 0.0f, -0.25f, 1.0f, 2.0f, 0.0f, 0.75f, 0.0f, 1.0f, 0.0f, 3.0f, 4.0f, 5.0f, 1.0f};
            std::memcpy(mem(kObj + kMat), rows, 64);
            std::memcpy(mem(kRef), rows, 64);
            const auto before0 = snap(kObj, 0x1000);
            Game_SetYawBasis_C06439(gptr<void>(kObj), angle);
            // reference: the callees on their own (they are checked elsewhere); the matrix turned in place about Y
            const float s = Libc_sinf(angle), c = Libc_cosf(angle);
            sceVu0RotMatrixY(gptr<float>(kRef), gptr<float>(kRef), angle);
            auto expected = before0;
            const uint32_t sb = fbits(s), cb = fbits(c);
            std::memcpy(&expected[0x1a0], &sb, 4);
            std::memset(&expected[0x1a4], 0, 4);
            std::memcpy(&expected[0x1a8], &cb, 4);
            std::memcpy(&expected[kMat], mem(kRef), 64);
            GA2T_CHECK(snap(kObj, 0x1000) == expected);
            if (angle == 0.0f && fbits(angle) == 0u)
            {
                GA2T_CHECK(R32(kObj + 0x1a0) == 0u && R32(kObj + 0x1a4) == 0u && R32(kObj + 0x1a8) == 0x3f800000u);
            }
        }
        ::ga2::g_env.ctx = nullptr;
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW60YawBasis);

    // C05670: strchr
    int runW60Strchr()
    {
        const int before = counters().failures;
        installArena();
        // the model of the listing's result: first byte that is 0 or equals c & 0xff, returned if it equals c & 0xff
        auto model = [](uint32_t s, int32_t c) -> uint32_t {
            const uint32_t want = static_cast<uint32_t>(c) & 0xffu;
            uint32_t p = s;
            while (*mem(p) != 0 && *mem(p) != want)
                ++p;
            return *mem(p) == want ? p : 0u;
        };
        // fixed cases at every start alignment of a 16 byte quadword
        const uint32_t base = 0x00c20000u;
        for (uint32_t off = 0; off < 32; ++off)
        {
            std::memset(mem(base), 0x41, 0x100);
            putStr(base + off, "hello, world");
            const uint32_t s = base + off;
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), 'h').addr == s);
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), 'o').addr == s + 4);
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), 'w').addr == s + 7);
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), 'd').addr == s + 11);
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), 'z').addr == 0u);
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), 0).addr == s + 12); // the terminator
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), 'A').addr == 0u);   // 0x41 only behind the terminator
            // only the low byte of c counts
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), static_cast<int32_t>(0x12345600u | 'r')).addr == s + 9);
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), static_cast<int32_t>(0xabcdef00u)).addr == s + 12);
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), -1).addr == 0u); // 0xff not present
        }
        // bytes >= 0x80, 0x01 and 0x7f (neighbours of the carry tricks), the character before the terminator
        {
            std::memset(mem(base), 0, 0x100);
            const uint8_t text[] = {0x80, 0x81, 0xff, 0x01, 0x7f, 0xfe, 0x41, 0x00, 0x80, 0x00};
            std::memcpy(mem(base + 3), text, sizeof(text));
            const uint32_t s = base + 3;
            const int32_t cs[] = {0x80, 0x81, 0xff, 0x01, 0x7f, 0xfe, 0x41, 0, 0x02, 0x100, -128, -127, 0x7e};
            for (int32_t c : cs)
                GA2T_CHECK(Libc_strchr(gptr<const char>(s), c).addr == model(s, c));
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), 0x80).addr == s);
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), -2).addr == s + 5);
        }
        // sweep: random strings with the terminator at a random place, random start alignment, targets inside and behind
        Rng rng(60);
        for (int i = 0; i < 4000; ++i)
        {
            const uint32_t s = base + 0x40u + rng.below(48);
            const uint32_t len = rng.below(70);
            for (uint32_t k = 0; k < 0x100; ++k)
            {
                uint32_t r = rng.below(8);
                mem(s)[k] = static_cast<uint8_t>(r == 0 ? 0x80 + rng.below(0x80) : r == 1 ? 0x41 : rng.below(256));
            }
            mem(s)[len] = 0;
            for (uint32_t k = 0; k < len; ++k)
                if (mem(s)[k] == 0)
                    mem(s)[k] = 1u + static_cast<uint8_t>(rng.below(255));
            int32_t c = static_cast<int32_t>(rng.below(4) == 0 ? 0u : rng.below(256) | (rng.below(2) ? rng.next() << 8 : 0u));
            if (rng.below(3) == 0 && len)
                c = (c & ~0xff) | mem(s)[rng.below(len)];
            const auto img = snap(s - 0x40, 0x200);
            GA2T_CHECK(Libc_strchr(gptr<const char>(s), c).addr == model(s, c));
            GA2T_CHECK(snap(s - 0x40, 0x200) == img); // reads only
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW60Strchr);

    namespace
    {
        // independent decoders of the LEB128 forms (value, bytes used)
        uint32_t uleb(uint32_t a, uint32_t &n)
        {
            uint32_t v = 0, shift = 0;
            n = 0;
            for (;;)
            {
                const uint8_t b = *mem(a + n++);
                v |= static_cast<uint32_t>(b & 0x7f) << shift;
                shift += 7;
                if (!(b & 0x80))
                    return v;
            }
        }
        uint32_t sleb(uint32_t a, uint32_t &n)
        {
            uint32_t v = 0, shift = 0;
            n = 0;
            for (;;)
            {
                const uint8_t b = *mem(a + n++);
                v |= static_cast<uint32_t>(b & 0x7f) << shift;
                shift += 7;
                if (!(b & 0x80))
                {
                    if (shift < 32 && (b & 0x40))
                        v |= ~0u << shift;
                    return v;
                }
            }
        }
    } // namespace

    // C05566: extract_cie_info
    int runW60ExtractCieInfo()
    {
        const int before = counters().failures;
        constexpr uint32_t kCie = 0x00c30000u, kCi = 0x00c31000u;
        struct Case { const char *aug; bool eh; bool z; };
        const Case cases[] = {{"", false, false}, {"eh", true, false}, {"zR", false, true}, {"zeh", false, true}, {"z", false, true},
                              {"abc", false, false}, {"e", false, false}, {"ehz", false, false}, {"Z", false, false}};
        for (uint32_t start : {0x00c30040u, 0x00c30041u, 0x00c30042u, 0x00c30043u})
            for (const Case &cs : cases)
                for (int variant = 0; variant < 3; ++variant)
                {
                    begin();
                    putStr(kData_Str_CieAugEh, "eh");
                    std::memset(mem(kCi), 0xcc, 0x40);
                    // the augmentation string at `start`; the word at cie+4 is chosen so that cie - word + 0xd == start
                    putStr(start, cs.aug);
                    W32(kCie + 4, kCie + 0xdu - start);
                    const uint32_t len = static_cast<uint32_t>(std::strlen(cs.aug));
                    uint32_t p = start + len + 1;
                    if (cs.eh)
                    {
                        const uint8_t eh[4] = {0x11, 0x22, 0x33, 0x44};
                        std::memcpy(mem(p), eh, 4); // unaligned for odd starts
                        p += 4;
                    }
                    // code alignment (uleb), data alignment (sleb), return column byte, then the 'z' length and data
                    static const uint8_t ulebs[3][3] = {{0x01, 0, 0}, {0x81, 0x01, 0}, {0xe5, 0x8e, 0x26}};
                    static const uint8_t slebs[3][3] = {{0x7c, 0, 0}, {0xff, 0x00, 0}, {0x80, 0x80, 0x7f}};
                    const uint8_t *u = ulebs[variant], *sl = slebs[variant];
                    uint32_t q = p;
                    for (unsigned k = 0; k < 3; ++k) { mem(q)[0] = u[k]; ++q; if (!(u[k] & 0x80)) break; }
                    for (unsigned k = 0; k < 3; ++k) { mem(q)[0] = sl[k]; ++q; if (!(sl[k] & 0x80)) break; }
                    mem(q)[0] = static_cast<uint8_t>(0xf0 + variant);
                    const uint32_t raCol = q;
                    ++q;
                    mem(q)[0] = static_cast<uint8_t>(variant == 0 ? 3 : variant == 1 ? 0x85 : 0x90); // z length (uleb)
                    if (variant == 1) mem(q)[1] = 0x01;
                    if (variant == 2) mem(q)[1] = 0x02;
                    const auto ciBefore = snap(kCi, 0x40);
                    const uint32_t result = ::ga2::gptr<const uint8_t>(Libgcc_ExtractCieInfo_C05566(gptr<const void>(kCie), gptr<void>(kCi))).addr;
                    GA2T_CHECK(R32(kCi) == start);
                    if (!cs.aug[0] || cs.eh || cs.z)
                    {
                        // expected values from the listing's walk
                        uint32_t n1, n2;
                        const uint32_t cA = uleb(p, n1);
                        const uint32_t dA = sleb(p + n1, n2);
                        uint32_t expect = p + n1 + n2;
                        GA2T_CHECK(R32(kCi + 4) == (cs.eh ? 0x44332211u : 0u));
                        GA2T_CHECK(R32(kCi + 8) == cA && R32(kCi + 0xc) == dA);
                        GA2T_CHECK(expect == raCol);
                        GA2T_CHECK(R32(kCi + 0x10) == 0xf0u + static_cast<uint32_t>(variant));
                        expect += 1;
                        if (cs.z)
                        {
                            uint32_t n3;
                            const uint32_t zl = uleb(expect, n3);
                            expect += n3 + zl;
                        }
                        GA2T_CHECK(result == expect);
                        // nothing else of the record changed
                        auto ciAfter = snap(kCi, 0x40);
                        for (uint32_t o : {0u, 4u, 8u, 0xcu, 0x10u})
                            std::memcpy(&ciAfter[o], &ciBefore[o], 4);
                        GA2T_CHECK(ciAfter == ciBefore);
                    }
                    else
                    {
                        GA2T_CHECK(result == 0u);
                        auto ciAfter = snap(kCi, 0x40);
                        std::memcpy(&ciAfter[0], &ciBefore[0], 4);
                        GA2T_CHECK(ciAfter == ciBefore); // only +0 was written
                    }
                    ::ga2::g_env.ctx = nullptr;
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW60ExtractCieInfo);

    // ------------------------------------------------------------------------------------------------------------------
    // Groups with the real heap (C00022): the world is a seeded default heap, a source area and a destination area. The expected
    // image is made by an independent model run on the same start state (it allocates with C00022 in the order the listing
    // allocates); the native then runs from the restored start state and must leave the same image and result.
    namespace
    {
        constexpr uint32_t kBlock = 0x00a00000u, kBlockSize = 0x8000u;
        constexpr uint32_t kHeapLow = kData_Heap_Default - 0xa0u;
        constexpr uint32_t kSrcArea = 0x00c40000u, kDstArea = 0x00c50000u;

        struct Region { uint32_t at, size; };
        const std::vector<Region> kWorld = {{kHeapLow, 0x100}, {kBlock, kBlockSize + 0x20u}, {kSrcArea, 0x1000}, {kDstArea, 0x1000}, {0, 0x800}};

        void freshWorld()
        {
            begin();
            ::t36test::seedHeap(kData_Heap_Default, kBlock, kBlockSize);
        }
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> v;
            for (const Region &r : kWorld)
                v.insert(v.end(), mem(r.at), mem(r.at) + r.size);
            return v;
        }
        void restore(const std::vector<uint8_t> &data)
        {
            size_t pos = 0;
            for (const Region &r : kWorld)
            {
                std::memcpy(mem(r.at), data.data() + pos, r.size);
                pos += r.size;
            }
        }
        uint64_t widen64(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        struct VecKind
        {
            uint32_t elemSize, labelWord, file;
        };
        uint32_t allocateFor(const VecKind &k, uint32_t bytes)
        {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(R32(k.labelWord)), gptr<const char>(k.file), 0x7bu).addr;
        }
        // source vector headers at kSrcArea, their element blocks from the heap (counts of elements; 0 = empty without a block)
        void buildSources(const VecKind &k, const std::vector<uint32_t> &counts, Rng &rng)
        {
            for (size_t i = 0; i < counts.size(); ++i)
            {
                const uint32_t h = kSrcArea + 0x10u * static_cast<uint32_t>(i);
                uint32_t block = 0;
                if (counts[i])
                {
                    block = allocateFor(k, counts[i] * k.elemSize + 0x20u);
                    for (uint32_t b = 0; b < counts[i] * k.elemSize; ++b)
                        *mem(block + b) = static_cast<uint8_t>(rng.next());
                }
                W32(h + 0, 0x1000u + static_cast<uint32_t>(i));
                W32(h + 4, block);
                W32(h + 8, block + counts[i] * k.elemSize);
                W32(h + 0xc, block + counts[i] * k.elemSize + 0x20u);
            }
        }
        // the listing's construction of one destination header from a source header, in an independent form
        void modelHeader(const VecKind &k, uint32_t d, uint32_t s)
        {
            const uint32_t bytes = R32(s + 8) - R32(s + 4);
            uint32_t block = 0;
            if (bytes != 0)
                block = allocateFor(k, bytes);
            if (block)
                std::memmove(mem(block), mem(R32(s + 4)), bytes);
            W32(d + 4, block);
            W32(d + 8, block + bytes);
            W32(d + 0xc, block + bytes);
        }
        // returns the destination after the range, as the register the listing leaves
        uint64_t modelCopyRange(const VecKind &k, uint32_t first, uint32_t last, uint64_t dest)
        {
            for (uint32_t s = first; s != last; s += 0x10u)
            {
                if (dest != 0)
                    modelHeader(k, static_cast<uint32_t>(dest), s);
                dest = widen64(static_cast<uint32_t>(dest) + 0x10u);
            }
            return dest;
        }
        uint64_t modelFill(const VecKind &k, uint64_t dest, uint32_t count, uint32_t src)
        {
            for (uint32_t i = 0; i < count; ++i)
            {
                if (dest != 0)
                    modelHeader(k, static_cast<uint32_t>(dest), src);
                dest = widen64(static_cast<uint32_t>(dest) + 0x10u);
            }
            return dest;
        }

        template <class Native, class Model>
        void checkAgainstModel(Native native, Model model)
        {
            const auto start = image();
            const uint64_t expected = model();
            const auto expectedImage = image();
            restore(start);
            const uint64_t got = native();
            GA2T_CHECK(got == expected);
            GA2T_CHECK(image() == expectedImage);
        }

        template <class CopyFn, class FillFn>
        void runVectorKind(const VecKind &k, CopyFn copyFn, FillFn fillFn, uint32_t seed)
        {
            const std::vector<std::vector<uint32_t>> cases = {{3}, {1}, {0}, {2, 5, 0, 1}, {4, 4}, {7}};
            for (const auto &counts : cases)
                for (uint64_t dest : {static_cast<uint64_t>(kDstArea), static_cast<uint64_t>(0), static_cast<uint64_t>(1) << 32,
                                      (static_cast<uint64_t>(0x77) << 32) | kDstArea})
                {
                    freshWorld();
                    Rng rng(seed + static_cast<uint32_t>(counts.size()) * 7u);
                    buildSources(k, counts, rng);
                    const uint32_t first = kSrcArea, last = kSrcArea + 0x10u * static_cast<uint32_t>(counts.size());
                    checkAgainstModel([&] { return copyFn(first, last, dest); }, [&] { return modelCopyRange(k, first, last, dest); });
                    for (uint32_t pick = 0; pick < counts.size(); pick += 2)
                    {
                        const uint32_t n = 3u;
                        freshWorld();
                        Rng rng2(seed + 99u);
                        buildSources(k, counts, rng2);
                        const uint32_t src = kSrcArea + 0x10u * pick;
                        checkAgainstModel([&] { return fillFn(dest, n, src); }, [&] { return modelFill(k, dest, n, src); });
                    }
                }
            // empty range and zero count return the destination register unchanged
            freshWorld();
            const uint64_t odd = 0xdead00000000abc0ull;
            const auto before = image();
            GA2T_CHECK(copyFn(kSrcArea, kSrcArea, odd) == odd);
            GA2T_CHECK(fillFn(odd, 0u, kSrcArea) == odd);
            GA2T_CHECK(image() == before);
        }
    } // namespace

    int runW60VectorCopies()
    {
        const int before = counters().failures;
        const VecKind roll = {0x2au, kData_Label_RollTextTag, kData_File_Repalloc_2e6598};
        runVectorKind(
            roll, [&](uint32_t f, uint32_t l, uint64_t d) { return Game_CopyRollTextVectors_C06644(f, l, d); },
            [&](uint64_t d, uint32_t n, uint32_t s) { return Game_FillRollTextVectors_C06645(d, n, gptr<const void>(s)); }, 6644);
#if GA2_DISC_IS(EIGOU_1)
        {
            const VecKind unit = {0x28u, kData_Label_RevivalUnitParamTag, kData_File_Repalloc_2dee68};
            runVectorKind(
                unit, [&](uint32_t f, uint32_t l, uint64_t d) { return Game_CopyRevivalUnitParamVectors_C06340(f, l, d); },
                [&](uint64_t d, uint32_t n, uint32_t s) { // no fill form on this disc: the copy of one header n times
                    uint64_t r = d;
                    for (uint32_t i = 0; i < n; ++i)
                        r = Game_CopyRevivalUnitParamVectors_C06340(s, s + 0x10u, r);
                    return r;
                },
                6340);
        }
#endif
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW60VectorCopies);

    // C06118: the tree copy
    namespace
    {
        constexpr uint32_t kNodeStride = 0x20u;
        uint32_t modelTree(uint32_t src, uint32_t parent)
        {
            auto clone = [&](uint32_t s) {
                const uint32_t n = C00022(gptr<void>(kData_Heap_Default), 0x14u, 0x10u, gptr<const char>(R32(kData_Label_TaskGroupTag)),
                                          gptr<const char>(kData_File_Repalloc_2d8610), 0x7bu)
                                       .addr;
                W32(n + 0, R32(s + 0));
                W32(n + 0x10, R32(s + 0x10));
                W32(n + 8, 0);
                W32(n + 0xc, 0);
                return n;
            };
            const uint32_t top = clone(src);
            W32(top + 4, parent);
            if (R32(src + 0xc))
                W32(top + 0xc, modelTree(R32(src + 0xc), top));
            uint32_t p = top;
            for (uint32_t x = R32(src + 8); x != 0; x = R32(x + 8))
            {
                const uint32_t y = clone(x);
                W32(p + 8, y);
                W32(y + 4, p);
                if (R32(x + 0xc))
                    W32(y + 0xc, modelTree(R32(x + 0xc), y));
                p = y;
            }
            return top;
        }
        // structural equality of two trees (colour, value, shape, parent links)
        bool sameTree(uint32_t a, uint32_t b, uint32_t parentOfB)
        {
            if (!a != !b)
                return false;
            if (!a)
                return true;
            return R32(a) == R32(b) && R32(a + 0x10) == R32(b + 0x10) && R32(b + 4) == parentOfB && sameTree(R32(a + 8), R32(b + 8), b) &&
                   sameTree(R32(a + 0xc), R32(b + 0xc), b);
        }
    } // namespace

    int runW60TreeCopy()
    {
        const int before = counters().failures;
        for (uint32_t nodes : {1u, 2u, 3u, 6u, 11u, 25u})
            for (uint32_t seed = 1; seed <= 4; ++seed)
            {
                freshWorld();
                Rng rng(nodes * 31u + seed);
                for (uint32_t i = 0; i < nodes; ++i)
                {
                    const uint32_t n = kSrcArea + kNodeStride * i;
                    W32(n + 0, rng.below(2));
                    W32(n + 0x10, rng.next());
                    if (i)
                    {
                        // attach below a random earlier node on a free side
                        for (;;)
                        {
                            const uint32_t at = kSrcArea + kNodeStride * rng.below(i);
                            const uint32_t side = rng.below(2) ? 8u : 0xcu;
                            if (R32(at + side) == 0)
                            {
                                W32(at + side, n);
                                W32(n + 4, at);
                                break;
                            }
                        }
                    }
                }
                const uint32_t parent = 0x00c4f000u + seed;
                const auto start = image();
                const uint32_t expectedRoot = modelTree(kSrcArea, parent);
                const auto expectedImage = image();
                restore(start);
                const uint32_t got = Game_CopyTaskGroupTree_C06118(0x1234567800000000ull + seed, gptr<void>(kSrcArea), gptr<void>(parent)).addr;
                GA2T_CHECK(got == expectedRoot);
                GA2T_CHECK(image() == expectedImage);
                GA2T_CHECK(sameTree(kSrcArea, got, parent));
                GA2T_CHECK(got >= kBlock && got < kBlock + kBlockSize);
            }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW60TreeCopy);

    // C06630, C06631, C06632: the records with three CFixString<30> members
    namespace
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBlocks = 6, kW50 = 0x5c, kF[3] = {0x60, 0x90, 0xbc}, kWs[5] = {0x88, 0x8c, 0xb8, 0xe4, 0xe8}, kStride = 0xec;
        constexpr uint32_t kNumWs = 5;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kBlocks = 6, kW50 = 0x5c, kF[3] = {0x60, 0x90, 0xb8}, kWs[5] = {0x88, 0x8c, 0xe0, 0xe4, 0}, kStride = 0xe8;
        constexpr uint32_t kNumWs = 4;
#else
        constexpr uint32_t kBlocks = 5, kW50 = 0x50, kF[3] = {0x54, 0x84, 0xac}, kWs[5] = {0x7c, 0x80, 0xd4, 0xd8, 0}, kStride = 0xdc;
        constexpr uint32_t kNumWs = 4;
#endif
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }

        void fillRecord(uint32_t at, Rng &rng)
        {
            for (uint32_t b = 0; b < kStride; ++b)
                *mem(at + b) = static_cast<uint8_t>(rng.next());
            for (uint32_t f : kF)
            {
                const uint16_t len = static_cast<uint16_t>(rng.below(0x21));
                std::memcpy(mem(at + f + 0x20), &len, 2);
            }
        }
        // the expected destination record (bytes of `dst` that the copy leaves alone stay)
        void modelRecord(uint32_t d, uint32_t s, bool vtable)
        {
            std::memcpy(mem(d), mem(s), 0x14u + 12u * kBlocks); // the five words and the 12 byte pieces
            std::memcpy(mem(d + kW50), mem(s + kW50), 4);
            for (uint32_t f : kF)
            {
                const uint16_t len = R16(s + f + 0x20);
                std::memcpy(mem(d + f), mem(s + f), len + 1u);
                std::memcpy(mem(d + f + 0x20), &len, 2);
                if (vtable)
                    W32(d + f + 0x24, kData_VtblFixString30);
            }
            for (uint32_t i = 0; i < kNumWs; ++i)
                std::memcpy(mem(d + kWs[i]), mem(s + kWs[i]), 4);
        }
        void prepare(uint32_t srcRecords, Rng &rng)
        {
            freshWorld();
            for (uint32_t i = 0; i < srcRecords; ++i)
                fillRecord(kSrcArea + kStride * i, rng);
            for (uint32_t b = 0; b < 0x800; ++b)
                *mem(kDstArea + b) = static_cast<uint8_t>(0xe0 + (b & 0xf));
        }
    } // namespace

    int runW60RecordCopies()
    {
        const int before = counters().failures;
        for (uint32_t n : {0u, 1u, 2u, 4u})
        {
            // C06630: [first, last) in the destination area filled with the record at kSrcArea
            {
                Rng rng(630u + n);
                prepare(1, rng);
                const auto start = image();
                for (uint32_t i = 0; i < n; ++i)
                    modelRecord(kDstArea + kStride * i, kSrcArea, false);
                const auto expected = image();
                restore(start);
                Game_FillRecordRange_C06630(kDstArea, kDstArea + kStride * n, gptr<const void>(kSrcArea));
                GA2T_CHECK(image() == expected);
            }
            // C06631: copy n records to dest (a zero or 1 << 32 dest register: the first entry is skipped or written at 0)
            for (uint64_t dest : {static_cast<uint64_t>(kDstArea), static_cast<uint64_t>(0), static_cast<uint64_t>(1) << 32})
            {
                Rng rng(631u + n);
                prepare(n ? n : 1, rng);
                const auto start = image();
                uint64_t d = dest;
                for (uint32_t i = 0; i < n; ++i)
                {
                    if (d != 0)
                        modelRecord(static_cast<uint32_t>(d), kSrcArea + kStride * i, true);
                    d = widen64(static_cast<uint32_t>(d) + kStride);
                }
                const auto expected = image();
                restore(start);
                const uint64_t got = Game_CopyRecordRange_C06631(kSrcArea, kSrcArea + kStride * n, dest);
                GA2T_CHECK(got == d);
                GA2T_CHECK(image() == expected);
                // C06632: n copies of the first record
                Rng rng2(632u + n);
                prepare(1, rng2);
                const auto start2 = image();
                uint64_t e = dest;
                for (uint32_t i = 0; i < n; ++i)
                {
                    if (e != 0)
                        modelRecord(static_cast<uint32_t>(e), kSrcArea, true);
                    e = widen64(static_cast<uint32_t>(e) + kStride);
                }
                const auto expected2 = image();
                restore(start2);
                const uint64_t got2 = Game_FillRecords_C06632(dest, n, gptr<const void>(kSrcArea));
                GA2T_CHECK(got2 == e);
                GA2T_CHECK(image() == expected2);
            }
        }
        // empty range / zero count: the destination register comes back untouched
        {
            Rng rng(5);
            prepare(1, rng);
            const uint64_t odd = 0xdead00000000abc0ull;
            const auto before0 = image();
            GA2T_CHECK(Game_CopyRecordRange_C06631(kSrcArea, kSrcArea, odd) == odd);
            GA2T_CHECK(Game_FillRecords_C06632(odd, 0u, gptr<const void>(kSrcArea)) == odd);
            GA2T_CHECK(image() == before0);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW60RecordCopies);

    // C06060: float to unsigned 64 bit
    int runW60FixUnsSfDi()
    {
        const int before = counters().failures;
        begin();
        std::vector<float> values = {0.0f, -0.0f, 1.0f, 1.5f, 0.99999994f, 4294967296.0f, 4294967808.0f, 1.0e10f, 3.0e18f, 9.2233715e18f,
                                     9.223372036854775808e18f, 1.5e19f, 1.8446742e19f, 123456789.0f, 16777217.0f, -1.0f, -1e30f, 1e-40f, -1e-40f};
        values.push_back(bitsf(0x5f7fffffu)); // the largest float below 2^64
        values.push_back(bitsf(0x5f000000u)); // 2^63
        values.push_back(bitsf(0x4f800000u)); // 2^32
        values.push_back(bitsf(0x4f7fffffu)); // just below 2^32
        Rng rng(6060);
        for (int i = 0; i < 400; ++i)
        {
            const uint32_t exponent = 100u + rng.below(91); // 2^-27 .. just below 2^64
            const uint32_t sign = rng.below(5) == 0 ? 0x80000000u : 0u;
            values.push_back(bitsf(sign | (exponent << 23) | (rng.next() & 0x7fffffu)));
        }
        for (float x : values)
        {
            const uint64_t expected = x < 0.0f ? 0ull : static_cast<uint64_t>(x);
            GA2T_CHECK(Libgcc_fixunssfdi_C06060(x) == expected);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW60FixUnsSfDi);
}
GA2_END_DISC_NS
