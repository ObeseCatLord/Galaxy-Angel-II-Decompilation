// Art-free synthetic tests for wave t49; expected values are worked out from the instruction listings with models that
// share no code with the natives (callees that the listings call are run directly where their effects are the oracle).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t49.h"
#include "ga2/vu0.h"
#include "w_t36_support.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;

    namespace
    {
        constexpr uint32_t kBlock49 = 0x00a00000u;
        constexpr uint32_t kBlockSize49 = 0x10000u;
        constexpr uint32_t kStack49 = 0x01fc0000u;

        // A live scheduler context and a heap seeded with one free block (as the t47 tests do).
        struct Env49
        {
            R5900Context &ctx;
            RuntimeScope scope;
            static R5900Context &boot()
            {
                installArena();
                return installContext();
            }
            Env49() : ctx(boot()), scope(ctx) { reseed(); }
            ~Env49() { ::ga2::g_env.ctx = nullptr; }
            void reseed()
            {
                installArena();
                seedHeap(kData_Heap_Default, kBlock49, kBlockSize49);
                resetContext();
            }
            // A fresh machine context (the arena is kept)
            void resetContext()
            {
                ctx = R5900Context{};
                ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f); // vf0 = (0, 0, 0, 1), Q = 1 as the runtime's main thread has them
                ctx.vu0_q = 1.0f;
                set(ctx, 29u, kStack49);
                set(ctx, 31u, 0x12345678u);
                ctx.pc = 0u;
                ::ga2::g_env.ctx = &ctx;
            }
        };

        void putString(uint32_t at, const std::string &text) { std::memcpy(mem(at), text.c_str(), text.size() + 1); }
        std::vector<uint8_t> snapshot(uint32_t from, uint32_t bytes) { return std::vector<uint8_t>(mem(from), mem(from) + bytes); }
        void fill(uint32_t from, uint32_t bytes, uint8_t value) { std::memset(mem(from), value, bytes); }
        float u2f(uint32_t b)
        {
            float f;
            std::memcpy(&f, &b, 4);
            return f;
        }
        uint32_t f2u(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
    }

    // The lui / addiu arithmetic of each listing against the generated addresses (zettai, mugen-1, mugen-2, eigou-1, eigou-2).
    int runWT49Addresses()
    {
        const int before = counters().failures;
        constexpr uint32_t vtbl[]{0x2D0000u + 0x3F28u, 0x2F0000u + 0x528u, 0x2D0000u + 0x5A28u, 0x300000u - 0x19D8u, 0x2F0000u + 0x15E8u};
        constexpr uint32_t name[]{0x2B0000u + 0x6668u, 0x2D0000u + 0x2B68u, 0x2C0000u - 0x7E98u, 0x2E0000u + 0xBE8u, 0x2D0000u + 0x3BE8u};
        GA2T_CHECK(kData_Vtbl_CCallbackDrawObj == vtbl[GA2_DISC] && kData_Ptr_RA_DrawObj_Name == name[GA2_DISC]);
        // the file string of C00421 (t0) and the heap (a0)
        constexpr uint32_t file[]{0x2E0000u - 0x6130u, 0x2F0000u + 0x66E0u, 0x2E0000u - 0x45B0u, 0x300000u + 0x4960u, 0x2F0000u + 0x77E0u};
        constexpr uint32_t heap[]{0x2B0000u + 0x6420u, 0x2D0000u + 0x2920u, 0x2B0000u + 0x7F20u, 0x2E0000u + 0x9A0u, 0x2D0000u + 0x39A0u};
        GA2T_CHECK(kData_File_Repalloc_2d9ed0 == file[GA2_DISC] && kData_Heap_Default == heap[GA2_DISC]);

        // C00949: the displacements of the stores of the listing, per disc, from the two lui values of the disc
        struct Words
        {
            uint32_t lowBase, highBase;
            int32_t d88, d80, d84, d9c, db0, dbc, d98;       // 0x2bca88 .. 0x2bca98 (against the low base)
            int32_t e48, e44, e4c, e940;                     // 0x7ead48, 0x7ead44, 0x7ead4c, 0x7ea940 (high base)
            int32_t t8;                                      // the base of the count (+0x1f0)
        };
        constexpr Words words[]{
            {0x2C0000u, 0x7F0000u, -0x3578, -0x3580, -0x357C, -0x3564, -0x3550, -0x3544, -0x3568, -0x52B8, -0x52BC, -0x52B4, -0x56C0, -0x3360},
            {0x2E0000u, 0x510000u, -0x7078, -0x7080, -0x707C, -0x7064, -0x7050, -0x7044, -0x7068, -0x7774, -0x7778, -0x7770, -0x7B80, -0x6E60},
            {0x2C0000u, 0x7F0000u, -0x1A78, -0x1A80, -0x1A7C, -0x1A64, -0x1A50, -0x1A44, -0x1A68, -0x3638, -0x363C, -0x3634, -0x3A40, -0x1860},
            {0x2E0000u, 0x510000u, 0x7008, 0x7000, 0x7004, 0x701C, 0x7030, 0x703C, 0x7018, 0x710C, 0x7108, 0x7110, 0x6D00, 0x7220},
            {0x2E0000u, 0x510000u, -0x5FF8, -0x6000, -0x5FFC, -0x5FE4, -0x5FD0, -0x5FC4, -0x5FE8, -0x62F4, -0x62F8, -0x62F0, -0x6700, -0x5DB8},
        };
        const Words &w = words[GA2_DISC];
        GA2T_CHECK(kData_Word_2bca88 == w.lowBase + static_cast<uint32_t>(w.d88));
        GA2T_CHECK(kData_Word_2bca80 == w.lowBase + static_cast<uint32_t>(w.d80));
        GA2T_CHECK(kData_Word_2bca84 == w.lowBase + static_cast<uint32_t>(w.d84));
        GA2T_CHECK(kData_Word_2bca9c == w.lowBase + static_cast<uint32_t>(w.d9c));
        GA2T_CHECK(kData_Word_2bcab0 == w.lowBase + static_cast<uint32_t>(w.db0));
        GA2T_CHECK(kData_Word_2bcabc == w.lowBase + static_cast<uint32_t>(w.dbc));
        GA2T_CHECK(kData_Word_2bca98 == w.lowBase + static_cast<uint32_t>(w.d98));
        GA2T_CHECK(kData_Word_7ead48 == w.highBase + static_cast<uint32_t>(w.e48));
        GA2T_CHECK(kData_Word_7ead44 == w.highBase + static_cast<uint32_t>(w.e44));
        GA2T_CHECK(kData_Word_7ead4c == w.highBase + static_cast<uint32_t>(w.e4c));
        GA2T_CHECK(kData_Word_7ea940 == w.highBase + static_cast<uint32_t>(w.e940));
        GA2T_CHECK(kData_Word_2bce90 == w.lowBase + static_cast<uint32_t>(w.t8) + 0x1F0u);

        // C00968: the count word (lui + lw displacement) and the table (lui + addiu, + 0x10 for the value words)
        constexpr uint32_t count[]{0x2C0000u - 0x355Cu, 0x2E0000u - 0x705Cu, 0x2C0000u - 0x1A5Cu, 0x2E0000u + 0x7024u, 0x2E0000u - 0x5FDCu};
        constexpr uint32_t table[]{0x7F0000u - 0x5C00u + 0x10u, 0x500000u + 0x7F40u + 0x10u, 0x7F0000u - 0x3F80u + 0x10u,
                                   0x510000u + 0x67C0u + 0x10u, 0x510000u - 0x6C40u + 0x10u};
        GA2T_CHECK(kData_Word_2bcaa4 == count[GA2_DISC] && kData_Table_7ea410 == table[GA2_DISC]);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT49Addresses);

    namespace
    {
        constexpr uint32_t kObj110 = 0x00b00000u;

        // C00110 model: words of the array at +0xc30, indexed by the signed first and last (64 bit compare)
        void model110(std::vector<uint32_t> &words, int64_t set, int64_t first, int64_t last)
        {
            if (!(first < last))
                return;
            const uint32_t count = static_cast<uint32_t>(last) - static_cast<uint32_t>(first);
            for (uint32_t k = 0; k < count; ++k)
            {
                const int64_t index = static_cast<int32_t>(static_cast<uint32_t>(first) + k);
                uint32_t &word = words[static_cast<size_t>(index + 8)];
                word = set != 0 ? (word | 1u) : (word & ~1u);
            }
        }
    }

    int runWT49BitRange()
    {
        const int before = counters().failures;
        installArena();
        struct Case
        {
            int64_t set, first, last;
        };
        const Case cases[] = {
            {1, 2, 6},   {0, 2, 6},   {1, 3, 3},   {1, 5, 2},   {1, -2, 1},   {0, -8, 3},  {1, 0x100000002ll, 5},
            {0, 2, 0x100000005ll},     {0x100000000ll, 1, 4},   {-1, 0, 3},   {0, 0, 1},    {1, -0x100000000ll + 2, 5},
            {1, static_cast<int64_t>(0x8000000000000000ull), 1},   // first is the smallest i64: 32 bit low word 0
        };
        for (const Case &c : cases)
        {
            // the words -8 .. 11 around the start of the array (the largest case writes four of them)
            std::vector<uint32_t> words(20);
            for (size_t i = 0; i < words.size(); ++i)
            {
                words[i] = (i & 1u) ? 0xa5a5a5a5u : 0x5a5a5a5au; // bit 0 set on the odd ones
                put32(kObj110 + 0xc30u + static_cast<uint32_t>(static_cast<int32_t>(i) - 8) * 4u, words[i]);
            }
            // the cases whose 32-bit count is huge are only run when it stays inside the window
            const uint32_t count = static_cast<uint32_t>(c.last) - static_cast<uint32_t>(c.first);
            if (c.first < c.last && count > 12u)
                continue;
            model110(words, c.set, c.first, c.last);
            Common_SetWordBit0Range_C00110(gptr<void>(kObj110), c.set, c.first, c.last);
            for (size_t i = 0; i < words.size(); ++i)
                GA2T_CHECK(get32(kObj110 + 0xc30u + static_cast<uint32_t>(static_cast<int32_t>(i) - 8) * 4u) == words[i]);
        }
        // the register compares: first > last as i64 although the low words would loop; set = 0x100000000 is non-zero
        put32(kObj110 + 0xc30u + 8u, 0xf0u);
        Common_SetWordBit0Range_C00110(gptr<void>(kObj110), 1, 0x100000002ll, 5);
        GA2T_CHECK(get32(kObj110 + 0xc30u + 8u) == 0xf0u);
        Common_SetWordBit0Range_C00110(gptr<void>(kObj110), 0x100000000ll, 2, 3);
        GA2T_CHECK(get32(kObj110 + 0xc30u + 8u) == 0xf1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT49BitRange);

    namespace
    {
        // C00176 model: the base name logic on std::string, the strncpy padding and the final zero byte
        std::vector<uint8_t> model176(const std::string &path, int64_t size, bool &strcpyPath)
        {
            std::vector<uint8_t> out(0x80, 0xee);
            size_t cut = path.rfind('/');
            if (cut == std::string::npos)
                cut = path.rfind('\\');
            std::string base = path;
            strcpyPath = false;
            if (cut != std::string::npos)
            {
                base = path.substr(cut + 1);
                strcpyPath = static_cast<int64_t>(base.size()) < size;
            }
            if (strcpyPath)
            {
                std::memcpy(out.data(), base.c_str(), base.size() + 1);
                return out;
            }
            const uint32_t n = static_cast<uint32_t>(size) - 1u;
            for (uint32_t i = 0; i < n; ++i)
                out[i] = i < base.size() ? static_cast<uint8_t>(base[i]) : 0u;
            out[n] = 0u; // the zero byte at dst + size - 1
            return out;
        }
    }

    int runWT49BaseName()
    {
        const int before = counters().failures;
        installArena();
        constexpr uint32_t dst = 0x00b10000u, src = 0x00b11000u;
        struct Case
        {
            const char *path;
            int64_t size;
        };
        const Case cases[] = {
            {"dir/file.txt", 0x20}, {"dir/file.txt", 8}, {"dir/file.txt", 9}, {"file.txt", 0x20}, {"a\\b\\cd", 0x10},
            {"a/b\\c", 0x10},       {"a\\b/c", 0x10},     {"x/abcdef", 0x100000003ll}, {"dir/", 5}, {"", 4}, {"q/ab", 1}, {"ab", 1},
            {"a/b/c/d", 2},         {"a/b/c/d", 1},       {"long/name.bin", 6},        {"long/name.bin", 0x100000000ll + 20},
            {"/", 3},               {"\\x", 2},
        };
        for (const Case &c : cases)
        {
            fill(dst, 0x80, 0xee);
            putString(src, c.path);
            bool strcpyPath = false;
            const std::vector<uint8_t> expected = model176(c.path, c.size, strcpyPath);
            const gptr<char> result = Common_CopyBaseName_C00176(gptr<char>(dst), gptr<const char>(src), c.size);
            GA2T_CHECK(result.addr == dst);
            GA2T_CHECK(snapshot(dst, 0x80) == expected);
            // the source is not changed
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(src)), c.path) == 0);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT49BaseName);

    namespace
    {
        struct Entry380
        {
            const char *name;
            int32_t current;
        };
        constexpr uint32_t kSelf380 = 0x00b20000u, kArray380 = 0x00b21000u, kEntries380 = 0x00b22000u, kNames380 = 0x00b23000u;

        void setup380(const std::vector<Entry380> &entries)
        {
            fill(kSelf380, 0x40, 0x5a);
            fill(kEntries380, 0x400, 0x77);
            put32(kSelf380 + 4u, kArray380);
            put32(kSelf380 + 8u, kArray380 + 4u * static_cast<uint32_t>(entries.size()));
            for (size_t i = 0; i < entries.size(); ++i)
            {
                const uint32_t e = kEntries380 + 0x40u * static_cast<uint32_t>(i);
                put32(kArray380 + 4u * static_cast<uint32_t>(i), e);
                put32(e + 4u, kNames380 + 0x20u * static_cast<uint32_t>(i));
                putString(kNames380 + 0x20u * static_cast<uint32_t>(i), entries[i].name);
                put32(e + 8u, static_cast<uint32_t>(entries[i].current));
            }
        }
    }

    int runWT49NamedEntry()
    {
        const int before = counters().failures;
        installArena();
        constexpr uint32_t kName = 0x00b24000u;
        struct Case
        {
            const char *find;
            int32_t current;
            int64_t count;
            uint32_t value;
        };
        const Case cases[] = {
            {"beta", 5, 10, 0x11111111u},   {"beta", 20, 10, 0x22222222u},  {"beta", -3, 10, 0x33333333u},
            {"beta", 7, 0, 0x44444444u},    {"beta", 7, 1, 0x55555555u},    {"beta", 3, 0x100000005ll, 0x66666666u},
            {"beta", 9, 5, 0u},             {"alpha", 2, 4, 0x77777777u},   {"gamma", 100, 100, 0xffffffffu},
            {"beta", 0x7fffffff, 0x80000000ll, 0x88888888u},               {"beta", static_cast<int32_t>(0x80000000u), 3, 1u},
            {"betaa", 5, 5, 9u},            {"bet", 5, 5, 9u},              {"BETA", 5, 5, 9u},  {"", 5, 5, 9u},
        };
        for (const Case &c : cases)
        {
            const std::vector<Entry380> entries{{"alpha", 11}, {"beta", c.current}, {"gamma", 12}, {"beta", 13}};
            setup380(entries);
            putString(kName, c.find);
            const std::vector<uint8_t> entriesBefore = snapshot(kEntries380, 0x400);
            const std::vector<uint8_t> selfBefore = snapshot(kSelf380, 0x40);
            Common_SetNamedEntryRange_C00380(gptr<void>(kSelf380), gptr<const char>(kName), static_cast<int32_t>(c.count), c.value);
            // the model: the first entry with that name
            std::vector<uint8_t> expected = entriesBefore;
            for (size_t i = 0; i < entries.size(); ++i)
            {
                if (std::strcmp(entries[i].name, c.find) != 0)
                    continue;
                const int32_t last = static_cast<int32_t>(static_cast<uint32_t>(c.count) - 1u);
                const int32_t high = std::max(last, 0);
                const int32_t low = std::max(std::min(entries[i].current, high), 0);
                uint8_t *e = expected.data() + 0x40u * i;
                const uint32_t w28 = c.value, w14 = 1u, wc = 0u, w10 = static_cast<uint32_t>(high), w8 = static_cast<uint32_t>(low);
                std::memcpy(e + 0x28, &w28, 4);
                std::memcpy(e + 0x14, &w14, 4);
                std::memcpy(e + 0xc, &wc, 4);
                std::memcpy(e + 0x10, &w10, 4);
                std::memcpy(e + 8, &w8, 4);
                break;
            }
            GA2T_CHECK(snapshot(kEntries380, 0x400) == expected);
            GA2T_CHECK(snapshot(kSelf380, 0x40) == selfBefore);
        }
        // an empty vector does nothing (not even a read of the first element)
        fill(kSelf380, 0x40, 0x5a);
        put32(kSelf380 + 4u, kArray380);
        put32(kSelf380 + 8u, kArray380);
        fill(kEntries380, 0x400, 0x77);
        putString(kName, "beta");
        Common_SetNamedEntryRange_C00380(gptr<void>(kSelf380), gptr<const char>(kName), 3, 1u);
        GA2T_CHECK(snapshot(kEntries380, 0x400) == std::vector<uint8_t>(0x400, 0x77));
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT49NamedEntry);

    int runWT49StateWords()
    {
        const int before = counters().failures;
        installArena();
        constexpr uint32_t kTable = 0x00b30000u;
        const uint32_t words[] = {kData_Word_2bca80, kData_Word_2bca84, kData_Word_2bca88, kData_Word_2bca98, kData_Word_2bca9c,
                                  kData_Word_2bcab0, kData_Word_2bcabc, kData_Word_7ead44, kData_Word_7ead48, kData_Word_7ead4c,
                                  kData_Word_7ea940};
#if GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kThree = 4u;
#else
        constexpr uint32_t kThree = 3u;
#endif
        const uint32_t expectedWords[] = {kThree, 7u, 0x31u, 0xffffffffu, 0xffffffffu, 0u, 0u, 0x24u, 1u, 0u, 0u};
        for (int32_t count : {0, 1, 3, 5, -1, -0x7fffffff - 1})
        {
            for (uint32_t w : words)
                put32(w, 0x77777777u);
            put32(kData_Word_2bce90, static_cast<uint32_t>(count));
            put32(kData_Word_2bce90 + 4u, kTable);
            fill(kTable, 0x24 * 6, 0xa5);
            GA2T_CHECK(Common_InitStateWordsAndClearEntries_C00949() == 1);
            for (size_t i = 0; i < sizeof words / sizeof words[0]; ++i)
                GA2T_CHECK(get32(words[i]) == expectedWords[i]);
            // the count and the table pointer are only read
            GA2T_CHECK(get32(kData_Word_2bce90) == static_cast<uint32_t>(count) && get32(kData_Word_2bce90 + 4u) == kTable);
            for (int32_t i = 0; i < 6; ++i)
            {
                // word +0x20 of the first count entries is cleared, nothing else of the table changes
                for (uint32_t off = 0; off < 0x24u; off += 4u)
                {
                    const bool cleared = off == 0x20u && i < count;
                    GA2T_CHECK(get32(kTable + 0x24u * static_cast<uint32_t>(i) + off) == (cleared ? 0u : 0xa5a5a5a5u));
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT49StateWords);

    namespace
    {
        constexpr uint32_t kBelow968 = 0x100u, kSlots968 = 0x20u;
        // The slot table of C00968 as bytes: 0x100 bytes below the table, then 0x20 slots of 0x40 bytes (the table has 0x14;
        // the others only matter for a count above 0x14)
        struct Slots
        {
            std::vector<uint8_t> bytes = std::vector<uint8_t>(kBelow968 + 0x40 * kSlots968, 0x33);
            uint8_t *at(int index) { return bytes.data() + kBelow968 + 0x40 * index; }
        };
    }

    int runWT49SlotTable()
    {
        const int before = counters().failures;
        installArena();
        constexpr uint32_t kName = 0x00b40000u;
        const uint32_t table = kData_Table_7ea410;
        struct Case
        {
            int32_t count;
            std::vector<int> used; // which slots of the first 0x14 hold text
            const char *name;
            uint32_t value;
        };
        std::vector<int> all, none, sparse{0, 1, 3}, tail{1, 2, 3}, almost;
        for (int i = 0; i < 0x14; ++i)
        {
            all.push_back(i);
            if (i != 0x13)
                almost.push_back(i);
        }
        const Case cases[] = {
            {0, none, "first", 0x1001u},        {1, {0}, "second", 0x1002u},       {3, {0, 1}, "third", 0x1003u},
            {3, tail, "free-first", 0x1004u},   {4, sparse, "gap", 0x1005u},       {0x13, all, "append-last", 0x1006u},
            {0x14, all, "full", 0x1007u},       {2, {0, 1}, "append", 0x1008u},    {-1, none, "negative", 0x1009u},
            {-3, all, "very-negative", 0x100au}, {0x14, almost, "late-gap", 0x100bu}, {0x16, all, "over", 0x100cu},
            {0x15, almost, "late-gap-over", 0x100du},
        };
        for (const Case &c : cases)
        {
            Slots model;
            for (int i = 0; i < 0x14; ++i)
            {
                uint8_t *p = model.at(i);
                const uint32_t marker = 0x9000u + static_cast<uint32_t>(i);
                std::memcpy(p, &marker, 4);
                std::memset(p + 0x10, 0, 0x30);
                if (std::find(c.used.begin(), c.used.end(), i) != c.used.end())
                    std::memcpy(p + 0x10, "used", 4);
            }
            std::memcpy(mem(table - kBelow968), model.bytes.data(), model.bytes.size());
            put32(kData_Word_2bcaa4, static_cast<uint32_t>(c.count));
            putString(kName, c.name);

            // the listing: the first free slot among the first count slots, else slot number count when below 0x14
            int target = -1000;
            for (int i = 0; i < c.count; ++i)
                if (model.at(i)[0x10] == 0)
                {
                    target = i;
                    break;
                }
            uint32_t countAfter = static_cast<uint32_t>(c.count);
            if (target == -1000 && c.count < 0x14)
            {
                target = c.count;
                countAfter = static_cast<uint32_t>(c.count) + 1u;
            }
            if (target != -1000)
            {
                uint8_t *p = model.at(target);
                std::memcpy(p + 0x10, c.name, std::strlen(c.name) + 1); // strcpy: the text and its zero byte
                std::memcpy(p, &c.value, 4);
            }
            Common_StoreNameInSlot_C00968(gptr<const char>(kName), c.value);
            GA2T_CHECK(snapshot(table - kBelow968, static_cast<uint32_t>(model.bytes.size())) == model.bytes);
            GA2T_CHECK(get32(kData_Word_2bcaa4) == countAfter);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT49SlotTable);

    namespace
    {
        constexpr uint32_t kCache = 0x00b50000u, kDst726 = 0x00b60000u, kEntries726 = 0x00b51000u;

        struct Cached
        {
            const char *name;
            std::vector<uint8_t> plain;
            std::vector<uint8_t> packed; // empty: stored as it is
        };

        // The ring list of the entries: self + 0x78 is the sentinel, the links are at +0x88 of the entries
        void setup726(const std::vector<Cached> &entries)
        {
            fill(kCache, 0x100, 0x5a);
            fill(kEntries726, 0x4000, 0);
            uint32_t previous = kCache + 0x78u;
            for (size_t i = 0; i < entries.size(); ++i)
            {
                const uint32_t e = kEntries726 + 0x400u * static_cast<uint32_t>(i);
                putString(e, entries[i].name);
                put32(e + 0x80u, static_cast<uint32_t>(entries[i].plain.size()));
                put32(e + 0x84u, static_cast<uint32_t>(entries[i].packed.size()));
                const std::vector<uint8_t> &data = entries[i].packed.empty() ? entries[i].plain : entries[i].packed;
                std::memcpy(mem(e + 0xc0u), data.data(), data.size());
                put32(previous, e + 0x88u); // previous node's next link (the sentinel's word 0 at +0x78 for the first)
                put32(e + 0x88u + 4u, previous);
                previous = e + 0x88u;
            }
            put32(previous, kCache + 0x78u);
            put32(kCache + 0x78u + 4u, previous);
        }
    }

    int runWT49CacheRead()
    {
        const int before = counters().failures;
        Env49 env;
        std::vector<uint8_t> hello{'h', 'e', 'l', 'l', 'o'};
        std::vector<uint8_t> text;
        for (int i = 0; i < 300; ++i)
            text.push_back(static_cast<uint8_t>("abcabcabdxyz"[i % 12]));
        const std::vector<uint8_t> storedBlock = arzBlock(hello, 0, false);
        const std::vector<uint8_t> lzssBlock = arzBlock(text, 1, false);
        const std::vector<Cached> entries{{"one", hello, {}}, {"two", hello, storedBlock}, {"three", text, lzssBlock},
                                          {"one", {'x', 'x'}, {}}, {"on", {'o'}, {}}};
        auto run = [&](const char *name, uint64_t limit) {
            putString(0x00b5f000u, name);
            fill(kDst726, 0x400, 0xcc);
            return Common_ReadCacheEntry_C00726(gptr<void>(kCache), gptr<const char>(0x00b5f000u), gptr<void>(kDst726), limit);
        };
        setup726(entries);
        const std::vector<uint8_t> cacheBefore = snapshot(kCache, 0x100);
        // stored entry: copied with memcpy; the first of two entries with the name wins
        GA2T_CHECK(run("one", 5) == 1u);
        GA2T_CHECK(std::memcmp(mem(kDst726), "hello", 5) == 0 && mem(kDst726)[5] == 0xcc);
        GA2T_CHECK(run("one", 4) == 0u && mem(kDst726)[0] == 0xcc);            // size 5 > limit 4
        GA2T_CHECK(run("one", 0x100000005ull) == 1u && std::memcmp(mem(kDst726), "hello", 5) == 0); // limit is a 64 bit value
        GA2T_CHECK(run("one", 0xffffffffull) == 1u && std::memcmp(mem(kDst726), "hello", 5) == 0);
        // the sizes compare as sign-extended words against a 64 bit limit: a negative size is larger than any small limit
        put32(kEntries726 + 0x80u, 0xfffffffeu);
        GA2T_CHECK(run("one", 0x7fffffffull) == 0u && mem(kDst726)[0] == 0xcc);
        put32(kEntries726 + 0x80u, 5u);
        // packed entries go through Arz_Decompress (stored block, then an LZSS block)
        GA2T_CHECK(run("two", 5) == 1u && std::memcmp(mem(kDst726), "hello", 5) == 0);
        GA2T_CHECK(run("two", 4) == 0u && mem(kDst726)[0] == 0xcc);
        GA2T_CHECK(run("three", 300) == 1u && std::memcmp(mem(kDst726), text.data(), 300) == 0);
        GA2T_CHECK(run("three", 299) == 0u && mem(kDst726)[0] == 0xcc);
        // the capacity handed to the decoder is the low word of limit: it passes the size test but not the decoder's
        GA2T_CHECK(run("three", 0x100000000ull + 100) == 1u && mem(kDst726)[0] == 0xcc);
        GA2T_CHECK(run("three", 0x100000000ull + 300) == 1u && std::memcmp(mem(kDst726), text.data(), 300) == 0);
        // names: exact compares, no entry, the later entries of the ring
        GA2T_CHECK(run("on", 1) == 1u && mem(kDst726)[0] == 'o' && mem(kDst726)[1] == 0xcc);
        GA2T_CHECK(run("o", 1) == 0u && run("ones", 5) == 0u && run("", 5) == 0u && run("ONE", 5) == 0u);
        GA2T_CHECK(snapshot(kCache, 0x100) == cacheBefore); // the cache object itself is not written
        // an empty ring
        setup726({});
        GA2T_CHECK(run("one", 5) == 0u && mem(kDst726)[0] == 0xcc);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT49CacheRead);

    namespace
    {
        constexpr uint32_t kSelf49 = 0x00c00000u, kOld49 = 0x00c20000u, kText49 = 0x00c30000u, kCounter49 = 0x00c40000u;

        // A vector object with one old node whose key text is 20 characters long: begin/end/capacity as given.
        void vectorSetup49(uint32_t begin, uint32_t end, uint32_t capacity)
        {
            for (uint32_t off = 0; off < 0x40u; off += 4u)
                put32(kSelf49 + off, 0x5a5a5a5au);
            put32(kSelf49 + 4u, begin);
            put32(kSelf49 + 8u, end);
            put32(kSelf49 + 0xcu, capacity);
            put32(kSelf49 + 0x10u, 0xffffffffu);
            put32(kOld49 + 4u, kText49 + 0x100u);
            putString(kText49 + 0x100u, "twenty characters!!!");
            putString(kText49, "key");
            putString(kText49 + 0x20u, "a key of twelve"); // 15 characters
        }
        gptr<void> allocate49(uint32_t bytes)
        {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u);
        }
    }

    // C00384: a type 4 node appended to a pointer vector (room, full, empty and full).
    int runWT49PushNode()
    {
        const int before = counters().failures;
        Env49 env;
        for (int mode = 0; mode < 3; ++mode)
        {
            for (const uint32_t counterStart : {0u, 41u, 0xffffffffu, 0x7fffffffu})
            {
                env.reseed();
                const uint32_t array = mode == 2 ? 0u : allocate49(0x10u).addr;
                if (mode == 0) // room in the vector, one old node
                {
                    put32(array, kOld49);
                    vectorSetup49(array, array + 4u, array + 0x10u);
                }
                else if (mode == 1) // full: C06133 grows the vector
                {
                    put32(array, kOld49);
                    vectorSetup49(array, array + 4u, array + 4u);
                }
                else // empty and full
                    vectorSetup49(0u, 0u, 0u);
                for (uint32_t off = 0; off < 0x40u; off += 4u)
                    put32(kCounter49 + off, 0x6b6b6b6bu);
                put32(kCounter49 + 0x24u, counterStart);
                Common_PushType4Node_C00384(gptr<void>(kSelf49), kText49, 0xa2a2a2a2u, 0xa3a3a3a3u, 0xa4a4a4a4u, gptr<void>(kCounter49));
                const uint32_t begin = get32(kSelf49 + 4u), end = get32(kSelf49 + 8u);
                GA2T_CHECK(end - begin == (mode == 2 ? 4u : 8u));
                const uint32_t node = get32(end - 4u);
                GA2T_CHECK(node >= kBlock49 && node < kBlock49 + kBlockSize49);
                if (mode != 2)
                    GA2T_CHECK(get32(begin) == kOld49);
                GA2T_CHECK(get32(node) == 4u && get32(node + 4u) == kText49);
                GA2T_CHECK(get32(node + 0x18u) == 0xa2a2a2a2u && get32(node + 0x1cu) == 0xa3a3a3a3u);
                GA2T_CHECK(get32(node + 0x20u) == 0xa4a4a4a4u && get32(node + 0x24u) == kCounter49);
                // the counter word is incremented; the other words of the counter object are not touched
                GA2T_CHECK(get32(kCounter49 + 0x24u) == counterStart + 1u);
                GA2T_CHECK(get32(kCounter49 + 0x20u) == 0x6b6b6b6bu && get32(kCounter49 + 0x28u) == 0x6b6b6b6bu);
                // C00388 ran: the cursor is clamped to 0 and the width is the longest key text (at least 8)
                GA2T_CHECK(get32(kSelf49 + 0x10u) == 0u);
                GA2T_CHECK(get32(kSelf49 + 0x20u) == (mode == 2 ? 8u : 20u));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT49PushNode);

    // C00421: the CCallbackDrawObj constructor and its ring node.
    int runWT49CallbackDrawObj()
    {
        const int before = counters().failures;
        Env49 env;
        constexpr uint32_t self = 0x00c50000u, head = 0x00c51000u, other = 0x00c52000u;
        for (int mode = 0; mode < 2; ++mode)
        {
            env.reseed();
            fill(kBlock49 + 0x10u, kBlockSize49 - 0x10u, 0xcc); // the node payloads are rewritten below
            seedHeap(kData_Heap_Default, kBlock49, kBlockSize49);
            put32(kData_Ptr_RA_DrawObj_Name, 0x00c53000u);
            putString(0x00c53000u, "RA_DrawObj");
            fill(self, 0x80, 0x5a);
            put32(self + 0x2cu, head);
            if (mode == 0) // an empty ring: the head points to itself
            {
                put32(head, head);
                put32(head + 4u, head);
            }
            else // one more node before the head
            {
                put32(head, other);
                put32(head + 4u, other);
                put32(other, head);
                put32(other + 4u, head);
            }
            const gptr<void> object = Common_NewCallbackDrawObj_C00421(gptr<void>(self));
            GA2T_CHECK(object.addr >= kBlock49 && object.addr < kBlock49 + kBlockSize49);
            // the 0x28 byte object: type 3, the vtable, everything else zero
            const uint32_t o = object.addr;
            GA2T_CHECK(get32(o) == 3u && get32(o + 0x1cu) == kData_Vtbl_CCallbackDrawObj);
            for (uint32_t off : {4u, 8u, 0xcu, 0x10u, 0x14u, 0x18u, 0x20u, 0x24u})
                GA2T_CHECK(get32(o + off) == 0u);
            // the ring node (0xc bytes) is the next allocation: +8 holds the object, +0 the head, +4 the old last node
            const uint32_t last = mode == 0 ? head : other;
            uint32_t node = 0u;
            for (uint32_t candidate = o + 0x20u; candidate < o + 0x400u; candidate += 0x10u)
                if (get32(candidate + 8u) == o && get32(candidate) == head)
                    node = candidate;
            GA2T_CHECK(node != 0u && node != o);
            GA2T_CHECK(get32(node + 4u) == last);
            GA2T_CHECK(get32(head + 4u) == node);
            GA2T_CHECK(get32(last) == node); // the old last node (the head itself for an empty ring) links to the new one
            GA2T_CHECK(get32(self + 0x2cu) == head && get32(self) == 0x5a5a5a5au);
            if (mode == 1)
                GA2T_CHECK(get32(head) == other && get32(other + 4u) == head);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT49CallbackDrawObj);

    // C00770: the look-at matrix builder, checked against C00750 run directly on the direction vector.
    int runWT49LookAtMatrix()
    {
        const int before = counters().failures;
        Env49 env;
        constexpr uint32_t pos = 0x00c60000u, target = 0x00c60010u, up = 0x00c60020u, out = 0x00c61000u, oracleOut = 0x00c62000u,
                           dir = 0x00c63000u;
        struct Case
        {
            std::array<float, 4> pos, target, up;
        };
        const Case cases[] = {
            {{1.0f, 2.0f, 3.0f, 4.0f}, {4.0f, 6.0f, 3.0f, 5.0f}, {0.0f, 1.0f, 0.0f, 0.0f}},
            {{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 5.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 0.0f}},
            {{-1.5f, 0.25f, 9.0f, 0.0f}, {2.5f, -3.75f, 1.0f, 2.0f}, {0.3f, 0.9f, 0.1f, 0.0f}},
            {{10.0f, 20.0f, 30.0f, 40.0f}, {10.5f, 20.0f, 30.0f, 40.0f}, {0.0f, 0.0f, 1.0f, 0.0f}},
        };
        for (int stock = 0; stock < 2; ++stock)
        {
            for (const Case &c : cases)
            {
                env.reseed();
                for (int i = 0; i < 4; ++i)
                {
                    put32(pos + 4u * static_cast<uint32_t>(i), f2u(c.pos[static_cast<size_t>(i)]));
                    put32(target + 4u * static_cast<uint32_t>(i), f2u(c.target[static_cast<size_t>(i)]));
                    put32(up + 4u * static_cast<uint32_t>(i), f2u(c.up[static_cast<size_t>(i)]));
                }
                fill(out, 0x40, 0xcd);
                // the oracle: the identity of the listing, then C00750 on target - pos (the four lanes subtracted in float)
                fill(oracleOut, 0x40, 0);
                put32(oracleOut + 0x30u + 12u, f2u(1.0f)); // vf4 = (0, 0, 0, 1)
                put32(oracleOut + 0x20u + 8u, f2u(1.0f));  // vf5 = (0, 0, 1, 0)
                put32(oracleOut + 0x10u + 4u, f2u(1.0f));  // vf6 = (0, 1, 0, 0)
                put32(oracleOut + 0x0u, f2u(1.0f));        // vf7 = (1, 0, 0, 0)
                for (int i = 0; i < 4; ++i)
                    put32(dir + 4u * static_cast<uint32_t>(i), f2u(c.target[static_cast<size_t>(i)] - c.pos[static_cast<size_t>(i)]));
                // vf4 .. vf7 as the listing's identity sequence leaves them (the callee may not write all of them)
                env.ctx.vu0_vf[4] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                env.ctx.vu0_vf[5] = _mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f);
                env.ctx.vu0_vf[6] = _mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f);
                env.ctx.vu0_vf[7] = _mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f);
                Vu0_BuildOrthonormalBasis_C00750(oracleOut, gptr<float>(dir), up);
                std::array<uint32_t, 16> expected{};
                for (size_t i = 0; i < 16; ++i)
                    expected[i] = get32(oracleOut + 4u * static_cast<uint32_t>(i));
                std::swap(expected[1], expected[4]); // +4 <-> +0x10
                std::swap(expected[2], expected[8]); // +8 <-> +0x20
                std::swap(expected[6], expected[9]); // +0x18 <-> +0x24
                expected[12] = f2u(c.pos[0]);
                expected[13] = f2u(c.pos[1]);
                expected[14] = f2u(c.pos[2]);
                // vf4..vf7 the oracle's call left
                std::array<uint32_t, 16> oracleVf{};
                for (unsigned r = 0; r < 4; ++r)
                    std::memcpy(&oracleVf[r * 4u], &env.ctx.vu0_vf[4 + r], 16);

                // the call under test: from the guest entry (stock) or plainly
                env.resetContext();
                constexpr uint32_t sentinelS0 = 0x11223344u, sentinelS1 = 0x55667788u, returnPc = 0x00123450u;
                set(env.ctx, 16u, 0xaaaa00000000ull | sentinelS0);
                set(env.ctx, 17u, 0xbbbb00000000ull | sentinelS1);
                set(env.ctx, 31u, returnPc);
                if (stock)
                    env.ctx.pc = kAddr_Vu0_BuildLookAtBasisMatrix_C00770;
                Vu0_BuildLookAtBasisMatrix_C00770(out, gptr<float>(pos), gptr<float>(target), up);
                for (size_t i = 0; i < 16; ++i)
                    GA2T_CHECK(get32(out + 4u * static_cast<uint32_t>(i)) == expected[i]);
                std::array<uint32_t, 16> vf{};
                for (unsigned r = 0; r < 4; ++r)
                    std::memcpy(&vf[r * 4u], &env.ctx.vu0_vf[4 + r], 16);
                GA2T_CHECK(vf == oracleVf);
                if (stock)
                {
                    // the guest return: sp and ra as at the entry, pc at the return address, the JR as the branch
                    GA2T_CHECK(get(env.ctx, 29u) == kStack49 && get(env.ctx, 31u) == returnPc);
                    GA2T_CHECK(env.ctx.pc == returnPc && env.ctx.branch_pc == kAddr_Vu0_BuildLookAtBasisMatrix_C00770 + 0xc0u);
                    GA2T_CHECK(get(env.ctx, 16u) == (0xaaaa00000000ull | sentinelS0) && get(env.ctx, 17u) == (0xbbbb00000000ull | sentinelS1));
                    // the float registers the lwc1 sequence leaves
                    GA2T_CHECK(f2u(env.ctx.f[0]) == f2u(c.pos[2]) && f2u(env.ctx.f[1]) == f2u(c.pos[1]));
                }
                else
                    GA2T_CHECK(get(env.ctx, 29u) == kStack49); // the frame is released
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT49LookAtMatrix);
} // namespace tests
GA2_END_DISC_NS
