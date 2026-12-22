// t191: the game routines (C01867, C01872, C03400, C01044, C04170, C03707, C03931, C01343). Offsets, constants and call
// order in the expectations are read from each disc's listing. The release routines are compared with those steps made by
// hand on the same memory (image oracle), and by the stubs, pools and words they touch.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "w_t180_support.h"
#include "w_t191_support.h"

#include <array>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t180test;
    using t191test::PrintSpy;
    using t191test::sameImage;

    namespace
    {
        using Words191 = std::vector<uint32_t>;
        // distinct non-null payloads; some with bit 31 set
        constexpr uint32_t tag(uint32_t i) { return (i & 1u ? 0x80000000u : 0u) + 0x1000u + i; }
        constexpr uint32_t kSelf = 0x00600000u, kTable = 0x00640000u, kSlotWords = 0x00642000u, kGens = 0x00643000u,
                           kKeys = 0x00650000u, kThing = 0x00660000u, kScratch = 0x00670000u, kBig = 0x00a00000u;

        void reset191()
        {
            std::memset(mem(kSelf), 0, 0x80000u); // self, handle table, keys, things, scratch
            initHeap();
            initNodePool();
            initCgPool();
        }
        // a handle table of 16 slots; handle(i) names values[i]
        uint32_t handle191(uint32_t i, uint32_t value)
        {
            put32(kTable + 4u, kSlotWords);
            put32(kTable + 8u, kSlotWords + 0x40u);
            put32(kTable + 0x14u, kGens);
            put32(kGens + 4u * i, 0x8000u + i);
            put32(kSlotWords + 4u * i, value);
            return ((0x8000u + i) << 16) | i;
        }
        // A queued object's virtual call (C00119: vtable at +8, the entry at +0x18) goes to a function that only returns.
        void virtualReturn191(uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = static_cast<uint32_t>(get(*ctx, 31u)); }
        void queueable191(PS2Runtime &runtime, uint32_t object)
        {
            constexpr uint32_t kVtable = 0x00668000u, kFunction = 0x002bfac0u;
            (void)runtime.registerFunction(kFunction, &virtualReturn191);
            put32(object + 8u, kVtable);
            put32(kVtable + 0x18u, 0u);
            put32(kVtable + 0x1cu, kFunction);
        }
        uint32_t zeroBlock191(uint32_t bytes)
        {
            const uint32_t at = block(bytes);
            std::memset(mem(at), 0, bytes);
            return at;
        }
        void free191(uint32_t payload) { (void)C00060(gptr<void>(payload)); }

        // ---------------------------------------------------------------- C01867 / C01872
        void keyedCases()
        {
            constexpr uint32_t kNode = kScratch, kEntry = kThing;
            const auto seed = [](uint32_t id, uint32_t n) {
                const uint32_t offset = (id & 0x1ffu) * 4u;
                put32(kKeys + 0x82cu + offset, id);
                put32(kKeys + 0x2cu + offset, kEntry + 0x40u * n);
                put32(kEntry + 0x40u * n + 0x1cu, 0x11111111u);
            };
            for (const bool guest : {false, true})
                for (const float value : {1.5f, -2.25f})
                    for (const int shape : {0, 1, 2, 3, 4, 5})
                    {
                        World w;
                        reset191();
                        put32(kData_KeyedEntryTablePtr, kKeys);
                        seed(0x25u, 0u);
                        seed(0x126u, 1u);
                        // shapes: 0 first node, 1 third node, 2 none of three, 3 empty list, 4 no object,
                        //         5 an object whose low word is 0 (the test is on the whole register)
                        for (uint32_t i = 0; i < 3u; ++i)
                        {
                            put32(kNode + 0x80u * i, i == 2u ? 0u : kNode + 0x80u * (i + 1u));
                            put32(kNode + 0x80u * i + 0x34u, 0x9cu + 2u * i);
                        }
                        if (shape == 0 || shape == 4 || shape == 5)
                        {
                            put32(kNode + 0x34u, 0x9du);
                            put32(kNode + 0x60u, 0x25u);
                            put32(kNode + 0x80u + 0x34u, 0x9du); // only the first match counts
                            put32(kNode + 0x80u + 0x60u, 0x126u);
                        }
                        if (shape == 1)
                        {
                            put32(kNode + 0x100u + 0x34u, 0x9du);
                            put32(kNode + 0x100u + 0x60u, 0x126u);
                        }
                        put32(kSelf + 0x10u, shape == 3 ? 0u : kNode);
                        uint64_t object = shape == 4 ? 0u : kSelf;
                        if (shape == 5)
                        {
                            object = 0x100000000ull;
                            put32(0x10u, kNode);
                        }
                        w.env.prepare();
                        invoke<&Game_SetKeyedFloatOfNode9D_C01867>(w.env, guest, kAddr_Game_SetKeyedFloatOfNode9D_C01867, object,
                                                                   value);
                        const bool first = shape == 0 || shape == 5, third = shape == 1;
                        GA2T_CHECK(get32(kEntry + 0x1cu) == (first ? floatBitsOf(value) : 0x11111111u));
                        GA2T_CHECK(get32(kEntry + 0x5cu) == (third ? floatBitsOf(value) : 0x11111111u));
                        GA2T_CHECK(!guest || w.env.preserved());
                        put32(0x10u, 0u);
                    }
            for (const bool guest : {false, true})
            {
                World w;
                reset191();
                constexpr uint32_t kSource = kThing, kMatrix = kThing + 0x100u;
                put32(kData_KeyedEntryTablePtr, kKeys);
                put32(kKeys + 4u, kSource);
                std::memset(mem(kSource), 0xaa, 0x40u);
                for (uint32_t i = 0; i < 16u; ++i)
                    put32(kMatrix + 4u * i, floatBitsOf(i % 5u == 0u ? 1.0f : (i >= 12u ? static_cast<float>(i) : 0.0f)));
                w.env.prepare();
                GA2T_CHECK(sameImage(
                    [&] {
                        invoke<&Game_SetScreamBankMatrixSource_C01872>(w.env, guest, kAddr_Game_SetScreamBankMatrixSource_C01872,
                                                                       gptr<void>(kMatrix));
                    },
                    [&] { Common_SetMatrixSource(gptr<void>(kSource), gptr<void>(kMatrix), 0u); }));
                GA2T_CHECK(get32(kSource + 0x20u) == kMatrix && get32(kSource + 0x24u) == 0u);
                GA2T_CHECK(!guest || w.env.preserved());
            }
        }

        // ---------------------------------------------------------------- C03400
        void modelCases()
        {
            for (const bool guest : {false, true})
                for (const uint32_t present : {0u, 1u, 2u, 3u})
                {
                    World w;
                    reset191();
                    std::array<uint32_t, 2> model{};
                    for (uint32_t i = 0; i < 2u; ++i)
                    {
                        const uint32_t payload = zeroBlock191(0x80u);
                        model[i] = (present >> i) & 1u ? payload : 0u;
                        put32(kSelf + 0x94u + 4u * i, model[i]);
                    }
                    put32(kSelf + 0x90u, 0x9090u);
                    put32(kSelf + 0x9cu, 0x9c9cu);
                    w.env.prepare();
                    GA2T_CHECK(sameImage(
                        [&] {
                            invoke<&Game_DeleteBgModelPair_C03400>(w.env, guest, kAddr_Game_DeleteBgModelPair_C03400,
                                                                   gptr<void>(kSelf));
                        },
                        [&] {
                            for (uint32_t i = 0; i < 2u; ++i)
                                if (model[i])
                                {
                                    free191(model[i]); // flags 3: the empty model is released, then freed
                                    put32(kSelf + 0x94u + 4u * i, 0u);
                                }
                        },
                        present == 0u));
                    GA2T_CHECK(get32(kSelf + 0x94u) == 0u && get32(kSelf + 0x98u) == 0u);
                    GA2T_CHECK(get32(kSelf + 0x90u) == 0x9090u && get32(kSelf + 0x9cu) == 0x9c9cu);
                    GA2T_CHECK(!guest || w.env.preserved());
                }
        }

        // ---------------------------------------------------------------- C01044
        void omakeCases()
        {
            constexpr uint32_t kFound = kThing, kFoundTable = kThing + 0x100u, kObjectA = kThing + 0x200u,
                               kObjectB = kThing + 0x300u, kObjectTable = kThing + 0x400u;
            struct Case
            {
                bool found, a, b, node, list;
            };
            const Case cases[] = {{true, true, true, true, true},    {false, true, false, false, true},
                                  {true, false, true, true, false},  {false, false, false, false, false},
                                  {true, true, true, false, false}};
            for (const bool guest : {false, true})
            {
                { // no record
                    World w;
                    reset191();
                    put32(kData_Word_OmakeRecord_t191, 0u);
                    put32(kData_Word_HandleTable_t191, 0u);
                    w.env.prepare();
                    GA2T_CHECK(sameImage(
                        [&] {
                            invoke<&Game_ReleaseOmakeRecord_C01044>(w.env, guest, kAddr_Game_ReleaseOmakeRecord_C01044);
                        },
                        [] {}, true));
                    GA2T_CHECK(stubs().seen.empty());
                }
                for (const Case &c : cases)
                {
                    World w;
                    reset191();
                    const uint32_t record = zeroBlock191(0x40u), list = zeroBlock191(0x40u);
                    put32(list, list); // an empty node list
                    put32(list + 4u, list);
                    const uint32_t handle = handle191(3u, kFound);
                    put32(kData_Word_HandleTable_t191, kTable);
                    put32(record, c.list ? list : 0u);
                    put32(record + 4u, c.node ? cgNode(2) : 0u);
                    put32(record + 8u, c.a ? kObjectA : 0u);
                    put32(record + 0xcu, c.b ? kObjectB : 0u);
                    put32(record + 0x10u, c.found ? handle : handle + 0x10000u);
                    put32(kData_Word_OmakeRecord_t191, record);
                    put32(kData_Word_OmakeSaved_t191, 0x5a5a0001u);
                    // three vtables: the found object's (at +0x24), and the two record objects' (at +0x18)
                    put32(kFound + 0x24u, kFoundTable);
                    put16(kFoundTable + 8u, static_cast<uint16_t>(-8));
                    put32(kFoundTable + 0xcu, stubAddress(0));
                    put32(kObjectA + 0x18u, kObjectTable);
                    put16(kObjectTable + 8u, 0x10u);
                    put32(kObjectTable + 0xcu, stubAddress(1));
                    put32(kObjectB + 0x18u, kObjectTable + 0x20u);
                    put16(kObjectTable + 0x28u, static_cast<uint16_t>(-0x20));
                    put32(kObjectTable + 0x2cu, stubAddress(2));

                    const auto start = heapImage();
                    put32(record + 0x10u, 0x5a5a0001u);
                    put32(record + 8u, 0u);
                    put32(record + 0xcu, 0u);
                    if (c.list)
                    {
                        free191(list);
                        put32(record, 0u);
                    }
                    free191(record);
                    const auto expected = heapImage();
                    restoreHeap(start);

                    w.env.prepare();
                    invoke<&Game_ReleaseOmakeRecord_C01044>(w.env, guest, kAddr_Game_ReleaseOmakeRecord_C01044);
                    GA2T_CHECK(heapImage() == expected);
                    GA2T_CHECK(get32(kData_Word_OmakeRecord_t191) == 0u);
                    GA2T_CHECK(releasedCg() == (c.node ? Words191{cgNode(2)} : Words191{}));
                    struct Call
                    {
                        unsigned stub;
                        uint32_t self, keep;
                    };
                    std::vector<Call> want;
                    if (c.found)
                        want.push_back({0u, kFound + 0x1cu - 8u, kFound + 0x1cu});
                    if (c.a)
                        want.push_back({1u, kObjectA + 0x10u, kObjectA});
                    if (c.b)
                        want.push_back({2u, kObjectB - 0x20u, kObjectB});
                    const auto &seen = stubs().seen;
                    GA2T_CHECK(seen.size() == want.size());
                    for (size_t i = 0; i < want.size() && i < seen.size(); ++i)
                        GA2T_CHECK(seen[i].stub == want[i].stub && static_cast<uint32_t>(seen[i].a0) == want[i].self &&
                                   seen[i].a1 == 3u && static_cast<uint32_t>(seen[i].a2) == want[i].keep);
                    GA2T_CHECK(!guest || w.env.preserved());
                }
            }
            { // the handle table is built on first use; its handle names nothing
                World w;
                reset191();
                PrintSpy spy(w.env.scope.runtime);
                seedHeap(kData_Heap_Default, kBig, 0x40000u);
                const uint32_t record = zeroBlock191(0x40u);
                put32(kData_Word_OmakeRecord_t191, record);
                put32(kData_Word_HandleTable_t191, 0u);
                w.env.prepare();
                invoke<&Game_ReleaseOmakeRecord_C01044>(w.env, false, kAddr_Game_ReleaseOmakeRecord_C01044);
                const uint32_t table = get32(kData_Word_HandleTable_t191);
                GA2T_CHECK(table >= kBig && table < kBig + 0x40000u);
                GA2T_CHECK(get32(kData_Word_OmakeRecord_t191) == 0u && stubs().seen.empty());
            }
        }

        // ---------------------------------------------------------------- C04170
        void thumbnailCases191()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kCallback = 0x002970f0u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kCallback = 0x002b35a8u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kCallback = 0x00298c00u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kCallback = 0x002c1618u;
#else
            constexpr uint32_t kCallback = 0x002b4628u;
#endif
            constexpr uint32_t kList = kScratch, kPool = kTable + 0x8000u, kTags = kTable + 0xa000u, kFree = kTable + 0xb000u;
            for (const bool guest : {false, true})
                for (const uint32_t group : {0u, 3u})
                {
                    World w;
                    reset191();
                    seedHeap(kData_Heap_Default, kBig, 0x40000u);
                    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690), kThing, 0x80 * 8, 0x80);
                    put32(kList, kList);
                    put32(kList + 4u, kList);
                    // the handle tables of the task base
                    put32(kTable + 4u, kSlotWords);
                    put32(kTable + 8u, kSlotWords + 0x10u);
                    put32(kTable + 0x14u, kTags);
                    put32(kTable + 0x18u, kTags + 0x10u);
                    put32(kTable + 0x20u, kFree);
                    put32(kTable + 0x24u, kFree);
                    put32(kTable + 0x28u, kFree + 0x10u);
                    put32(kTable + 0x2cu, kFree + 0x20u);
                    for (uint32_t i = 0; i < 4u; ++i)
                        put32(kFree + 4u * i, i);
                    put32(kData_Ptr_HandleTables_t105, kTable);
                    std::memset(mem(kSelf), 0xc3, 0x60u);
                    uint64_t result = 0;
                    w.env.prepare();
                    GA2T_CHECK(sameImage(
                        [&] {
                            result = invoke<&AdvMode_CThumbnailMaker_Construct_C04170>(
                                w.env, guest, kAddr_AdvMode_CThumbnailMaker_Construct_C04170, gptr<void>(kSelf), group, kList);
                        },
                        [&] {
                            (void)Common_ConstructTaskBase_C00086(gptr<void>(kSelf), group, 0u);
                            put32(kSelf + 8u, kData_Vtbl_ThumbA_t191);
                            put32(kSelf + 0x2cu, kData_Vtbl_ThumbC_t191);
                            put32(kSelf + 0x4cu, kList);
                            put32(kSelf + 0x24u, kData_Vtbl_ThumbB_t191);
                            put32(kSelf + 0x48u, 0u);
                            const uint32_t buffer = C00022(gptr<void>(kData_Heap_Default), 0xe100u, 0x40u,
                                                           gptr<const char>(kData_Str_ThumbName_t191),
                                                           gptr<const char>(kData_Str_ThumbFile_t191), 0xabu)
                                                        .addr;
                            put32(kSelf + 0x54u, buffer);
                            put32(kSelf + 0x50u,
                                  Common_AllocSortedNode(gptr<void>(kList), kCallback, kSelf, 0u, 0u).addr);
                        }));
                    const uint32_t node = get32(kSelf + 0x50u), buffer = get32(kSelf + 0x54u);
                    GA2T_CHECK(node != 0u && static_cast<uint32_t>(result) == node);
                    GA2T_CHECK(buffer >= kBig && buffer < kBig + 0x40000u && (buffer & 0x3fu) == 0u);
                    GA2T_CHECK(get32(node + 0x78u) == kCallback && get32(node + 0x7cu) == kSelf && get32(node + 0xcu) == 0u);
                    GA2T_CHECK(get32(kList) == node && get32(kSelf + 0x34u) == group);
                    GA2T_CHECK(!guest || w.env.preserved());
                }
        }

        // ---------------------------------------------------------------- C03707
        void eventModeCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kOwned = 0x7cu, kOwnedIf = 0x8cu, kFirstLine = 0xe8u, kSecondLine = 0xebu;
#else
            constexpr uint32_t kOwned = 0x78u, kOwnedIf = 0x88u, kFirstLine = 0xd2u, kSecondLine = 0xd5u;
#endif
            constexpr uint32_t kNone = 0x00007777u;
            const uint32_t fields[8] = {0xcu, 0x14u, 0x18u, 0x1cu, 0x20u, 0x24u, 0x28u, 0x2cu};
            for (const bool guest : {false, true})
                for (const uint32_t live : {0u, 0xffu, 0x5au, 0x01u, 0x80u})
                {
                    World w;
                    reset191();
                    put32(kData_Word_HandleNone_C03707_t191, kNone);
                    put32(kData_Word_HandleTable_t191, kTable);
                    for (uint32_t i = 0; i < 8u; ++i)
                        put32(kSelf + fields[i], (live >> i) & 1u ? handle191(i, kThing + 0x100u * i) : kNone);
                    for (uint32_t i = 0; i < 8u; ++i)
                        queueable191(w.env.scope.runtime, kThing + 0x100u * i);
                    put32(kSelf + 0x30u, 0x3030u);
                    put32(kSelf + 0x34u, kScratch);
                    put32(kSelf + 0x38u, cgNode(1));
                    put32(kSelf + 0x3cu, cgNode(2));
                    put32(kSelf + kOwned, kScratch);
                    put32(kSelf + kOwned + 4u, cgNode(3));
                    put32(kSelf + kOwnedIf, live ? kScratch : 0u);
                    put32(kSelf + kOwnedIf + 4u, cgNode(4));
                    const uint32_t vm = zeroBlock191(0x100u), other = live == 0x80u ? 0u : zeroBlock191(0x40u);
                    put32(vm + 0x34u, vm + 0x34u); // an empty node list
                    put32(vm + 0x38u, vm + 0x34u);
                    put32(kSelf + 8u, vm);
                    put32(kSelf + 0x10u, other);
                    uint64_t result = 99u;
                    w.env.prepare();
                    GA2T_CHECK(sameImage(
                        [&] {
                            result = invoke<&Game_ReleaseEventModeScene_C03707>(
                                w.env, guest, kAddr_Game_ReleaseEventModeScene_C03707, gptr<void>(kSelf));
                        },
                        [&] {
                            for (const uint32_t field : fields)
                                if (get32(kSelf + field) != kNone)
                                {
                                    (void)Common_QueueHandleObjectNode_C00098(gptr<void>(kTable), get32(kSelf + field));
                                    put32(kSelf + field, kNone);
                                }
                            Common_ReleaseCgNode_C00549(gptr<void>(kScratch), gptr<void>(cgNode(1)));
                            Common_ReleaseCgNode_C00549(gptr<void>(kScratch), gptr<void>(cgNode(2)));
                            put32(kSelf + 0x34u, 0u);
                            Game_ReleaseOwnedCgNode_C03735(gptr<void>(kSelf + kOwned));
                            Game_ReleaseOwnedCgNodeIfOwned_C03742(gptr<void>(kSelf + kOwnedIf));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                            (void)Asn_DestroyObject_C07246(gptr<void>(vm));
#else
                            Asn_TeardownVm_C04501(gptr<void>(vm));
#endif
                            (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(vm), kData_Str_EventModeFile_t191,
                                         kFirstLine);
                            put32(kSelf + 8u, 0u);
                            (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(other), kData_Str_EventModeFile_t191,
                                         kSecondLine);
                        }));
                    if (other == 0u)
                        GA2T_CHECK(result == 0u);
                    Words191 cg{cgNode(1), cgNode(2), cgNode(3)};
                    if (live)
                        cg.push_back(cgNode(4));
                    GA2T_CHECK(releasedCg() == cg);
                    for (uint32_t i = 0; i < 8u; ++i)
                        GA2T_CHECK(get32(kSelf + fields[i]) == kNone);
                    uint32_t queued = 0;
                    for (uint32_t i = 0; i < 8u; ++i)
                        queued += (live >> i) & 1u;
                    GA2T_CHECK(get32(kTable + 0x1438u) == queued);
                    GA2T_CHECK(get32(kSelf + 8u) == 0u && get32(kSelf + 0x30u) == 0x3030u && get32(kSelf + 0x10u) == other);
                    GA2T_CHECK(!guest || w.env.preserved());
                }
        }

        // ---------------------------------------------------------------- C03931
        void interfaceCases()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kChild = 0x7cu;
#else
            constexpr uint32_t kChild = 0x80u;
#endif
            constexpr uint32_t kNone = 0x00007777u, kMgr = kScratch, kScene = kThing, kHolder = kThing + 0x1000u,
                               kValue = kThing + 0x1100u, kRecords = kThing + 0x1200u, kObjects = kThing + 0x1400u;
            struct Case
            {
                int32_t state, count;
                uint32_t live; // the queue words that hold a handle
                bool child;
            };
            const Case cases[] = {{-1, 3, 7u, true},      {static_cast<int32_t>(0x80000000u), 3, 7u, true},
                                  {0, 0, 7u, false},      {5, -1, 7u, true},
                                  {0, 1, 1u, false},      {1, 3, 5u, true},
                                  {0x7fffffff, 3, 2u, true}, {0, 2, 0u, false}};
            for (const bool guest : {false, true})
                for (const Case &c : cases)
                {
                    World w;
                    reset191();
                    PrintSpy spy(w.env.scope.runtime);
                    put32(kData_Word_HandleNone_C03931_t191, kNone);
                    put32(kData_Word_HandleTable_t191, kTable);
                    put32(kData_Word_InterfaceMgr_t191, kMgr);
                    put32(kMgr + 0x1cu, handle191(6u, kScene)); // entry 6 names the scene
                    put32(kSelf + 4u, 0xffffffffu);
                    put32(kSelf + 0x10u, kRecords);
                    put32(kSelf + 0x18u, kHolder);
                    put32(kSelf + 0x24u, handle191(9u, kValue));
                    put32(kSelf + 0x68u, static_cast<uint32_t>(c.count));
                    put32(kSelf + 0x74u, static_cast<uint32_t>(c.state));
                    for (uint32_t i = 0; i < 3u; ++i)
                        put32(kSelf + 0x28u + 4u * i, (c.live >> i) & 1u ? handle191(i, kObjects + 0x100u * i) : kNone);
                    const uint32_t child = c.child ? zeroBlock191(0x200u) : 0u;
                    put32(kSelf + kChild, child);
                    for (uint32_t i = 0; i < 3u; ++i)
                        queueable191(w.env.scope.runtime, kObjects + 0x100u * i);
                    queueable191(w.env.scope.runtime, kValue);
                    queueable191(w.env.scope.runtime, kScene);
                    w.env.prepare();
                    GA2T_CHECK(sameImage(
                        [&] {
                            invoke<&Game_ReleaseSceneInterfaceHandles_C03931>(
                                w.env, guest, kAddr_Game_ReleaseSceneInterfaceHandles_C03931, gptr<void>(kSelf));
                        },
                        [&] {
                            if (c.state < 0)
                                return;
                            Game_ReleaseSceneTextures_C01473(gptr<void>(kScene));
                            put32(kSelf + 0x74u, 0xffffffffu);
                            put32(kSelf + 4u, 0xfffffe5au);
                            Game_SetRaHandleIndexedBitsAndVisible_C03959(gptr<void>(kSelf), 1u);
                            Game_UpdateCgDisplayFromFlags_C03936(gptr<void>(kSelf));
                            (void)Game_StoreReturnValue_C04183(gptr<void>(kHolder));
                            Game_StoreWord88_C03862(gptr<void>(Game_GetRaHandleValue_C03966(gptr<void>(kSelf))), kNone);
                            Game_ReleaseAnimRecords_C03918(gptr<void>(kRecords));
                            for (int32_t i = 0; i < c.count; ++i)
                            {
                                const uint32_t field = kSelf + 0x28u + 4u * static_cast<uint32_t>(i);
                                if (get32(field) != kNone)
                                {
                                    (void)Common_QueueHandleObjectNode_C00098(gptr<void>(kTable), get32(field));
                                    put32(field, kNone);
                                }
                            }
                            if (child)
                            {
                                (void)Game_DestroyRecordVectorObject_C04104(gptr<void>(child), 3u);
                                put32(kSelf + kChild, 0u);
                            }
                        },
                        c.state < 0));
                    if (c.state >= 0)
                    {
                        GA2T_CHECK(get32(kSelf + 0x74u) == 0xffffffffu && get32(kHolder + 4u) == 0xffffffffu);
                        GA2T_CHECK(get32(kValue + 0x88u) == kNone && get32(kSelf + kChild) == 0u);
                        for (int32_t i = 0; i < 3; ++i)
                            GA2T_CHECK((get32(kSelf + 0x28u + 4u * static_cast<uint32_t>(i)) == kNone) ==
                                       (i < c.count || ((c.live >> i) & 1u) == 0u));
                    }
                    GA2T_CHECK(!guest || w.env.preserved());
                }
        }

        // ---------------------------------------------------------------- C01343
        void saveLoadCases()
        {
            struct Layout
            {
                uint32_t texture, listA, listB, extra, extraCount;
                uint32_t blocks[4];
                uint32_t array, extraBlock, tail, zeroed, buffer, object;
            };
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            const Layout k{0xcecu, 0x130u, 0x11cu, 0u, 0u, {0xa54u, 0xa58u, 0xa60u, 0xa64u}, 0xa8cu, 0u, 0xa4cu, 0xa50u,
                           0xce8u, 0x148u};
#elif GA2_DISC_IS(MUGEN_1)
            const Layout k{0xe28u, 0x1b8u, 0x1a4u, 0x1d0u, 5u, {0xb90u, 0xb94u, 0xb9cu, 0xba0u}, 0xbc8u, 0u, 0xb88u, 0xb8cu,
                           0xe24u, 0x1e4u};
#elif GA2_DISC_IS(EIGOU_1)
            const Layout k{0x1094u, 0x180u, 0x16cu, 0x198u, 6u, {0xdfcu, 0xe00u, 0xe08u, 0xe0cu}, 0xe34u, 0u, 0xdf4u, 0xdf8u,
                           0x1090u, 0x1b0u};
#else
            const Layout k{0xe2cu, 0x1b8u, 0x1a4u, 0x1d0u, 6u, {0xb94u, 0xb98u, 0xba0u, 0xba4u}, 0xbccu, 0xcecu, 0xb8cu,
                           0xb90u, 0xe28u, 0x1e8u};
#endif
            constexpr uint32_t kObjectTable = kScratch + 0x100u, kObject = kScratch + 0x200u;
            for (const bool guest : {false, true})
                for (const uint32_t mask : {0xffffffffu, 0u, 0x55555555u, 0xaaaaaaaau})
                {
                    World w;
                    reset191();
                    PrintSpy spy(w.env.scope.runtime);
                    uint32_t bit = 0;
                    const auto pick = [&] { return ((mask >> (bit++ % 32u)) & 1u) != 0u; };
                    Words191 nodes, payloads;
                    const auto slot = [&](uint32_t at, uint32_t value) {
                        const bool on = pick();
                        put32(kSelf + at, on ? value : 0u);
                        return on;
                    };
                    for (uint32_t i = 0; i < 6u; ++i)
                        if (slot(k.listA + 4u * i, tag(i)))
                            nodes.push_back(tag(i));
                    for (uint32_t i = 0; i < 5u; ++i)
                        if (slot(k.listB + 4u * i, tag(10u + i)))
                            nodes.push_back(tag(10u + i));
                    for (uint32_t i = 0; i < k.extraCount; ++i)
                        if (slot(k.extra + 4u * i, tag(20u + i)))
                            nodes.push_back(tag(20u + i));
                    put32(kSelf + k.extra + 4u * k.extraCount + 0x400u * (k.extra == 0u), 0u);
                    std::vector<uint32_t> blockFields{k.blocks[0], k.blocks[1], k.blocks[2], k.blocks[3]};
                    for (uint32_t i = 0; i < 6u; ++i)
                        blockFields.push_back(k.array + 0x30u * i);
                    if (k.extraBlock)
                        blockFields.push_back(k.extraBlock);
                    blockFields.push_back(k.tail);
                    for (const uint32_t at : blockFields)
                        if (const uint32_t payload = zeroBlock191(0x20u); slot(at, payload))
                            payloads.push_back(payload);
                    const uint32_t buffer = zeroBlock191(0x20u);
                    const bool hasBuffer = slot(k.buffer, buffer);
                    const bool hasTexture = slot(k.texture, 0x1234u);
                    const bool hasNode = slot(4u, cgNode(7));
                    put32(kSelf, kScratch);
                    const bool hasObject = slot(k.object, kObject);
                    put32(kObject + 0x24u, kObjectTable);
                    put16(kObjectTable + 8u, static_cast<uint16_t>(-4));
                    put32(kObjectTable + 0xcu, stubAddress(0));
                    put32(kSelf + k.zeroed, 0x99999999u);

                    const auto start = heapImage();
                    if (hasTexture) // it marks its own global, which lies beside the heap object
                        (void)Common_ReleaseFontTexture_C00287();
                    for (const uint32_t payload : payloads)
                        free191(payload);
                    if (hasBuffer)
                        free191(buffer);
                    const auto expected = heapImage();
                    restoreHeap(start);
                    w.env.prepare();
                    invoke<&Game_ReleaseSaveLoadScene_C01343>(w.env, guest, kAddr_Game_ReleaseSaveLoadScene_C01343,
                                                              gptr<void>(kSelf));
                    GA2T_CHECK(heapImage() == expected);
                    GA2T_CHECK(releasedNodes() == nodes);
                    GA2T_CHECK(releasedCg() == (hasNode ? Words191{cgNode(7)} : Words191{}));
                    for (uint32_t i = 0; i < 6u; ++i)
                        GA2T_CHECK(get32(kSelf + k.listA + 4u * i) == 0u && get32(kSelf + k.array + 0x30u * i) == 0u);
                    for (uint32_t i = 0; i < 5u; ++i)
                        GA2T_CHECK(get32(kSelf + k.listB + 4u * i) == 0u);
                    for (uint32_t i = 0; i < k.extraCount; ++i)
                        GA2T_CHECK(get32(kSelf + k.extra + 4u * i) == 0u);
                    for (const uint32_t at : blockFields)
                        GA2T_CHECK(get32(kSelf + at) == 0u);
                    GA2T_CHECK(get32(kSelf + k.zeroed) == 0u && get32(kSelf + 4u) == 0u && get32(kSelf + k.buffer) == 0u);
                    GA2T_CHECK(get32(kSelf + k.texture) == 0u && get32(kSelf + k.object) == 0u && get32(kSelf) == kScratch);
                    const auto &seen = stubs().seen;
                    GA2T_CHECK(seen.size() == (hasObject ? 1u : 0u));
                    if (seen.size() == 1u)
                        GA2T_CHECK(static_cast<uint32_t>(seen[0].a0) == kObject + 0x1cu - 4u && seen[0].a1 == 3u &&
                                   static_cast<uint32_t>(seen[0].a2) == kObject + 0x1cu);
                    GA2T_CHECK(!guest || w.env.preserved());
                }
        }
    }

    int runW191Game()
    {
        const int before = counters().failures, checks = counters().checks;
        keyedCases();
        modelCases();
        omakeCases();
        thumbnailCases191();
        eventModeCases();
        interfaceCases();
        saveLoadCases();
        std::printf("[t191] game %s: %d checks\n", GA2_DISC_NAME, counters().checks - checks);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW191Game);
}
GA2_END_DISC_NS
