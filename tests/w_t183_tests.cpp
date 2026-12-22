// t183: the small natives (CG node pool and releases, texture pair, clump rotation, CG entry match, scene releases,
// full screen rectangle).
#include "ga2/data_addr_n6_f.h"
#include "w_t183_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t183test;

    int runW183CgPool()
    {
        const int before = counters().failures;
        for (const bool guest : {false, true})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            constexpr uint32_t kAllocator = kObj, kMemory = 0x00a20000u;
            put32(kAllocator, 0x31u);
            put32(kAllocator + 4u, stubAddress(0));
            stubs().results[0] = {kMemory};
            (void)invoke<&Common_CreateCgNodePool_C00575>(w.env, guest, kAddr_Common_CreateCgNodePool_C00575,
                                                          gptr<void>(kAllocator), 3);
            GA2T_CHECK(get32(kData_Word_CgNodeAllocator_t183) == kAllocator);
            GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == 0x31u && stubs().seen[0].a1 == 0x180u);
            const uint32_t pool = kData_Pool_CgNodes_t183;
            GA2T_CHECK(get32(pool) == kMemory && get32(pool + 4u) == 0x80u && get32(pool + 8u) == 3u &&
                       get32(pool + 0x14u) == kAllocator);
            GA2T_CHECK(w.env.preserved());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183CgPool);

    int runW183TexturePair()
    {
        const int before = counters().failures;
        for (const bool guest : {false, true})
            for (const bool made : {false, true})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                seedTextures(2u);
                image(kData_Image_TexPairA_t183, 0x400u, 0x13u, 128u, 64u);
                image(kData_Image_TexPairB_t183, 0x400u, 0x13u, 64u, 32u);
                text(kData_Name_TexPairA_t183, "first");
                text(kData_Name_TexPairB_t183, "second");
                put32(kData_Word_TexPair_t183, made ? 0x1234u : 0u);
                put32(kData_Word_TexPair_t183 + 4u, 0xdeadbeefu);
                (void)invoke<&Common_CreateTexturePairOnce_C00283>(w.env, guest, kAddr_Common_CreateTexturePairOnce_C00283);
                const uint32_t first = get32(kData_Word_TexPair_t183), second = get32(kData_Word_TexPair_t183 + 4u);
                if (made)
                {
                    GA2T_CHECK(first == 0x1234u && second == 0xdeadbeefu && get32(kData_TexPool_t171 + 0xcu) == 2u);
                }
                else
                {
                    GA2T_CHECK(first == kTexEntries + 0x60u && second == kTexEntries);
                    GA2T_CHECK(get16(first + 0x54u) == 128u && get16(second + 0x54u) == 64u);
                    GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(first + 0x34u)), "first") == 0);
                    GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(second + 0x34u)), "second") == 0);
                }
                GA2T_CHECK(w.env.preserved() && w.out().empty());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183TexturePair);

    int runW183OwnedNode()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = kObj, kOwner = kOther;
        for (const bool guest : {false, true})
            for (const bool conditional : {false, true})
                for (const bool owned : {false, true})
                    for (const bool held : {false, true})
                    {
                        World w;
                        CgNodes pool(2u);
                        put32(kSelf, owned ? kOwner : 0u);
                        put32(kSelf + 4u, held ? pool.nodes[1] : 0u);
                        put32(kSelf + 8u, 0x5a5a5a5au);
                        if (conditional)
                            (void)invoke<&Game_ReleaseOwnedCgNodeIfOwned_C03742>(
                                w.env, guest, kAddr_Game_ReleaseOwnedCgNodeIfOwned_C03742, gptr<void>(kSelf));
                        else
                            (void)invoke<&Game_ReleaseOwnedCgNode_C03735>(w.env, guest, kAddr_Game_ReleaseOwnedCgNode_C03735,
                                                                          gptr<void>(kSelf));
                        const bool runs = !conditional || owned;
                        GA2T_CHECK(pool.released(1u) == (runs && held) && pool.linked(0u));
                        GA2T_CHECK(CgNodes::freeCount() == (runs && held ? 1u : 0u));
                        GA2T_CHECK(get32(kSelf) == 0u);
                        GA2T_CHECK(get32(kSelf + 4u) == (runs || !held ? 0u : pool.nodes[1]));
                        GA2T_CHECK(get32(kSelf + 8u) == 0x5a5a5a5au && w.env.preserved());
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183OwnedNode);

    int runW183Clumps()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = kObj, kEntries = kObj + 0x1000u, kClumps = kObj + 0x2000u, kNodes = kObj + 0x4000u;
        constexpr uint32_t kRef = kObj + 0x8000u;
        const float pi = floatOf(0x40490fdau), turn = floatOf(0x40c90fdau);
        for (const bool guest : {false, true})
            for (const uint32_t selector : {0u, 1u})
            {
                World w;
                put32(kData_PlugInTable_7fb788 - 4u, 0u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    const uint32_t entry = kEntries + 0x10u * i, clump = kClumps + 0x40u * i, node = kNodes + 0x100u * i;
                    put32(kSelf + 0x24u + 4u * i, entry);
                    put32(entry + 4u, clump);
                    put32(clump + 0xcu, node);
                    for (uint32_t k = 0; k < 4u; ++k)
                        putFloat(node + 0x30u + 20u * k, 1.0f);
                }
                put32(kSelf + 0x3cu, selector);
                const float speed[2] = {2.0f, -3.0f}, angle[2] = {3.0f, 0.5f}, dt = 0.25f;
                for (uint32_t i = 0; i < 2u; ++i)
                {
                    if (selector == 0u)
                        putFloat(kSelf + 0x2cu + 4u * i, speed[i]);
                    putFloat(kSelf + 0x34u + 4u * i, angle[i]);
                }
                (void)invoke<&Game_UpdateTwoSpinningClumps_C01001>(w.env, guest, kAddr_Game_UpdateTwoSpinningClumps_C01001,
                                                                   gptr<void>(kSelf), dt);
                // 3.0 + 2 * 0.25 passes pi: the turn is taken off; 0.5 - 0.75 stays
                // With selector 1 the entry pointers are the words read as speeds (+0x2c, +0x30): as floats about 1e-38,
                // which leave the angles as they are.
                const float first = selector == 0u ? 3.5f - turn : 3.0f, second = selector == 0u ? -0.25f : 0.5f;
                GA2T_CHECK(3.5f > pi);
                GA2T_CHECK(isFloat(kSelf + 0x34u, first) && isFloat(kSelf + 0x38u, second));
                for (uint32_t i = 0; i < 2u; ++i)
                {
                    float identity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
                    std::memcpy(mem(kRef), identity, sizeof identity);
                    sceVu0RotMatrixY(gptr<float>(kRef + 0x40u), gptr<float>(kRef), i == 0u ? first : second);
                    const uint32_t chosen = 2u * selector + i, other = 2u * (1u - selector) + i;
                    GA2T_CHECK(std::memcmp(mem(kNodes + 0x100u * chosen + 0x70u), mem(kRef + 0x40u), 0x40u) == 0);
                    GA2T_CHECK(get32(kNodes + 0x100u * other + 0x70u) == 0u);
                }
                GA2T_CHECK(w.env.preserved() && w.lastBreak() == 0u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183Clumps);

    int runW183EntryRelease()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = kObj, kGame = 0x00a30000u, kOwnerTable = 0x00a34000u, kRecord = 0x00a35000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kManagerAt = 0x458u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kManagerAt = 0x500u;
#else
        constexpr uint32_t kManagerAt = 0x460u;
#endif
        for (const bool guest : {false, true})
            for (const bool held : {false, true})
                for (const bool blocked : {false, true})
                    for (const bool matches : {false, true})
                    {
                        World w;
                        CgNodes pool(1u);
                        put32(kData_GamePtr_t183, kGame);
                        put32(kGame + kManagerAt, 0x00a36000u);
                        put32(kSelf + 0x60u, held ? pool.nodes[0] : 0u);
                        put32(kSelf + 0x9cu, blocked ? 1u : 0u);
                        // entry 1 of the owner's table holds id 0x101; releasing it bumps the generation
                        put32(kData_Word_EntryOwner_t183, kOwnerTable);
                        put32(kSelf + 0x90u, matches ? 0x101u : 0x201u);
                        const uint32_t entry = kOwnerTable + 0x38u;
                        put32(entry + 0x10u, kRecord);
                        put32(entry + 0x14u, 1u);
                        put32(entry + 0x1cu, 0x101u);
                        (void)invoke<&Game_ReleaseCgNodeAndEntry_C02548>(w.env, guest, kAddr_Game_ReleaseCgNodeAndEntry_C02548,
                                                                         gptr<void>(kSelf));
                        GA2T_CHECK(pool.released(0u) == held);
                        const bool released = !blocked && matches;
                        GA2T_CHECK(get32(entry + 0x10u) == (released ? 0u : kRecord));
                        GA2T_CHECK((get32(entry + 0x1cu) >> 8) == (released ? 2u : 1u));
                        GA2T_CHECK(w.env.preserved());
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183EntryRelease);

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
    int runW183MatchingEntry()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = kObj, kEntries = 0x00a31000u, kManager = 0x00a32000u, kTarget = 0x00a33000u;
        constexpr uint32_t slots = GA2_DISC_IS(EIGOU_1) ? 6u : 4u;
        constexpr uint32_t callbacks[]{0u, 0x001f02f8u, 0u, 0x001fa488u, 0x001f0ed8u};
        const uint32_t ids[] = {0x80000007u};
        for (const bool guest : {false, true})
            for (uint32_t match = 0; match <= slots; ++match)
                for (const bool held : {false, true})
                    for (const uint64_t wanted : {0xffffffff80000007ull, 0x0000000080000007ull})
                    {
                        World w;
                        CgNodes pool(8u);
                        for (uint32_t i = 0; i < 8u; ++i)
                        {
                            const uint32_t entry = kEntries + 0x40u * i;
                            // slot 0 is empty when the match is later; entry `match` and the one after it carry the id
                            put32(kSelf + 0x50u + 8u * i, i == 0u && match != 0u ? 0u : entry);
                            put32(entry + 4u, kManager);
                            put32(entry + 8u, i == match || i == match + 1u ? ids[0] : 0x1111u);
                            put32(entry + 0x18u, held ? pool.nodes[i] : 0u);
                        }
                        put32(kSelf + 0x4cu, kManager);
                        (void)invoke<&Game_ApplyMatchingCgEntry_C03460>(w.env, guest, kAddr_Game_ApplyMatchingCgEntry_C03460,
                                                                        gptr<void>(kSelf), gptr<void>(kTarget), wanted);
                        const bool found = match < slots && wanted == 0xffffffff80000007ull;
                        GA2T_CHECK(get32(kTarget + 0x78u) == (found ? callbacks[GA2_DISC] : 0u));
                        GA2T_CHECK(get32(kTarget + 0x7cu) == (found ? kEntries + 0x40u * match : 0u));
                        for (uint32_t i = 0; i < 8u; ++i)
                        {
                            const bool taken = found && i == match;
                            GA2T_CHECK(get32(kEntries + 0x40u * i + 0x18u) == (held && !taken ? pool.nodes[i] : 0u));
                            GA2T_CHECK(pool.released(i) == (taken && held));
                        }
                        GA2T_CHECK(w.env.preserved());
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183MatchingEntry);

    int runW183AllNodes()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00c00000u, kGlobal = 0x00a32000u, kVtable = 0x00a32100u, kOwner = 0x00a33000u;
        // the release order of the listing
        std::vector<uint32_t> offsets;
        for (uint32_t n = 0; n < 4u * 39u; ++n)
        {
            offsets.push_back(0x7cu + 0x20u * n);
            for (uint32_t m = 0; m < 3u; ++m)
            {
                offsets.push_back(0x80u + 0x20u * n + 4u * m);
                offsets.push_back(0x8cu + 0x20u * n + 4u * m);
            }
        }
        for (const uint32_t offset : {0x50u, 0x5cu, 0x60u, 0x68u, 0x64u, 0x6cu, 0x70u})
            offsets.push_back(offset);
        for (const bool guest : {false, true})
            for (const bool global : {false, true})
            {
                World w;
                const uint32_t count = static_cast<uint32_t>(offsets.size());
                CgNodes pool(count);
                std::vector<uint32_t> expected;
                for (uint32_t i = 0; i < count; ++i)
                {
                    const bool empty = i % 5u == 3u;
                    put32(kSelf + offsets[i], empty ? 0u : pool.nodes[i]);
                    if (!empty)
                        expected.insert(expected.begin(), pool.nodes[i]);
                }
                put32(kSelf + 0x48u, kOwner);
                put32(kSelf + 0x4cu, 0x77u);
                put32(kSelf + 0x54u, 0x1234u);
                put32(kData_Ptr_C03188Global_t183, global ? kGlobal : 0u);
                put32(kGlobal + 0x10u, kVtable);
                put16(kVtable + 8u, static_cast<uint16_t>(-0x10));
                put32(kVtable + 0xcu, stubAddress(1));
                (void)invoke<&Game_ReleaseAllCgNodes_C03188>(w.env, guest, kAddr_Game_ReleaseAllCgNodes_C03188,
                                                             gptr<void>(kSelf));
                GA2T_CHECK(pool.freeList() == expected);
                for (const uint32_t offset : offsets)
                    GA2T_CHECK(get32(kSelf + offset) == 0u);
                GA2T_CHECK(get32(kSelf + 0x48u) == 0u && get32(kSelf + 0x4cu) == 0u && get32(kSelf + 0x54u) == 0x1234u);
                GA2T_CHECK(stubs().seen.size() == (global ? 1u : 0u));
                if (global && stubs().seen.size() == 1u)
                {
                    const Seen &s = stubs().seen[0];
                    GA2T_CHECK(s.a0 == kGlobal - 0x10u && s.a1 == 3u && s.a2 == kGlobal);
                    GA2T_CHECK(s.sp == kStack - 0x60u - kCalloutGap);
                }
                GA2T_CHECK(w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183AllNodes);
#endif

    int runW183FullScreen()
    {
        const int before = counters().failures;
        const uint32_t state = kData_AxlBss - 0x2460u;
        constexpr uint32_t kBytes = 0x600u;
        struct Case
        {
            uint32_t r, g, b, a, s8, flagA, flagB;
        };
        const Case cases[] = {{0x111u, 0x222u, 0x333u, 0x444u, 5u, 1u, 1u}, {1u, 2u, 3u, 0xffu, 0u, 1u, 0u},
                              {9u, 8u, 7u, 6u, 3u, 0u, 1u}, {1u, 1u, 1u, 1u, 1u, 0u, 0u}};
        const auto seed = [&]() {
            openPacket();
            put32(state + 8u, 640u);
            put32(state + 0xcu, 448u);
            for (uint32_t i = 0; i < 0x120u; ++i)
                mem(Axl_AddrOf_7f8e10().addr + i)[0] = static_cast<uint8_t>(i * 3u + 1u);
        };
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                std::vector<uint8_t> want;
                uint32_t wantBase = 0;
                {
                    World w;
                    seed();
                    Axl_DrawRectSprite_C04660(0, 0, 640, 448, c.r & 0xffu, c.g & 0xffu, c.b & 0xffu, c.a & 0xffu, c.s8,
                                              c.flagA, c.flagB);
                    want.assign(mem(kPacket), mem(kPacket) + kBytes);
                    wantBase = packetBase();
                }
                World w;
                seed();
                (void)invoke<&Axl_DrawFullScreenRect_C04662>(w.env, guest, kAddr_Axl_DrawFullScreenRect_C04662, c.r, c.g, c.b,
                                                             c.a, c.s8, c.flagA, c.flagB);
                GA2T_CHECK(std::memcmp(mem(kPacket), want.data(), kBytes) == 0 && packetBase() == wantBase);
                GA2T_CHECK((wantBase != kPacket) == (c.flagA != 0u || c.flagB != 0u));
                GA2T_CHECK(w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183FullScreen);
}
GA2_END_DISC_NS
