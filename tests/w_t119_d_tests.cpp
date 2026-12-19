// t119: art-free test of C01803 (Game_LoadIdxRecordVector_C01803, src/game/w_t119_idxrec.cpp). A synthetic CIdxRead section holds
// the count keys, the ids with the seven ints of each record and the names; the vector, the int keyed tree and the default heap are
// built in guest memory. Expected records are computed from the ints the test wrote (independently of the native); the per-disc
// layout numbers come from the listings (0x20 byte records, fields at +0xE .. on most discs; 0x24 byte records on eigou-1).
#include "w_t44_idx_env.h"
#include "w_t36_support.h"

#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t36.h"

#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    inline void note119(const char *name, int checks0)
    {
        std::fprintf(stderr, "[t119] %s %s: %d checks\n", name, GA2_DISC_NAME, ::ga2test::counters().checks - checks0);
    }

    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;
    using namespace t40;
    using namespace t44idx;

    namespace
    {
        constexpr uint32_t L119d(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Str_C01803_A_t119 == L119d(0x2E, 0x290) && kData_Str_C01803_B_t119 == L119d(0x2E, 0x2A0));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Str_C01803_A_t119 == L119d(0x30, -0x2A80) && kData_Str_C01803_B_t119 == L119d(0x30, -0x2A70));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Str_C01803_A_t119 == L119d(0x2E, 0x1F30) && kData_Str_C01803_B_t119 == L119d(0x2E, 0x1F40));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Str_C01803_A_t119 == L119d(0x31, -0x4450) && kData_Str_C01803_B_t119 == L119d(0x31, -0x4440));
#else
        static_assert(kData_Str_C01803_A_t119 == L119d(0x30, -0x1650) && kData_Str_C01803_B_t119 == L119d(0x30, -0x1640));
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kStride = 0x24u, kFrame = 0xF0u, kSaves = 0xA0u, kLookup = 0x14u, kName = 0x18u;
#else
        constexpr uint32_t kStride = 0x20u, kFrame = 0xE0u, kSaves = 0x90u, kLookup = 0x18u, kName = 0x1Cu;
#endif
        constexpr uint32_t kSelf = 0x00700000u, kTree = 0x00710000u, kHeader = 0x00711000u, kNodes = 0x00712000u, kStore = 0x00720000u;

        struct Rec
        {
            int32_t ints[7];
            bool hasName;
        };

        // The record the original builds from the seven ints (word 3 doubles as the tree key); `look` is the lookup field.
        void expectRecord(uint8_t *rec, const Rec &r, uint32_t look, uint32_t nameAddr)
        {
            auto w = [&](uint32_t off, uint32_t v) { std::memcpy(rec + off, &v, 4); };
            const uint32_t i[7] = {static_cast<uint32_t>(r.ints[0]), static_cast<uint32_t>(r.ints[1]), static_cast<uint32_t>(r.ints[2]),
                                   static_cast<uint32_t>(r.ints[3]), static_cast<uint32_t>(r.ints[4]), static_cast<uint32_t>(r.ints[5]),
                                   static_cast<uint32_t>(r.ints[6])};
#if GA2_DISC_IS(EIGOU_1)
            rec[0x1F] = static_cast<uint8_t>(i[0]);
            rec[0x20] = static_cast<uint8_t>(i[1]);
            w(4, i[2]);
            w(8, i[3]);
            rec[0x1E] = static_cast<uint8_t>(i[4]);
            const uint16_t half = static_cast<uint16_t>(i[5]);
            std::memcpy(rec + 0x1C, &half, 2);
            w(0, i[6]);
            w(0x10, 0u);
#else
            rec[0xE] = static_cast<uint8_t>(i[0]);
            rec[0xF] = static_cast<uint8_t>(i[1]);
            w(4, i[2]);
            w(8, i[3]);
            rec[0xC] = static_cast<uint8_t>(i[4]);
            rec[0xD] = static_cast<uint8_t>(i[5]);
            w(0, i[6]);
            w(0x14, 0u);
#endif
            w(kLookup, look);
#if GA2_DISC_IS(EIGOU_1)
            w(kLookup, look);
#endif
            w(kName, nameAddr);
        }
    }

    int runW119IdxRecords()
    {
        const int checks0 = ::ga2test::counters().checks;
        GEnv f;
        const int before = ::ga2test::counters().failures;
        setupLibc();
        strtodenv::seedDivisionTables();
        // the tree: root key 9 with leaves 5 and 20 (nodes: left +8, right +0xC, key +0x10, data +0x14; header: root +4, leftmost +8)
        struct Node
        {
            uint32_t addr;
            int32_t key;
            uint32_t data, left, right;
        };
        const Node nodes[3] = {{kNodes, 9, 0x99000009u, kNodes + 0x40u, kNodes + 0x80u},
                               {kNodes + 0x40u, 5, 0x55000005u, 0u, 0u},
                               {kNodes + 0x80u, 20, 0x20000014u, 0u, 0u}};
        struct Scenario
        {
            int32_t keyA;                 // the value of the first key (stored at self + 0)
            int32_t count;                // the value of the second key
            uint32_t oldSize;             // records already in the vector
            std::vector<Rec> recs;
        };
        const Scenario scenarios[] = {
            {-12345, 3, 0, {{{1, 2, 300, 5, 0x1ff, 0x100, 77}, true}, {{-1, 255, -7, -3, 4, 5, 6}, true}, {{9, 8, 7, 20, 6, 5, 4}, false}}},
            {42, 2, 4, {{{1, 2, 3, 9, 4, 5, 6}, true}, {{7, 6, 5, 8, 4, 3, 2}, true}}},
            {7, 0, 2, {}},
            {0, 4, 1, {{{1, 1, 1, 5, 1, 1, 1}, false}, {{2, 2, 2, 20, 2, 2, 2}, false}, {{3, 3, 3, 0, 3, 3, 3}, true}, {{4, 4, 4, 4, 4, 4, 4}, true}}},
            {5, 2, 2, {{{1, 2, 3, 9, 4, 5, 6}, true}, {{9, 9, 9, 9, 9, 9, 9}, true}}}};
        for (const Scenario &s : scenarios)
        {
            f.enter(0u);
            ::t36test::seedHeap(kData_Heap_Default, 0x00a00000u, 0x10000u);
            std::memset(::ga2test::mem(kSelf), 0, 0x40);
            std::memset(::ga2test::mem(kStore), 0x5A, 0x2000);
            std::memset(::ga2test::mem(kTree), 0, 0x20);
            wr(kTree + 4u, kHeader);
            wr(kHeader + 4u, nodes[0].addr);
            wr(kHeader + 8u, nodes[1].addr);
            wr(kHeader + 0xCu, nodes[2].addr);
            for (const Node &n : nodes)
            {
                wr(n.addr + 8u, n.left);
                wr(n.addr + 0xCu, n.right);
                wr(n.addr + 0x10u, static_cast<uint32_t>(n.key));
                wr(n.addr + 0x14u, n.data);
            }
            putText(kData_Str_C01803_A_t119, "KEYA");
            putText(kData_Str_C01803_B_t119, "KEYB");
            Section sec{"SEC", {}};
            sec.entries.push_back({"KEYA", std::to_string(s.keyA)});
            sec.entries.push_back({"KEYB", std::to_string(s.count)});
            std::vector<std::string> names;
            for (size_t k = 0; k < s.recs.size(); ++k)
            {
                const Rec &r = s.recs[k];
                std::string ints;
                for (int j = 0; j < 7; ++j)
                    ints += (j ? "," : "") + std::to_string(r.ints[j]);
                sec.entries.push_back({"#" + std::to_string(k), ints});
                names.push_back("name_" + std::to_string(k) + std::string(k, 'x'));
                if (r.hasName)
                    sec.entries.push_back({"#" + std::to_string(s.count + static_cast<int>(k)), names.back()});
            }
            buildTable({sec});
            wr(kReader + 4u, 3u); // loaded, section 0 open
            wr(kSelf + 0x0Cu, kStore);
            wr(kSelf + 0x10u, kStore + s.oldSize * kStride);
            wr(kSelf + 0x14u, kStore + 0x1800u); // end of the storage: no reallocation
            Game_LoadIdxRecordVector_C01803(gptr<void>(kSelf), gptr<CIdxRead>(kReader), gptr<void>(kTree));
            // size: the vector ends count records after its start (shrunk or grown)
            GA2T_CHECK(rd(kSelf) == static_cast<uint32_t>(s.keyA));
            GA2T_CHECK(rd(kSelf + 0x0Cu) == kStore);
            GA2T_CHECK(rd(kSelf + 0x10u) == kStore + static_cast<uint32_t>(s.count) * kStride);
            uint32_t total = 0;
            for (size_t k = 0; k < s.recs.size(); ++k)
                total += s.recs[k].hasName ? static_cast<uint32_t>(names[k].size()) + 1u : 0u;
            const uint32_t buffer = rd(kSelf + 4u);
            GA2T_CHECK(total == 0u ? true : buffer != 0u);
            uint32_t used = 0;
            for (size_t k = 0; k < s.recs.size(); ++k)
            {
                const Rec &r = s.recs[k];
                // the lookup: negative key 0, a found key its node's data, any other the data of the leftmost node
                uint32_t look = 0;
                if (r.ints[3] >= 0)
                {
                    look = nodes[1].data;
                    for (const Node &n : nodes)
                        if (n.key == r.ints[3])
                            look = n.data;
                }
                // fields the loader leaves alone keep what the record had: zero for appended records, 0x5A for the ones that were there
                uint8_t expected[0x24];
                std::memset(expected, k < s.oldSize ? 0x5A : 0x00, sizeof expected);
                const uint32_t nameAddr = r.hasName ? buffer + used : 0u;
                expectRecord(expected, r, look, nameAddr);
                if (r.hasName)
                    used += static_cast<uint32_t>(names[k].size()) + 1u;
                GA2T_CHECK(std::memcmp(::ga2test::mem(kStore + static_cast<uint32_t>(k) * kStride), expected, kStride) == 0);
                if (r.hasName && buffer != 0u)
                    GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(::ga2test::mem(nameAddr)), names[k].c_str()) == 0);
            }
            // a record behind the new end keeps its old contents when the vector shrank; the frame holds the saved registers
            if (s.oldSize > static_cast<uint32_t>(s.count) && s.count >= 0)
                GA2T_CHECK(*::ga2test::mem(kStore + static_cast<uint32_t>(s.oldSize - 1) * kStride + 3u) == 0x5Au);
            for (unsigned i = 0; i < 8u; ++i)
            {
                uint64_t saved;
                std::memcpy(&saved, ::ga2test::mem(GEnv::kStack - kFrame + kSaves + 8u * i), 8);
                GA2T_CHECK(saved == f.seeded[16 + i]);
            }
            GA2T_CHECK(f.reg(29u) == GEnv::kStack);
            for (unsigned r = 16; r <= 23; ++r)
                GA2T_CHECK(f.reg(r) == f.seeded[r]);
        }
        note119("runW119IdxRecords", checks0);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW119IdxRecords);
}
GA2_END_DISC_NS
