// t124 art-free tests (compiled once per disc): C00960.
#include "ga2gen.h"

#include "ga2/bits.h"

#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t124.h"
#include "ga2/data_addr_wave_t49.h"
#include "w_t111_stub.h"

#include <emmintrin.h>
#include <string>
#include <vector>

#include <cstdint>
#include <cstdio>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    // ------------------------------------------------------------------------------------------------ C00960
    int runW124SetFlagAndReset()
    {
        const int before = counters().failures;
        Env57 env;
        for (const bool guest : {true, false})
        {
            env.reseed();
            auto &ctx = env.ctx;
            junkRegisters(ctx, kStack57);
            put32(kData_Word_C00960_Flag_t124, 0x55u);
            put32(kData_Word_C00950_Set31_t111, 0u);
            put32(kData_Word_C00950_One_t111, 0u);
            put32(kStack57 - 0x10u, 0u);
            int32_t result;
            if (guest)
            {
                ctx.pc = kAddr_Common_SetFlagAndResetRecordTables_C00960;
                ::ga2::abi::callin<&Common_SetFlagAndResetRecordTables_C00960, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                GA2T_CHECK(ctx.pc == kReturn);
                result = static_cast<int32_t>(get(ctx, 2u));
                GA2T_CHECK(get(ctx, 2u) == 1u);
            }
            else
            {
                ctx.pc = 0x00400100u;
                result = Common_SetFlagAndResetRecordTables_C00960();
            }
            GA2T_CHECK(result == 1);
            GA2T_CHECK(callerState(ctx, kStack57));
            GA2T_CHECK(get32(kData_Word_C00960_Flag_t124) == 1u);
            // the reset ran: it stores 0x31 and 1 into its global words
            GA2T_CHECK(get32(kData_Word_C00950_Set31_t111) == 0x31u);
            GA2T_CHECK(get32(kData_Word_C00950_One_t111) == 1u);
            // ra at +0 of the 0x10-byte frame
            GA2T_CHECK(get64(kStack57 - 0x10u) == kReturn);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW124SetFlagAndReset);

    // ------------------------------------------------------------------------------------------------ C03348
    namespace
    {
        constexpr uint32_t kOwner = 0x00930000u, kSelfTree = 0x00900400u, kHeader = 0x00910000u;

        struct TableLayout
        {
            uint32_t table = 0, block = 0, node = 0;
        };

        // The tree of the owner holds one node (key word 0, as in the t116 test of the wrapper); the table has `count`
        // entries whose +0x90 words are `objects`; `withBlock` allocates the second block.
        TableLayout buildTable(unsigned count, const uint32_t *objects, bool withBlock, bool withTable)
        {
            TableLayout layout;
            layout.node = allocate57(0x60u).addr;
            for (uint32_t o = 0; o < 0x60u; o += 4u)
                put32(layout.node + o, 0u);
            put32(layout.node, 1u);
            put32(layout.node + 4u, kHeader);
            put32(kHeader + 4u, layout.node);
            put32(kHeader + 8u, layout.node);
            put32(kHeader + 0xcu, layout.node);
            put32(kSelfTree, 0u);
            put32(kSelfTree + 4u, kHeader);
            put32(kSelfTree + 8u, 1u);
            put32(kOwner + 4u, kSelfTree);
            put32(kData_Ptr_C03348_Owner_t124, kOwner);
            if (withTable)
            {
                layout.table = allocate57(0xa0u * (count ? count : 1u)).addr;
                for (uint32_t o = 0; o < 0xa0u * count; o += 4u)
                    put32(layout.table + o, 0x11110000u + o);
                for (unsigned i = 0; i < count; ++i)
                    put32(layout.table + 0xa0u * i + 0x90u, objects[i]);
            }
            if (withBlock)
                layout.block = allocate57(0x30u).addr;
            put32(kData_Word_C03348_Count_t124, count);
            put32(kData_Ptr_C03348_Table_t124, layout.table);
            put32(kData_Ptr_C03348_Block_t124, layout.block);
            put32(kData_Word_C03348_Clear_t124, 0x5a5a5a5au);
            return layout;
        }

        std::vector<uint8_t> image(const TableLayout &)
        {
            std::vector<uint8_t> all = snapshot57(kSelfTree, 0x40u);
            for (auto part : {snapshot57(kHeader, 0x20u), snapshot57(kOwner, 0x10u), snapshot57(kData_Word_C03348_Count_t124, 0x10u), heapImage57()})
                all.insert(all.end(), part.begin(), part.end());
            return all;
        }
    }

    int runW124ReleaseEntryTable()
    {
        const int before = counters().failures;
        struct Case
        {
            unsigned count;
            uint32_t objects[2];
            bool block;
        };
        const Case cases[] = {{0u, {0u, 0u}, true},          // nothing to do
                              {1u, {0u, 0u}, true},          // the found object, both blocks released
                              {1u, {0u, 0u}, false},         // no second block
                              {1u, {0u, 0u}, true}};         // (a miss on a one-node tree makes the tree callee loop: not used)
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                std::vector<uint8_t> viaNative, reference;
                for (unsigned pass = 0; pass < 2u; ++pass)
                {
                    Env57 env;
                    auto &ctx = env.ctx;
                    junkRegisters(ctx, kStack57);
                    const TableLayout layout = buildTable(c.count, c.objects, c.block, true);
                    if (pass == 0u)
                    {
                        if (guest)
                        {
                            ctx.pc = kAddr_Game_ReleaseEntryTable_C03348;
                            ::ga2::abi::callin<&Game_ReleaseEntryTable_C03348, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                            GA2T_CHECK(ctx.pc == kReturn);
                        }
                        else
                        {
                            ctx.pc = 0x00400100u;
                            Game_ReleaseEntryTable_C03348();
                        }
                        GA2T_CHECK(callerState(ctx, kStack57));
                        viaNative = image(layout);
                        GA2T_CHECK(get32(kData_Word_C03348_Count_t124) == 0u);
                        if (c.count != 0u)
                        {
                            GA2T_CHECK(get32(kData_Ptr_C03348_Block_t124) == 0u && get32(kData_Word_C03348_Clear_t124) == 0u);
                            GA2T_CHECK(get32(kData_Ptr_C03348_Table_t124) == layout.table); // the table word itself stays
                            // the node (key 0) was erased from the tree by the entry whose word is 0
                            bool hit = false;
                            for (unsigned i = 0; i < c.count; ++i)
                                hit = hit || c.objects[i] == 0u;
                            (void)hit;
                        }
                        else
                        {
                            GA2T_CHECK(get32(kData_Ptr_C03348_Block_t124) == layout.block && get32(kData_Word_C03348_Clear_t124) == 0x5a5a5a5au);
                        }
                    }
                    else if (c.count != 0u)
                    {
                        // the same calls in the listing's order
                        for (unsigned i = 0; i < c.count; ++i)
                        {
                            const uint32_t entry = get32(kData_Ptr_C03348_Table_t124) + 0xa0u * i;
                            Common_RemoveTreeEntryByObjectWrapper_C00431(::ga2::gptr<void>(get32(kOwner + 4u)), sx(get32(entry + 0x90u)));
                            put32(entry + 0x90u, 0u);
                        }
                        (void)C00062(::ga2::gptr<void>(layout.table));
                        if (layout.block != 0u)
                            (void)C00062(::ga2::gptr<void>(layout.block));
                        put32(kData_Ptr_C03348_Block_t124, 0u);
                        put32(kData_Word_C03348_Count_t124, 0u);
                        put32(kData_Word_C03348_Clear_t124, 0u);
                        reference = image(layout);
                    }
                }
                if (c.count != 0u)
                    GA2T_CHECK(viaNative == reference);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW124ReleaseEntryTable);

    // ------------------------------------------------------------------------------------------------ C00778
    namespace
    {
        constexpr uint32_t kNodeBase = 0x00c00000u, kParent = 0x00bf0000u, kNodeSize = 0x100u;
        uint32_t nodeAt(unsigned k) { return kNodeBase + kNodeSize * k; }
        constexpr uint32_t kStamp = 0x77u;

        struct Node
        {
            float rows[4][4];
            float out[4][4];
            uint32_t parent, child, next, stamp, callback, argument, busy;
        };

        float flt(uint32_t bits) { return ::ga2::floatFromBits(bits); }

        void writeNode(unsigned k, const Node &n)
        {
            std::memcpy(mem(nodeAt(k)), n.rows, 0x40);
            std::memcpy(mem(nodeAt(k) + 0x40u), n.out, 0x40);
            put32(nodeAt(k) + 0x80u, n.parent);
            put32(nodeAt(k) + 0x84u, n.child);
            put32(nodeAt(k) + 0x88u, n.next);
            put32(nodeAt(k) + 0x8cu, n.stamp);
            put32(nodeAt(k) + 0x90u, n.callback);
            put32(nodeAt(k) + 0x94u, n.argument);
            put32(nodeAt(k) + 0x98u, n.busy);
        }

        struct Model
        {
            std::vector<Node> nodes; // by index; address nodeAt(k)
            float parentMatrix[4][4];
            std::vector<std::pair<uint32_t, uint32_t>> calls; // (node address, argument)
            int indexOf(uint32_t address) const
            {
                if (address == 0u)
                    return -1;
                return static_cast<int>((address - kNodeBase) / kNodeSize);
            }
            const float (*matrixOf(const Node &n) const)[4]
            {
                return n.parent == kParent ? parentMatrix : nodes[static_cast<size_t>(indexOf(n.parent))].out;
            }
            void visit(uint32_t address, int32_t a1)
            {
                if (address == 0u)
                    return;
                Node &n = nodes[static_cast<size_t>(indexOf(address))];
                visit(n.child, a1);
                const uint32_t old = n.stamp;
                if (static_cast<int32_t>(old - static_cast<uint32_t>(a1)) >= 0)
                {
                    n.stamp = kStamp;
                    visit(n.next, static_cast<int32_t>(old));
                    return;
                }
                const float (*m)[4] = matrixOf(n);
                for (int r = 0; r < 4; ++r)
                    for (int l = 0; l < 4; ++l)
                    {
                        const float x = n.rows[r][0], y = n.rows[r][1], z = n.rows[r][2], w = n.rows[r][3];
                        float acc = m[0][l] * x;
                        acc = acc + m[1][l] * y;
                        acc = acc + m[2][l] * z;
                        n.out[r][l] = acc + m[3][l] * w;
                    }
                n.stamp = kStamp;
                if (n.callback != 0u && n.busy == 0u)
                    calls.emplace_back(address, n.argument);
                visit(n.next, a1);
            }
        };

        std::vector<uint32_t> &busySeen()
        {
            static std::vector<uint32_t> v;
            return v;
        }
        void busyHook(unsigned, size_t index)
        {
            busySeen().push_back(get32(static_cast<uint32_t>(recs()[index].a0) + 0x98u));
        }
    }

    int runW124NodeTree()
    {
        const int before = counters().failures;
        // nodes: 0 root, 1 its child, 2 its next, 3 the child of node 1, 4 the next of node 1 (a chain below the root)
        for (const bool guest : {true, false})
            for (unsigned scenario = 0; scenario < 8u; ++scenario)
            {
                Env57 env;
                auto &ctx = env.ctx;
                StubScope stubs(env.scope.runtime);
                junkRegisters(ctx, kStack57);
                Model model;
                model.nodes.assign(5u, Node{});
                float seed = 0.5f;
                for (int r = 0; r < 4; ++r)
                    for (int l = 0; l < 4; ++l)
                    {
                        model.parentMatrix[r][l] = seed + 0.25f * static_cast<float>(r) - 0.125f * static_cast<float>(l);
                        seed += 0.0625f;
                    }
                std::memcpy(mem(kParent + 0x40u), model.parentMatrix, 0x40);
                // the stamps: below a1 (= 10) take the matrix path, others the copy path
                const uint32_t stamps[8][5] = {{5, 5, 5, 5, 5},   {20, 5, 5, 5, 5}, {5, 20, 5, 5, 5}, {5, 5, 20, 5, 5},
                                               {5, 5, 5, 20, 5}, {5, 5, 5, 5, 20}, {20, 20, 20, 20, 20}, {0xfffffff0u, 5, 0x7ffffff0u, 5, 3}};
                for (unsigned k = 0; k < 5u; ++k)
                {
                    Node &n = model.nodes[k];
                    for (int r = 0; r < 4; ++r)
                        for (int l = 0; l < 4; ++l)
                        {
                            n.rows[r][l] = 1.0f + 0.5f * static_cast<float>(k) + 0.25f * static_cast<float>(r) + 0.0625f * static_cast<float>(l);
                            n.out[r][l] = -1.0f;
                        }
                    n.parent = k == 0u ? kParent : (k == 3u ? nodeAt(1u) : nodeAt(0u));
                    n.stamp = stamps[scenario][k];
                    n.callback = (k == 1u || k == 4u || (k == 2u && scenario == 3u) || (k == 0u && scenario == 5u)) ? kStubAddr[k % 2u] : 0u;
                    n.argument = 0xfffffff0u + k;
                    n.busy = (k == 4u) ? 1u : 0u; // busy: the callback of node 4 is not called
                }
                model.nodes[0].child = nodeAt(1u);
                model.nodes[0].next = nodeAt(2u);
                model.nodes[1].child = nodeAt(3u);
                model.nodes[1].next = nodeAt(4u);
                for (unsigned k = 0; k < 5u; ++k)
                    writeNode(k, model.nodes[k]);
                put32(kData_Word_C00778_Stamp_t124, kStamp);
                hook() = &busyHook;
                busySeen().clear();
                Model expected = model;
                const uint64_t a1 = 0xabcdef0000000000ull | 10u; // only the low word is compared; passed on whole
                const uint64_t node = (scenario == 5u ? 0x1234567800000000ull : 0ull) | nodeAt(0u);
                expected.visit(nodeAt(0u), 10);
                if (guest)
                {
                    set(ctx, 4u, node);
                    set(ctx, 5u, a1);
                    ctx.pc = kAddr_Common_UpdateNodeTree_C00778;
                    ::ga2::abi::callin<&Common_UpdateNodeTree_C00778, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    Common_UpdateNodeTree_C00778(node, a1);
                }
                GA2T_CHECK(callerState(ctx, kStack57));
                for (unsigned k = 0; k < 5u; ++k)
                {
                    const Node &e = expected.nodes[k];
                    GA2T_CHECK(std::memcmp(mem(nodeAt(k) + 0x40u), e.out, 0x40) == 0);
                    GA2T_CHECK(get32(nodeAt(k) + 0x8cu) == e.stamp);
                    GA2T_CHECK(get32(nodeAt(k) + 0x98u) == e.busy);
                }
                // the callbacks: node, argument (sign extended), the busy word set while the callee runs, sp below the frame
                const auto &r = recs();
                GA2T_CHECK(r.size() == expected.calls.size());
                for (size_t i = 0; i < r.size() && i < expected.calls.size(); ++i)
                {
                    GA2T_CHECK(r[i].a0 == (scenario == 5u && expected.calls[i].first == nodeAt(0u) ? node : sx(expected.calls[i].first)));
                    GA2T_CHECK(r[i].a1 == sx(expected.calls[i].second));
                    GA2T_CHECK(r[i].sp < kStack57 - 0x20u);
                    GA2T_CHECK(i < busySeen().size() && busySeen()[i] == 1u);
                }
                // the top level frame: the caller's s0, s1 and ra
                GA2T_CHECK(get64(kStack57 - 0x20u) == kJunk + 16u && get64(kStack57 - 0x18u) == kJunk + 17u && get64(kStack57 - 0x10u) == kReturn);
                // the frame of the last level one below (the next of the root): s0 = the root, s1 = a1 as the root holds it
                const uint32_t rootOld = stamps[scenario][0];
                const uint64_t rootS1 = (static_cast<int32_t>(rootOld - 10u) >= 0) ? sx(rootOld) : a1;
                GA2T_CHECK(get64(kStack57 - 0x40u) == node);
                GA2T_CHECK(get64(kStack57 - 0x38u) == rootS1);
                GA2T_CHECK(get64(kStack57 - 0x30u) == kAddr_Common_UpdateNodeTree_C00778 + 0x104u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW124NodeTree);

    // ------------------------------------------------------------------------------------------------ C00946
    namespace
    {
        constexpr uint32_t kRecs = 0x00a40000u, kDest = 0x00a50000u, kSrc = 0x00a70000u;

        // A byte image of the guest regions the function touches; the model works on a copy.
        struct Shadow
        {
            struct Region
            {
                uint32_t at, size;
                std::vector<uint8_t> bytes;
            };
            std::vector<Region> regions;
            void add(uint32_t at, uint32_t size) { regions.push_back({at, size, std::vector<uint8_t>(mem(at), mem(at) + size)}); }
            uint8_t *find(uint32_t address)
            {
                for (Region &r : regions)
                    if (address >= r.at && address < r.at + r.size)
                        return &r.bytes[address - r.at];
                return nullptr;
            }
            uint32_t r32(uint32_t address)
            {
                uint32_t v = 0;
                if (uint8_t *p = find(address))
                    std::memcpy(&v, p, 4);
                else
                    std::memcpy(&v, mem(address), 4);
                return v;
            }
            void w32(uint32_t address, uint32_t v)
            {
                if (uint8_t *p = find(address))
                    std::memcpy(p, &v, 4);
            }
            uint8_t r8(uint32_t address)
            {
                if (uint8_t *p = find(address))
                    return *p;
                return *mem(address);
            }
            void w8(uint32_t address, uint8_t v)
            {
                if (uint8_t *p = find(address))
                    *p = v;
            }
            bool matchesMemory() const
            {
                for (const Region &r : regions)
                    if (std::memcmp(r.bytes.data(), mem(r.at), r.size) != 0)
                        return false;
                return true;
            }
        };

        struct NamedEntry
        {
            const char *name;
            uint32_t value;
        };

        void putText(uint32_t at, const char *text) { std::memcpy(mem(at), text, std::strlen(text) + 1u); }
    }

    int runW124SyncSaveSlot()
    {
        const int before = counters().failures;
        const uint32_t state = kData_Rec_C00946_State_t124, base = kData_Obj_C00946_Base_t124;
        const uint32_t kNameBase1 = base + 1u, kName15c = base + 0x15cu, kName20 = base + 0x20u;
        const uint32_t table = kData_Table_7ea410;
        // scenario: which stage finds a difference (0 none, 1..5) and the phase 1 case
        struct Scenario
        {
            int index;          // state +0x114
            int count;          // record count (word)
            bool callback;
            int differ;         // 0 none; 1 name at base +1; 2 icon.sys; 3 base +0x15c; 4 base +0x20; 5 + record number 0..2 (differ = 5 + k); 8 record count 0
            bool mismatchValue; // the stage's name is found with a different value (instead of missing)
        };
        const Scenario scenarios[] = {
            {-1, 3, false, 0, false}, {1, 3, true, 0, false}, {0, 3, false, 0, false}, {2, 3, true, 0, false}, {3, 3, true, 0, false},
            {-5, 3, true, 0, false},  {1, 3, true, 1, false}, {1, 3, true, 1, true},  {-1, 3, false, 2, false}, {-1, 3, false, 2, true},
            {-1, 3, false, 3, false}, {-1, 3, false, 3, true}, {-1, 3, false, 4, false}, {-1, 3, false, 4, true}, {0, 3, false, 5, false},
            {-1, 3, false, 6, true},  {-1, 3, false, 7, false}, {2, 3, true, 7, true},  {-1, 3, false, 8, false}};
        for (const bool guest : {true, false})
            for (const Scenario &sc : scenarios)
            {
                Env57 env;
                auto &ctx = env.ctx;
                StubScope stubs(env.scope.runtime);
                junkRegisters(ctx, kStack57);
                // the named table: entries 0x40 bytes (value at +0, name at +0x10); the stages look up through it
                std::vector<NamedEntry> entries;
                entries.push_back({"abc", 0u});                                // base + 1 (stage 1 wants 0)
                entries.push_back({"icon.sys", 0x3c4u});                       // stage 2 wants 0x3c4
                entries.push_back({"bcd", 0x70u});                             // stage 3 wants base +0x1c0 = 0x70
                entries.push_back({"cde", 0x80u});                             // stage 4 wants base +0x1d4 = 0x80
                entries.push_back({"r0", 0x55u});                              // records want base +0x1d8 = 0x55
                entries.push_back({"r1", 0x55u});
                entries.push_back({"r2", 0x55u});
                auto setEntry = [&](const char *name, uint32_t value, bool present) {
                    for (auto it = entries.begin(); it != entries.end(); ++it)
                        if (std::strcmp(it->name, name) == 0)
                        {
                            if (!present)
                                entries.erase(it);
                            else
                                it->value = value;
                            return;
                        }
                };
                switch (sc.differ)
                {
                case 1: setEntry("abc", 9u, !sc.mismatchValue ? false : true); break;
                case 2: setEntry("icon.sys", 0x3c5u, sc.mismatchValue); break;
                case 3: setEntry("bcd", 0x71u, sc.mismatchValue); break;
                case 4: setEntry("cde", 0x81u, sc.mismatchValue); break;
                case 5: case 6: case 7: setEntry(sc.differ == 5 ? "r0" : (sc.differ == 6 ? "r1" : "r2"), 0x56u, sc.mismatchValue); break;
                default: break;
                }
                if (sc.differ == 1 && !sc.mismatchValue)
                    setEntry("abc", 0u, false);
                std::memset(mem(table), 0, 0x40u * 0x14u);
                for (size_t i = 0; i < entries.size(); ++i)
                {
                    put32(table + 0x40u * i, entries[i].value);
                    putText(table + 0x40u * i + 0x10u, entries[i].name);
                }
                put32(kData_Word_2bcaa4, static_cast<uint32_t>(entries.size()));
                // the names and values of the base object
                putText(kNameBase1, "abc");
                putText(kName15c, "bcd");
                putText(kName20, "cde");
                putText(kData_Str_C00946_IconSys_t124, "icon.sys");
                put32(base + 0x1bcu, 0x0a1bc000u);
                put32(base + 0x1c0u, 0x70u);
                put32(base + 0x1d4u, 0x80u);
                put32(base + 0x1d8u, 0x55u);
                put32(base + 0x1dcu, static_cast<uint32_t>(sc.differ == 8 ? 0 : 3));
                put32(base + 0x1e0u, 0x0a1e0000u);
                put32(base + 0x1e8u, kSrc);
                put32(base + 0x1f8u, sc.callback ? kStubAddr[0] : 0u);
                put32(base + 0x1fcu, 0xfffffff0u);
                for (unsigned i = 0; i < 0x55u; ++i)
                    *mem(kSrc + i) = static_cast<uint8_t>(0xc0u + i);
                put32(kData_Word_C00946_Count_t124, static_cast<uint32_t>(sc.count));
                put32(kData_Ptr_C00946_Records_t124, kRecs);
                const char *recordNames[3] = {"r0", "r1", "r2"};
                for (unsigned i = 0; i < 3u; ++i)
                {
                    std::memset(mem(kRecs + 0x30u * i), 0, 0x30);
                    putText(kRecs + 0x30u * i, recordNames[i]);
                    put32(kRecs + 0x30u * i + 0x20u, kDest + 0x100u * i);
                    put32(kRecs + 0x30u * i + 0x24u, 0x11u);
                    put32(kRecs + 0x30u * i + 0x28u, 0xffffffffu);
                    put32(kRecs + 0x30u * i + 0x2cu, 0x13u);
                    std::memset(mem(kDest + 0x100u * i), 0xee, 0x100);
                }
                // state record: index, state word, a marker word
                std::memset(mem(state), 0, 0x120);
                put32(state, 0x1234abcdu);
                put32(state + 0x114u, static_cast<uint32_t>(sc.index));
                put32(kData_Word_C00946_State_t124, 0u);
                put32(kData_Buf_C00946_Pending_t124, 0xcafef00du);

                Shadow m;
                m.add(state, 0x120);
                m.add(table, 0x40u * 0x14u);
                m.add(kData_Word_2bcaa4, 4);
                m.add(kData_Word_C00946_State_t124, 4);
                m.add(kRecs, 0x30u * 3u);
                m.add(kDest, 0x300);
                // -- the model of the listing
                const int32_t idx = sc.index;
                if (idx >= 0 && idx < sc.count)
                {
                    const uint32_t rec = kRecs + 0x30u * static_cast<uint32_t>(idx);
                    const uint32_t dst = m.r32(rec + 0x20u);
                    for (unsigned i = 0; i < 0x55u; ++i)
                        m.w8(dst + i, static_cast<uint8_t>(0xc0u + i));
                    m.w32(rec + 0x24u, 0x55u);
                    m.w32(rec + 0x28u, m.r32(rec + 0x28u) & 0xfffffffcu);
                    m.w32(rec + 0x2cu, 2u);
                }
                m.w32(state + 0x114u, 0xffffffffu);
                // the lookup in the table the stages see (named entries by position; a later store adds slots)
                auto lookup = [&](const char *name) -> int32_t {
                    const uint32_t count = m.r32(kData_Word_2bcaa4);
                    for (uint32_t i = 0; i < count; ++i)
                    {
                        const uint32_t e = table + 0x40u * i;
                        std::string text;
                        for (uint32_t k = 0; m.r8(e + 0x10u + k) != 0; ++k)
                            text.push_back(static_cast<char>(m.r8(e + 0x10u + k)));
                        if (text == name)
                            return static_cast<int32_t>(m.r32(e));
                    }
                    return -1;
                };
                auto storeSlot = [&](const char *name, uint32_t value) {
                    const uint32_t count = m.r32(kData_Word_2bcaa4);
                    uint32_t slot = count; // the first free slot among the used ones, else the next one
                    for (uint32_t i = 0; i < count; ++i)
                        if (m.r8(table + 0x40u * i + 0x10u) == 0)
                        {
                            slot = i;
                            break;
                        }
                    if (slot >= 0x14u)
                        return;
                    for (uint32_t k = 0; ; ++k)
                    {
                        m.w8(table + 0x40u * slot + 0x10u + k, static_cast<uint8_t>(name[k]));
                        if (name[k] == 0)
                            break;
                    }
                    m.w32(table + 0x40u * slot, value);
                    if (slot == count)
                        m.w32(kData_Word_2bcaa4, count + 1u);
                };
                auto update = [&](const char *name, uint32_t buffer, uint32_t value) {
                    for (uint32_t k = 0; ; ++k)
                    {
                        m.w8(state + 0xcu + k, static_cast<uint8_t>(name[k]));
                        if (name[k] == 0 || k == 8u)
                            break;
                    }
                    m.w32(state + 0x10cu, buffer);
                    m.w32(state + 0x110u, value);
                    storeSlot(name, value);
                    m.w32(kData_Word_C00946_State_t124, 0x39u);
                };
                const auto differs = [&](const char *name, uint32_t expected) {
                    const int32_t r = lookup(name);
                    return r < 0 || static_cast<uint32_t>(r) != expected;
                };
                bool done = false;
                if (lookup("abc") != 0)
                {
                    update("abc", 0u, 0u);
                    done = true;
                }
                if (!done && differs("icon.sys", 0x3c4u))
                {
                    update("icon.sys", kData_Buf_C00946_Pending_t124, 0x3c4u);
                    done = true;
                }
                if (!done && differs("bcd", 0x70u))
                {
                    update("bcd", 0x0a1bc000u, 0x70u);
                    done = true;
                }
                if (!done && differs("cde", 0x80u))
                {
                    update("cde", 0x0a1e0000u, 0x80u);
                    done = true;
                }
                if (!done)
                {
                    for (int i = 0; i < (sc.differ == 8 ? 0 : 3); ++i)
                        if (differs(recordNames[i], 0x55u))
                        {
                            update(recordNames[i], kSrc, 0x55u);
                            m.w32(state + 0x114u, static_cast<uint32_t>(i));
                            m.w32(kData_Word_C00946_State_t124, m.r32(state));
                            done = true;
                            break;
                        }
                    if (!done)
                        m.w32(kData_Word_C00946_State_t124, m.r32(state));
                }
                if (guest)
                {
                    ctx.pc = kAddr_Common_SyncSaveSlotRecord_C00946;
                    ::ga2::abi::callin<&Common_SyncSaveSlotRecord_C00946, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    Common_SyncSaveSlotRecord_C00946();
                }
                GA2T_CHECK(callerState(ctx, kStack57));
                GA2T_CHECK(m.matchesMemory());
                // the callback of phase 1
                const bool called = sc.callback && idx >= 0 && idx < sc.count;
                GA2T_CHECK(recs().size() == (called ? 1u : 0u));
                if (called && !recs().empty())
                {
                    GA2T_CHECK(recs()[0].a0 == 0u && recs()[0].a1 == static_cast<uint64_t>(idx) && recs()[0].a2 == sx(0xfffffff0u));
                    GA2T_CHECK(recs()[0].sp < kStack57 - 0x50u);
                }
                // the frame: s0 .. s7 at +0 .. +0x38, fp +0x40, ra +0x48
                for (unsigned i = 0; i < 8u; ++i)
                    GA2T_CHECK(get64(kStack57 - 0x50u + 8u * i) == kJunk + 16u + i);
                GA2T_CHECK(get64(kStack57 - 0x50u + 0x40u) == kJunk + 30u && get64(kStack57 - 0x50u + 0x48u) == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW124SyncSaveSlot);
} // namespace tests
GA2_END_DISC_NS
