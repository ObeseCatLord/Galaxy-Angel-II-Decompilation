// Art-free tests of the native functions of this tree, compiled once per disc (so every per-disc variant of every
// function is exercised with its own data addresses). No game data: the guest arena is filled with synthetic structures.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/libc_host.h"
#include "ga2/types/CIdxRead.h"
#include "runtime/ga2_kernel.h"
#include "test_support.h"

#include <cctype>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <map>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using ::ga2::types::CIdxRead;
    using ::ga2::types::IdxData;
    using ::ga2::types::IdxKey;
    using ::ga2::types::IdxSection;

    constexpr uint32_t kReentStruct = 0x00500000u;

    // The program's character class table (newlib's layout: entry 0 is for EOF, entry c + 1 for character c) and the
    // reentrancy structure, at this disc's addresses.
    void setupLibcData()
    {
        uint8_t *table = mem(kData_CtypeTable - 1);
        table[0] = 0;
        for (int c = 0; c < 256; ++c)
        {
            uint8_t f = 0;
            if (c < 32 || c == 127)
                f = 0x20;
            if (c >= 9 && c <= 13)
                f = 0x28;
            if (c == ' ')
                f = 0x88;
            if ((c >= 33 && c <= 47) || (c >= 58 && c <= 64) || (c >= 91 && c <= 96) || (c >= 123 && c <= 126))
                f = 0x10;
            if (c >= '0' && c <= '9')
                f = 0x04;
            if (c >= 'A' && c <= 'Z')
                f = (c <= 'F') ? 0x41 : 0x01;
            if (c >= 'a' && c <= 'z')
                f = (c <= 'f') ? 0x42 : 0x02;
            table[1 + c] = f;
        }
        ::ga2::store<uint32_t>(kData_ReentVar, kReentStruct);
        ::ga2::store<uint32_t>(kData_EmptyStringVar, kData_EmptyString);
        ::ga2::store<uint8_t>(kData_EmptyString, 0);
    }

    uint32_t putString(uint32_t at, const std::string &s)
    {
        std::memcpy(mem(at), s.c_str(), s.size() + 1);
        return at;
    }

    // ------------------------------------------------------------------------------------------------ libc

    bool skipForGlibc(const std::string &s, int base)
    {
        // The program's strtol (newlib) differs from glibc's where "0x" is not followed by a hex digit: it gives up on
        // the whole number (end = start), glibc keeps the leading "0". Not a property under test here.
        size_t i = 0;
        while (i < s.size() && (s[i] == ' ' || (s[i] >= 9 && s[i] <= 13)))
            ++i;
        if (i < s.size() && (s[i] == '+' || s[i] == '-'))
            ++i;
        if ((base == 0 || base == 16) && i + 1 < s.size() && s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X'))
        {
            const char n = i + 2 < s.size() ? s[i + 2] : '\0';
            if (!std::isxdigit(static_cast<unsigned char>(n)))
                return true;
        }
        // newer glibc also takes a "0b" prefix (base 0 or 2); the program's does not
        if ((base == 0 || base == 2) && i + 1 < s.size() && s[i] == '0' && (s[i + 1] == 'b' || s[i + 1] == 'B'))
            return true;
        return false;
    }

    void testLibc()
    {
        // strlen, strcmp, strcpy
        const std::vector<std::string> words = {"", "a", "abc", "abd", "abcd", "ab\xff", "ab\x01", "0123456789abcdef0123456789abcdef"};
        for (const auto &a : words)
        {
            for (const auto &b : words)
            {
                putString(0x00900000, a);
                putString(0x00900100, b);
                const int32_t got = host::strcmp(gptr<const char>(0x00900000), gptr<const char>(0x00900100));
                // sign and zero-ness equal the unsigned byte comparison
                int expect = 0;
                for (size_t k = 0;; ++k)
                {
                    const uint8_t x = k <= a.size() ? static_cast<uint8_t>(a.c_str()[k]) : 0;
                    const uint8_t y = k <= b.size() ? static_cast<uint8_t>(b.c_str()[k]) : 0;
                    if (x != y)
                    {
                        expect = x - y;
                        break;
                    }
                    if (x == 0)
                        break;
                }
                GA2T_CHECK(got == expect);
            }
            putString(0x00900000, a);
            GA2T_CHECK(host::strlen(gptr<const char>(0x00900000)) == a.size());
            std::memset(mem(0x00900200), 0x55, 64);
            host::strcpy(gptr<char>(0x00900200), gptr<const char>(0x00900000));
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(0x00900200)), a.c_str()) == 0);
            GA2T_CHECK(*mem(0x00900200 + a.size() + 1) == 0x55); // nothing written past the NUL
        }
        // strtol against the C library on random strings
        Rng rng(7);
        const char alphabet[] = " \t+-0123456789abcdefxXzZ_,";
        const int bases[] = {0, 10, 16, 8, 2, 36, 0, 10};
        int compared = 0;
        for (int n = 0; n < 40000; ++n)
        {
            std::string s;
            const uint32_t len = rng.below(14);
            for (uint32_t k = 0; k < len; ++k)
                s.push_back(alphabet[rng.below(sizeof(alphabet) - 1)]);
            const int base = bases[rng.below(8)];
            if (skipForGlibc(s, base))
                continue;
            putString(0x00900000, s);
            ::ga2::store<int32_t>(kReentStruct, 0);
            gptr<const char> end;
            const int64_t got = host::strtol_r(gptr<int32_t>(kReentStruct), gptr<const char>(0x00900000), &end, base);
            char *e = nullptr;
            errno = 0;
            const long long want = std::strtoll(s.c_str(), &e, base);
            const bool errMatch = (::ga2::load<int32_t>(kReentStruct) == 0x22) == (errno == ERANGE);
            if (got != want || end.addr != 0x00900000u + static_cast<uint32_t>(e - s.c_str()) || !errMatch)
            {
                std::fprintf(stderr, "strtol mismatch [%s] base %d: got %lld end+%u errno %d, want %lld end+%d errno %d\n", s.c_str(),
                             base, static_cast<long long>(got), end.addr - 0x00900000u, ::ga2::load<int32_t>(kReentStruct), want,
                             static_cast<int>(e - s.c_str()), errno);
            }
            GA2T_CHECK(got == want && end.addr == 0x00900000u + static_cast<uint32_t>(e - s.c_str()) && errMatch);
            ++compared;
        }
        GA2T_CHECK(compared > 20000);
        // the program's own quirk: "0x" without a digit gives up the whole number
        putString(0x00900000, "0xg");
        gptr<const char> end;
        GA2T_CHECK(host::strtol_r(gptr<int32_t>(kReentStruct), gptr<const char>(0x00900000), &end, 0) == 0);
        GA2T_CHECK(end.addr == 0x00900000u);
        // the wrapper reads the structure from the global word
        ::ga2::store<int32_t>(kReentStruct, 0);
        putString(0x00900000, "99999999999999999999");
        GA2T_CHECK(host::strtol(gptr<const char>(0x00900000), nullptr, 0) == INT64_MAX);
        GA2T_CHECK(::ga2::load<int32_t>(kReentStruct) == 0x22);
    }

    // ------------------------------------------------------------------------------------------------ ARZ

    struct SyscallRecord
    {
        int count = 0;
        uint32_t number = 0;
        uint64_t a0 = 0, a1 = 0, a2 = 0, a3 = 0;
    };
    SyscallRecord g_syscalls;
    uint64_t recordSyscall(uint32_t number, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3)
    {
        g_syscalls = SyscallRecord{g_syscalls.count + 1, number, a0, a1, a2, a3};
        return 0;
    }

    // Runs Arz_Decompress on a block; returns the result and leaves the output at 0x00800000, the size at 0x007f0000.
    int32_t runArz(const std::vector<uint8_t> &block, int32_t cap, int32_t srcSize = -1)
    {
        std::memcpy(mem(0x00700000), block.data(), block.size());
        ::ga2::store<int32_t>(0x007f0000, cap);
        std::memset(mem(0x00800000), 0xAA, 0x20000);
        return Arz_Decompress(gptr<uint8_t>(0x00800000), gptr<int32_t>(0x007f0000), gptr<const char>(0x00700000),
                              srcSize < 0 ? static_cast<int32_t>(block.size()) : srcSize);
    }

    void testArz()
    {
        ::ga2::kernel::g_syscallHook = &recordSyscall;
        Rng rng(11);
        std::vector<std::vector<uint8_t>> sets;
        sets.push_back({});
        sets.push_back({'x'});
        sets.push_back(std::vector<uint8_t>(5, 'a'));
        sets.push_back(std::vector<uint8_t>(40, 0));
        {
            std::vector<uint8_t> v;
            for (int k = 0; k < 6000; ++k)
                v.push_back("abc"[k % 3]);
            sets.push_back(v);
        }
        {
            std::vector<uint8_t> v; // incompressible, 5000 bytes: crosses the 0x1000 switch with literals only
            for (int k = 0; k < 5000; ++k)
                v.push_back(static_cast<uint8_t>(rng.next()));
            sets.push_back(v);
        }
        {
            std::vector<uint8_t> v; // text-like with repeats at many distances, 14000 bytes
            const std::string words[] = {"galaxy ", "angel ", "the ", "of ", "mugen ", "eigou ", "zettai ", "ryouiki "};
            while (v.size() < 14000)
            {
                const std::string &w = words[rng.below(8)];
                v.insert(v.end(), w.begin(), w.end());
            }
            sets.push_back(v);
        }
        {
            std::vector<uint8_t> v; // exactly 0x1000 and 0x1000 + 1 bytes
            for (int k = 0; k < 4096; ++k)
                v.push_back(static_cast<uint8_t>((k * 7) ^ (k >> 5)));
            sets.push_back(v);
            v.push_back(1);
            sets.push_back(v);
        }
        for (const auto &data : sets)
        {
            for (int spaced = 0; spaced < 2; ++spaced)
            {
                for (int method = 0; method < 2; ++method)
                {
                    const std::vector<uint8_t> block = arzBlock(data, method, spaced != 0);
                    const int32_t r = runArz(block, static_cast<int32_t>(data.size()));
                    // an empty block: the capacity 0 becomes -1, which is below the header size 0: refused
                    if (data.empty())
                    {
                        GA2T_CHECK(r == 0 && ::ga2::load<int32_t>(0x007f0000) == -1);
                        continue;
                    }
                    GA2T_CHECK(r == 1);
                    GA2T_CHECK(::ga2::load<int32_t>(0x007f0000) == static_cast<int32_t>(data.size()));
                    GA2T_CHECK(std::memcmp(mem(0x00800000), data.data(), data.size()) == 0);
                    GA2T_CHECK(mem(0x00800000)[data.size()] == 0xAA); // nothing written past the data
                }
            }
        }
        const std::vector<uint8_t> data = sets[6];
        std::vector<uint8_t> block = arzBlock(data, 1, false);
        // the decoder issues the FlushCache syscall (0x64) once per accepted block, with a0 = 0 and a1-a3 as the
        // original's registers hold them: byte 7 of the block << 24, the block's address and its length
        g_syscalls = SyscallRecord{};
        GA2T_CHECK(runArz(block, static_cast<int32_t>(data.size())) == 1);
        GA2T_CHECK(g_syscalls.count == 1 && g_syscalls.number == 0x64 && g_syscalls.a0 == 0);
        GA2T_CHECK(g_syscalls.a1 == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(block[7]) << 24))));
        GA2T_CHECK(g_syscalls.a2 == 0x00700000u && g_syscalls.a3 == block.size());
        g_syscalls = SyscallRecord{};
        GA2T_CHECK(runArz(block, static_cast<int32_t>(data.size()) - 1) == 0);
        GA2T_CHECK(g_syscalls.count == 0); // refused before the call
        // too small a capacity: the header size is compared first, nothing is written
        GA2T_CHECK(runArz(block, static_cast<int32_t>(data.size()) - 1) == 0);
        GA2T_CHECK(mem(0x00800000)[0] == 0xAA);
        // a capacity below 1 becomes -1 and stays
        GA2T_CHECK(runArz(block, 0) == 0 && ::ga2::load<int32_t>(0x007f0000) == -1);
        // bad tag, bad method, short blocks
        std::vector<uint8_t> bad = block;
        bad[0] = 'X';
        GA2T_CHECK(runArz(bad, 1 << 20) == 0);
        bad = block;
        bad[3] = 'z';
        GA2T_CHECK(runArz(bad, 1 << 20) == 0);
        bad = block;
        bad[3] = '2'; // a method this decoder does not have
        GA2T_CHECK(runArz(bad, 1 << 20) == 0);
        bad = block;
        bad[3] = 'a'; // a hex digit that is not 0 or 1
        GA2T_CHECK(runArz(bad, 1 << 20) == 0);
        GA2T_CHECK(runArz(block, 1 << 20, 7) == 0);
        // the payload decodes to more than the header says: stopped by the capacity checks, returns 0
        {
            const std::vector<uint8_t> blockSmallHeader = arzBlock(data, 1, false, 100);
            GA2T_CHECK(runArz(blockSmallHeader, 100) == 0);
        }
        // the original's off-by-one: a match is admitted when cap >= out + n + 2, and copies n + 3 bytes
        {
            std::vector<uint8_t> v;
            for (int k = 0; k < 100; ++k)
                v.push_back(static_cast<uint8_t>(rng.next()));
            std::vector<uint8_t> tail(v.begin() + 10, v.begin() + 28);
            v.insert(v.end(), tail.begin(), tail.end()); // the last token is an 18 byte match
            const std::vector<uint8_t> b = arzBlock(v, 1, false, static_cast<int>(v.size()) - 1);
            const int32_t r = runArz(b, static_cast<int32_t>(v.size()) - 1);
            GA2T_CHECK(r == 1);
            GA2T_CHECK(::ga2::load<int32_t>(0x007f0000) == static_cast<int32_t>(v.size())); // one past the capacity
            GA2T_CHECK(std::memcmp(mem(0x00800000), v.data(), v.size()) == 0);
        }
        // the source length decides where decoding stops, not the header size
        {
            std::vector<uint8_t> v(300, 'q');
            const std::vector<uint8_t> b = arzBlock(v, 1, false, 100);
            const int32_t r = runArz(b, 400);
            GA2T_CHECK(r == 1 && ::ga2::load<int32_t>(0x007f0000) == 300);
        }
    }

    // ------------------------------------------------------------------------------------------------ CIdxRead

    struct Entry
    {
        std::string key, value;
    };
    struct Section
    {
        std::string name;
        std::vector<Entry> entries;
    };

    uint32_t hashOf(const std::string &s)
    {
        uint32_t h = 0;
        for (unsigned char c : s)
            h = h * 0x25 + c;
        return h;
    }

    constexpr uint32_t kText = 0x00600000u;
    constexpr uint32_t kSections = 0x00610000u;
    constexpr uint32_t kKeys = 0x00620000u;
    constexpr uint32_t kData = 0x00630000u;
    constexpr uint32_t kReader = 0x00640000u;

    std::vector<std::pair<int, std::string>> g_keyOrder;

    // Lays the table out as the loader does: strings in a text block, a 12 byte record per section, a 20 byte record per
    // key (id = the number after '#', else -1).
    void buildTable(const std::vector<Section> &secs)
    {
        uint32_t textAt = kText;
        uint32_t keyIndex = 0;
        for (size_t s = 0; s < secs.size(); ++s)
        {
            const uint32_t name = textAt;
            putString(name, secs[s].name);
            textAt += static_cast<uint32_t>(secs[s].name.size()) + 1;
            ::ga2::store<uint32_t>(kSections + 12 * s + 0, hashOf(secs[s].name));
            ::ga2::store<uint32_t>(kSections + 12 * s + 4, name);
            ::ga2::store<uint32_t>(kSections + 12 * s + 8, keyIndex);
            for (const Entry &e : secs[s].entries)
            {
                const uint32_t key = textAt;
                putString(key, e.key);
                textAt += static_cast<uint32_t>(e.key.size()) + 1;
                const uint32_t value = textAt;
                putString(value, e.value);
                textAt += static_cast<uint32_t>(e.value.size()) + 1;
                const uint32_t at = kKeys + 20 * keyIndex;
                ::ga2::store<uint32_t>(at + 0, hashOf(e.key));
                ::ga2::store<int32_t>(at + 4, !e.key.empty() && e.key[0] == '#' ? std::atoi(e.key.c_str() + 1) : -1);
                ::ga2::store<uint32_t>(at + 8, key);
                ::ga2::store<uint32_t>(at + 12, value);
                ::ga2::store<int32_t>(at + 16, static_cast<int32_t>(e.value.size()));
                ++keyIndex;
            }
        }
        ::ga2::store<int32_t>(kData + 0, 1);
        ::ga2::store<uint32_t>(kData + 4, kText);
        ::ga2::store<uint32_t>(kData + 8, kSections);
        ::ga2::store<uint32_t>(kData + 12, kKeys);
        ::ga2::store<uint32_t>(kData + 16, static_cast<uint32_t>(secs.size()));
        ::ga2::store<int32_t>(kData + 20, static_cast<int32_t>(keyIndex));
        ::ga2::store<uint32_t>(kReader + 0, 0);
        ::ga2::store<uint32_t>(kReader + 4, 1);
        ::ga2::store<uint32_t>(kReader + 8, 0);
        ::ga2::store<uint32_t>(kReader + 12, kData);
    }

    gptr<CIdxRead> reader() { return gptr<CIdxRead>(kReader); }
    gptr<const char> str(uint32_t at, const std::string &s) { return gptr<const char>(putString(at, s)); }
    std::string cstr(gptr<const char> p)
    {
        std::string s;
        for (uint32_t i = 0; p[i] != '\0'; ++i)
            s.push_back(p[i]);
        return s;
    }

    void testIdx()
    {
        const std::vector<Section> secs = {
            {"Alpha",
             {{"#1", "10"},
              {"#2", "20,30,40"},
              {"name", "Bob"},
              {"num", "0x1f"},
              {"big", "99999999999"},
              {"ovf", "99999999999999999999"},
              {"neg", "-12"},
              {"low", "-3000000000"},
              {"empty", ""},
              {"text", "abc"},
              {"#7", "7,x"},
              {"#9", "1,2,,4"},
              {"longv", "0123456789abcdef"}}},
            {"Beta", {{"#1", "111"}, {"only", "5"}}},
            {"Gamma", {}},
            {"Delta", {{"#3", "3"}}},
        };
        setupLibcData();
        buildTable(secs);
        const uint32_t kOut = 0x00700000u;
        const uint32_t kName = 0x00710000u;

        // before a section is selected
        GA2T_CHECK(CIdxRead_GetKeyCount(reader()) == 0);
        GA2T_CHECK(CIdxRead_GetMaxId(reader()) == -1);
        GA2T_CHECK(CIdxRead_GetIdAt(reader(), 0) == -1);
        GA2T_CHECK(CIdxRead_GetKeyAt(reader(), 0).addr == 0);
        GA2T_CHECK(CIdxRead_GetStrPtrFromKey(reader(), str(kName, "name"), gptr<const char>(0x1234)).addr == 0);
        GA2T_CHECK(CIdxRead_GetStrPtrFromIdx(reader(), 1, gptr<const char>(0x1234)).addr == 0);
        GA2T_CHECK(CIdxRead_GetIntFromIdx(reader(), 1, 77) == 77);
        GA2T_CHECK(CIdxRead_GetIntFromKey(reader(), str(kName, "num"), 77) == 77);
        GA2T_CHECK(CIdxRead_EnumEntry(reader(), 0, gptr<int32_t>(0), gptr<gptr<const char>>(0), gptr<const char>(5)).addr == 0);
        GA2T_CHECK(CIdxRead_GetSectionFirstKey(reader()) == 0);

        // sections
        GA2T_CHECK(CIdxRead_FindSection(reader(), str(kName, "Gamma")) == 2);
        GA2T_CHECK(CIdxRead_FindSection(reader(), str(kName, "Nope")) == 0xffffffffu);
        GA2T_CHECK(CIdxRead_HasSection(reader(), str(kName, "Delta")) == 1);
        GA2T_CHECK(CIdxRead_HasSection(reader(), str(kName, "delta")) == 0);
        GA2T_CHECK(CIdxRead_OpenSection(reader(), str(kName, "Nope")) == 0);
        GA2T_CHECK((::ga2::load<uint32_t>(kReader + 4) & 2) == 0);
        GA2T_CHECK(CIdxRead_OpenSection(reader(), str(kName, "Beta")) == 1);
        GA2T_CHECK(::ga2::load<uint32_t>(kReader + 8) == 1 && (::ga2::load<uint32_t>(kReader + 4) & 3) == 3);
        GA2T_CHECK(CIdxRead_GetKeyCount(reader()) == 2);
        GA2T_CHECK(CIdxRead_GetSectionFirstKey(reader()) == 13 && CIdxRead_GetSectionEndKey(reader()) == 15);
        GA2T_CHECK(CIdxRead_OpenSection(reader(), str(kName, "Gamma")) == 1);
        GA2T_CHECK(CIdxRead_GetKeyCount(reader()) == 0 && CIdxRead_GetMaxId(reader()) == -1);
        GA2T_CHECK(CIdxRead_OpenSection(reader(), str(kName, "Delta")) == 1);
        GA2T_CHECK(CIdxRead_GetSectionEndKey(reader()) == 16); // the last section ends at the key count
        CIdxRead_CloseSection(reader());
        GA2T_CHECK((::ga2::load<uint32_t>(kReader + 4) & 2) == 0 && ::ga2::load<uint32_t>(kReader + 8) == 0);
        // no table loaded: a section cannot be opened
        ::ga2::store<uint32_t>(kReader + 4, 0);
        GA2T_CHECK(CIdxRead_OpenSection(reader(), str(kName, "Alpha")) == 0);
        ::ga2::store<uint32_t>(kReader + 4, 1);

        GA2T_CHECK(CIdxRead_OpenSection(reader(), str(kName, "Alpha")) == 1);
        const auto &alpha = secs[0].entries;
        GA2T_CHECK(CIdxRead_GetKeyCount(reader()) == static_cast<int32_t>(alpha.size()));
        GA2T_CHECK(CIdxRead_GetMaxId(reader()) == 9);
        for (size_t k = 0; k < alpha.size(); ++k)
        {
            const int32_t id = !alpha[k].key.empty() && alpha[k].key[0] == '#' ? std::atoi(alpha[k].key.c_str() + 1) : -1;
            GA2T_CHECK(CIdxRead_GetIdAt(reader(), static_cast<int32_t>(k)) == id);
            GA2T_CHECK(cstr(CIdxRead_GetKeyAt(reader(), static_cast<int32_t>(k))) == alpha[k].key);
            ::ga2::store<int32_t>(kOut, 0x5555);
            ::ga2::store<uint32_t>(kOut + 4, 0x5555);
            const gptr<const char> v = CIdxRead_EnumEntry(reader(), static_cast<int32_t>(k), gptr<int32_t>(kOut),
                                                          gptr<gptr<const char>>(kOut + 4), gptr<const char>(0x77));
            GA2T_CHECK(cstr(v) == alpha[k].value);
            GA2T_CHECK(::ga2::load<int32_t>(kOut) == id);
            GA2T_CHECK(cstr(gptr<const char>(::ga2::load<uint32_t>(kOut + 4))) == alpha[k].key);
        }
        GA2T_CHECK(CIdxRead_GetIdAt(reader(), 13) == -1 && CIdxRead_GetKeyAt(reader(), 13).addr == 0);
        // EnumEntry past the end, with and without the out pointers
        ::ga2::store<int32_t>(kOut, 0x5555);
        ::ga2::store<uint32_t>(kOut + 4, 0x5555);
        GA2T_CHECK(CIdxRead_EnumEntry(reader(), 13, gptr<int32_t>(kOut), gptr<gptr<const char>>(kOut + 4), gptr<const char>(0x77)).addr == 0x77);
        GA2T_CHECK(::ga2::load<int32_t>(kOut) == -1 && ::ga2::load<uint32_t>(kOut + 4) == kData_EmptyString);
        GA2T_CHECK(CIdxRead_EnumEntry(reader(), 13, gptr<int32_t>(0), gptr<gptr<const char>>(0), gptr<const char>(0x78)).addr == 0x78);

        // strings by id and by key
        GA2T_CHECK(cstr(CIdxRead_GetStrPtrFromIdx(reader(), 2, gptr<const char>(0))) == "20,30,40");
        GA2T_CHECK(CIdxRead_GetStrPtrFromIdx(reader(), 55, gptr<const char>(0x99)).addr == 0x99);
        GA2T_CHECK(cstr(CIdxRead_GetStrPtrFromKey(reader(), str(kName, "name"), gptr<const char>(0))) == "Bob");
        GA2T_CHECK(CIdxRead_GetStrPtrFromKey(reader(), str(kName, "nope"), gptr<const char>(0x99)).addr == 0x99);
        GA2T_CHECK(cstr(CIdxRead_GetStrPtrFromKey(reader(), str(kName, "#7"), gptr<const char>(0))) == "7,x");
        std::memset(mem(kOut), 0x55, 64);
        GA2T_CHECK(CIdxRead_GetStrFromIdx(reader(), 2, gptr<char>(kOut), 64, gptr<const char>(0)) == 1);
        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(kOut)), "20,30,40") == 0 && mem(kOut)[9] == 0x55);
        std::memset(mem(kOut), 0x55, 64);
        GA2T_CHECK(CIdxRead_GetStrFromIdx(reader(), 2, gptr<char>(kOut), 9, gptr<const char>(0)) == 1); // exactly fits
        GA2T_CHECK(CIdxRead_GetStrFromIdx(reader(), 2, gptr<char>(kOut), 8, str(kName, "dflt")) == 0);    // one short: default
        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(kOut)), "dflt") == 0);
        GA2T_CHECK(CIdxRead_GetStrFromIdx(reader(), 99, gptr<char>(kOut), 8, gptr<const char>(0)) == 0);
        GA2T_CHECK(mem(kOut)[0] == 0); // null default: the empty string
        std::memset(mem(kOut), 0x55, 64);
        GA2T_CHECK(CIdxRead_GetStrFromIdx(reader(), 2, gptr<char>(kOut), 0, gptr<const char>(0)) == 0 && mem(kOut)[0] == 0x55);
        GA2T_CHECK(CIdxRead_GetStrFromIdx(reader(), 2, gptr<char>(0), 8, gptr<const char>(0)) == 0);
        GA2T_CHECK(CIdxRead_GetStrFromKey(reader(), str(kName, "longv"), gptr<char>(kOut), 64, gptr<const char>(0)) == 1);
        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(kOut)), "0123456789abcdef") == 0);
        GA2T_CHECK(CIdxRead_GetStrFromKey(reader(), str(kName, "longv"), gptr<char>(kOut), 16, str(kName + 64, "d2")) == 0);
        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(kOut)), "d2") == 0);
        GA2T_CHECK(CIdxRead_GetStrFromKey(reader(), gptr<const char>(0), gptr<char>(kOut), 16, str(kName + 64, "d3")) == 0);
        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(kOut)), "d3") == 0);
        GA2T_CHECK(CIdxRead_GetStrFromKey(reader(), str(kName, "zzz"), gptr<char>(kOut), 16, gptr<const char>(0)) == 0 && mem(kOut)[0] == 0);

        // ints
        ::ga2::store<int32_t>(kReentStruct, 0);
        GA2T_CHECK(CIdxRead_GetIntFromIdx(reader(), 1, -5) == 10);
        GA2T_CHECK(CIdxRead_GetIntFromIdx(reader(), 42, -5) == -5);
        GA2T_CHECK(CIdxRead_GetIntFromKey(reader(), str(kName, "num"), -5) == 31);
        GA2T_CHECK(CIdxRead_GetIntFromKey(reader(), str(kName, "neg"), -5) == -12);
        GA2T_CHECK(CIdxRead_GetIntFromKey(reader(), str(kName, "big"), -5) == static_cast<int32_t>(99999999999ll));
        GA2T_CHECK(CIdxRead_GetIntFromKey(reader(), str(kName, "low"), -5) == 0);
        GA2T_CHECK(CIdxRead_GetIntFromKey(reader(), str(kName, "empty"), -5) == -5);
        GA2T_CHECK(CIdxRead_GetIntFromKey(reader(), str(kName, "text"), -5) == 0); // not a number: strtol gives 0
        GA2T_CHECK(::ga2::load<int32_t>(kReentStruct) == 0);
        GA2T_CHECK(CIdxRead_GetIntFromKey(reader(), str(kName, "ovf"), -5) == 0);
        GA2T_CHECK(::ga2::load<int32_t>(kReentStruct) == 0x22);
        GA2T_CHECK(CIdxRead_GetIntFromKey(reader(), str(kName, "nope"), -5) == -5);
        GA2T_CHECK(CIdxRead_GetIntFromIdx(reader(), 7, -5) == 7);
        // lists
        int32_t want3[3] = {20, 30, 40};
        std::memset(mem(kOut), 0xEE, 64);
        GA2T_CHECK(CIdxRead_GetIntsFromIdx(reader(), 2, gptr<int32_t>(kOut), 8) == 3);
        GA2T_CHECK(std::memcmp(mem(kOut), want3, 12) == 0 && ::ga2::load<uint32_t>(kOut + 12) == 0xEEEEEEEEu);
        GA2T_CHECK(CIdxRead_GetIntsFromIdx(reader(), 2, gptr<int32_t>(kOut), 2) == 2);
        GA2T_CHECK(CIdxRead_GetIntsFromIdx(reader(), 2, gptr<int32_t>(kOut), 0) == 0);
        GA2T_CHECK(CIdxRead_GetIntsFromIdx(reader(), 7, gptr<int32_t>(kOut), 8) == 1); // "7,x": 7 then no number
        GA2T_CHECK(CIdxRead_GetIntsFromIdx(reader(), 9, gptr<int32_t>(kOut), 8) == 2); // "1,2,,4": stops at the empty element
        GA2T_CHECK(CIdxRead_GetIntsFromIdx(reader(), 55, gptr<int32_t>(kOut), 8) == 0);
        GA2T_CHECK(CIdxRead_GetIntsFromKey(reader(), str(kName, "#2"), gptr<int32_t>(kOut), 8) == 3);
        GA2T_CHECK(CIdxRead_GetIntsFromKey(reader(), str(kName, "#2"), gptr<int32_t>(kOut), 1) == 1);
        GA2T_CHECK(CIdxRead_GetIntsFromKey(reader(), str(kName, "nope"), gptr<int32_t>(kOut), 8) == 0);
        GA2T_CHECK(Idx_ParseInts(str(kName, "5,6,7"), gptr<int32_t>(kOut), 8) == 3 && ::ga2::load<int32_t>(kOut + 8) == 7);
        GA2T_CHECK(Idx_ParseInts(str(kName, "5,6,7"), gptr<int32_t>(kOut), 2) == 2);
        GA2T_CHECK(Idx_ParseInts(str(kName, "5,"), gptr<int32_t>(kOut), 8) == 1);
        GA2T_CHECK(Idx_ParseInts(str(kName, "x"), gptr<int32_t>(kOut), 8) == 0);
        GA2T_CHECK(Idx_ParseInts(str(kName, "5"), gptr<int32_t>(kOut), 0) == 0);
        // enumerated ints
        GA2T_CHECK(CIdxRead_EnumEntryInt(reader(), 0, gptr<int32_t>(0), gptr<gptr<const char>>(0), -5) == 10);
        GA2T_CHECK(CIdxRead_EnumEntryInt(reader(), 3, gptr<int32_t>(0), gptr<gptr<const char>>(0), -5) == 31);
        GA2T_CHECK(CIdxRead_EnumEntryInt(reader(), 8, gptr<int32_t>(0), gptr<gptr<const char>>(0), -5) == 0); // empty value
        GA2T_CHECK(CIdxRead_EnumEntryInt(reader(), 99, gptr<int32_t>(0), gptr<gptr<const char>>(0), -5) == -5);
    }

    int run()
    {
        installArena();
        setupLibcData();
        const int before = counters().failures;
        testLibc();
        testArz();
        testIdx();
        return counters().failures - before;
    }
}
GA2_END_DISC_NS
