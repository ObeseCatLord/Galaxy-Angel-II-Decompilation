// Art-free synthetic tests for wave t69, part 3: C00945 (the pick of the next name: four fixed names, then the entries of a
// table). Every scenario is written to guest memory, the host model below applies the listing's rules to a copy of the same
// bytes, and the guest bytes after the call must equal the model's. The model works on raw byte arrays (a 0x40 byte slot table,
// a 0x30 byte entry table, the name block) and finds names with its own C string compare.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t5.h"
#include "ga2/data_addr_wave_t63.h"
#include "ga2/data_addr_wave_t69.h"
#include "test_support.h"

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
        uint32_t rd32(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, mem(a), 4);
            return v;
        }
        void wr32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void wrStr(uint32_t a, const std::string &s) { std::memcpy(mem(a), s.c_str(), s.size() + 1); }

        constexpr uint32_t kEntries = 0x00c60000u; // the 0x30 byte entries (pointer word kData_Ptr_C00945)
        constexpr uint32_t kBlockLen = 0x240u;      // the name block image: base - 0x20 .. base + 0x220
        constexpr uint32_t kTableLen = 8u * 0x40u;
        constexpr uint32_t kEntryLen = 8u * 0x30u;

        using Bytes = std::vector<uint8_t>;
        std::string cstr(const Bytes &v, size_t at, size_t limit)
        {
            std::string s;
            for (size_t i = 0; i < limit && v[at + i] != 0; ++i)
                s.push_back(static_cast<char>(v[at + i]));
            return s;
        }
        int32_t word32(const Bytes &v, size_t at)
        {
            int32_t x;
            std::memcpy(&x, &v[at], 4);
            return x;
        }
        void setWord32(Bytes &v, size_t at, uint32_t x) { std::memcpy(&v[at], &x, 4); }

        struct Scenario
        {
            std::vector<std::pair<int32_t, std::string>> table; // C00966: word at +0, name at +0x10 of each 0x40 byte slot
            struct Entry
            {
                std::string name;
                uint32_t flags28;
                uint32_t kind2c;
            };
            std::vector<Entry> entries;
            std::string n1, n3, n4;
            int32_t exp3, exp4, exp5;
            uint32_t flags;
            int32_t loopCount;
        };

        // What the guest memory is expected to hold after the call.
        struct Model
        {
            Bytes table, entries, block, buffer;
            uint32_t state, flags;
            int32_t tableCount, entryCount;
            int category = 0; // 1..5: which step picked; 0: nothing
        };

        Model model(const Scenario &s)
        {
            Model m;
            const uint32_t base = kData_Base_C00945;
            m.table.assign(mem(kData_NamedTableEntries_7ea410), mem(kData_NamedTableEntries_7ea410) + kTableLen);
            m.entries.assign(mem(kEntries), mem(kEntries) + kEntryLen);
            m.block.assign(mem(base - 0x20u), mem(base - 0x20u) + kBlockLen);
            m.buffer.assign(mem(kData_Buffer_C00945), mem(kData_Buffer_C00945) + 0x20);
            m.state = 0x11111111u;
            m.flags = s.flags;
            m.tableCount = static_cast<int32_t>(s.table.size());
            m.entryCount = static_cast<int32_t>(s.entries.size());
            // the three lookups of the 0x40 byte table (C00966 / C00967) and the entry kind of C00970
            auto find = [&](const std::string &name) -> int32_t {
                for (int32_t i = 0; i < m.tableCount; ++i)
                    if (cstr(m.table, i * 0x40u + 0x10u, 0x30) == name)
                        return word32(m.table, i * 0x40u);
                return -1;
            };
            auto clearSlot = [&](const std::string &name) {
                for (int32_t i = 0; i < m.tableCount; ++i)
                    if (cstr(m.table, i * 0x40u + 0x10u, 0x30) == name)
                    {
                        m.table[i * 0x40u + 0x10u] = 0;
                        return;
                    }
            };
            auto kind4 = [&](const std::string &name) -> uint32_t {
                for (int32_t i = 0; i < m.entryCount; ++i)
                    if (cstr(m.entries, i * 0x30u, 0x28) == name)
                        return word32(m.entries, i * 0x30u + 0x2c) == 4 ? 1u : 0u;
                return 0u;
            };
            auto take = [&](const std::string &name) {
                std::memcpy(&m.buffer[0], name.c_str(), name.size() + 1);
                clearSlot(name);
                m.state = 0x3Eu;
            };
            if (find(s.n1) > 0)
            {
                take(s.n1);
                m.category = 1;
                return m;
            }
            {
                const int32_t found = find("icon.sys");
                if (found >= 0 && found != 0x3C4)
                {
                    std::memcpy(&m.buffer[0], "icon.sys", 9);
                    clearSlot("icon.sys");
                    m.state = 0x3Eu;
                    m.category = 2;
                    return m;
                }
            }
            {
                const int32_t found = find(s.n3);
                if (found >= 0 && found != s.exp3)
                {
                    take(s.n3);
                    m.category = 3;
                    return m;
                }
            }
            {
                const int32_t found = find(s.n4);
                if (((s.flags >> 3) & 1u) != 0u || (found >= 0 && found != s.exp4))
                {
                    take(s.n4);
                    m.flags = s.flags & 0xFFFFFFF7u;
                    m.category = 4;
                    return m;
                }
            }
            for (int32_t i = 0; i < s.loopCount; ++i)
            {
                const std::string name = cstr(m.entries, i * 0x30u, 0x28);
                const uint32_t k = kind4(name);
                const int32_t found = find(name);
                if (k != 0u || (found >= 0 && found != s.exp5))
                {
                    take(name);
                    setWord32(m.entries, i * 0x30u + 0x28, static_cast<uint32_t>(word32(m.entries, i * 0x30u + 0x28)) & 0xFFFFFFFEu);
                    m.category = 5;
                    return m;
                }
            }
            m.state = 0x3Fu;
            return m;
        }

        void write(const Scenario &s)
        {
            installArena();
            installContext();
            const uint32_t base = kData_Base_C00945;
            wrStr(base + 1u, s.n1);
            wrStr(base + 0x20u, s.n4);
            wrStr(base + 0x15Cu, s.n3);
            wr32(base + 0x1C0u, static_cast<uint32_t>(s.exp3));
            wr32(base + 0x1D4u, static_cast<uint32_t>(s.exp4));
            wr32(base + 0x1D8u, static_cast<uint32_t>(s.exp5));
            wr32(base + 0x1DCu, static_cast<uint32_t>(s.loopCount));
            wrStr(kData_Str_Icon_C00945, "icon.sys");
            wr32(kData_NamedTableCount_2bcaa4, static_cast<uint32_t>(s.table.size()));
            for (size_t i = 0; i < s.table.size(); ++i)
            {
                const uint32_t slot = kData_NamedTableEntries_7ea410 + 0x40u * static_cast<uint32_t>(i);
                std::memset(mem(slot), 0x5C, 0x40);
                wr32(slot, static_cast<uint32_t>(s.table[i].first));
                wrStr(slot + 0x10u, s.table[i].second);
            }
            wr32(kData_Count_C00970, static_cast<uint32_t>(s.entries.size()));
            wr32(kData_Ptr_C00945, kEntries);
            for (size_t i = 0; i < s.entries.size(); ++i)
            {
                const uint32_t e = kEntries + 0x30u * static_cast<uint32_t>(i);
                std::memset(mem(e), 0x3D, 0x30);
                wrStr(e, s.entries[i].name);
                wr32(e + 0x28u, s.entries[i].flags28);
                wr32(e + 0x2cu, s.entries[i].kind2c);
            }
            std::memset(mem(kData_Buffer_C00945), 0x77, 0x20);
            wr32(kData_State_C00945, 0x11111111u);
            wr32(kData_Flags_C00945, s.flags);
        }

        // Runs the scenario; returns the step that picked (0: none) and counts the failures through GA2T_CHECK.
        int run(const Scenario &s, int line)
        {
            write(s);
            const Model m = model(s);
            Common_PickChangedName_C00945();
            const bool ok = rd32(kData_State_C00945) == m.state && rd32(kData_Flags_C00945) == m.flags &&
                            Bytes(mem(kData_Buffer_C00945), mem(kData_Buffer_C00945) + 0x20) == m.buffer &&
                            Bytes(mem(kData_NamedTableEntries_7ea410), mem(kData_NamedTableEntries_7ea410) + kTableLen) == m.table &&
                            Bytes(mem(kEntries), mem(kEntries) + kEntryLen) == m.entries &&
                            Bytes(mem(kData_Base_C00945 - 0x20u), mem(kData_Base_C00945 - 0x20u) + kBlockLen) == m.block &&
                            rd32(kData_Ptr_C00945) == kEntries && rd32(kData_NamedTableCount_2bcaa4) == static_cast<uint32_t>(m.tableCount) &&
                            rd32(kData_Count_C00970) == static_cast<uint32_t>(m.entryCount);
            ::ga2test::check(ok, "C00945 scenario", GA2_DISC_NAME, line);
            return m.category;
        }
    }

    // The listing's lui/addiu numbers against the generated addresses.
    int runW69PickAddresses()
    {
        const int before = counters().failures;
        constexpr uint32_t d = GA2_DISC;
        constexpr uint32_t base[]{0x2C0000u - 0x3360u, 0x2E0000u - 0x6E60u, 0x2C0000u - 0x1860u, 0x2E0000u + 0x7220u, 0x2E0000u - 0x5DB8u};
        constexpr uint32_t state[]{0x2C0000u - 0x3578u, 0x2E0000u - 0x7078u, 0x2C0000u - 0x1A78u, 0x2E0000u + 0x7008u, 0x2E0000u - 0x5FF8u};
        constexpr uint32_t flags[]{0x2C0000u - 0x3560u, 0x2E0000u - 0x7060u, 0x2C0000u - 0x1A60u, 0x2E0000u + 0x7020u, 0x2E0000u - 0x5FE0u};
        constexpr uint32_t ptr[]{0x2C0000u - 0x3160u, 0x2E0000u - 0x6C60u, 0x2C0000u - 0x1660u, 0x2E0000u + 0x7420u, 0x2E0000u - 0x5BB8u};
        constexpr uint32_t icon[]{0x2E0000u - 0x37F0u, 0x300000u - 0x6FD0u, 0x2E0000u - 0x1C70u, 0x300000u + 0x72B0u, 0x300000u - 0x5D80u};
        constexpr uint32_t buffer[]{0x7F0000u - 0x52A8u, 0x510000u - 0x7760u, 0x7F0000u - 0x3628u, 0x510000u + 0x7120u, 0x510000u - 0x62E0u};
        GA2T_CHECK(kData_Base_C00945 == base[d] && kData_State_C00945 == state[d] && kData_Flags_C00945 == flags[d]);
        GA2T_CHECK(kData_Ptr_C00945 == ptr[d] && kData_Str_Icon_C00945 == icon[d] && kData_Buffer_C00945 == buffer[d]);
        // the first name is the lui / addiu pair base + 1 (-0x335f ...); the pointer word is C00970's
        constexpr uint32_t first[]{0x2C0000u - 0x335Fu, 0x2E0000u - 0x6E5Fu, 0x2C0000u - 0x185Fu, 0x2E0000u + 0x7221u, 0x2E0000u - 0x5DB7u};
        GA2T_CHECK(kData_Base_C00945 + 1u == first[d]);
        GA2T_CHECK(kData_Ptr_C00945 == kData_Ptr_C00970);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69PickAddresses);

    int runW69PickChangedName()
    {
        const int before = counters().failures;
        R5900Context *oldCtx = ::ga2::g_env.ctx;
        using Entry = Scenario::Entry;
        const std::vector<Entry> quiet = {{"e0", 0xFu, 0u}, {"e1", 0xFFFFFFFFu, 3u}, {"e2", 0x11u, 0u}};
        Scenario base;
        base.table = {{5, "other"}, {0, "n1"}, {-4, "n3"}, {9, "n4"}, {0x3C4, "icon.sys"}};
        base.entries = quiet;
        base.n1 = "n1";
        base.n3 = "n3";
        base.n4 = "n4";
        base.exp3 = -4;
        base.exp4 = 9;
        base.exp5 = 77;
        base.flags = 0x80000007u;
        base.loopCount = 3;
        int picked[6] = {};
        // nothing qualifies: the entry words are not in the table (-1), the four names are zero / negative / equal / 0x3c4
        picked[run(base, __LINE__)]++;
        // step 1: a positive word; a zero word, a negative word and a missing name are not enough
        {
            Scenario s = base;
            s.table[1].first = 1;
            picked[run(s, __LINE__)]++;
            s.table[1].first = 0x7FFFFFFF;
            picked[run(s, __LINE__)]++;
            s.table[1].first = -1;
            picked[run(s, __LINE__)]++;
            s.table[1].first = 0;
            picked[run(s, __LINE__)]++;
            s.n1 = "absent";
            picked[run(s, __LINE__)]++;
        }
        // step 2: icon.sys with a word other than 0x3c4 (0 and negative: 0 picks, negative does not)
        for (const int32_t word : {0, 1, 0x3C3, 0x3C5, -1, -0x3C4, 0x3C4})
        {
            Scenario s = base;
            s.table[4].first = word;
            picked[run(s, __LINE__)]++;
        }
        // step 3: the word differs from the expected word (read first); equal or negative does not pick
        for (const int32_t word : {-4, -3, 0, 1, 77, -1})
            for (const int32_t exp : {-4, 0, 5})
            {
                Scenario s = base;
                s.table[2].first = word;
                s.exp3 = exp;
                picked[run(s, __LINE__)]++;
            }
        // step 4: bit 3 of the flag word picks whatever the lookup says (and clears only that bit); otherwise a word that differs
        for (const uint32_t flags : {0x80000007u, 0x80000008u, 0x8u, 0xFFFFFFFFu, 0xFFFFFFF7u, 0u, 0x10u, 0x7FFFFFF0u})
            for (const int32_t word : {9, 10, -1, 0})
            {
                Scenario s = base;
                s.flags = flags;
                s.table[3].first = word;
                picked[run(s, __LINE__)]++;
                s.n4 = "absent";
                picked[run(s, __LINE__)]++;
            }
        // step 5: a kind 4 entry picks (the first entry of its text decides), as does a word that differs from the expected one
        for (int mode = 0; mode < 6; ++mode)
        {
            Scenario s = base;
            s.entries = {{"e0", 0xFu, 0u}, {"e1", 0xFFFFFFFFu, 4u}, {"e2", 0x11u, 0u}, {"e1", 0x5u, 0u}};
            s.loopCount = 4;
            if (mode == 1)
                s.entries[1].kind2c = 3u;
            if (mode == 2)
            {
                s.entries[1].kind2c = 0u;
                s.table.push_back({3, "e2"});
            }
            if (mode == 3)
            {
                s.entries[1].kind2c = 0u;
                s.table.push_back({77, "e2"}); // equal to the expected word: no pick
            }
            if (mode == 4)
            {
                s.entries[1].kind2c = 0u;
                s.entries[3].kind2c = 4u; // a duplicate name: the first entry decides
            }
            if (mode == 5)
            {
                s.entries[3].kind2c = 4u;
                s.entries[1].kind2c = 0u;
                s.table.push_back({-9, "e3"});
            }
            picked[run(s, __LINE__)]++;
            s.loopCount = 0;
            picked[run(s, __LINE__)]++;
            s.loopCount = -5;
            picked[run(s, __LINE__)]++;
            s.loopCount = 1;
            picked[run(s, __LINE__)]++;
            s.loopCount = 2;
            picked[run(s, __LINE__)]++;
        }
        // random combinations
        Rng rng(69);
        const std::vector<std::string> pool = {"n1", "n3", "n4", "icon.sys", "e0", "e1", "e2", "e3", "zz", "other"};
        const int32_t words[] = {-1, 0, 1, 5, 0x3C4, 7, -7, 77, 9, -4};
        for (int round = 0; round < 600; ++round)
        {
            Scenario s;
            const unsigned tableSize = rng.below(7);
            for (unsigned i = 0; i < tableSize; ++i)
                s.table.push_back({words[rng.below(10)], pool[rng.below(10)]});
            const unsigned entryCount = rng.below(5);
            for (unsigned i = 0; i < entryCount; ++i)
                s.entries.push_back({pool[rng.below(10)], rng.next(), rng.below(3) == 0 ? 4u : rng.below(5)});
            s.n1 = pool[rng.below(10)];
            s.n3 = pool[rng.below(10)];
            s.n4 = pool[rng.below(10)];
            s.exp3 = words[rng.below(10)];
            s.exp4 = words[rng.below(10)];
            s.exp5 = words[rng.below(10)];
            s.flags = rng.next();
            s.loopCount = rng.below(6) == 0 ? -static_cast<int32_t>(rng.below(3)) : static_cast<int32_t>(entryCount);
            picked[run(s, __LINE__)]++;
        }
        for (int category = 0; category <= 5; ++category)
            GA2T_CHECK(picked[category] > 0);
        ::ga2::g_env.ctx = oldCtx;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69PickChangedName);
}
GA2_END_DISC_NS
