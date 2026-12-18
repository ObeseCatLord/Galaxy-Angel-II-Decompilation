// Art-free tests of the wave t99 common natives (compiled once per disc): the link-entry wrappers C00104 / C00108 (flag word in the
// wrapper's own frame, C06105 behind), C00109 (bit 0 of the 0x100 array words, C00110), C00116 (chain count, C06108) and the matrix
// source setter of the keyed entry table object C00892. Expected values are worked out from the instruction listings (dossiers)
// with models written in a different shape from the natives; the callees run for real on the same memory image. The per-disc
// numbers of C00892 are the lui / lw pairs of each listing.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSp99 = 0x00F00000u;
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void beginCtx99()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp99));
            c.pc = 0x00400100u; // not an entry: C++ calls
        }

        // lui / lw pair of the listing of C00892 on this disc (the address of the keyed entry table pointer variable)
        constexpr uint32_t L99(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_KeyedEntryTablePtr == L99(0x2C, -0x5210));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_KeyedEntryTablePtr == L99(0x2D, 0x72F0));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_KeyedEntryTablePtr == L99(0x2C, -0x3710));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_KeyedEntryTablePtr == L99(0x2E, 0x5370));
#else
        static_assert(kData_KeyedEntryTablePtr == L99(0x2E, -0x7C90));
#endif

        // The link entry fixture of C06105 / C06108: the entry idx of the object at +0x30 + 0xc * idx holds the link (object + 0x1c)
        // of the first object of a chain; the link word at +0x1c of an object leads to the next object's +0x1c word (0 ends the
        // chain) and the word at +0x3c is the flag word whose bit 0 C06091 changes.
        constexpr uint32_t kSelf = 0x00640000u, kObjects = 0x00641000u;
        constexpr unsigned kObjectCount = 10;
        struct Chain { uint32_t entry; int objects[3]; };
        // objects 0..7 as in the C06105 test (entries 0, 1, 2, 4, 5), object 8 on entry 0xff, object 9 on entry 0x100
        const Chain kChains[] = {{0, {0, -1, -1}}, {1, {1, 2, -1}}, {2, {3, 4, 5}}, {4, {6, -1, -1}}, {5, {7, -1, -1}},
                                 {0xff, {8, -1, -1}}, {0x100, {9, -1, -1}}};

        void setupLinks(uint32_t sentinel)
        {
            std::memset(mem(kSelf), 0, 0x1000);
            for (unsigned k = 0; k < kObjectCount; ++k)
            {
                W32(kObjects + 0x100u * k + 0x1cu, 0u);
                W32(kObjects + 0x100u * k + 0x3cu, sentinel);
            }
            for (const Chain &c : kChains)
            {
                W32(kSelf + 0x30u + 0xcu * c.entry, kObjects + 0x100u * static_cast<uint32_t>(c.objects[0]) + 0x1cu);
                for (int pos = 0; pos < 3 && c.objects[pos] >= 0; ++pos)
                    if (pos + 1 < 3 && c.objects[pos + 1] >= 0)
                        W32(kObjects + 0x100u * static_cast<uint32_t>(c.objects[pos]) + 0x1cu,
                            kObjects + 0x100u * static_cast<uint32_t>(c.objects[pos + 1]) + 0x1cu);
            }
        }
        // the objects on the entries first .. last - 1 (whole signed registers, the entry index is the low word)
        void markedObjects(int64_t first, int64_t last, bool (&seen)[kObjectCount])
        {
            for (bool &s : seen)
                s = false;
            for (int64_t i = first; i < last; i = static_cast<int32_t>(static_cast<uint32_t>(i) + 1u))
                for (const Chain &c : kChains)
                    if (c.entry == static_cast<uint32_t>(i))
                        for (int pos = 0; pos < 3 && c.objects[pos] >= 0; ++pos)
                            seen[c.objects[pos]] = true;
        }
        // 1 when bit 0 of every flag word is as a flag value of `flag` leaves it on the marked objects, untouched elsewhere
        void checkFlags(const bool (&seen)[kObjectCount], uint32_t sentinel, uint32_t flag)
        {
            for (unsigned k = 0; k < kObjectCount; ++k)
            {
                const uint32_t expected = !seen[k] ? sentinel : (flag != 0u ? (sentinel | 1u) : (sentinel & ~1u));
                GA2T_CHECK(R32(kObjects + 0x100u * k + 0x3cu) == expected);
            }
        }
    } // namespace

    // ---------------------------------------------------------------------------------------------------- C00104
    int runWT99FlagValueToLinkChains()
    {
        const int before = counters().failures;
        struct Case { int64_t first, last; uint32_t value; };
        const Case cases[] = {
            {1, 4, 1u},                                        // entries 1, 2, 3 (3 has no chain)
            {0, 6, 0x80000000u},                               // only bit 31: the word is non-zero, bit 0 of the objects is set
            {2, 3, 0u},                                        // zero clears bit 0
            {3, 3, 1u},                                        // empty range
            {4, 2, 1u},                                        // reversed range
            {(int64_t{1} << 32) | 1, 3, 1u},                   // upper bits set: not below last (a 32 bit compare would run)
            {-(int64_t{1} << 32) + 1, 3, 1u},                  // negative with upper bits: below last, entries 1, 2
            {0, static_cast<int64_t>(0xffffffff00000005ull), 1u}, // negative last with upper bits: empty
            {5, 6, 0xffffffffu},
            {0xfe, 0x101, 2u},                                 // entries 0xfe, 0xff, 0x100 (bit 0 of the value is not what counts)
            {0, 6, 0x100u},                                    // non-zero word, bit 0 clear: still sets bit 0
        };
        for (const Case &k : cases)
        {
            beginCtx99();
            const uint32_t sentinel = k.value != 0u ? 0xf0f0f0f0u : 0xf0f0f0f1u;
            setupLinks(sentinel);
            std::memset(mem(kSp99 - 0x100u), 0x6e, 0x100);
            Common_ApplyFlagValueToLinkChains_C00104(gptr<void>(kSelf), k.value, k.first, k.last);
            bool seen[kObjectCount];
            markedObjects(k.first, k.last, seen);
            checkFlags(seen, sentinel, k.value);
            GA2T_CHECK(R32(kSp99 - 0x20u) == k.value); // the word of the wrapper's own frame (sp + 0 of its 0x20 byte frame)
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29])) == kSp99);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT99FlagValueToLinkChains);

    // ---------------------------------------------------------------------------------------------------- C00108
    int runWT99FlagValueToAllLinkChains()
    {
        const int before = counters().failures;
        for (const uint32_t value : {1u, 0u, 0x80000000u, 0x100u, 0xffffffffu})
        {
            beginCtx99();
            const uint32_t sentinel = value != 0u ? 0xf0f0f0f0u : 0xf0f0f0f1u;
            setupLinks(sentinel);
            Common_ApplyFlagValueToAllLinkChains_C00108(gptr<void>(kSelf), value);
            bool seen[kObjectCount];
            markedObjects(0, 0x100, seen);
            GA2T_CHECK(seen[0] && seen[8] && !seen[9]); // entry 0xff is the last one handled, entry 0x100 is outside
            checkFlags(seen, sentinel, value);
            GA2T_CHECK(R32(kSp99 - 0x20u) == value);
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29])) == kSp99);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT99FlagValueToAllLinkChains);

    // ---------------------------------------------------------------------------------------------------- C00109
    int runWT99SetWordBit0AllEntries()
    {
        const int before = counters().failures;
        constexpr uint32_t self = 0x00650000u, array = self + 0xc30u;
        const int64_t sets[] = {1, 0, 2, -1, 0x100000000ll, static_cast<int64_t>(0x8000000000000000ull), 0x7fffffffffffffffll};
        for (const int64_t set : sets)
        {
            beginCtx99();
            for (uint32_t i = 0; i < 0x108u; ++i) // the array words and some words around it, alternating bit 0
                W32(array - 0x10u + 4u * i, 0xa5a5a5a4u + (i & 1u) + (i << 8));
            Common_SetWordBit0AllEntries_C00109(gptr<void>(self), set);
            for (uint32_t i = 0; i < 0x108u; ++i)
            {
                const uint32_t original = 0xa5a5a5a4u + (i & 1u) + (i << 8);
                const bool inside = i >= 4u && i < 4u + 0x100u;
                const uint32_t expected = !inside ? original : (set != 0 ? (original | 1u) : (original & ~1u));
                GA2T_CHECK(R32(array - 0x10u + 4u * i) == expected);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT99SetWordBit0AllEntries);

    // ---------------------------------------------------------------------------------------------------- C00116
    int runWT99CountChainObjectsDiscardAll()
    {
        const int before = counters().failures;
        beginCtx99();
        setupLinks(0x11223344u);
        std::memset(mem(kSp99 - 0x100u), 0x6e, 0x100);
        Common_CountChainObjectsDiscardAll_C00116(gptr<void>(kSelf));
        // the counter the wrapper hands to C06108 lives in its frame (sp + 0): the objects of the entries 0 .. 0xff, object 9 on
        // entry 0x100 not counted
        bool seen[kObjectCount];
        markedObjects(0, 0x100, seen);
        uint32_t expected = 0;
        for (const bool s : seen)
            expected += s ? 1u : 0u;
        GA2T_CHECK(expected == 9u);
        GA2T_CHECK(R32(kSp99 - 0x20u) == expected);
        GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29])) == kSp99);
        // the walk only reads: the flag words and links are unchanged
        for (unsigned k = 0; k < kObjectCount; ++k)
            GA2T_CHECK(R32(kObjects + 0x100u * k + 0x3cu) == 0x11223344u);
        // no chains at all: the counter is zero
        std::memset(mem(kSelf), 0, 0x1000);
        std::memset(mem(kSp99 - 0x100u), 0x6e, 0x100);
        Common_CountChainObjectsDiscardAll_C00116(gptr<void>(kSelf));
        GA2T_CHECK(R32(kSp99 - 0x20u) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT99CountChainObjectsDiscardAll);

    // ---------------------------------------------------------------------------------------------------- C00892
    int runWT99SetMatrixSourceOfGlobal()
    {
        const int before = counters().failures;
        constexpr uint32_t holder = 0x00660000u, source = 0x00661000u, decoy = 0x00662000u, matrix = 0x00663000u;
        auto fill = [&](uint32_t a, uint32_t n, uint8_t b) { std::memset(mem(a), b, n); };
        // mode 3: the matrix pointer and mode are stored in the object at +4 of the holder, the first argument is ignored
        for (const uint32_t unusedArg : {0u, 0x1234u, 0xffffffffu})
        {
            beginCtx99();
            W32(kData_KeyedEntryTablePtr, holder);
            W32(holder + 4, source);
            W32(holder + 0, decoy); // the word at +0 is not the object
            fill(source, 0x40, 0x77);
            fill(decoy, 0x40, 0x55);
            Common_SetMatrixSourceOfGlobal_C00892(gptr<void>(unusedArg), gptr<void>(matrix), 3u);
            GA2T_CHECK(R32(source + 0x20) == matrix && R32(source + 0x24) == 3u);
            GA2T_CHECK(R32(source) == 0x77777777u && R32(source + 0x10) == 0x77777777u); // a mode other than 0 leaves the position
            GA2T_CHECK(R32(decoy + 0x20) == 0x55555555u && R32(decoy + 0x24) == 0x55555555u);
        }
        // mode 0: identity rotation, translation (1, 2, 3): the position becomes the inverse translation and the velocity words clear
        beginCtx99();
        W32(kData_KeyedEntryTablePtr, holder);
        W32(holder + 4, source);
        fill(source, 0x40, 0x77);
        for (uint32_t i = 0; i < 16; ++i)
            W32(matrix + i * 4, 0);
        W32(matrix + 0x00, 0x3f800000u);
        W32(matrix + 0x14, 0x3f800000u);
        W32(matrix + 0x28, 0x3f800000u);
        W32(matrix + 0x30, 0x3f800000u);
        W32(matrix + 0x34, 0x40000000u);
        W32(matrix + 0x38, 0x40400000u);
        W32(matrix + 0x3c, 0x3f800000u);
        Common_SetMatrixSourceOfGlobal_C00892(gptr<void>(0u), gptr<void>(matrix), 0u);
        GA2T_CHECK(R32(source + 0x20) == matrix && R32(source + 0x24) == 0u);
        GA2T_CHECK(R32(source + 0x0) == 0xbf800000u && R32(source + 0x4) == 0xc0000000u && R32(source + 0x8) == 0xc0400000u);
        GA2T_CHECK(R32(source + 0x10) == 0u && R32(source + 0x14) == 0u && R32(source + 0x18) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT99SetMatrixSourceOfGlobal);
} // namespace tests
GA2_END_DISC_NS
