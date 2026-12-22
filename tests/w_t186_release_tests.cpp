// t186 tests: the release routines. A released texture is one of the texture pool with one reference, so the pool's free
// list shows which textures went and in which order; callbacks are the t115 stubs.
#include "w_t180_support.h"

#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t186.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t180test;

    namespace
    {
        using Words = std::vector<uint32_t>;
        constexpr uint32_t kTex = 0x00d00000u, kTexLinks = 0x00d40000u, kSlotPool186 = 0x00d80000u, kSelf = 0x00da0000u,
                           kData = 0x00dc0000u;

        uint32_t g_freeAtStart = 0;
        void resetRelease()
        {
            initHeap();
            initNodePool();
            initCgPool();
            AxlFixedMemPool_Init(gptr<void>(kData_Pool_Textures_t180), kTex, 0x80 * 64, 0x80);
            AxlFixedMemPool_Init(gptr<void>(kData_Pool_TexSlots_t180), kSlotPool186, 0x40 * 8, 0x40);
            std::memset(mem(kSelf), 0, 0x1000u);
            std::memset(mem(kData), 0, 0x8000u);
        }
        // `n` textures with one reference each, linked to cells of their own
        Words textures(uint32_t n)
        {
            Words out;
            for (uint32_t i = 0; i < n; ++i)
            {
                const uint32_t t = AxlFixedMemPool_Alloc(gptr<void>(kData_Pool_Textures_t180)).addr;
                std::memset(mem(t), 0, 0x80u);
                put32(t + 0x1cu, kTexLinks + 0x20u * i);
                put32(t + 0x20u, kTexLinks + 0x20u * i + 0x10u);
                put32(t + 0x18u, 1u);
                mem(t + 0x5au)[0] = 1u;
                out.push_back(t);
            }
            g_freeAtStart = get32(kData_Pool_Textures_t180 + 0xcu);
            return out;
        }
        // the textures returned to the pool since textures(), oldest first
        Words released()
        {
            Words out;
            uint32_t node = get32(kData_Pool_Textures_t180 + 0x10u);
            for (uint32_t i = g_freeAtStart; i < get32(kData_Pool_Textures_t180 + 0xcu); ++i, node = get32(node))
                out.insert(out.begin(), node);
            return out;
        }

        void panelCases()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kCountA = 0x34u, kListA = 0x38u, kCountB = 0x36u, kListB = 0x50u;
#else
            constexpr uint32_t kCountA = 0x40u, kListA = 0x44u, kCountB = 0x42u, kListB = 0x5cu;
#endif
            for (bool guest : {false, true})
                for (bool own : {false, true})
                    for (int16_t countA : {int16_t{-1}, int16_t{0}, int16_t{1}})
                        for (int16_t countB : {int16_t{0}, int16_t{2}})
                        {
                            World w;
                            resetRelease();
                            const Words t = textures(8);
                            if (own)
                                put32(kSelf + 8u, t[0]);
                            put32(kSelf + 4u, 0u); // nothing to push
                            put16(kSelf + kCountA, static_cast<uint16_t>(countA));
                            put16(kSelf + kCountB, static_cast<uint16_t>(countB));
                            put32(kSelf + kListA, t[1]);
                            put32(kSelf + kListA + 0xcu, t[2]);
                            put32(kSelf + kListB, t[3]);
                            put32(kSelf + kListB + 0xcu, t[4]);
                            put32(kSelf + kListB + 0x18u, t[5]);
                            invoke<&Game_ReleasePanelTextures_C03305>(w.env, guest, kAddr_Game_ReleasePanelTextures_C03305,
                                                                      gptr<void>(kSelf));
                            Words want;
                            if (own)
                                want.push_back(t[0]);
                            if (countA > 0)
                                want.push_back(t[1]);
                            if (countB > 0)
                                want.insert(want.end(), {t[3], t[4]});
                            GA2T_CHECK(released() == want);
                            GA2T_CHECK(get32(kSelf + kListA) == (countA > 0 ? 0u : t[1]) && get32(kSelf + kListA + 0xcu) == t[2]);
                            GA2T_CHECK(get32(kSelf + kListB) == (countB > 0 ? 0u : t[3]) && get32(kSelf + kListB + 0x18u) == t[5]);
                            GA2T_CHECK(get32(kSelf + 8u) == 0u && get16(kSelf + kCountA) == 0u && get16(kSelf + kCountB) == 0u);
                            GA2T_CHECK(w.env.preserved());
                        }
            { // the node +4 goes to the pool with the default heap and kind 2 (the word sign-extended)
                World w;
                resetRelease();
                const uint32_t pool = kData_Obj_TexHeapOwner_t186, node = kData + 0x100u;
                std::memset(mem(pool + 8u), 0, 0x10u);
                put32(pool + 8u, node);
                put32(kSelf + 4u, 0x80001234u);
                Game_ReleasePanelTextures_C03305(gptr<void>(kSelf));
                GA2T_CHECK(get32(node) == kData_Obj_DefaultHeap_t186 && get32(node + 8u) == 0x80001234u &&
                           get32(node + 0xcu) == 2u && get32(kSelf + 4u) == 0u);
            }
        }

        void sceneCases()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kNode = 0xb8u, kWorkA = 0xbcu, kWorkB = 0xe4u, kWords = 5u, kSingles = 0x134u,
                               kPairs = 0x10cu, kPairCount = 5u, kRest = 0x13cu, kEnd1 = 0xb4u, kEnd2 = 0xb0u;
#else
            constexpr uint32_t kNode = 0x1a8u, kWorkA = 0x1acu, kWorkB = 0x1fcu, kWords = 10u, kSingles = 0x3b4u,
                               kPairs = 0x364u, kPairCount = 10u, kRest = 0x3bcu, kEnd1 = 0x1a4u, kEnd2 = 0x1a0u;
#endif
            for (bool guest : {false, true})
                for (bool node : {false, true})
                {
                    World w;
                    resetRelease();
                    const Words t = textures(20);
                    const uint32_t list = cgNode(1), child = cgNode(2);
                    std::memset(mem(kSelf), 0x5a, 0x600u);
                    put32(kSelf + kEnd2, 0u); // no callback
                    put32(kSelf + 0x48u, list);
                    put32(kSelf + kNode, node ? child : 0u);
                    put32(kSelf + kSingles, t[0]);
                    put32(kSelf + kSingles + 4u, t[1]);
                    for (uint32_t i = 0; i < kPairCount * 2u; ++i)
                        put32(kSelf + kPairs + 4u * i, 0u);
                    for (uint32_t i = 0; i < 5u; ++i)
                        put32(kSelf + kRest + 4u * i, i == 2u ? 0u : t[10 + i]);
                    // entry A at pair 0, second slot; entry B at the last pair, first slot
                    const uint32_t a = block(), b = block();
                    std::memset(mem(a), 0, 0x14u);
                    std::memset(mem(b), 0, 0x14u);
                    put32(kSelf + kPairs + 4u, a);
                    put32(kSelf + kPairs + 8u * (kPairCount - 1u), b);
                    put32(a, t[2]);
                    put32(a + 0xcu, t[3]);
                    put32(a + 0x10u, t[4]);
                    put32(b + 4u, t[5]);
                    put32(b + 8u, t[6]);
                    const std::vector<uint8_t> heap = heapImage();
                    (void)C00060(gptr<void>(a));
                    (void)C00060(gptr<void>(b));
                    const std::vector<uint8_t> freed = heapImage();
                    restoreHeap(heap);
                    invoke<&Game_ReleaseSceneTextures_C01473>(w.env, guest, kAddr_Game_ReleaseSceneTextures_C01473,
                                                              gptr<void>(kSelf));
                    GA2T_CHECK((released() == Words{t[0], t[1], t[2], t[3], t[4], t[5], t[6], t[10], t[11], t[13], t[14]}));
                    GA2T_CHECK(releasedCg() == (node ? Words{child} : Words{}));
                    GA2T_CHECK(heapImage() == freed);
                    GA2T_CHECK(get32(kSelf + kNode) == 0u && get32(kSelf + kEnd1) == 0u && get32(kSelf + kEnd2) == 0u);
                    GA2T_CHECK(get32(kSelf + 0x48u) == 0u && get32(kSelf + 0x4cu) == 0u && get32(kSelf + 0x50u) == 0u);
                    for (uint32_t i = 0; i < kWords; ++i)
                        GA2T_CHECK(get32(kSelf + kWorkA + 4u * i) == 0u && get32(kSelf + kWorkB + 4u * i) == 0u);
                    GA2T_CHECK(get32(kSelf + kPairs + 4u) == 0u && get32(kSelf + kPairs + 8u * (kPairCount - 1u)) == 0u);
                    GA2T_CHECK(get32(kSelf + kSingles) == 0u && get32(kSelf + kSingles + 4u) == 0u && get32(kSelf + kRest) == 0u &&
                               get32(kSelf + kRest + 0x10u) == 0u);
                    GA2T_CHECK(w.env.preserved());
                }
        }

#if !GA2_DISC_IS(EIGOU_1)
        void omakeCases()
        {
            for (bool guest : {false, true})
                for (uint64_t flags : {uint64_t{0}, uint64_t{1}, uint64_t{2}, uint64_t{3}, uint64_t{0x100000000ull}})
                {
                    World w;
                    resetRelease();
                    const Words t = textures(6);
                    const uint32_t object = block(0x90u);
                    std::memset(mem(object), 0, 0x90u);
                    // array 0: three records (the middle one without a texture); array 2: a negative count; array 5: one
                    const uint32_t records0 = block(3u * 0x12cu), name = block(), high = block(), low = block(),
                                   records5 = block(0x140u);
                    std::memset(mem(records0), 0, 3u * 0x12cu);
                    std::memset(mem(records5), 0, 0x140u);
                    put32(object + 8u, 3u);
                    put32(object + 0x14u, records0);
                    put32(records0 + 0x128u, t[3]);
                    put32(records0 + 2u * 0x12cu + 0x128u, t[0]);
                    put32(object + 0x28u, 0x80000000u);
                    put32(object + 0x58u, 1u);
                    put32(object + 0x64u, records5);
                    put32(records5 + 0x128u, t[1]);
                    put32(object + 0x88u, name);
                    put32(object + 0x54u, high);
                    put32(object + 0x24u, low);
                    const std::vector<uint8_t> heap = heapImage();
                    (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(name), 0u, 0u);
                    for (uint32_t pointer : {records5, high, low, records0})
                        (void)C00062(gptr<void>(pointer));
                    uint64_t expect = 0u;
                    if (flags & 1u)
                        expect = C00060(gptr<void>(object));
                    const std::vector<uint8_t> freed = heapImage();
                    restoreHeap(heap);
                    const uint64_t result = invoke<&Game_DestroyOmakeScene_C06735>(
                        w.env, guest, kAddr_Game_DestroyOmakeScene_C06735, gptr<void>(object), flags);
                    GA2T_CHECK((released() == Words{t[3], t[0], t[1]}));
                    GA2T_CHECK(result == expect);
                    GA2T_CHECK(heapImage() == freed);
                    GA2T_CHECK(w.env.preserved());
                }
        }
#endif

        void advCases()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kRecords = 0x7cu;
#else
            constexpr uint32_t kRecords = 0x80u;
#endif
            constexpr uint32_t kTables = 0x00e00000u, kOwnerObj = kData + 0x200u, kSlots = kData + 0x300u,
                               kVtables = kData + 0x800u, kNull = 0x12345678u;
            for (bool guest : {false, true})
                for (int32_t count : {-1, 0, 3})
                {
                    World w;
                    resetRelease();
                    std::memset(mem(kTables), 0, 0x1500u);
                    put32(kData_Ptr_RaHandleTables_t186, kTables);
                    put32(kData_Word_NullHandle_t186, kNull);
                    put32(kData_Ptr_AdvSlotOwner_t186, kOwnerObj);
                    put32(kOwnerObj + 0xcu, kSlots);
                    // the objects of slots 0 and 3, deleted through their vtables (the stubs record the order)
                    for (uint32_t i : {0u, 1u})
                    {
                        const uint32_t object = kData + 0x400u + 0x100u * i;
                        put32(kSlots + 4u * (i * 3u), object);
                        put32(object + 0xc8u, kVtables + 0x20u * i);
                        put16(kVtables + 0x20u * i + 8u, static_cast<uint16_t>(8 * i));
                        put32(kVtables + 0x20u * i + 0xcu, stubAddress(i));
                    }
                    put32(kSelf + 0x24u, 0x00010001u);
                    put32(kSelf + 0x1cu, kNull);
                    put32(kSelf + 0x20u, 0x00010002u);
                    put32(kSelf + 0x68u, static_cast<uint32_t>(count));
                    for (uint32_t i = 0; i < 4u; ++i)
                        put32(kSelf + 0x28u + 4u * i, i == 1u ? kNull : 0x00020000u + i);
                    put32(kSelf + 8u, cgNode(0));
                    put32(kSelf + 0x6cu, cgNode(4));
                    put32(kSelf + 0x70u, cgNode(3));
                    put32(kSelf + 0xcu, 0x77u);
                    const uint32_t object18 = block();
                    put32(kSelf + 0x18u, object18);
                    const std::vector<uint8_t> heap = heapImage();
                    C04178(gptr<void>(object18), 3u);
                    const std::vector<uint8_t> freed = heapImage();
                    restoreHeap(heap);
                    invoke<&Game_ReleaseAdvSceneObjects_C03928>(w.env, guest, kAddr_Game_ReleaseAdvSceneObjects_C03928,
                                                                gptr<void>(kSelf));
                    GA2T_CHECK(get32(kSelf + 0x24u) == kNull && get32(kSelf + 0x1cu) == kNull && get32(kSelf + 0x20u) == kNull);
                    for (int32_t i = 0; i < 4; ++i)
                        GA2T_CHECK(get32(kSelf + 0x28u + 4u * static_cast<uint32_t>(i)) ==
                                   (i < count || i == 1 ? kNull : 0x00020000u + static_cast<uint32_t>(i)));
                    GA2T_CHECK(stubs().seen.size() == 2u && stubs().seen[0].stub == 0u && stubs().seen[1].stub == 1u &&
                               stubs().seen[1].a0 == sx(kData + 0x500u + 8u) && stubs().seen[0].a1 == 3u);
                    GA2T_CHECK(get32(kSlots) == 0u && get32(kSlots + 0xcu) == 0u && get32(kSlots + 0x18u) == 0xffffffffu);
                    GA2T_CHECK(heapImage() == freed);
                    GA2T_CHECK((releasedCg() == Words{cgNode(4), cgNode(3)}));
                    GA2T_CHECK(get32(kSelf + 0x6cu) == 0u && get32(kSelf + 0x70u) == 0u && get32(kSelf + 0x18u) == 0u &&
                               get32(kSelf + kRecords) == 0u && get32(kSelf + 0x10u) == 0u && get32(kSelf + 0x14u) == 0u &&
                               get32(kSelf + 8u) == 0u && get32(kSelf + 0xcu) == 0u);
                    GA2T_CHECK(w.env.preserved());
                }
        }

        void clumpCases()
        {
            constexpr uint32_t kMaterials = kData + 0x1000u, kAtomics = kData + 0x2000u, kAllocator = kData + 0x100u,
                               kGeometry = kData + 0x3000u, kPlugins = kData + 0x3900u,
                               kElements = kData + 0x4000u, kStride = 0x40u, kContext = 0x80000040u;
            for (bool guest : {false, true})
                for (bool callbacks : {false, true})
                {
                    World w;
                    resetRelease();
                    const Words t = textures(3);
                    put32(kSelf + 0x10u, kMaterials);
                    put32(kSelf + 0x14u, 3u);
                    put32(kSelf + 0x18u, kAtomics);
                    put32(kSelf + 0x1cu, 3u);
                    put32(kSelf + 0x24u, kAllocator);
                    put32(kAllocator, kContext);
                    put32(kAllocator + 8u, stubAddress(3));
                    put32(kData_Word_AtomicStride_t159, kStride);
                    // material 0: elements {t1, none}; material 1: no textures; material 2: {t0, t2}
                    uint32_t element = kElements;
                    const auto material = [&](uint32_t m, std::initializer_list<uint32_t> words) {
                        const uint32_t record = kMaterials + 0x80u * m, head = record + 0x50u;
                        uint32_t previous = head;
                        put32(record + 0x58u, static_cast<uint32_t>(words.size()));
                        for (const uint32_t word : words)
                        {
                            put32(element, word);
                            put32(previous, element + 0x10u);
                            previous = element + 0x10u;
                            element += 0x20u;
                        }
                        put32(previous, head);
                    };
                    material(0, {t[1], 0u});
                    material(1, {});
                    material(2, {t[0], t[2]});
                    // atomic 0 has a geometry with a callback, atomic 1 none, atomic 2 a geometry without one
                    put32(kAtomics + 0xcu, kGeometry);
                    put32(kGeometry + 0x68u, stubAddress(0));
                    put32(kAtomics + 2u * kStride + 0xcu, kGeometry + 0x100u);
                    put32(kData_PlugInTable_7fb788 - 4u, 2u);
                    put32(kData_PlugInTable_7fb788, kPlugins);
                    put32(kData_PlugInTable_7fb788 + 4u, kPlugins + 0x100u);
                    put32(kPlugins + 0x100u + 0x58u, stubAddress(1));
                    if (callbacks)
                    {
                        put32(kData_Word_ClumpAtomicFn_t186, stubAddress(2));
                        put32(kData_Word_ClumpAtomicArg1_t186, 0x80000001u);
                        put32(kData_Word_ClumpAtomicArg2_t186, 0x22u);
                        put32(kData_Word_ClumpFn_t186, stubAddress(2));
                        put32(kData_Word_ClumpArg1_t186, 0x33u);
                        put32(kData_Word_ClumpArg2_t186, 0x44u);
                    }
                    stubs().results[3] = {0x1122334455667788ull};
                    const uint64_t result =
                        invoke<&AxlClumpDestroy>(w.env, guest, kAddr_AxlClumpDestroy, gptr<void>(kSelf));
                    GA2T_CHECK((released() == Words{t[1], t[0], t[2]}));
                    GA2T_CHECK(result == 0x1122334455667788ull);
                    const auto &seen = stubs().seen;
                    const size_t expected = callbacks ? 7u : 3u;
                    GA2T_CHECK(seen.size() == expected);
                    if (seen.size() == expected)
                    {
                        GA2T_CHECK(seen[0].stub == 0u && seen[0].a0 == sx(kAtomics) && seen[0].a1 == sx(kSelf) &&
                                   seen[0].a2 == sx(kAllocator));
                        GA2T_CHECK(seen[1].stub == 1u && seen[1].a0 == sx(kSelf) && seen[1].a1 == sx(kAllocator));
                        if (callbacks)
                        {
                            for (uint32_t i = 0; i < 3u; ++i)
                                GA2T_CHECK(seen[2 + i].stub == 2u && seen[2 + i].a0 == sx(kAtomics + i * kStride) &&
                                           seen[2 + i].a1 == sx(0x80000001u) && seen[2 + i].a2 == 0x22u);
                            GA2T_CHECK(seen[5].stub == 2u && seen[5].a0 == sx(kSelf) && seen[5].a1 == 0x33u && seen[5].a2 == 0x44u);
                        }
                        const Seen &last = seen.back();
                        GA2T_CHECK(last.stub == 3u && last.a0 == sx(kContext) && last.a1 == sx(kSelf) &&
                                   last.a2 == sx(kData_Str_ClumpFileA_t186));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                        GA2T_CHECK(last.a3 == 0x454u);
#else
                        GA2T_CHECK(last.a3 == 0x457u);
#endif
                    }
                    GA2T_CHECK(w.env.preserved());
                }
        }
    }

    int runW186Release()
    {
        const int before = counters().failures;
        panelCases();
        sceneCases();
#if !GA2_DISC_IS(EIGOU_1)
        omakeCases();
#endif
        advCases();
        clumpCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW186Release);
}
GA2_END_DISC_NS
