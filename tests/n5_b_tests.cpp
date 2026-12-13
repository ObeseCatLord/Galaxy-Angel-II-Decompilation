// Art-free tests of the N5 group B natives (compiled once per disc): small accessors against hand-built objects, the
// random generator and the angle table against models, the named entry search and reader, the path table lookup and the
// path splitter against std::string / std::map models, and the object helpers against hand-computed effects. The real
// check against the original code is the lockstep harness (L1).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/fpu.h"
#include "runtime/ga2_kernel.h"
#include "test_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00800000u;
        constexpr uint32_t kHeap = 0x00900000u;
        constexpr uint32_t kOut = 0x00a00000u;
        constexpr uint32_t kStack = 0x01f00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t R8(uint32_t a) { return *mem(a); }
        void W8(uint32_t a, uint32_t v) { *mem(a) = static_cast<uint8_t>(v); }
        uint32_t W16(uint32_t a, uint32_t v) { const uint16_t x = static_cast<uint16_t>(v); std::memcpy(mem(a), &x, 2); return a + 2; }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        // a string into the arena at address a (with its terminator); returns the address after it
        uint32_t putStr(uint32_t a, const std::string &s)
        {
            for (size_t i = 0; i < s.size(); ++i)
                W8(a + static_cast<uint32_t>(i), static_cast<uint8_t>(s[i]));
            W8(a + static_cast<uint32_t>(s.size()), 0);
            return a + static_cast<uint32_t>(s.size()) + 1;
        }
        std::string getStr(uint32_t a)
        {
            std::string s;
            while (R8(a) != 0)
                s.push_back(static_cast<char>(R8(a++)));
            return s;
        }

        // the guest stack the GuestFrame functions use
        void setupStack()
        {
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
        }

        // ---------------------------------------------------------------------------------------- accessors

        void testAccessors()
        {
            for (uint32_t i = 0; i < 0x80; ++i)
                W32(kObj + i * 4, 0x1000u + i);

            Common_SetWord4C(gptr<void>(kObj), 0xcafef00du);
            GA2T_CHECK(R32(kObj + 0x4c) == 0xcafef00du && R32(kObj + 0x48) == 0x1000u + 0x12u && R32(kObj + 0x50) == 0x1000u + 0x14u);

            // Common_GetWord10OfWord0: the object at +0 names another
            W32(kObj, kHeap);
            W32(kHeap + 0x10, 0x5a5a1234u);
            GA2T_CHECK(Common_GetWord10OfWord0(gptr<void>(kObj)) == 0x5a5a1234u);

            // Common_GetWord4OfWord10OfWord20
            const uint32_t a = kHeap + 0x100, b = kHeap + 0x200;
            W32(kObj + 0x20, a);
            W32(a + 0x10, b);
            W32(b + 4, 0x77665544u);
            GA2T_CHECK(Common_GetWord4OfWord10OfWord20(gptr<void>(kObj)) == 0x77665544u);

            // Common_GetWord30OfWord4
            W32(kObj + 4, kHeap + 0x300);
            W32(kHeap + 0x330, 0x13572468u);
            GA2T_CHECK(Common_GetWord30OfWord4(gptr<void>(kObj)) == 0x13572468u);

            // the float at +0xa0 (a NaN with a payload keeps its bits) and the address of that member
            W32(kObj + 0xa0, 0x7fc01234u);
            GA2T_CHECK(bitsOf(Common_GetFloatA0(gptr<void>(kObj))) == 0x7fc01234u);
            WF(kObj + 0xa0, -2.5f);
            GA2T_CHECK(Common_GetFloatA0(gptr<void>(kObj)) == -2.5f);
            GA2T_CHECK(Common_AddressOfA0(gptr<void>(kObj)).addr == kObj + 0xa0u);
            GA2T_CHECK(Common_AddressOfA0(gptr<void>(0x00123450u)).addr == 0x001234f0u);
        }

        void testCurrentRecord()
        {
            const uint32_t arr = kHeap, recs = kHeap + 0x100, ent = kHeap + 0x200, rec = kHeap + 0x300, tab = kHeap + 0x400;
            W32(kObj + 0x44, arr);
            W32(kObj + 0x50, 1);
            W32(kObj + 0x24, recs);
            W32(arr + 4, ent);
            W32(ent, 2);
            W32(recs + 8, rec);
            W32(rec + 4, tab);
            W32(tab + 0x1c, 0x42424242u);
            GA2T_CHECK(Common_CurrentRecordTableWord1C(gptr<void>(kObj)) == 0x42424242u);
            // a null record gives 0 (and the table is not read)
            W32(recs + 8, 0);
            GA2T_CHECK(Common_CurrentRecordTableWord1C(gptr<void>(kObj)) == 0u);
            // another current entry
            W32(kObj + 0x50, 0);
            W32(arr, ent + 0x20);
            W32(ent + 0x20, 1);
            W32(recs + 4, rec + 0x40);
            W32(rec + 0x44, tab + 0x40);
            W32(tab + 0x5c, 0x99u);
            GA2T_CHECK(Common_CurrentRecordTableWord1C(gptr<void>(kObj)) == 0x99u);
        }

        void testPredicates()
        {
            // CAxo::CAxo
            for (uint32_t i = 0; i < 6; ++i)
                W32(kOut + i * 4, 0xdeadbeefu);
            CAxo_CAxo(gptr<void>(kOut));
            GA2T_CHECK(R32(kOut) == 0 && R32(kOut + 4) == 0 && R32(kOut + 8) == kData_Vtbl_CAxo && R32(kOut + 12) == 0xdeadbeefu);

            // Common_GlobalKindIsOther
            W32(kData_GlobalObjectPtr, 0);
            GA2T_CHECK(Common_GlobalKindIsOther() == 0u);
            W32(kData_GlobalObjectPtr, kHeap);
            const int32_t kinds[] = {-1, 0, 1, 2, 3, 4, 5, 6, 0x10005, 0x7fffffff};
            for (int32_t k : kinds)
            {
                W32(kHeap + 4, static_cast<uint32_t>(k));
                const uint32_t want = (k == 1 || k == 5) ? 0u : 1u;
                GA2T_CHECK(Common_GlobalKindIsOther() == want);
            }

            // Cg_TestKind4Bit8 (the manager is not read)
            GA2T_CHECK(Cg_TestKind4Bit8(gptr<void>(0x1234u), gptr<void>(0)) == 0u);
            const uint32_t flagsSet[] = {0x100u, 0x1ffu, 0xffffffffu, 0x00000100u | 0x80000000u};
            const uint32_t flagsClear[] = {0u, 0xffu, 0xfffffeffu, 0x80000000u};
            for (uint32_t k = 0; k < 8; ++k)
            {
                W32(kHeap + 8, k);
                for (uint32_t f : flagsSet)
                {
                    W32(kHeap + 0x10, f);
                    GA2T_CHECK(Cg_TestKind4Bit8(gptr<void>(0x1234u), gptr<void>(kHeap)) == (k == 4 ? 1u : 0u));
                }
                for (uint32_t f : flagsClear)
                {
                    W32(kHeap + 0x10, f);
                    GA2T_CHECK(Cg_TestKind4Bit8(gptr<void>(0x1234u), gptr<void>(kHeap)) == 0u);
                }
            }

            // Cg_SetFloats60
            W32(kObj + 0x60, 0x11111111u);
            W32(kObj + 0x64, 0x22222222u);
            W32(kObj + 8, 1);
            GA2T_CHECK(Cg_SetFloats60(1.0f, 2.0f, gptr<void>(0x99u), gptr<void>(0)) == 0u);
            for (uint32_t k = 0; k < 6; ++k)
            {
                W32(kObj + 0x60, 0x11111111u);
                W32(kObj + 0x64, 0x22222222u);
                W32(kObj + 8, k);
                const float a = ::ga2::floatFromBits(0x7fc00001u); // a NaN: the stores are plain copies
                const uint32_t r = Cg_SetFloats60(a, 3.25f, gptr<void>(0x99u), gptr<void>(kObj));
                if (k <= 2)
                {
                    GA2T_CHECK(r == 1u && R32(kObj + 0x60) == 0x7fc00001u && RF(kObj + 0x64) == 3.25f);
                }
                else
                {
                    GA2T_CHECK(r == 0u && R32(kObj + 0x60) == 0x11111111u && R32(kObj + 0x64) == 0x22222222u);
                }
            }
            W32(kObj + 8, 0xffffffffu);
            GA2T_CHECK(Cg_SetFloats60(1.0f, 2.0f, gptr<void>(0), gptr<void>(kObj)) == 0u);
        }

        // ---------------------------------------------------------------------------------------- random numbers

        void testRandom()
        {
            std::vector<uint32_t> s(0x209);
            for (uint32_t i = 0; i < 0x209; ++i)
            {
                s[i] = i * 0x9e3779b1u + (i << 7) + 12345u;
                W32(kData_RandomState + i * 4, s[i]);
            }
            // plain steps: the word at the incremented index
            W32(kData_RandomIndex, 5);
            GA2T_CHECK(Common_RandomNextWord() == s[6]);
            GA2T_CHECK(R32(kData_RandomIndex) == 6u);
            GA2T_CHECK(Common_RandomNextWord() == s[7]);
            GA2T_CHECK(Common_RandomNext31() == (s[8] >> 1));
            GA2T_CHECK(R32(kData_RandomIndex) == 8u);
            W32(kData_RandomIndex, 0xffffffffu); // -1: the next index is 0
            GA2T_CHECK(Common_RandomNextWord() == s[0]);
            GA2T_CHECK(R32(kData_RandomIndex) == 0u);
            // the last word still comes without mixing
            W32(kData_RandomIndex, 0x207);
            GA2T_CHECK(Common_RandomNextWord() == s[0x208]);
            // the next step passes the end: the state is mixed and the index restarts
            std::vector<uint32_t> m = s;
            for (uint32_t i = 0; i < 32; ++i)
                m[i] ^= m[i + 489];
            for (uint32_t j = 0; j < 489; ++j)
                m[32 + j] ^= m[j];
            GA2T_CHECK(Common_RandomNextWord() == m[0]);
            GA2T_CHECK(R32(kData_RandomIndex) == 0u);
            bool same = true;
            for (uint32_t i = 0; i < 0x209; ++i)
                same = same && R32(kData_RandomState + i * 4) == m[i];
            GA2T_CHECK(same);
            // a second mix of the mixed state, through the 31 bit variant
            for (uint32_t i = 0; i < 0x209; ++i)
                s[i] = m[i];
            W32(kData_RandomIndex, 0x208);
            for (uint32_t i = 0; i < 32; ++i)
                s[i] ^= s[i + 489];
            for (uint32_t j = 0; j < 489; ++j)
                s[32 + j] ^= s[j];
            GA2T_CHECK(Common_RandomNext31() == (s[0] >> 1));
            same = true;
            for (uint32_t i = 0; i < 0x209; ++i)
                same = same && R32(kData_RandomState + i * 4) == s[i];
            GA2T_CHECK(same);
            // the 31 bit value is never negative
            for (int k = 0; k < 2000; ++k)
                GA2T_CHECK(Common_RandomNext31() < 0x80000000u);
            GA2T_CHECK(R32(kData_RandomIndex) < 0x209u);
        }

        void testTable1024()
        {
            for (uint32_t i = 0; i < 1024; ++i)
                WF(kData_Table1024Anchor + 0x10 + i * 4, static_cast<float>(i) * 0.5f);
            const float c = ::ga2::floatFromBits(0x4322f983u);
            const float xs[] = {0.0f, 1.0f, -1.0f, 0.5f, 3.14159265f, 6.2831853f, 7.0f, -7.0f, 100.25f, 1e10f, -1e10f, 1e-7f, -0.001f};
            for (float x : xs)
            {
                // model: the product, truncated toward zero with saturation, taken modulo 1024
                const double p = static_cast<double>(x * c);
                int64_t i;
                if (p >= 2147483648.0)
                    i = 0x7fffffff;
                else if (p <= -2147483648.0)
                    i = -2147483648ll;
                else
                    i = static_cast<int64_t>(p);
                const uint32_t idx = static_cast<uint32_t>(i) & 0x3ffu;
                GA2T_CHECK(Common_LookupTable1024(x) == static_cast<float>(idx) * 0.5f);
            }
            GA2T_CHECK(Common_LookupTable1024(1.0f) == 162.0f * 0.5f);
            GA2T_CHECK(Common_LookupTable1024(-1.0f) == static_cast<float>(1024 - 162) * 0.5f);
            GA2T_CHECK(Common_LookupTable1024(1e10f) == 1023.0f * 0.5f); // saturates to INT_MAX
            GA2T_CHECK(Common_LookupTable1024(-1e10f) == 0.0f);          // saturates to INT_MIN
            GA2T_CHECK(Common_LookupTable1024(::ga2::floatFromBits(0x7fc00000u)) == 1023.0f * 0.5f); // NaN counts as INT_MAX
        }

        // ---------------------------------------------------------------------------------------- named entries

        struct Named
        {
            std::string name;
            std::vector<uint8_t> data;
            bool packed;
        };

        // Builds the eight records of kData_NamedTables: record 1 holds the odd named entries, record 4 the others, record
        // 2 has no entries (count 0), record 3 is disabled (word +0x24 zero) and holds a copy of "bb" that must not be
        // found, record 0 has no header. Returns the entries by name.
        void buildNamed(const std::vector<std::string> &recA, const std::vector<std::string> &recB, std::map<std::string, Named> &all,
                        uint32_t &blobBase)
        {
            uint32_t heap = kHeap + 0x10000;
            std::memset(mem(kData_NamedTables), 0, 8 * 0x28);
            auto build = [&](int rec, const std::vector<std::string> &names, uint32_t base, bool enabled) {
                const uint32_t r = kData_NamedTables + static_cast<uint32_t>(rec) * 0x28u;
                const uint32_t header = heap;
                heap += 0x10;
                W32(header + 4, static_cast<uint32_t>(names.size()));
                const uint32_t entries = heap;
                heap += static_cast<uint32_t>(names.size()) * 0x10u;
                uint32_t blob = base;
                for (size_t i = 0; i < names.size(); ++i)
                {
                    Named n;
                    n.name = names[i];
                    n.packed = (i % 2) == 1;
                    for (size_t k = 0; k < 40 + i * 3; ++k)
                        n.data.push_back(static_cast<uint8_t>((k * 5 + i * 11 + static_cast<size_t>(rec)) & 0xff));
                    // a repetitive tail makes the compressed form shorter, but any content is valid
                    for (int k = 0; k < 30; ++k)
                        n.data.push_back('x');
                    const uint32_t e = entries + static_cast<uint32_t>(i) * 0x10u;
                    const uint32_t nameAddr = heap;
                    heap = putStr(heap, n.name);
                    heap = (heap + 3) & ~3u;
                    W32(e, nameAddr);
                    W32(e + 4, blob - base);
                    W32(e + 8, static_cast<uint32_t>(n.data.size()));
                    if (n.packed)
                    {
                        const std::vector<uint8_t> block = arzBlock(n.data, 1, false);
                        std::memcpy(mem(blob), block.data(), block.size());
                        W32(e + 0xc, static_cast<uint32_t>(block.size()));
                        blob += static_cast<uint32_t>(block.size());
                    }
                    else
                    {
                        std::memcpy(mem(blob), n.data.data(), n.data.size());
                        W32(e + 0xc, 0);
                        blob += static_cast<uint32_t>(n.data.size());
                    }
                    blob = (blob + 15) & ~15u;
                    all[n.name + "@" + std::to_string(rec)] = n;
                }
                W32(r + 4, header);
                W32(r + 8, entries);
                W32(r + 0xc, base);
                W32(r + 0x24, enabled ? 1u : 0u);
            };
            blobBase = kHeap + 0x40000;
            build(1, recA, blobBase, true);
            build(4, recB, blobBase + 0x20000, true);
            build(2, {}, blobBase + 0x30000, true);
            build(3, {"bb"}, blobBase + 0x38000, false);
            // record 0: a header but the enable word zero, record 5: an enable word but no header
            W32(kData_NamedTables + 5 * 0x28 + 0x24, 1u);
        }

        void testNamed()
        {
            installArena();
            setupStack();
            auto prev = ::ga2::kernel::g_syscallHook;
            ::ga2::kernel::g_syscallHook = [](uint32_t, uint64_t, uint64_t, uint64_t, uint64_t) -> uint64_t { return 0; };
            std::map<std::string, Named> all;
            uint32_t blobBase = 0;
            const std::vector<std::string> recA = {"a", "bb", "bc", "d", "ee", "m", "zz"};
            const std::vector<std::string> recB = {"c1", "c2", "c3", "d"};
            buildNamed(recA, recB, all, blobBase);
            const uint32_t nameBuf = kOut;
            const uint32_t outW = kOut + 0x100;

            // every entry is found, by record order (a name in both records, "d", is found in record 1 first)
            for (int rec : {1, 4})
            {
                const std::vector<std::string> &names = rec == 1 ? recA : recB;
                for (size_t i = 0; i < names.size(); ++i)
                {
                    putStr(nameBuf, names[i]);
                    W32(outW, 0xffffffffu);
                    const gptr<void> e = Common_FindNamedEntry(gptr<const char>(nameBuf), gptr<uint32_t>(outW));
                    const int owner = (names[i] == "d") ? 1 : rec;
                    const uint32_t entries = R32(kData_NamedTables + static_cast<uint32_t>(owner) * 0x28u + 8);
                    GA2T_CHECK(e.addr != 0u);
                    GA2T_CHECK(getStr(R32(e.addr)) == names[i]);
                    GA2T_CHECK(e.addr >= entries && e.addr < entries + 0x100u);
                    GA2T_CHECK(R32(outW) == R32(kData_NamedTables + static_cast<uint32_t>(owner) * 0x28u + 0xc));
                    // no out pointer is allowed
                    GA2T_CHECK(Common_FindNamedEntry(gptr<const char>(nameBuf), gptr<uint32_t>(0u)).addr == e.addr);
                    // the size accessor
                    GA2T_CHECK(Common_GetNamedEntrySize(gptr<const char>(nameBuf)) == static_cast<int32_t>(R32(e.addr + 8)));
                }
            }
            // names that are not there: smaller than all, between, prefixes, longer, the disabled record's "bb" copy is
            // found only through record 1
            const char *missing[] = {"", "0", "b", "bd", "c", "c4", "e", "ez", "zzz", "zy", "~", "A"};
            for (const char *m : missing)
            {
                putStr(nameBuf, m);
                W32(outW, 0x12345678u);
                GA2T_CHECK(Common_FindNamedEntry(gptr<const char>(nameBuf), gptr<uint32_t>(outW)).addr == 0u);
                GA2T_CHECK(R32(outW) == 0x12345678u);
                GA2T_CHECK(Common_GetNamedEntrySize(gptr<const char>(nameBuf)) == -1);
            }
            // the disabled record (word +0x24 zero) is skipped, the one without a header too: remove "bb" from record 1
            // by renaming its entry; the copy in record 3 stays unfound
            {
                const uint32_t entries = R32(kData_NamedTables + 1 * 0x28 + 8);
                const uint32_t nameAddr = R32(entries + 1 * 0x10);
                W8(nameAddr + 1, 'a'); // "ba" still sorts between "a" and "bc"
                putStr(nameBuf, "bb");
                GA2T_CHECK(Common_FindNamedEntry(gptr<const char>(nameBuf), gptr<uint32_t>(0u)).addr == 0u);
                putStr(nameBuf, "ba");
                GA2T_CHECK(Common_FindNamedEntry(gptr<const char>(nameBuf), gptr<uint32_t>(0u)).addr != 0u);
                W8(nameAddr + 1, 'b'); // restore
            }

            // Common_ReadNamedEntry: stored entries are copied, packed ones decompressed
            for (const auto &kv : all)
            {
                const std::string &key = kv.first;
                const size_t at = key.find('@');
                const std::string name = key.substr(0, at);
                const int rec = std::stoi(key.substr(at + 1));
                if (rec != 1 && !(rec == 4 && name != "d"))
                    continue;
                const Named &n = kv.second;
                putStr(nameBuf, name);
                const uint32_t dst = kOut + 0x1000;
                std::memset(mem(dst), 0xaa, 0x400);
                const int32_t cap = static_cast<int32_t>(n.data.size());
                const int32_t r = Common_ReadNamedEntry(gptr<const char>(nameBuf), gptr<uint8_t>(dst), cap);
                GA2T_CHECK(r == cap);
                GA2T_CHECK(std::memcmp(mem(dst), n.data.data(), n.data.size()) == 0);
                GA2T_CHECK(R8(dst + static_cast<uint32_t>(n.data.size())) == 0xaa); // nothing past the data
                // a bigger capacity is fine too
                std::memset(mem(dst), 0xaa, 0x400);
                GA2T_CHECK(Common_ReadNamedEntry(gptr<const char>(nameBuf), gptr<uint8_t>(dst), cap + 100) == cap);
                GA2T_CHECK(std::memcmp(mem(dst), n.data.data(), n.data.size()) == 0);
                // a smaller one is refused (-1) and nothing is written
                std::memset(mem(dst), 0xaa, 0x400);
                GA2T_CHECK(Common_ReadNamedEntry(gptr<const char>(nameBuf), gptr<uint8_t>(dst), cap - 1) == -1);
                GA2T_CHECK(R8(dst) == 0xaa && R8(dst + 1) == 0xaa);
                GA2T_CHECK(Common_ReadNamedEntry(gptr<const char>(nameBuf), gptr<uint8_t>(dst), -5) == -1);
            }
            // an unknown name
            putStr(nameBuf, "nope");
            GA2T_CHECK(Common_ReadNamedEntry(gptr<const char>(nameBuf), gptr<uint8_t>(kOut + 0x1000), 1000) == -1);
            ::ga2::kernel::g_syscallHook = prev;
        }

        // ---------------------------------------------------------------------------------------- paths

        void testScanToSlash()
        {
            struct Case
            {
                const char *s;
                int32_t len;
                uint32_t slash;
            };
            const Case cases[] = {{"abc/def", 3, 1}, {"abc", 3, 0}, {"", 0, 0}, {"/x", 0, 1}, {"a/", 1, 1}, {"\\a\\b", 4, 0}, {"x//y", 1, 1}};
            for (const Case &c : cases)
            {
                putStr(kOut, c.s);
                W32(kOut + 0x100, 0x7777u);
                const uint32_t r = Common_ScanToSlash(gptr<const char>(kOut), gptr<int32_t>(kOut + 0x100));
                GA2T_CHECK(r == c.slash && static_cast<int32_t>(R32(kOut + 0x100)) == c.len);
            }
            // a high byte (a negative char) is an ordinary character
            W8(kOut, 0xe0);
            W8(kOut + 1, '/');
            W8(kOut + 2, 0);
            GA2T_CHECK(Common_ScanToSlash(gptr<const char>(kOut), gptr<int32_t>(kOut + 0x100)) == 1u && R32(kOut + 0x100) == 1u);
        }

        // One 24 byte entry of the path table: kind at +0, the name pointer at +4, words +8.. as the caller likes.
        struct PathEnt
        {
            uint32_t kind;
            std::string name;
            uint32_t w8, wC, w10, w14;
        };

        uint32_t g_nameHeap;
        void putEntry(uint32_t table, uint32_t index, const PathEnt &e)
        {
            const uint32_t p = table + index * 24u;
            const uint32_t nameAddr = g_nameHeap;
            g_nameHeap = putStr(g_nameHeap, e.name);
            W32(p, e.kind);
            W32(p + 4, nameAddr);
            W32(p + 8, e.w8);
            W32(p + 0xc, e.wC);
            W32(p + 0x10, e.w10);
            W32(p + 0x14, e.w14);
        }

        void testPathTable()
        {
            installArena();
            setupStack();
            const uint32_t table = kHeap + 0x20000;
            g_nameHeap = kHeap + 0x30000;
            // the table pointer is null: nothing is found
            W32(kData_PathTableBase, 0);
            W32(kData_PathTableCount, 3);
            putStr(kOut, "boot");
            GA2T_CHECK(Common_FindPathEntry(gptr<const char>(kOut)).addr == 0u);
            // 0 boot (file), 1 data (dir: 2 children from 3), 2 zz (file); 3 a.bin, 4 sub (dir: 1 child from 5); 5 deep.txt
            putEntry(table, 0, {2, "boot", 0x100, 0x101, 0x102, 0x103});
            putEntry(table, 1, {1, "data", 2, 3, 0x1111, 0x2222});
            putEntry(table, 2, {2, "zz", 0x200, 0x201, 0x202, 0x203});
            putEntry(table, 3, {2, "a.bin", 0x300, 0x301, 0x302, 0x303});
            putEntry(table, 4, {1, "sub", 1, 5, 0x4444, 0x5555});
            putEntry(table, 5, {3, "deep.txt", 0x500, 0x501, 0x502, 0x503});
            W32(kData_PathTableBase, table);
            W32(kData_PathTableCount, 3);
            struct Case
            {
                const char *path;
                int entry; // -1: not found
            };
            const Case cases[] = {{"boot", 0}, {"data", -1}, {"zz", 2}, {"data/a.bin", 3}, {"data/sub", -1}, {"data/sub/deep.txt", 5},
                                  {"nope", -1}, {"boot/x", -1}, {"zz/a.bin", -1}, {"dat", -1}, {"dataa", -1}, {"", -1}, {"data/", -1},
                                  {"a.bin", -1}, {"data/a.bi", -1}, {"data/a.bin/", -1}, {"data/sub/deep.tx", -1}, {"data/sub/deep.txt/x", -1},
                                  {"data//a.bin", -1}, {"zzz", -1}, {"/boot", -1}, {"data/zz", -1}, {"data/sub/", -1}};
            for (const Case &c : cases)
            {
                putStr(kOut, c.path);
                const gptr<void> e = Common_FindPathEntry(gptr<const char>(kOut));
                GA2T_CHECK(e.addr == (c.entry < 0 ? 0u : table + static_cast<uint32_t>(c.entry) * 24u));
            }
            // Common_GetPathEntryInfo
            for (uint32_t i = 0; i < 5; ++i)
                W32(kOut + 0x200 + i * 4, 0xabababab);
            putStr(kOut, "data/a.bin");
            GA2T_CHECK(Common_GetPathEntryInfo(gptr<const char>(kOut), gptr<uint32_t>(kOut + 0x200)) == 1u);
            GA2T_CHECK(R32(kOut + 0x200) == 0x300u && R32(kOut + 0x204) == 0x301u && R32(kOut + 0x208) == 0x302u &&
                       R32(kOut + 0x20c) == 0x303u && R32(kOut + 0x210) == 0xabababab);
            for (uint32_t i = 0; i < 5; ++i)
                W32(kOut + 0x200 + i * 4, 0xabababab);
            putStr(kOut, "data/none");
            GA2T_CHECK(Common_GetPathEntryInfo(gptr<const char>(kOut), gptr<uint32_t>(kOut + 0x200)) == 0u);
            GA2T_CHECK(R32(kOut + 0x200) == 0xabababab && R32(kOut + 0x20c) == 0xabababab);
            // the table pointer is read again for every directory step: moving the table between calls works
            // (no stale state is kept)
            std::memcpy(mem(table + 0x1000), mem(table), 6 * 24);
            W32(kData_PathTableBase, table + 0x1000);
            putStr(kOut, "data/sub/deep.txt");
            GA2T_CHECK(Common_FindPathEntry(gptr<const char>(kOut)).addr == table + 0x1000 + 5 * 24u);
            W32(kData_PathTableBase, table);

            // flat tables of every size 1..40: all names are found, and names between / around them are not
            for (uint32_t n = 1; n <= 40; ++n)
            {
                g_nameHeap = kHeap + 0x30000;
                const uint32_t t = kHeap + 0x40000;
                std::vector<std::string> names;
                for (uint32_t i = 0; i < n; ++i)
                {
                    char buf[16];
                    std::snprintf(buf, sizeof buf, "k%02u", i * 2 + 1);
                    names.push_back(buf);
                    putEntry(t, i, {2, buf, i, i + 1, i + 2, i + 3});
                }
                W32(kData_PathTableBase, t);
                W32(kData_PathTableCount, n);
                for (uint32_t i = 0; i < n; ++i)
                {
                    putStr(kOut, names[i]);
                    GA2T_CHECK(Common_FindPathEntry(gptr<const char>(kOut)).addr == t + i * 24u);
                }
                for (uint32_t i = 0; i <= n; ++i)
                {
                    char buf[16];
                    std::snprintf(buf, sizeof buf, "k%02u", i * 2);
                    putStr(kOut, buf);
                    GA2T_CHECK(Common_FindPathEntry(gptr<const char>(kOut)).addr == 0u);
                }
                putStr(kOut, "k");
                GA2T_CHECK(Common_FindPathEntry(gptr<const char>(kOut)).addr == 0u);
                putStr(kOut, "k011");
                GA2T_CHECK(Common_FindPathEntry(gptr<const char>(kOut)).addr == 0u);
            }
        }

        void testSplitPath()
        {
            installArena();
            setupStack();
            struct Parts
            {
                std::string dir, name, ext;
                bool noSep;
            };
            // the model, written from the description: the extension (from the last '.') is cut off first, then the
            // last '\' (else '/') splits directory and name
            auto model = [](const std::string &path) {
                Parts p{};
                std::string s = path;
                const size_t dot = s.rfind('.');
                if (dot != std::string::npos)
                {
                    p.ext = s.substr(dot);
                    s = s.substr(0, dot);
                }
                size_t sep = s.rfind('\\');
                if (sep == std::string::npos)
                    sep = s.rfind('/');
                if (sep != std::string::npos)
                {
                    p.name = s.substr(sep + 1);
                    p.dir = s.substr(0, sep + 1);
                    p.noSep = false;
                }
                else
                {
                    p.name = s;
                    p.noSep = true;
                }
                return p;
            };
            const char *paths[] = {"dir\\sub\\file.ext", "a/b/c.tar.gz", "file", "file.txt", "a\\b/c", "x.y\\z", "/", "\\", "a/b/", "dir/", ".hidden",
                                   "c:\\games\\ga2\\data.bin", "..", "a.b.c", "", "/etc/x", "only/slash.txt"};
            const uint32_t pathAddr = kOut, dirAddr = kOut + 0x400, nameAddr = kOut + 0x800, extAddr = kOut + 0xc00;
            W8(kData_SplitPathNoDirByte, 0x7e);
            for (const char *path : paths)
            {
                putStr(pathAddr, path);
                std::memset(mem(dirAddr), 0x55, 0x100);
                std::memset(mem(nameAddr), 0x55, 0x100);
                std::memset(mem(extAddr), 0x55, 0x100);
                Common_SplitPath(gptr<const char>(pathAddr), gptr<char>(dirAddr), gptr<char>(nameAddr), gptr<char>(extAddr));
                const Parts p = model(path);
                GA2T_CHECK(getStr(nameAddr) == p.name);
                if (p.noSep)
                {
                    GA2T_CHECK(R8(dirAddr) == 0x7e && R8(dirAddr + 1) == 0x55); // one byte only
                }
                else
                {
                    GA2T_CHECK(getStr(dirAddr) == p.dir);
                }
                if (p.ext.empty() && std::string(path).find('.') == std::string::npos)
                {
                    GA2T_CHECK(R8(extAddr) == 0x55); // untouched
                }
                else
                {
                    GA2T_CHECK(getStr(extAddr) == p.ext);
                }
                GA2T_CHECK(getStr(pathAddr) == path); // the source is not modified
                // null outputs: the others are the same
                std::memset(mem(dirAddr), 0x55, 0x100);
                std::memset(mem(nameAddr), 0x55, 0x100);
                std::memset(mem(extAddr), 0x55, 0x100);
                Common_SplitPath(gptr<const char>(pathAddr), gptr<char>(0), gptr<char>(nameAddr), gptr<char>(0));
                GA2T_CHECK(getStr(nameAddr) == p.name && R8(dirAddr) == 0x55 && R8(extAddr) == 0x55);
                std::memset(mem(nameAddr), 0x55, 0x100);
                Common_SplitPath(gptr<const char>(pathAddr), gptr<char>(dirAddr), gptr<char>(0), gptr<char>(extAddr));
                if (!p.noSep)
                {
                    GA2T_CHECK(getStr(dirAddr) == p.dir);
                }
                GA2T_CHECK(R8(nameAddr) == 0x55);
                Common_SplitPath(gptr<const char>(pathAddr), gptr<char>(0), gptr<char>(0), gptr<char>(0));
            }
        }

        // ---------------------------------------------------------------------------------------- object helpers

        void testTimeInGap()
        {
            // 3 spans (start, length): (10, 20) (40, 5) (100, 50); the end of the covered range is 200
            const uint32_t o = kObj + 0x1000;
            PS2Runtime runtime;
            const auto checkGap = [&](float time) -> uint32_t {
                R5900Context ctx{};
                ctx.pc = kAddr_Common_IsTimeInGap;
                ctx.f[12] = time;
                ::ga2::abi::setScalarReg(ctx.r[4], o);
                ::ga2::abi::setScalarReg(ctx.r[29], kStack);
                ::ga2::abi::setScalarReg(ctx.r[31], 0x00108000u);
                ::ga2::abi::callin<&Common_IsTimeInGap, 0u>(::ga2::g_arena, &ctx, &runtime);
                return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[2]));
            };
            std::memset(mem(o), 0, 0x40);
            W8(o, 3);
            W16(o + 2, 200);
            const uint32_t spans[3][2] = {{10, 20}, {40, 5}, {100, 50}};
            for (int i = 0; i < 3; ++i)
            {
                W16(o + 4 + static_cast<uint32_t>(i) * 4, spans[i][0]);
                W16(o + 6 + static_cast<uint32_t>(i) * 4, spans[i][1]);
            }
            auto model = [&](int32_t f) -> uint32_t {
                if (f >= 200)
                    return 0;
                for (int i = 0; i < 3; ++i)
                {
                    if (f < static_cast<int32_t>(spans[i][0]))
                        return 1;
                    if (f < static_cast<int32_t>(spans[i][0] + spans[i][1]))
                        return 0;
                }
                return 1;
            };
            // times in quarter seconds: t * 60 + 0.5 is exact, the frame is the truncated value
            for (int32_t k = -20; k <= 60; ++k)
            {
                const float t = static_cast<float>(k) * 0.25f;
                const int32_t f = k >= 0 ? 15 * k : 15 * k + 1;
                GA2T_CHECK(checkGap(t) == model(f));
            }
            GA2T_CHECK(checkGap(1e30f) == 0u);                              // saturates above the end
            GA2T_CHECK(checkGap(::ga2::floatFromBits(0x7fc00000u)) == 0u);  // NaN: INT_MAX
            GA2T_CHECK(checkGap(-1e30f) == 1u);                             // INT_MIN: before the first span
            // frame 10 (t = 10/60 as 1/6 s: 10.0 + 0.5 truncates to 10) is the first frame inside the first span
            GA2T_CHECK(checkGap(1.0f / 6.0f) == model(10));
            // no spans: gap below the end, nothing at or above it
            W8(o, 0);
            GA2T_CHECK(checkGap(0.0f) == 1u);
            GA2T_CHECK(checkGap(3.0f) == 1u);   // frame 180
            GA2T_CHECK(checkGap(4.0f) == 0u);   // frame 240
            // a span starting at 0 holds frame 0
            W8(o, 1);
            W16(o + 4, 0);
            W16(o + 6, 3);
            GA2T_CHECK(checkGap(0.0f) == 0u);
            GA2T_CHECK(checkGap(0.25f) == 1u); // frame 15, after the span
        }

        void testSelectEntry()
        {
            const uint32_t o = kObj + 0x2000;
            const uint32_t arr = kHeap + 0x50000;
            const uint32_t e[5] = {kHeap + 0x51000, kHeap + 0x51100, kHeap + 0x51200, kHeap + 0x51300, kHeap + 0x51400};
            W32(o + 0x44, arr);
            for (uint32_t i = 0; i < 5; ++i)
                W32(arr + i * 4, e[i]);
            // e0: negative word +4 (returns the entry pointer, touches only +0x50 and +0x100)
            W32(e[0] + 4, 0xffffffffu);
            // e1: plain
            W32(e[1] + 4, 0);
            WF(e[1] + 0x10, 3.5f);
            WF(e[1] + 0x14, 9.0f);
            WF(e[1] + 0xc, 0.0f);
            // e2: the float at +0x10 is -1.0, the one at +0x14 is used; +0xc is not zero
            W32(e[2] + 4, 7);
            WF(e[2] + 0x10, -1.0f);
            WF(e[2] + 0x14, 9.0f);
            WF(e[2] + 0xc, 2.0f);
            // e3: a NaN at +0xc counts as not zero; +0x10 is NaN and copied raw
            W32(e[3] + 4, 0);
            W32(e[3] + 0x10, 0x7fc0abcdu);
            WF(e[3] + 0x14, 1.0f);
            W32(e[3] + 0xc, 0x7fc00000u);
            // e4: -0.0 equals 0.0
            W32(e[4] + 4, 1);
            WF(e[4] + 0x10, -1.0f);
            WF(e[4] + 0x14, -0.0f);
            WF(e[4] + 0xc, -0.0f);

            W32(o + 0x100, 5);
            W32(o + 0x104, 0x77777777u);
            GA2T_CHECK(Common_SelectEntryByIndex(gptr<void>(o), 0) == e[0]);
            GA2T_CHECK(R32(o + 0x50) == 0u && R32(o + 0x100) == 0u && R32(o + 0x104) == 0x77777777u);

            W32(o + 0x100, 5);
            GA2T_CHECK(Common_SelectEntryByIndex(gptr<void>(o), 1) == 1u);
            GA2T_CHECK(R32(o + 0x50) == 1u && RF(o + 0x104) == 3.5f && R32(o + 0x100) == 0u);

            GA2T_CHECK(Common_SelectEntryByIndex(gptr<void>(o), 2) == 1u);
            GA2T_CHECK(R32(o + 0x50) == 2u && RF(o + 0x104) == 9.0f && R32(o + 0x100) == 1u);

            GA2T_CHECK(Common_SelectEntryByIndex(gptr<void>(o), 3) == 1u);
            GA2T_CHECK(R32(o + 0x50) == 3u && R32(o + 0x104) == 0x7fc0abcdu && R32(o + 0x100) == 1u);

            GA2T_CHECK(Common_SelectEntryByIndex(gptr<void>(o), 4) == 1u);
            GA2T_CHECK(R32(o + 0x50) == 4u && bitsOf(RF(o + 0x104)) == bitsOf(-0.0f) && R32(o + 0x100) == 0u);
        }

        void testScaledPair()
        {
            const uint32_t o = kObj + 0x3000;
            const uint32_t outA = kOut + 0x300, outB = kOut + 0x304;
            auto setup = [&](uint32_t flags, float scale, int32_t i10, int32_t i18, int32_t i1c) {
                W32(o, flags);
                WF(o + 0xc, scale);
                W32(o + 0x10, static_cast<uint32_t>(i10));
                W32(o + 0x18, static_cast<uint32_t>(i18));
                W32(o + 0x1c, static_cast<uint32_t>(i1c));
                W32(outA, 0x1111u);
                W32(outB, 0x2222u);
            };
            // flag != 0, bit 1 clear: the words as they are; the result is the first
            setup(0xfdu, 0.5f, 11, 100, -50);
            GA2T_CHECK(Common_GetScaledPair(gptr<void>(o), 1, gptr<int32_t>(outA), gptr<int32_t>(outB)) == 100u);
            GA2T_CHECK(static_cast<int32_t>(R32(outA)) == 100 && static_cast<int32_t>(R32(outB)) == -50);
            // flag != 0, bit 1 set: times the scale times 8, truncated; the result is 2
            for (uint32_t flags : {2u, 3u, 0xffu, 0xfffffffeu | 2u})
            {
                setup(flags, 0.25f, 11, 100, -50);
                GA2T_CHECK(Common_GetScaledPair(gptr<void>(o), 7, gptr<int32_t>(outA), gptr<int32_t>(outB)) == 2u);
                GA2T_CHECK(static_cast<int32_t>(R32(outA)) == 200 && static_cast<int32_t>(R32(outB)) == -100);
            }
            setup(2, 0.3f, 11, 3, -3);
            GA2T_CHECK(Common_GetScaledPair(gptr<void>(o), 1, gptr<int32_t>(outA), gptr<int32_t>(outB)) == 2u);
            {
                const float s = 0.3f;
                const float a = (static_cast<float>(3) * s) * 8.0f, b = (static_cast<float>(-3) * s) * 8.0f;
                GA2T_CHECK(static_cast<int32_t>(R32(outA)) == static_cast<int32_t>(a) && static_cast<int32_t>(R32(outB)) == static_cast<int32_t>(b));
                GA2T_CHECK(static_cast<int32_t>(R32(outA)) == 7 && static_cast<int32_t>(R32(outB)) == -7);
            }
            setup(2, 1000.0f, 11, 0x40000000, -0x40000000); // saturates both ways
            GA2T_CHECK(Common_GetScaledPair(gptr<void>(o), 1, gptr<int32_t>(outA), gptr<int32_t>(outB)) == 2u);
            GA2T_CHECK(R32(outA) == 0x7fffffffu && R32(outB) == 0x80000000u);
            // flag == 0, bit 1 clear: the word at +0x10 and 0; the result is that word
            setup(0x1cu, 0.5f, 77, 100, -50);
            GA2T_CHECK(Common_GetScaledPair(gptr<void>(o), 0, gptr<int32_t>(outA), gptr<int32_t>(outB)) == 77u);
            GA2T_CHECK(R32(outA) == 77u && R32(outB) == 0u);
            // flag == 0, bit 1 set: scaled
            setup(2, 0.5f, 7, 100, -50);
            GA2T_CHECK(Common_GetScaledPair(gptr<void>(o), 0, gptr<int32_t>(outA), gptr<int32_t>(outB)) == 2u);
            GA2T_CHECK(R32(outA) == 28u && R32(outB) == 0u);
            setup(0xffffffffu, 0.5f, -3, 100, -50);
            GA2T_CHECK(Common_GetScaledPair(gptr<void>(o), 0, gptr<int32_t>(outA), gptr<int32_t>(outB)) == 2u);
            GA2T_CHECK(static_cast<int32_t>(R32(outA)) == -12 && R32(outB) == 0u);
        }

        void testListedNodes()
        {
            const uint32_t o = kObj + 0x4000;
            const uint32_t head = o + 0x78;
            const int32_t keys[4] = {1, 2, 1, 3};
            uint32_t node[4];
            auto build = [&]() {
                W32(head, head); // empty
                for (uint32_t i = 0; i < 4; ++i)
                {
                    node[i] = kHeap + 0x60000 + i * 0x100;
                    W32(node[i] + 0x90, 0xfffffff0u + i); // bit 1 (value 2) set in 2 and 3
                    W32(node[i] + 0x94, static_cast<uint32_t>(keys[i]));
                }
                for (uint32_t i = 0; i < 4; ++i)
                    W32(node[i] + 0x88, i + 1 < 4 ? node[i + 1] + 0x88 : head);
                W32(head, node[0] + 0x88);
                W32(head + 4, node[3] + 0x88);
            };
            auto flagsOf = [&](uint32_t i) { return R32(node[i] + 0x90); };
            auto keyOf = [&](uint32_t i) { return R32(node[i] + 0x94); };

            // an empty list: nothing happens
            build();
            W32(head, head);
            Common_SetListedMask2ByKey(gptr<void>(o), -1, 1);
            Common_SetListedKey(gptr<void>(o), -1, 5);
            GA2T_CHECK(flagsOf(0) == 0xfffffff0u && keyOf(0) == 1u && keyOf(3) == 3u);

            // set bit 2 of the nodes with key 1
            build();
            Common_SetListedMask2ByKey(gptr<void>(o), 1, 1);
            GA2T_CHECK(flagsOf(0) == (0xfffffff0u | 2u) && flagsOf(1) == 0xfffffff1u && flagsOf(2) == (0xfffffff2u | 2u) && flagsOf(3) == 0xfffffff3u);
            // clear it for the nodes with key 3 (node 3 had bits 0 and 1)
            Common_SetListedMask2ByKey(gptr<void>(o), 3, 0);
            GA2T_CHECK(flagsOf(3) == 0xfffffff1u && flagsOf(0) == 0xfffffff2u);
            // no node has key 9
            build();
            Common_SetListedMask2ByKey(gptr<void>(o), 9, 1);
            GA2T_CHECK(flagsOf(0) == 0xfffffff0u && flagsOf(1) == 0xfffffff1u && flagsOf(2) == 0xfffffff2u && flagsOf(3) == 0xfffffff3u);
            // key -1 is every node: set all, then clear all
            Common_SetListedMask2ByKey(gptr<void>(o), -1, 5);
            GA2T_CHECK(flagsOf(0) == 0xfffffff2u && flagsOf(1) == 0xfffffff3u && flagsOf(2) == 0xfffffff2u && flagsOf(3) == 0xfffffff3u);
            Common_SetListedMask2ByKey(gptr<void>(o), -1, 0);
            GA2T_CHECK(flagsOf(0) == 0xfffffff0u && flagsOf(1) == 0xfffffff1u && flagsOf(2) == 0xfffffff0u && flagsOf(3) == 0xfffffff1u);
            // the nodes' keys were not touched
            GA2T_CHECK(keyOf(0) == 1u && keyOf(1) == 2u && keyOf(2) == 1u && keyOf(3) == 3u);

            // Common_SetListedKey
            build();
            Common_SetListedKey(gptr<void>(o), 1, 7);
            GA2T_CHECK(keyOf(0) == 7u && keyOf(1) == 2u && keyOf(2) == 7u && keyOf(3) == 3u);
            Common_SetListedKey(gptr<void>(o), 7, 0xffffffffu); // value -1 does nothing
            GA2T_CHECK(keyOf(0) == 7u && keyOf(2) == 7u);
            Common_SetListedKey(gptr<void>(o), 9, 4);
            GA2T_CHECK(keyOf(0) == 7u && keyOf(1) == 2u && keyOf(3) == 3u);
            Common_SetListedKey(gptr<void>(o), -1, 9);
            GA2T_CHECK(keyOf(0) == 9u && keyOf(1) == 9u && keyOf(2) == 9u && keyOf(3) == 9u);
            GA2T_CHECK(flagsOf(0) == 0xfffffff0u && flagsOf(3) == 0xfffffff3u); // flags untouched
            // after the keys changed the new key finds them
            Common_SetListedMask2ByKey(gptr<void>(o), 9, 1);
            GA2T_CHECK(flagsOf(1) == 0xfffffff3u && flagsOf(2) == 0xfffffff2u);
        }
    } // namespace

    int runN5B()
    {
        installArena();
        const int before = counters().failures;
        setupStack();
        testAccessors();
        testCurrentRecord();
        testPredicates();
        testRandom();
        testTable1024();
        testNamed();
        testScanToSlash();
        testPathTable();
        testSplitPath();
        testTimeInGap();
        testSelectEntry();
        testScaledPair();
        testListedNodes();
        return counters().failures - before;
    }
} // namespace tests
GA2_END_DISC_NS
