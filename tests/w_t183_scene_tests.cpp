// t183: C01277 (scene holdings) and C04968 (clump texture records).
#include "ga2/data_addr_wave_t84.h"
#include "w_t183_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t183test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00c00000u, kG1 = 0x00a10000u, kTreeOwner = 0x00a10100u, kHeader = 0x00a10200u,
                           kObject = 0x00a10300u, kVtables = 0x00a10400u, kSlots = 0x00a10500u, kPrevious = 0x00a10800u,
                           kRecord = 0x00a10a00u, kChild = 0x00a11000u, kCgOwner = 0x00a12000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kBuffer1 = 0xe38u, kPair = 0xe34u, kTreeAt = 0x64u, kAt1 = 0x5cu, kGrid = 0x190u, kSingle = 0x2b0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBuffer1 = 0x970u, kPair = 0x96cu, kTreeAt = 0x7cu, kAt1 = 0x74u, kGrid = 0x1d4u, kSingle = 0x264u;
#else
        constexpr uint32_t kBuffer1 = 0xe6cu, kPair = 0xe68u, kTreeAt = 0x78u, kAt1 = 0x70u, kGrid = 0x1c0u, kSingle = 0x2e0u;
#endif
        constexpr uint32_t kGridWords = GA2_DISC_IS(EIGOU_1) ? 3u : 6u; // per (j, k)
    }

    int runW183SceneRelease()
    {
        const int before = counters().failures;
        for (const bool guest : {false, true})
            for (const bool filled : {false, true})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                CgNodes pool(8u);
                seedPushPool();
                seedDefaultHeap();
                const std::vector<uint32_t> empty = heapState();
                // the tree: one entry, its object is the second of the six tree words
                const uint32_t treeNode = heapBlock(0x60u);
                for (uint32_t o = 0; o < 0x60u; o += 4u)
                    put32(treeNode + o, 0u);
                put32(treeNode, 1u);
                put32(treeNode + 4u, kHeader);
                put32(treeNode + 0x58u, kObject);
                put32(kObject + 8u, kVtables);
                put16(kVtables + 8u, 0x20u);
                put32(kVtables + 0xcu, stubAddress(1));
                put32(kHeader, 0u);
                put32(kHeader + 4u, treeNode);
                put32(kHeader + 8u, treeNode);
                put32(kHeader + 0xcu, treeNode);
                put32(kTreeOwner + 8u, kHeader);
                put32(kTreeOwner + 0xcu, 1u);
                put32(kData_Ptr_SceneGlobal_t183, kG1);
                put32(kG1 + 4u, kTreeOwner);
                put32(kG1 + 0xcu, kSlots);
                // the slot object of the global, deleted through its table at +0xc8
                put32(kSlots, kPrevious);
                put32(kPrevious + 0xc8u, kVtables + 0x40u);
                put16(kVtables + 0x48u, 0x10u);
                put32(kVtables + 0x4cu, stubAddress(2));
                put32(kData_Ptr_SceneRecord_t183, kRecord);
                put32(kRecord + 8u + 0x9cu, 0x99u);

                const uint32_t buffer = heapBlock(0x40u), pair = heapBlock(0x20u), recordBlock = heapBlock(0x30u);
                put32(kRecord + 4u, recordBlock);
                put32(kSelf + kBuffer1, filled ? buffer : 0u);
                put32(kSelf + kPair, filled ? pair : 0u);
                put32(pair, kCgOwner);
                put32(pair + 4u, pool.nodes[0]);
                put32(pair + 8u, pool.nodes[1]);
                put32(kSelf + 0x48u, kCgOwner);
                std::vector<uint32_t> released; // CG nodes, last first
                std::vector<uint32_t> queued;
                if (filled)
                {
                    released = {pool.nodes[1], pool.nodes[0]};
                    for (uint32_t i = 0; i < 6u; ++i)
                        put32(kSelf + kTreeAt + 4u * i, i == 1u ? kObject : i == 3u ? 0u : 0x00a19000u + i);
                    put32(kSelf + kAt1, pool.nodes[2]);
                    put32(kSelf + kAt1 + 4u, pool.nodes[3]);
                    put32(kSelf + 0x4cu, pool.nodes[4]);
                    put32(kSelf + 0x50u, pool.nodes[5]);
                    for (uint32_t i = 2u; i < 6u; ++i)
                        released.insert(released.begin(), pool.nodes[i]);
                    for (uint32_t j = 0; j < 6u; ++j)
                        for (uint32_t k = 0; k < 2u; ++k)
                        {
                            for (uint32_t n = 0; n < kGridWords; ++n)
                            {
                                const uint32_t value = (j + k + n) % 4u == 1u ? 0u : 0x01000000u + 0x100u * j + 0x10u * k + n;
                                put32(kSelf + kGrid + 4u * (kGridWords * (2u * j + k) + n), value);
                                if (value != 0u)
                                    queued.push_back(value);
                            }
                            const uint32_t single = (j + k) % 3u == 2u ? 0u : 0x02000000u + 0x10u * j + k;
                            put32(kSelf + kSingle + 8u * j + 4u * k, single);
                            if (single != 0u)
                                queued.push_back(single);
                        }
                }
#if GA2_DISC_IS(EIGOU_1)
                put32(kSelf + 0x1d0u, filled ? kChild : 0u);
                put32(kChild + 0x24u, kVtables + 0x80u);
                put16(kVtables + 0x88u, static_cast<uint16_t>(-4));
                put32(kVtables + 0x8cu, stubAddress(0));
#endif
                (void)invoke<&Game_ReleaseSceneHoldings_C01277>(w.env, guest, kAddr_Game_ReleaseSceneHoldings_C01277,
                                                                gptr<void>(kSelf));
                GA2T_CHECK(pool.freeList() == released);
                GA2T_CHECK(pushed() == queued);
                GA2T_CHECK(get32(kSelf + kBuffer1) == 0u && get32(kSelf + kPair) == 0u);
                // the record's block is always released, the others when held
                if (filled)
                    GA2T_CHECK(heapState() == empty);
                GA2T_CHECK(get32(kRecord + 4u) == 0u && get32(kRecord + 8u + 0x9cu) == 0u);
                for (uint32_t i = 0; i < 6u; ++i)
                    GA2T_CHECK(get32(kSelf + kTreeAt + 4u * i) == 0u);
                GA2T_CHECK(get32(kTreeOwner + 0xcu) == (filled ? 0u : 1u));
                for (uint32_t i = 0; i < 2u; ++i)
                    GA2T_CHECK(get32(kSelf + kAt1 + 4u * i) == 0u && get32(kSelf + 0x4cu + 4u * i) == 0u);
                for (uint32_t j = 0; j < 6u; ++j)
                    for (uint32_t k = 0; k < 2u; ++k)
                    {
                        GA2T_CHECK(get32(kSelf + kSingle + 8u * j + 4u * k) == 0u);
                        if (filled && (j + k) % 4u != 1u)
                            GA2T_CHECK(get32(kSelf + kGrid + 4u * kGridWords * (2u * j + k)) != 0u); // not cleared
                    }
                GA2T_CHECK(get32(kSlots) == 0u && get32(kSlots + 0x18u) == 0xffffffffu);
                std::vector<const Seen *> calls;
                for (const Seen &s : stubs().seen)
                    calls.push_back(&s);
                std::vector<unsigned> order;
                for (const Seen *s : calls)
                    order.push_back(s->stub);
                std::vector<unsigned> wantOrder;
                if (filled && GA2_DISC_IS(EIGOU_1))
                    wantOrder.push_back(0u);
                if (filled)
                    wantOrder.push_back(1u);
                wantOrder.push_back(2u);
                GA2T_CHECK(order == wantOrder);
                if (order == wantOrder)
                {
                    GA2T_CHECK(calls.back()->a0 == kPrevious + 0x10u && calls.back()->a1 == 3u);
                    if (filled)
                        GA2T_CHECK(calls[calls.size() - 2u]->a0 == kObject + 0x20u && calls[calls.size() - 2u]->a1 == 3u);
                    if (filled && GA2_DISC_IS(EIGOU_1))
                        GA2T_CHECK(calls[0]->a0 == kChild + 0x1cu - 4u && calls[0]->a1 == 3u && calls[0]->a2 == kChild + 0x1cu &&
                                   get32(kSelf + 0x1d0u) == 0u);
                }
                GA2T_CHECK(w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183SceneRelease);

    namespace
    {
        constexpr uint32_t kModel = 0x00a20000u, kClump = 0x00a22000u, kLists = 0x00a24000u, kRecords = 0x00a28000u,
                           kTextureNodes = 0x00a2c000u, kAllocator = 0x00a2e000u;
        constexpr uint32_t kTag = 0x31474c50u, kTex = 0x20584554u, kEnd = 0x20444e45u;
        uint32_t g_t0 = 0, g_t1 = 0;
        void readT(unsigned, R5900Context *ctx)
        {
            g_t0 = static_cast<uint32_t>(get(*ctx, 8u));
            g_t1 = static_cast<uint32_t>(get(*ctx, 9u));
        }
    }

    int runW183ClumpRecords()
    {
        const int before = counters().failures;
        enum Case { kNormal, kNoChunk, kEmpty, kNullClump, kHighClump, kNoAtomics, kBadIndex };
        for (const bool guest : {false, true})
            for (const Case which : {kNormal, kNoChunk, kEmpty, kNullClump, kHighClump, kNoAtomics, kBadIndex})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                const uint32_t plugin = kData_Plugin_C04968_t183;
                put32(plugin + 0x44u, kTag);
                put32(plugin + 0x48u, 0x20u);
                put32(plugin + 0x4cu, 0x40u);
                // three entries: {atomic index, texture id, flags, value}
                const uint32_t entries[3][4] = {{1u, 7u, 0x21u, 0x3f800001u}, {0u, 8u, 0x10u, 0x80000000u}, {2u, 9u, 0u, 5u}};
                const uint32_t n = which == kEmpty ? 0u : 3u;
                uint32_t p = kModel;
                put32(p, which == kNoChunk ? kEnd : kTag);
                put32(p + 4u, 0x30u);
                put32(p + 8u, n);
                for (uint32_t i = 0; i < 3u; ++i)
                    for (uint32_t k = 0; k < 4u; ++k)
                        put32(p + 0x10u + 0x10u * i + 4u * k, entries[i][k]);
                p += 0x40u;
                // textures 7 (found), 8 (node missing) - 9 has no name
                put32(p, kTex);
                put32(p + 4u, 0x50u);
                put32(p + 8u, 2u);
                put32(p + 0x10u, 7u);
                text(p + 0x14u, "found");
                put32(p + 0x34u, 8u);
                text(p + 0x38u, "a_missing_name_of_more_than_31_characters");
                put32(p + 0x60u, kEnd);
                put32(kData_NodeList_7fb700, kTextureNodes + 0x1cu);
                put32(kTextureNodes + 0x1cu, kData_NodeList_7fb700);
                text(kTextureNodes + 0x34u, "found");
                put32(kAllocator, 0x66u);
                put32(kAllocator + 4u, stubAddress(0));
                stubs().results[0] = {kRecords};
                stubs().effect = &readT;

                const bool nullClump = which == kNullClump;
                const uint32_t clumpLow = nullClump ? 0u : kClump;
                const uint64_t clump = which == kHighClump ? (0x100000000ull | kClump) : clumpLow;
                const uint32_t atomics = which == kBadIndex ? 2u : 3u;
                put32(clumpLow + 0x10u, which == kNoAtomics ? 0u : kLists);
                put32(clumpLow + 0x14u, atomics);
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    put32(kLists + 0x80u * i + 0x54u, kLists + 0x80u * i + 0x50u);
                    put32(0x80u * i + 0x54u, 0x80u * i + 0x50u);
                }
                text(kData_Str_AssertFormat_t183, "A %x %d %x %x|");
                text(kData_Str_AssertIndexFormat_t183, "I %x %d %x %x|");
                text(kData_Str_Report_t183, "R %x|");
                text(kData_Str_NoNode_t183, "no node %s|");
                text(kData_Str_NoName_t183, "no name %d|");
                text(kData_Str_IndexReport_t183, "index %d of %d|");
                text(kData_Str_IndexTail_t183, "tail|");
                put32(clumpLow + 0x40u, 0x77u);
                put32(clumpLow + 0x44u, 0x77u);

                const uint64_t result = invoke<&Axl_BuildClumpTextureRecords_C04968>(
                    w.env, guest, kAddr_Axl_BuildClumpTextureRecords_C04968, clump, gptr<void>(kModel), gptr<void>(kAllocator));
                GA2T_CHECK(static_cast<uint32_t>(result) == (which == kNoChunk ? 0u : 1u));
                if (which == kNoChunk)
                {
                    GA2T_CHECK(get32(kClump + 0x40u) == 0u && get32(kClump + 0x44u) == 0u && stubs().seen.empty());
                    continue;
                }
                GA2T_CHECK(get32(clumpLow + 0x40u) == kRecords && get32(clumpLow + 0x44u) == n);
                GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == 0x66u && stubs().seen[0].a1 == n * 0x20u &&
                           stubs().seen[0].a2 == 0x10u && stubs().seen[0].a3 == kData_Str_AllocName_t183);
                GA2T_CHECK(g_t0 == kData_Str_AllocFile_t183 && g_t1 == 0xb9u);
                if (which == kEmpty)
                {
                    GA2T_CHECK(w.out().empty());
                    continue;
                }
                for (uint32_t i = 0; i < n; ++i)
                {
                    const uint32_t record = kRecords + 0x20u * i;
                    GA2T_CHECK(get32(record) == entries[i][0] && get32(record + 4u) == (i == 0u ? kTextureNodes : 0u));
                    GA2T_CHECK(get32(record + 8u) == (entries[i][2] | 0x10u) && get32(record + 0xcu) == entries[i][3] &&
                               get32(record + 0x10u) == 0u);
                    // appended to the list of its atomic: links at record + 4 + 0x10 and + 0x14
                    const uint32_t list = (which == kNoAtomics ? 0u : kLists) + 0x80u * entries[i][0];
                    GA2T_CHECK(get32(record + 0x14u) == list + 0x50u && get32(list + 0x54u) == record + 0x14u);
                }
                const std::string out = w.out();
                GA2T_CHECK(out.find("R " + format("%x", kData_Str_Report_t183 + 0x10u) + "|no node a_missing_name_of_more_than_31_|") !=
                           std::string::npos);
                GA2T_CHECK(out.find("|no name 9|") != std::string::npos);
                const uint32_t entry = kAddr_Axl_BuildClumpTextureRecords_C04968;
                const std::string first = format("A %x %d %x %x|", kData_Str_AssertFile_t183, 0x1d4u,
                                                 kData_Str_AssertFunction_t183, kData_Str_AssertClump_t183);
                const std::string second = format("A %x %d %x %x|", kData_Str_AssertFile_t183, 0x1d5u,
                                                  kData_Str_AssertFunction_t183, kData_Str_AssertAtomics_t183);
                const std::string third = format("I %x %d %x %x|", kData_Str_AssertFile_t183, 0x1d6u,
                                                 kData_Str_AssertFunction_t183, kData_Str_AssertIndex_t183) +
                                          "index 2 of 2|tail|";
                GA2T_CHECK((out.find(first) != std::string::npos) == nullClump);
                GA2T_CHECK((out.find(second) != std::string::npos) == (which == kNoAtomics));
                GA2T_CHECK((out.find(third) != std::string::npos) == (which == kBadIndex));
                const uint32_t brk = nullClump ? entry + 0x1ccu : which == kNoAtomics ? entry + 0x1fcu
                                     : which == kBadIndex                               ? entry + 0x254u
                                                                                        : 0u;
                GA2T_CHECK(w.lastBreak() == brk);
                GA2T_CHECK(w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183ClumpRecords);
}
GA2_END_DISC_NS
