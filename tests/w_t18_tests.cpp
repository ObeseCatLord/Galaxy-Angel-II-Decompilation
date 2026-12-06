// Art-free tests of the wave t18 natives (compiled once per disc): the masked byte table, word accessors, indexed address
// setters, the two-part buffer copy, the string- and int-keyed tree lookups, the record copy/fill loops, the CSLGCGManTask
// vtable slot, the Axl state words and sceSifWriteBackDCache. Per-disc addresses and offsets are written out below from each
// disc's instruction listing; expected values are computed here by hand or by small models (std::map-style searches over
// sorted vectors, byte-wise record copies), not by calling a function twice.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t18.h"
#include "test_support.h"

#include <algorithm>
#include <climits>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        uint8_t R8(uint32_t a) { return *mem(a); }
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void WF(uint32_t a, float f) { std::memcpy(mem(a), &f, 4); }
        void fill(uint32_t a, uint32_t n, uint8_t v) { std::memset(mem(a), v, n); }
        bool sameBytes(uint32_t a, const uint8_t *p, uint32_t n) { return std::memcmp(mem(a), p, n) == 0; }
        bool allEqual(uint32_t a, uint32_t n, uint8_t v)
        {
            for (uint32_t i = 0; i < n; ++i)
                if (R8(a + i) != v)
                    return false;
            return true;
        }

        // addresses of the data words from the lui/lw (addiu, sw) of each disc's listing (C04302, C04393, C05043, C06360,
        // C04589, C04592)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kListMask0 = 0x2ce400u, kListMask1 = 0x2ce404u, kListTable = 0x2ce130u, kListW2cdc60 = 0x2cdc60u;
        constexpr uint32_t kListObj = 0x2cfa28u, kListGamePtr = 0x2cca6cu, kListW40 = 0x7f8d60u, kListW44 = 0x7f8d64u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kListMask0 = 0x2eaa00u, kListMask1 = 0x2eaa04u, kListTable = 0x2ea730u, kListW2cdc60 = 0x2ea260u;
        constexpr uint32_t kListObj = 0x2ec028u, kListGamePtr = 0x2e8fbcu, kListW40 = 0x5168a0u, kListW44 = 0x5168a4u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kListMask0 = 0x2cff00u, kListMask1 = 0x2cff04u, kListTable = 0x2cfc30u, kListW2cdc60 = 0x2cf760u;
        constexpr uint32_t kListObj = 0x2d1528u, kListGamePtr = 0x2ce58cu, kListW40 = 0x7fa9e0u, kListW44 = 0x7fa9e4u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kListMask0 = 0x2f8b00u, kListMask1 = 0x2f8b04u, kListTable = 0x2f8830u, kListW2cdc60 = 0x2f8360u;
        constexpr uint32_t kListObj = 0x2fa128u, kListGamePtr = 0x2f7070u, kListW40 = 0x525120u, kListW44 = 0x525124u;
#else // EIGOU_2
        constexpr uint32_t kListMask0 = 0x2ebac0u, kListMask1 = 0x2ebac4u, kListTable = 0x2eb7f0u, kListW2cdc60 = 0x2eb320u;
        constexpr uint32_t kListObj = 0x2ed0e8u, kListGamePtr = 0x2ea06cu, kListW40 = 0x517d20u, kListW44 = 0x517d24u;
#endif

        // object layout of C05043 / C05044 (the listings): entry count, base address, destination words
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kObjCount = 0x64u, kObjBase = 0x58u, kObjDstA = 0x5Cu, kObjDstB = 0x60u;
#else
        constexpr uint32_t kObjCount = 0x60u, kObjBase = 0x54u, kObjDstA = 0x58u, kObjDstB = 0x5Cu;
#endif
        // list word of the game object read by C06360
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kListWordOff = 0x500u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kListWordOff = 0x460u;
#else
        constexpr uint32_t kListWordOff = 0x458u;
#endif
        // record size of the C06419 / C06420 element loops
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kStrideV = 0x24u;
#else
        constexpr uint32_t kStrideV = 0x20u;
#endif

        constexpr uint32_t kBufA = 0x00900000u;
        constexpr uint32_t kBufB = 0x00901000u;
        constexpr uint32_t kSrc1 = 0x00902000u;
        constexpr uint32_t kSrc2 = 0x00903000u;
        constexpr uint32_t kTreeObj = 0x00910000u;
        constexpr uint32_t kHeader = 0x00910100u;
        constexpr uint32_t kNodes = 0x00911000u;
        constexpr uint32_t kOut = 0x00912000u;
        constexpr uint32_t kKeyBuf = 0x00913000u;
        constexpr uint32_t kRecSrc = 0x00920000u;
        constexpr uint32_t kRecDst = 0x00921000u;

        // ------------------------------------------------------------------------------------------ table and accessors
        void testTableAndAccessors()
        {
            installArena();
            GA2T_CHECK(kData_Word_2ce400 == kListMask0 && kData_Word_2ce404 == kListMask1);
            GA2T_CHECK(kData_Table_2ce130 == kListTable && kData_Word_2cdc60 == kListW2cdc60);
            GA2T_CHECK(kData_Obj_2cfa28 == kListObj && kData_GameObjPtr_2cca6c_t18 == kListGamePtr);
            GA2T_CHECK(kData_Word_7f8d60 == kListW40 && kData_Word_7f8d64 == kListW44);

            // C04302: 48-bit mask over two words (garbage above bit 23 of the first word and above bit 23 of the second),
            // byte table with 0 and 0xff entries
            const uint32_t mask0 = 0xAB00C3A5u, mask1 = 0x5400B2D9u;
            W32(kListMask0, mask0);
            W32(kListMask1, mask1);
            uint8_t table[48];
            for (uint32_t i = 0; i < 48; ++i)
                table[i] = static_cast<uint8_t>(i * 7u + 0x90u);
            table[3] = 0xFF;
            table[30] = 0x00;
            std::memcpy(mem(kListTable), table, 48);
            for (uint32_t i = 0; i < 0x30; ++i)
            {
                const bool set = i < 24 ? ((mask0 >> i) & 1u) != 0 : ((mask1 >> (i - 24)) & 1u) != 0;
                const int32_t want = set ? static_cast<int32_t>(table[i]) : -1;
                GA2T_CHECK(Common_LookupMaskedByte48(i) == want);
            }
            GA2T_CHECK(Common_LookupMaskedByte48(0x30) == -1);
            GA2T_CHECK(Common_LookupMaskedByte48(0x31) == -1);
            GA2T_CHECK(Common_LookupMaskedByte48(0xFFu) == -1);
            GA2T_CHECK(Common_LookupMaskedByte48(0xFFFFFFFFu) == -1);
            // the whole register: upper bits set make the index out of range (an int-width parameter would see 0 or 5)
            W32(kListMask0, 0xFFFFFFFFu);
            GA2T_CHECK(Common_LookupMaskedByte48(0x100000000ull) == -1);
            GA2T_CHECK(Common_LookupMaskedByte48(0x100000005ull) == -1);
            GA2T_CHECK(Common_LookupMaskedByte48(0xFFFFFFFF00000005ull) == -1);
            GA2T_CHECK(Common_LookupMaskedByte48(0x8000000000000000ull) == -1);
            GA2T_CHECK(Common_LookupMaskedByte48(5) == static_cast<int32_t>(table[5]));
            // a 0xff table byte is 255, not -1
            GA2T_CHECK(Common_LookupMaskedByte48(3) == 255);

            // C04393
            W32(kListW2cdc60, 0x80123456u);
            GA2T_CHECK(Common_GetGlobalWord_2cdc60() == 0x80123456u);
            W32(kListW2cdc60, 0u);
            GA2T_CHECK(Common_GetGlobalWord_2cdc60() == 0u);

            // C04451
            W32(kRecSrc + 0x9C, 0xCAFEF00Du);
            W32(kRecSrc + 0x98, 0x11111111u);
            W32(kRecSrc + 0xA0, 0x22222222u);
            GA2T_CHECK(Common_GetWord9C(gptr<void>(kRecSrc)) == 0xCAFEF00Du);

            // C04531
            W32(kRecSrc + 0x18, 0x8765432Fu);
            W32(kRecSrc + 0x14, 0x11111111u);
            GA2T_CHECK(Game_GetWord18(gptr<void>(kRecSrc)) == 0x8765432Fu);

            // C04589, C04592
            W32(kListW40, 0xA1B2C3D4u);
            GA2T_CHECK(Axl_GetStateWord40() == 0xA1B2C3D4u);
            W32(kListW44, 0x01020304u);
            Axl_SetStateWord44(0x9ABCDEF0u);
            GA2T_CHECK(R32(kListW44) == 0x9ABCDEF0u && R32(kListW40) == 0xA1B2C3D4u);
        }

        // ------------------------------------------------------------------------------------------ indexed addresses
        void testIndexedAddr()
        {
            installArena();
            const uint32_t size1Field = 0x0F424000u; // >> 4 = 0xf4240
            const uint32_t size2 = 0x2000u;
            const uint32_t base = 0x00400000u;
            const int32_t count = 12;
            auto setup = [&]() {
                fill(kListObj, 0x200, 0);
                W32(kListObj + kObjCount, static_cast<uint32_t>(count));
                W32(kListObj + kObjBase, base);
                W32(kListObj + 0x1C4, size1Field);
                W32(kListObj + 0x1C8, size2);
                W32(kListObj + kObjDstA, 0xDEADBEEFu);
                W32(kListObj + kObjDstB, 0xFEEDFACEu);
            };
            // the product (size1 >> 4) * size2 overflows 32 bits: only its low 32 bits count
            const uint64_t product = static_cast<uint64_t>(size1Field >> 4) * size2;
            const uint32_t step = static_cast<uint32_t>(static_cast<uint32_t>(product) >> 4);
            for (int64_t idx = 0; idx < count; ++idx)
            {
                setup();
                const uint32_t want = base + (static_cast<uint32_t>(step * static_cast<uint32_t>(idx)) << 10);
                Common_SetIndexedAddrA(idx);
                GA2T_CHECK(R32(kListObj + kObjDstA) == want);
                GA2T_CHECK(R32(kListObj + kObjDstB) == 0xFEEDFACEu);
                setup();
                Common_SetIndexedAddrB(idx);
                GA2T_CHECK(R32(kListObj + kObjDstB) == want);
                GA2T_CHECK(R32(kListObj + kObjDstA) == 0xDEADBEEFu);
                GA2T_CHECK(R32(kListObj + kObjBase) == base && R32(kListObj + kObjCount) == static_cast<uint32_t>(count));
            }
            // out of range, negative, and indexes with upper bits (the whole register is tested)
            const int64_t bad[] = {count, count + 1, -1, INT64_MIN, 0x100000001ll, 0x100000000ll,
                                   static_cast<int64_t>(0xFFFFFFFF00000001ull), 0x7FFFFFFFFFFFFFFFll};
            for (int64_t idx : bad)
            {
                setup();
                Common_SetIndexedAddrA(idx);
                Common_SetIndexedAddrB(idx);
                GA2T_CHECK(R32(kListObj + kObjDstA) == 0xDEADBEEFu && R32(kListObj + kObjDstB) == 0xFEEDFACEu);
            }
            // a count of 0 and a negative count accept no index
            setup();
            W32(kListObj + kObjCount, 0);
            Common_SetIndexedAddrA(0);
            GA2T_CHECK(R32(kListObj + kObjDstA) == 0xDEADBEEFu);
            W32(kListObj + kObjCount, 0xFFFFFFFFu);
            Common_SetIndexedAddrA(0);
            Common_SetIndexedAddrB(0);
            GA2T_CHECK(R32(kListObj + kObjDstA) == 0xDEADBEEFu && R32(kListObj + kObjDstB) == 0xFEEDFACEu);
        }

        // ------------------------------------------------------------------------------------------ split buffer copy
        void fillPattern(uint32_t a, uint32_t n, uint8_t seed)
        {
            for (uint32_t i = 0; i < n; ++i)
                W8(a + i, static_cast<uint8_t>(seed + i * 5u));
        }

        // expected: the stream src1[0..len1) ++ src2[0..len2) laid over dst1 (size1 bytes) then dst2; sentinel 0xEE elsewhere
        void checkSplit(uint32_t size1, uint32_t size2, uint32_t len1, uint32_t len2, int line)
        {
            std::vector<uint8_t> stream;
            for (uint32_t i = 0; i < len1; ++i)
                stream.push_back(R8(kSrc1 + i));
            for (uint32_t i = 0; i < len2; ++i)
                stream.push_back(R8(kSrc2 + i));
            bool ok = true;
            for (uint32_t i = 0; i < size1; ++i)
                ok = ok && R8(kBufA + i) == (i < stream.size() ? stream[i] : 0xEE);
            for (uint32_t i = 0; i < size2; ++i)
                ok = ok && R8(kBufB + i) == (size1 + i < stream.size() ? stream[size1 + i] : 0xEE);
            check(ok, "split buffer contents", GA2_DISC_NAME, line);
        }

        void testSplitCopy()
        {
            installArena();
            struct C
            {
                uint32_t size1, size2, len1, len2;
            };
            const C cases[] = {
                {8, 32, 12, 10},  // len1 >= size1
                {8, 32, 8, 10},   // len1 == size1
                {8, 32, 8, 0},    // nothing in the second piece
                {16, 32, 4, 5},   // both fit in the first segment
                {16, 32, 4, 12},  // exactly fills it (len2 == rest: the split case with an empty tail)
                {16, 32, 4, 20},  // src2 split across the end of segment one
                {16, 32, 0, 20},  // empty first piece
                {16, 32, 0, 0},
                {16, 4, 10, 10},  // capacity 20 == 20
                {0, 24, 3, 4},    // no first segment
            };
            for (const C &c : cases)
            {
                fill(kBufA, 0x100, 0xEE);
                fill(kBufB, 0x100, 0xEE);
                fillPattern(kSrc1, 0x100, 0x11);
                fillPattern(kSrc2, 0x100, 0x77);
                const int32_t r = Common_CopyTwoPartsToSplitBuffer(gptr<void>(kBufA), c.size1, gptr<void>(kBufB),
                                                                   static_cast<int32_t>(c.size2), gptr<const void>(kSrc1),
                                                                   c.len1, gptr<const void>(kSrc2), c.len2);
                GA2T_CHECK(r == static_cast<int32_t>(c.len1 + c.len2));
                checkSplit(c.size1, c.size2, c.len1, c.len2, __LINE__);
                GA2T_CHECK(allEqual(kBufA + c.size1, 0x10, 0xEE));
            }
            // too small (capacity < total): 0 and nothing written
            {
                fill(kBufA, 0x100, 0xEE);
                fill(kBufB, 0x100, 0xEE);
                fillPattern(kSrc1, 0x100, 0x11);
                fillPattern(kSrc2, 0x100, 0x77);
                const int32_t r = Common_CopyTwoPartsToSplitBuffer(gptr<void>(kBufA), 8, gptr<void>(kBufB), 8,
                                                                   gptr<const void>(kSrc1), 9, gptr<const void>(kSrc2), 8);
                GA2T_CHECK(r == 0);
                GA2T_CHECK(allEqual(kBufA, 0x100, 0xEE) && allEqual(kBufB, 0x100, 0xEE));
            }
            // the capacity sum is 32-bit: size2 = 0x7fffffff, size1 = 2 wraps negative and is smaller than the length
            {
                fill(kBufA, 0x100, 0xEE);
                fill(kBufB, 0x100, 0xEE);
                const int32_t r = Common_CopyTwoPartsToSplitBuffer(gptr<void>(kBufA), 2, gptr<void>(kBufB), 0x7FFFFFFF,
                                                                   gptr<const void>(kSrc1), 1, gptr<const void>(kSrc2), 1);
                GA2T_CHECK(r == 0 && allEqual(kBufA, 0x100, 0xEE));
            }
            // len2 is the whole register: 0xffffffff00000002 is negative, so the pieces fit in segment one although the low
            // word (2) would not fit in the 1 byte that is left; the copy still moves 2 bytes (the low word) to dst1 + len1
            {
                fill(kBufA, 0x100, 0xEE);
                fill(kBufB, 0x100, 0xEE);
                fillPattern(kSrc1, 0x100, 0x11);
                fillPattern(kSrc2, 0x100, 0x77);
                const int32_t r = Common_CopyTwoPartsToSplitBuffer(gptr<void>(kBufA), 10, gptr<void>(kBufB), 20,
                                                                   gptr<const void>(kSrc1), 9, gptr<const void>(kSrc2),
                                                                   static_cast<int64_t>(0xFFFFFFFF00000002ull));
                GA2T_CHECK(r == 11);
                GA2T_CHECK(sameBytes(kBufA, mem(kSrc1), 9));
                GA2T_CHECK(R8(kBufA + 9) == R8(kSrc2) && R8(kBufA + 10) == R8(kSrc2 + 1));
                GA2T_CHECK(allEqual(kBufB, 0x100, 0xEE));
            }
        }

        // ------------------------------------------------------------------------------------------ trees
        struct StrTree
        {
            std::vector<std::string> keys; // sorted
            std::vector<uint32_t> addr;
        };

        uint32_t buildStr(StrTree &t, int lo, int hi) // [lo, hi)
        {
            if (lo >= hi)
                return 0;
            const int mid = (lo + hi) / 2;
            const uint32_t node = t.addr[mid];
            std::memset(mem(node), 0, 0x40);
            std::memcpy(mem(node + 0x10), t.keys[mid].c_str(), t.keys[mid].size() + 1);
            W32(node + 8, buildStr(t, lo, mid));
            W32(node + 0xC, buildStr(t, mid + 1, hi));
            return node;
        }

        StrTree makeStrTree(std::vector<std::string> keys)
        {
            std::sort(keys.begin(), keys.end());
            StrTree t;
            t.keys = keys;
            for (size_t i = 0; i < keys.size(); ++i)
                t.addr.push_back(kNodes + static_cast<uint32_t>(i) * 0x40u);
            fill(kTreeObj, 0x20, 0);
            fill(kHeader, 0x20, 0);
            W32(kTreeObj + 4, kHeader);
            W32(kHeader + 4, buildStr(t, 0, static_cast<int>(keys.size())));
            return t;
        }

        uint32_t strLowerBound(const StrTree &t, const std::string &k)
        {
            for (size_t i = 0; i < t.keys.size(); ++i)
                if (!(t.keys[i] < k))
                    return t.addr[i];
            return kHeader;
        }
        uint32_t strFind(const StrTree &t, const std::string &k)
        {
            for (size_t i = 0; i < t.keys.size(); ++i)
                if (t.keys[i] == k)
                    return t.addr[i];
            return kHeader;
        }

        void testStringTrees()
        {
            installArena();
            const std::vector<std::string> keys = {"apple", "banana", "cherry", "date", "fig", "grape", "kiwi", "banana2",
                                                   "\xC3zz", "cherrz", "a", "zzzz"};
            const StrTree t = makeStrTree(keys);
            std::vector<std::string> probes = keys;
            for (const char *p : {"", "b", "banan", "banana1", "cherr", "cherry!", "dat", "e", "fih", "l", "\x7f", "\xFF", "zzzzz",
                                  "\xC3", "\xC3zy", "\xC3zzz"})
                probes.push_back(p);
            for (const std::string &p : probes)
            {
                std::memcpy(mem(kKeyBuf), p.c_str(), p.size() + 1);
                const uint32_t wantFind = strFind(t, p), wantLb = strLowerBound(t, p);
                W32(kOut, 0xDEADBEEFu);
                GA2T_CHECK(Common_StrMapFind_C06166(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const char>(kKeyBuf)).addr == kOut);
                GA2T_CHECK(R32(kOut) == wantFind);
                W32(kOut, 0xDEADBEEFu);
                Common_StrMapFind_C06167(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const char>(kKeyBuf));
                GA2T_CHECK(R32(kOut) == wantFind);
                W32(kOut, 0xDEADBEEFu);
                Game_StrMapFind_C06373(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const char>(kKeyBuf));
                GA2T_CHECK(R32(kOut) == wantFind);
                W32(kOut, 0xDEADBEEFu);
                GA2T_CHECK(Common_StrMapLowerBound_C06168(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const char>(kKeyBuf)).addr == kOut);
                GA2T_CHECK(R32(kOut) == wantLb);
                W32(kOut, 0xDEADBEEFu);
                Common_StrMapLowerBound_C06170(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const char>(kKeyBuf));
                GA2T_CHECK(R32(kOut) == wantLb);
            }
            // an empty tree: the header
            fill(kTreeObj, 0x20, 0);
            fill(kHeader, 0x20, 0);
            W32(kTreeObj + 4, kHeader);
            std::memcpy(mem(kKeyBuf), "x", 2);
            W32(kOut, 0xDEADBEEFu);
            Common_StrMapFind_C06166(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const char>(kKeyBuf));
            GA2T_CHECK(R32(kOut) == kHeader);
            W32(kOut, 0xDEADBEEFu);
            Common_StrMapFind_C06167(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const char>(kKeyBuf));
            GA2T_CHECK(R32(kOut) == kHeader);
            W32(kOut, 0xDEADBEEFu);
            Game_StrMapFind_C06373(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const char>(kKeyBuf));
            GA2T_CHECK(R32(kOut) == kHeader);
            W32(kOut, 0xDEADBEEFu);
            Common_StrMapLowerBound_C06168(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const char>(kKeyBuf));
            GA2T_CHECK(R32(kOut) == kHeader);
            W32(kOut, 0xDEADBEEFu);
            Common_StrMapLowerBound_C06170(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const char>(kKeyBuf));
            GA2T_CHECK(R32(kOut) == kHeader);
        }

        uint32_t buildInt(const std::vector<int32_t> &keys, int lo, int hi)
        {
            if (lo >= hi)
                return 0;
            const int mid = (lo + hi) / 2;
            const uint32_t node = kNodes + static_cast<uint32_t>(mid) * 0x40u;
            std::memset(mem(node), 0, 0x40);
            W32(node + 0x10, static_cast<uint32_t>(keys[mid]));
            W32(node + 8, buildInt(keys, lo, mid));
            W32(node + 0xC, buildInt(keys, mid + 1, hi));
            return node;
        }

        void testIntTrees()
        {
            installArena();
            std::vector<int32_t> keys = {-100, -5, 0, 7, 42, 1000, INT_MIN, INT_MAX, -1, 1};
            std::sort(keys.begin(), keys.end());
            fill(kTreeObj, 0x20, 0);
            fill(kHeader, 0x20, 0);
            W32(kTreeObj + 4, kHeader);
            W32(kHeader + 4, buildInt(keys, 0, static_cast<int>(keys.size())));
            std::vector<int32_t> probes = keys;
            for (int32_t p : {-101, -6, -2, 2, 8, 43, 999, 1001, INT_MIN + 1, INT_MAX - 1})
                probes.push_back(p);
            for (int32_t p : probes)
            {
                W32(kKeyBuf, static_cast<uint32_t>(p));
                uint32_t want = kHeader;
                for (size_t i = 0; i < keys.size(); ++i)
                    if (keys[i] == p)
                        want = kNodes + static_cast<uint32_t>(i) * 0x40u;
                W32(kOut, 0xDEADBEEFu);
                GA2T_CHECK(Game_IntMapFind_C06405(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const int32_t>(kKeyBuf)).addr == kOut);
                GA2T_CHECK(R32(kOut) == want);
                W32(kOut, 0xDEADBEEFu);
                GA2T_CHECK(Game_IntMapFind_C06541(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const int32_t>(kKeyBuf)).addr == kOut);
                GA2T_CHECK(R32(kOut) == want);
            }
            // an empty tree: the header, without reading the key
            fill(kHeader, 0x20, 0);
            W32(kOut, 0xDEADBEEFu);
            Game_IntMapFind_C06405(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const int32_t>(kKeyBuf));
            GA2T_CHECK(R32(kOut) == kHeader);
            W32(kOut, 0xDEADBEEFu);
            Game_IntMapFind_C06541(gptr<void>(kOut), gptr<void>(kTreeObj), gptr<const int32_t>(kKeyBuf));
            GA2T_CHECK(R32(kOut) == kHeader);
        }

        // ------------------------------------------------------------------------------------------ record loops
        // one 0x24-byte record the way the listing does it, on a byte vector (offsets from its start): four 8-byte loads, four
        // 8-byte stores, then the word load and store; overlapping ranges give the listing's result
        void modelRecordVec(std::vector<uint8_t> &v, uint32_t dst, uint32_t src)
        {
            uint8_t tmp[0x20];
            std::memcpy(tmp, &v[src], 0x20);
            std::memcpy(&v[dst], tmp, 0x20);
            uint32_t w;
            std::memcpy(&w, &v[src + 0x20], 4);
            std::memcpy(&v[dst + 0x20], &w, 4);
        }

        void seedRecords(uint32_t base, uint32_t bytes, uint32_t seed)
        {
            Rng rng(seed);
            for (uint32_t i = 0; i < bytes; ++i)
                W8(base + i, static_cast<uint8_t>(rng.next()));
        }

        // copies via function f(first, last, dest) and the byte model; stride/word describe the record
        template <class F>
        void copyChecks(F f, uint32_t stride, bool word, int line)
        {
            // plain copy of 4 records: the destination is the source bytes, the return is the end cursor, the bytes beyond stay
            installArena();
            seedRecords(kRecSrc, 4 * stride, 1);
            fill(kRecDst, 0x200, 0xA5);
            gptr<void> r = f(kRecSrc, kRecSrc + 4 * stride, kRecDst);
            check(r.addr == kRecDst + 4 * stride, "copy return", GA2_DISC_NAME, line);
            check(sameBytes(kRecDst, mem(kRecSrc), 4 * stride), "copy contents", GA2_DISC_NAME, line);
            check(allEqual(kRecDst + 4 * stride, 0x40, 0xA5), "copy tail untouched", GA2_DISC_NAME, line);
            // empty range
            fill(kRecDst, 0x200, 0xA5);
            r = f(kRecSrc, kRecSrc, kRecDst + 0x10);
            check(r.addr == kRecDst + 0x10 && allEqual(kRecDst, 0x200, 0xA5), "empty range", GA2_DISC_NAME, line);
            // a destination of 0: the first record is skipped, the cursors still advance (the later ones land at stride, ...)
            installArena();
            seedRecords(kRecSrc, 4 * stride, 2);
            r = f(kRecSrc, kRecSrc + 4 * stride, 0);
            check(r.addr == 4 * stride, "null dest return", GA2_DISC_NAME, line);
            check(allEqual(0, stride, 0) && sameBytes(stride, mem(kRecSrc + stride), 3 * stride), "null dest contents",
                  GA2_DISC_NAME, line);
            // whole-register compares: a first with upper bits differs from last, so the loop runs until the narrowed cursor
            // reaches last (two records); the destination with upper bits is non-zero and its low word is the address
            installArena();
            seedRecords(kRecSrc, 4 * stride, 3);
            fill(kRecDst, 0x200, 0xA5);
            r = f(0x100000000ull + kRecSrc, kRecSrc + 2 * stride, 0x100000000ull + kRecDst);
            check(r.addr == kRecDst + 2 * stride, "wide return", GA2_DISC_NAME, line);
            check(sameBytes(kRecDst, mem(kRecSrc), 2 * stride) && allEqual(kRecDst + 2 * stride, 0x40, 0xA5), "wide contents",
                  GA2_DISC_NAME, line);
            // overlapping source and destination (dest = src + 8): each record is read before it is written
            installArena();
            seedRecords(kRecSrc, 6 * stride, 4);
            std::vector<uint8_t> expect(mem(kRecSrc), mem(kRecSrc) + 6 * stride + 0x40);
            for (uint32_t i = 0; i < 3; ++i)
            {
                uint8_t tmp[0x20];
                std::memcpy(tmp, &expect[i * stride], 0x20);
                std::memcpy(&expect[i * stride + 8], tmp, 0x20);
                if (word)
                {
                    uint32_t w;
                    std::memcpy(&w, &expect[i * stride + 0x20], 4);
                    std::memcpy(&expect[i * stride + 8 + 0x20], &w, 4);
                }
            }
            r = f(kRecSrc, kRecSrc + 3 * stride, kRecSrc + 8);
            check(r.addr == kRecSrc + 8 + 3 * stride, "overlap return", GA2_DISC_NAME, line);
            check(sameBytes(kRecSrc, expect.data(), 6 * stride), "overlap contents", GA2_DISC_NAME, line);
        }

        template <class F>
        void fillChecks(F f, uint32_t stride, bool word, int line)
        {
            installArena();
            seedRecords(kRecSrc, stride, 5);
            fill(kRecDst, 0x300, 0xA5);
            gptr<void> r = f(kRecDst, 3, kRecSrc);
            check(r.addr == kRecDst + 3 * stride, "fill return", GA2_DISC_NAME, line);
            bool ok = true;
            for (uint32_t i = 0; i < 3; ++i)
                ok = ok && sameBytes(kRecDst + i * stride, mem(kRecSrc), stride);
            check(ok && allEqual(kRecDst + 3 * stride, 0x40, 0xA5), "fill contents", GA2_DISC_NAME, line);
            // count 0: dest back, nothing written
            fill(kRecDst, 0x300, 0xA5);
            r = f(kRecDst + 8, 0, kRecSrc);
            check(r.addr == kRecDst + 8 && allEqual(kRecDst, 0x300, 0xA5), "fill zero", GA2_DISC_NAME, line);
            // a destination of 0: the first record is skipped, the second goes to address `stride`
            installArena();
            seedRecords(kRecSrc, stride, 6);
            r = f(0, 3, kRecSrc);
            check(r.addr == 3 * stride && allEqual(0, stride, 0), "fill null return", GA2_DISC_NAME, line);
            check(sameBytes(stride, mem(kRecSrc), stride) && sameBytes(2 * stride, mem(kRecSrc), stride), "fill null contents",
                  GA2_DISC_NAME, line);
            // the count is the whole register when tested for 0 and then counts down as a 32-bit value; the destination
            // register is whole, too
            installArena();
            seedRecords(kRecSrc, stride, 7);
            fill(kRecDst, 0x300, 0xA5);
            r = f(0x100000000ull + kRecDst, 0x100000002ll, kRecSrc);
            check(r.addr == kRecDst + 2 * stride, "fill wide return", GA2_DISC_NAME, line);
            check(sameBytes(kRecDst, mem(kRecSrc), stride) && sameBytes(kRecDst + stride, mem(kRecSrc), stride) &&
                      allEqual(kRecDst + 2 * stride, 0x40, 0xA5),
                  "fill wide contents", GA2_DISC_NAME, line);
            // the source is read again for every record: the source record lies inside the destination range
            installArena();
            seedRecords(kRecDst, 4 * stride, 8);
            const uint32_t srcAt = kRecDst + stride + 0x10;
            std::vector<uint8_t> expect(mem(kRecDst), mem(kRecDst) + 4 * stride + 0x40);
            for (uint32_t i = 0; i < 3; ++i)
            {
                uint8_t tmp[0x20];
                const uint32_t so = srcAt - kRecDst;
                std::memcpy(tmp, &expect[so], 0x20);
                std::memcpy(&expect[i * stride], tmp, 0x20);
                if (word)
                {
                    uint32_t w;
                    std::memcpy(&w, &expect[so + 0x20], 4);
                    std::memcpy(&expect[i * stride + 0x20], &w, 4);
                }
            }
            f(kRecDst, 3, srcAt);
            check(sameBytes(kRecDst, expect.data(), 4 * stride), "fill overlap", GA2_DISC_NAME, line);
        }

        void testRecordLoops()
        {
            const bool wordV = kStrideV == 0x24u;
            copyChecks([](uint64_t a, uint64_t b, uint64_t c) { return Game_UninitCopyRecords_C06419(a, b, c); }, kStrideV, wordV, __LINE__);
            copyChecks([](uint64_t a, uint64_t b, uint64_t c) { return Game_UninitCopyRecords24_C06549(a, b, c); }, 0x24u, true, __LINE__);
            copyChecks([](uint64_t a, uint64_t b, uint64_t c) { return Game_UninitCopyRecords24_C06550(a, b, c); }, 0x24u, true, __LINE__);
            fillChecks([](uint64_t d, int64_t n, uint32_t s) { return Game_UninitFillRecords_C06420(d, n, gptr<const void>(s)); }, kStrideV, wordV, __LINE__);
            fillChecks([](uint64_t d, int64_t n, uint32_t s) { return Game_UninitFillRecords24_C06553(d, n, gptr<const void>(s)); }, 0x24u, true, __LINE__);

            // C06552: fill the range [first, last) with one record, no null check, void
            installArena();
            seedRecords(kRecSrc, 0x24, 9);
            fill(kRecDst, 0x300, 0xA5);
            Game_FillRecordRange24_C06552(kRecDst, kRecDst + 3 * 0x24, gptr<const void>(kRecSrc));
            bool ok = true;
            for (uint32_t i = 0; i < 3; ++i)
                ok = ok && sameBytes(kRecDst + i * 0x24, mem(kRecSrc), 0x24);
            GA2T_CHECK(ok && allEqual(kRecDst + 3 * 0x24, 0x40, 0xA5));
            fill(kRecDst, 0x300, 0xA5);
            Game_FillRecordRange24_C06552(kRecDst, kRecDst, gptr<const void>(kRecSrc));
            GA2T_CHECK(allEqual(kRecDst, 0x300, 0xA5));
            // a first with upper bits runs two records to last; a zero first is written (no null check): records at 0, 0x24
            fill(kRecDst, 0x300, 0xA5);
            Game_FillRecordRange24_C06552(0x100000000ull + kRecDst, kRecDst + 2 * 0x24, gptr<const void>(kRecSrc));
            GA2T_CHECK(sameBytes(kRecDst, mem(kRecSrc), 0x24) && sameBytes(kRecDst + 0x24, mem(kRecSrc), 0x24) &&
                       allEqual(kRecDst + 2 * 0x24, 0x40, 0xA5));
            Game_FillRecordRange24_C06552(0, 0x24 * 2, gptr<const void>(kRecSrc));
            GA2T_CHECK(sameBytes(0, mem(kRecSrc), 0x24) && sameBytes(0x24, mem(kRecSrc), 0x24));
            // the source inside the range is re-read per record
            installArena();
            seedRecords(kRecDst, 4 * 0x24, 10);
            std::vector<uint8_t> expect(mem(kRecDst), mem(kRecDst) + 4 * 0x24 + 0x40);
            const uint32_t so = 0x24 + 0x10;
            for (uint32_t i = 0; i < 3; ++i)
                modelRecordVec(expect, i * 0x24, so);
            Game_FillRecordRange24_C06552(kRecDst, kRecDst + 3 * 0x24, gptr<const void>(kRecDst + so));
            GA2T_CHECK(sameBytes(kRecDst, expect.data(), 4 * 0x24));
        }

        // ------------------------------------------------------------------------------------------ C06360, C05860
        void testVtableAndSdk()
        {
            installArena();
            const uint32_t holder = 0x00930000u, head = 0x00931000u, node = 0x00931100u;
            W32(kListGamePtr, holder);
            W32(holder + kListWordOff, head);
            W32(head, node);
            W32(head + 4, node);
            W32(node, head);
            W32(node + 4, head);
            W32(node + 8, 0);               // kind 0: a fade object
            W32(node + 0x10, 0x20000001u);  // fade in
            WF(node + 0x70, 0.5f);          // elapsed
            WF(node + 0x74, 2.0f);          // length
            W32(node + 0x38, 0x00A1B2C3u);
            CSLGCGManTask_vfn_2(0.25f);
            // elapsed 0.75, alpha = trunc(0.75 / 2.0 * 255) = 95
            GA2T_CHECK(RF(node + 0x70) == 0.75f);
            GA2T_CHECK(R32(node + 0x38) == ((95u << 24) | 0x00A1B2C3u));
            CSLGCGManTask_vfn_2(0.5f); // 1.25 / 2.0 * 255 = 159.375 -> 159
            GA2T_CHECK(RF(node + 0x70) == 1.25f);
            GA2T_CHECK(R32(node + 0x38) == ((159u << 24) | 0x00A1B2C3u));
            // an empty list: nothing happens
            W32(head, head);
            W32(head + 4, head);
            CSLGCGManTask_vfn_2(0.5f);
            GA2T_CHECK(RF(node + 0x70) == 1.25f);

            // C05860: no effect on guest memory, whatever the range
            installArena();
            fillPattern(kBufA, 0x400, 0x31);
            std::vector<uint8_t> before(mem(kBufA), mem(kBufA) + 0x400);
            Sce_SifWriteBackDCache(gptr<void>(kBufA + 3), 0x200);
            Sce_SifWriteBackDCache(gptr<void>(kBufA), 0);
            Sce_SifWriteBackDCache(gptr<void>(kBufA), -5);
            Sce_SifWriteBackDCache(gptr<void>(kBufA), static_cast<int64_t>(0xFFFFFFFF00000040ull));
            GA2T_CHECK(sameBytes(kBufA, before.data(), 0x400));
        }
    } // namespace

    int runW18Accessors()
    {
        const int before = counters().failures;
        testTableAndAccessors();
        testIndexedAddr();
        testVtableAndSdk();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW18Accessors);

    int runW18SplitCopy()
    {
        const int before = counters().failures;
        testSplitCopy();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW18SplitCopy);

    int runW18Trees()
    {
        const int before = counters().failures;
        testStringTrees();
        testIntTrees();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW18Trees);

    int runW18Records()
    {
        const int before = counters().failures;
        testRecordLoops();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW18Records);
} // namespace tests
GA2_END_DISC_NS
