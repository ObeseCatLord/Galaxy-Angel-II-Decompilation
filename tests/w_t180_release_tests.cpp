// t180 tests: the release routines of game objects.
#include "w_t180_support.h"

#include "ga2/data_addr_wave_t69.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t180test;

    namespace
    {
        using Words = std::vector<uint32_t>;
        // distinct non-null payloads; some with bit 31 set (the register is sign-extended, the pool keeps the word)
        constexpr uint32_t tag(uint32_t i) { return (i & 1u ? 0x80000000u : 0u) + 0x1000u + i; }

        void reset(World &)
        {
            initHeap();
            initNodePool();
            initCgPool();
            std::memset(mem(kObj), 0, 0x1000u);
        }

        void thumbnailCases()
        {
            const auto entry = [](uint32_t i) { return kObj + 0x4cu + 0x10u * i; };
            for (bool guest : {false, true})
            {
                for (uint64_t index : {uint64_t{0}, uint64_t{5}, uint64_t{7}, uint64_t{8}, uint64_t{0xffffffffu},
                                       uint64_t{0x100000002ull}, ~uint64_t{0}})
                    for (uint32_t id : {0u, 9u, 0xffffffffu})
                    {
                        World w;
                        reset(w);
                        for (uint32_t i = 0; i < 9u; ++i)
                        {
                            put32(entry(i), 0x55u + i);
                            put32(entry(i) + 4u, id);
                            put32(entry(i) + 0xcu, cgNode(i));
                        }
                        invoke<&Game_ReleaseThumbnailEntry_C04140>(w.env, guest, kAddr_Game_ReleaseThumbnailEntry_C04140,
                                                                   gptr<void>(kObj), index);
                        const bool done = index < 8u && id != 0xffffffffu;
                        GA2T_CHECK(releasedCg() == (done ? Words{cgNode(static_cast<uint32_t>(index))} : Words{}));
                        for (uint32_t i = 0; i < 9u; ++i)
                        {
                            const bool hit = done && i == index;
                            GA2T_CHECK(get32(entry(i)) == (hit ? 0u : 0x55u + i) && get32(entry(i) + 4u) == (hit ? 0xffffffffu : id) &&
                                       get32(entry(i) + 0xcu) == (hit ? 0u : cgNode(i)));
                        }
                        GA2T_CHECK(w.env.preserved());
                    }
                World w;
                reset(w);
                const uint32_t ids[8] = {0u, 0xffffffffu, 3u, 0x80000000u, 1u, 1u, 0xfffffffeu, 2u};
                for (uint32_t i = 0; i < 8u; ++i)
                {
                    put32(entry(i), 0x55u + i);
                    put32(entry(i) + 4u, ids[i]);
                    put32(entry(i) + 0xcu, i == 4u ? 0u : cgNode(i));
                }
                put32(entry(8) + 4u, 1u);
                put32(entry(8) + 0xcu, cgNode(8));
                invoke<&Game_ReleaseThumbnailEntries_C04141>(w.env, guest, kAddr_Game_ReleaseThumbnailEntries_C04141,
                                                             gptr<void>(kObj));
                GA2T_CHECK((releasedCg() == Words{cgNode(0), cgNode(2), cgNode(5), cgNode(7)}));
                for (uint32_t i = 0; i < 8u; ++i)
                {
                    const bool hit = static_cast<int32_t>(ids[i]) >= 0;
                    GA2T_CHECK(get32(entry(i)) == (hit ? 0u : 0x55u + i) && get32(entry(i) + 4u) == (hit ? 0xffffffffu : ids[i]));
                    GA2T_CHECK(get32(entry(i) + 0xcu) == (hit || i == 4u ? 0u : cgNode(i)));
                }
                GA2T_CHECK(get32(entry(8) + 4u) == 1u && get32(entry(8) + 0xcu) == cgNode(8) && w.env.preserved());
            }
        }

        void eventCases()
        {
            for (bool guest : {false, true})
                for (bool filled : {false, true})
                {
                    World w;
                    reset(w);
                    Words nodes;
                    std::vector<uint32_t> slots;
                    for (uint32_t g = 0; g < 3u; ++g)
                        for (uint32_t i = 0; i < 4u; ++i)
                            slots.push_back(kObj + 0x64u + 0x10u * g + 4u * i);
                    slots.push_back(kObj + 0x94u);
                    slots.push_back(kObj + 0x98u);
                    for (uint32_t i = 0; i < slots.size(); ++i)
                    {
                        const uint32_t value = filled && i != 3u ? tag(i) : 0u;
                        put32(slots[i], value);
                        if (value)
                            nodes.push_back(value);
                    }
                    put32(kObj + 0x9cu, 0x9999u);
                    put32(kObj + 0x50u, kOther);
                    put32(kObj + 0x54u, filled ? cgNode(1) : 0u);
                    put32(kObj + 0x58u, filled ? cgNode(2) : 0u);
                    invoke<&Game_ReleaseEventSlots_C03640>(w.env, guest, kAddr_Game_ReleaseEventSlots_C03640, gptr<void>(kObj));
                    GA2T_CHECK(releasedNodes() == nodes);
                    // the second and third call of the +0x58 group get the cleared word
                    GA2T_CHECK(releasedCg() == (filled ? Words{cgNode(1), cgNode(2)} : Words{}));
                    for (uint32_t slot : slots)
                        GA2T_CHECK(get32(slot) == 0u);
                    GA2T_CHECK(get32(kObj + 0x50u) == 0u && get32(kObj + 0x54u) == 0u && get32(kObj + 0x58u) == 0u);
                    GA2T_CHECK(get32(kObj + 0x9cu) == 0x9999u && w.env.preserved());
                }
        }

#if !GA2_DISC_IS(EIGOU_1)
        void sceneCases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kGroups = 0x3cu, kBlockAt = 0x9cu;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kGroups = 0x38u, kBlockAt = 0x98u;
#else
            constexpr uint32_t kGroups = 0x3cu, kBlockAt = 0xa0u;
#endif
            for (bool guest : {false, true})
                for (bool filled : {false, true})
                {
                    World w;
                    reset(w);
                    put32(kObj + 4u, kOther);
                    for (uint32_t i = 0; i < 3u; ++i)
                        put32(kObj + 0x14u + 4u * i, filled ? cgNode(i) : 0u);
                    Words nodes;
                    for (uint32_t i = 0; i < 16u; ++i)
                    {
                        const uint32_t value = filled && i != 5u ? tag(i) : 0u;
                        put32(kObj + kGroups + 4u * i, value);
                        if (value)
                            nodes.push_back(value);
                    }
                    const uint32_t held = filled ? block() : 0u;
                    put32(kObj + kBlockAt, held);
                    const auto start = heapImage();
                    if (held)
                        (void)C00062(gptr<void>(held));
                    const auto expected = heapImage();
                    restoreHeap(start);
                    w.env.prepare();
                    invoke<&Game_ReleaseSceneNodes_C06740>(w.env, guest, kAddr_Game_ReleaseSceneNodes_C06740, gptr<void>(kObj));
                    GA2T_CHECK(releasedNodes() == nodes);
                    GA2T_CHECK(releasedCg() == (filled ? Words{cgNode(0), cgNode(1), cgNode(2)} : Words{}));
                    GA2T_CHECK(heapImage() == expected && get32(kObj + kBlockAt) == 0u);
                    for (uint32_t i = 0; i < 3u; ++i)
                        GA2T_CHECK(get32(kObj + 0x14u + 4u * i) == (filled ? cgNode(i) : 0u));
                    GA2T_CHECK(w.env.preserved());
                }
        }
#endif

        void recordCases()
        {
            for (bool guest : {false, true})
                for (uint32_t records : {0u, 1u, 3u})
                {
                    World w;
                    reset(w);
                    const uint32_t list = kOther;
                    std::memset(mem(list), 0, 0x100u);
                    put32(kObj + 0x58u, list);
                    put32(kObj + 0x5cu, list + 0x20u * records);
                    put32(kObj + 0x64u, kOther + 0x800u);
                    put32(kObj + 0x68u, cgNode(4));
                    std::vector<uint32_t> blocks, vectors;
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        const uint32_t payload = i != 1u ? block() : 0u;
                        uint32_t vector = 0u;
                        if (i != 0u)
                        {
                            vector = block();
                            std::memset(mem(vector), 0, 0x10u);
                        }
                        put32(list + 0x20u * i, payload);
                        put32(list + 0x20u * i + 0x1cu, vector);
                        blocks.push_back(payload);
                        vectors.push_back(vector);
                    }
                    const auto start = heapImage();
                    for (uint32_t i = 0; i < records; ++i)
                    {
                        if (blocks[i])
                            (void)C00060(gptr<void>(blocks[i]));
                        if (vectors[i])
                            (void)Game_DestroyEntryVector_C04082(gptr<void>(vectors[i]), 3u);
                    }
                    const auto expected = heapImage();
                    restoreHeap(start);
                    w.env.prepare();
                    invoke<&Game_ReleaseRecordList_C04087>(w.env, guest, kAddr_Game_ReleaseRecordList_C04087, gptr<void>(kObj));
                    GA2T_CHECK(heapImage() == expected && (records == 0u || expected != start));
                    GA2T_CHECK(releasedCg() == Words{cgNode(4)} && w.env.preserved());
                }
        }

        void slotCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kOwner = 0x500u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kOwner = 0x460u;
#else
            constexpr uint32_t kOwner = 0x458u;
#endif
            for (bool guest : {false, true})
                for (uint64_t flags : {uint64_t{0}, uint64_t{1}, uint64_t{2}, uint64_t{0x100000000ull}, uint64_t{0x100000003ull}})
                {
                    World w;
                    reset(w);
                    const uint32_t self = block(0x80u), inner = block();
                    std::memset(mem(self), 0, 0x80u);
                    std::memset(mem(inner), 0, 0x10u);
                    const uint32_t holder = kOther;
                    put32(holder + kOwner, kOther + 0x800u);
                    put32(kData_Ptr_GameHolder_t180, holder);
                    put32(self, inner);
                    Words cg;
                    for (uint32_t i = 0; i < 24u; ++i)
                        if (i % 3u != 1u)
                        {
                            put32(self + 0x10u + 4u * i, cgNode(i));
                            cg.push_back(cgNode(i));
                        }
                    put32(self + 0x70u, cgNode(30));
                    const auto start = heapImage();
                    (void)C00060(gptr<void>(inner));
                    put32(self + 4u, kData_Vtbl_CAsmSeqManager_C00495);
                    for (uint32_t i = 0; i < 24u; ++i)
                        put32(self + 0x10u + 4u * i, 0u);
                    uint64_t expectedResult = 0u;
                    if (flags & 1u)
                        expectedResult = C00060(gptr<void>(self));
                    const auto expected = heapImage();
                    restoreHeap(start);
                    w.env.prepare();
                    const uint64_t r = invoke<&Game_ReleaseCgSlots_C02831>(w.env, guest, kAddr_Game_ReleaseCgSlots_C02831,
                                                                           gptr<void>(self), flags);
                    GA2T_CHECK(r == expectedResult);
                    GA2T_CHECK(releasedCg() == cg);
                    GA2T_CHECK(heapImage() == expected);
                    GA2T_CHECK(w.env.preserved());
                }
        }

#if GA2_DISC_IS(EIGOU_1)
        void omakeNodeCases()
        {
            for (bool guest : {false, true})
                for (bool filled : {false, true})
                {
                    World w;
                    reset(w);
                    Words nodes;
                    const auto fill = [&](uint32_t offset, uint32_t i, bool set) {
                        const uint32_t value = set ? tag(i) : 0u;
                        put32(kObj + offset, value);
                        if (value)
                            nodes.push_back(value);
                    };
                    for (uint32_t i = 0; i < 6u; ++i)
                        fill(0x64u + 4u * i, i, filled && i != 2u);
                    for (uint32_t i = 0; i < 6u; ++i)
                        fill(0x7cu + 4u * i, 10u + i, filled && i != 5u);
                    for (uint32_t i = 0; i < 6u; ++i)
                        fill(0x4cu + 4u * i, 20u + i, filled && i != 0u);
                    fill(0xb70u, 30u, filled);
                    fill(0xb74u, 31u, filled);
                    put32(kObj + 4u, kOther);
                    put32(kObj + 0x14u, filled ? cgNode(0) : 0u);
                    put32(kObj + 0x18u, filled ? cgNode(1) : 0u);
                    const uint32_t object = kObj + 0x2000u, table = kObj + 0x2100u;
                    put32(object + 0x24u, table);
                    put16(table + 8u, static_cast<uint16_t>(-8));
                    put32(table + 0xcu, stubAddress(3));
                    put32(kObj + 0xb60u, filled ? object : 0u);
                    put32(kObj + 0xb78u, 0x1234u);
                    w.env.prepare();
                    invoke<&Game_ReleaseOmakeSceneNodes_C01106>(w.env, guest, kAddr_Game_ReleaseOmakeSceneNodes_C01106,
                                                                gptr<void>(kObj));
                    GA2T_CHECK(releasedNodes() == nodes);
                    GA2T_CHECK(releasedCg() == (filled ? Words{cgNode(0), cgNode(1)} : Words{}));
                    GA2T_CHECK(get32(kObj + 0x14u) == 0u && get32(kObj + 0x18u) == 0u && get32(kObj + 0xb60u) == 0u &&
                               get32(kObj + 0xb78u) == 0u);
                    GA2T_CHECK(stubs().seen.size() == (filled ? 1u : 0u));
                    if (filled && !stubs().seen.empty())
                        GA2T_CHECK(stubs().seen[0].stub == 3u && stubs().seen[0].a0 == object + 0x1cu - 8u &&
                                   stubs().seen[0].a1 == 3u && stubs().seen[0].sp == kStack - 0x30u - kCalloutGap);
                    GA2T_CHECK(w.env.preserved());
                }
        }

        void omakeBlockCases()
        {
            for (bool guest : {false, true})
                for (unsigned variant = 0; variant < 3u; ++variant)
                {
                    World w;
                    reset(w);
                    put32(kObj + 4u, kOther);
                    put32(kObj + 0x14u, cgNode(0));
                    put32(kObj + 0x98u, variant ? cgNode(1) : 0u);
                    uint32_t first = 0u, second = 0u, inner = 0u, word34 = 0u;
                    Words nodes;
                    if (variant != 0u)
                    {
                        first = block(0x60u);
                        inner = block();
                        word34 = variant == 2u ? block() : 0u;
                        std::memset(mem(first), 0, 0x60u);
                        put32(first + 0x58u, inner);
                        put32(first + 0x34u, word34);
                        second = block(0x60u);
                        std::memset(mem(second), 0, 0x60u);
                        put32(second + 0x44u, variant == 2u ? tag(1) : 0u);
                        put32(second + 0x48u, tag(2));
                        if (variant == 2u)
                            nodes.push_back(tag(1));
                        nodes.push_back(tag(2));
                    }
                    put32(kObj + 0x11cu, first);
                    put32(kObj + 0x120u, second);
                    for (uint32_t i = 0; i < 26u; ++i)
                    {
                        const uint32_t value = i == 7u ? 0u : tag(40u + i);
                        put32(kObj + 0x9cu + 4u * i, value);
                        if (value)
                            nodes.push_back(value);
                    }
                    put32(kObj + 0x104u, 0x4444u);
                    const auto start = heapImage();
                    if (first)
                    {
                        (void)C00024(gptr<void>(kData_Heap_Omake_t180), gptr<void>(inner), sx(kData_Str_OmakeFile_t180), 0x7d3u);
                        if (word34)
                            (void)C00062(gptr<void>(word34));
                        (void)C00060(gptr<void>(first));
                        (void)C00060(gptr<void>(second));
                    }
                    const auto expected = heapImage();
                    restoreHeap(start);
                    w.env.prepare();
                    invoke<&Game_ReleaseOmakeSceneBlocks_C01122>(w.env, guest, kAddr_Game_ReleaseOmakeSceneBlocks_C01122,
                                                                 gptr<void>(kObj));
                    GA2T_CHECK(heapImage() == expected && (variant == 0u || expected != start));
                    GA2T_CHECK(releasedNodes() == nodes);
                    GA2T_CHECK((releasedCg() == (variant ? Words{cgNode(0), cgNode(1)} : Words{cgNode(0)})));
                    GA2T_CHECK(w.env.preserved());
                }
        }
#endif
    }

    int runW180Release()
    {
        const int before = counters().failures;
        thumbnailCases();
        eventCases();
        recordCases();
        slotCases();
#if GA2_DISC_IS(EIGOU_1)
        omakeNodeCases();
        omakeBlockCases();
#else
        sceneCases();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW180Release);
}
GA2_END_DISC_NS
