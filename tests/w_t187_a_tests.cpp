// t187, part A: the release routines, the small state words, the event commands, the retarget, the list texture, the sprite,
// the primitive start and the model draw. Callees that are native run for real; the pipeline calls go to stubs.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_t11.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t180_support.h"

#include <cstdio>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t180test;

    namespace
    {
        constexpr uint32_t kSelf187 = 0x00640000u, kTex187 = 0x00641000u, kMgr187 = 0x00648000u, kBss187 = kData_AxlBss;

        void expect187(const char *what, uint64_t got, uint64_t want, int line)
        {
            if (got != want)
                std::fprintf(stderr, "t187 %s: got %llx want %llx (line %d)\n", what, static_cast<unsigned long long>(got),
                             static_cast<unsigned long long>(want), line);
            ::ga2test::check(got == want, what, GA2_DISC_NAME, line);
        }
#define EXPECT187(got, want) expect187(#got, static_cast<uint64_t>(got), static_cast<uint64_t>(want), __LINE__)

        uint32_t texture187(uint32_t i) { return kTex187 + 0x80u * i; }

        // ------------------------------------------------------------ C01052, C01074, C01084
        template <auto Fn>
        void releaseCase(uint32_t entry, uint32_t array, uint32_t count, uint32_t last)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t slotBase = 0xd0u, flagsAt = 0u, idAt = 8u, floatAt = 0xcu;
#else
            constexpr uint32_t slotBase = 0xa0u, flagsAt = 8u, idAt = 0x10u, floatAt = 0x14u;
#endif
            for (bool guest : {false, true})
                for (bool filled : {true, false})
                {
                    World w;
                    initCgPool();
                    std::memset(mem(kSelf187), 0, 0x400u);
                    for (uint32_t i = 0; i < 10u; ++i)
                        put32(texture187(i) + 0x18u, 2u);
                    put32(kData_SlotMgr_2b68e0, kMgr187);
                    const uint32_t slot = kMgr187 + 0x48u + slotBase;
                    std::memset(mem(kMgr187), 0, 0x300u);
                    put32(slot + idAt, 0x101u);
                    put32(slot + flagsAt, 1u);
                    put32(kSelf187 + array - 4u, texture187(8));
                    put32(kSelf187 + array + 4u * count, texture187(9));
                    if (filled)
                    {
                        for (uint32_t i = 0; i < count; ++i)
                            if (i != 1u)
                                put32(kSelf187 + array + 4u * i, texture187(i));
                        put32(kSelf187 + 0x20u, kOther);
                        put32(kSelf187 + 0x24u, cgNode(3));
                        put32(kSelf187 + last, 0x101u);
                    }
                    invoke<Fn>(w.env, guest, entry, gptr<void>(kSelf187));
                    for (uint32_t i = 0; i < count; ++i)
                    {
                        EXPECT187(get32(kSelf187 + array + 4u * i), 0u);
                        EXPECT187(get32(texture187(i) + 0x18u), filled && i != 1u ? 1u : 2u);
                    }
                    EXPECT187(get32(texture187(8) + 0x18u), 2u);
                    EXPECT187(get32(texture187(9) + 0x18u), 2u);
                    EXPECT187(get32(kSelf187 + array - 4u), texture187(8));
                    EXPECT187(get32(kSelf187 + array + 4u * count), texture187(9));
                    EXPECT187(get32(kSelf187 + 0x24u), 0u);
                    EXPECT187(get32(kSelf187 + last), 0u);
                    const auto freed = releasedCg();
                    EXPECT187(freed.size(), filled ? 1u : 0u);
                    if (filled && freed.size() == 1u)
                        EXPECT187(freed[0], cgNode(3));
                    EXPECT187(get32(slot + flagsAt), filled ? 3u : 1u);
                    EXPECT187(get32(slot + floatAt), filled ? 0x3e000000u : 0u);
                    GA2T_CHECK(!guest || w.env.preserved());
                }
        }

        // ------------------------------------------------------------ C00484, C00286
        void wakeCases()
        {
            for (bool guest : {false, true})
                for (int32_t id : {-1, -100, 0, 5})
                    for (uint32_t state : {0u, 3u})
                    {
                        World w;
                        put32(kData_Word_MovieThreadId_t187, static_cast<uint32_t>(id));
                        put32(kData_Word_MovieWakeFlag_t187, 0u);
                        put32(kData_Word_MovieState_t187, state);
                        put32(kData_Obj_MpegState_t175, 0u);
                        set(w.env.ctx, 3u, 0x7777u);
                        set(w.env.ctx, 4u, 0x8888u);
                        invoke<&Common_WakeMovieThread_C00484>(w.env, guest, kAddr_Common_WakeMovieThread_C00484);
                        EXPECT187(get32(kData_Word_MovieWakeFlag_t187), id < 0 ? 0u : 1u);
                        EXPECT187(get(w.env.ctx, 3u), id < 0 ? 0x7777u : 0x33u);
                        EXPECT187(get(w.env.ctx, 4u), id < 0 ? 0x8888u : static_cast<uint64_t>(id));
                    }
        }

        void sharedCases()
        {
            for (bool guest : {false, true})
                for (uint32_t users : {2u, 1u, 0u})
                {
                    World w;
                    const uint32_t table = kData_BlockTable_7f96e8;
                    std::memset(mem(table), 0, 0x40u);
                    put16(table + 0x2004u, 0u);
                    put16(table + 0x2008u, 16u);
                    put32(table + 0x20u + 4u, 4u);
                    put16(table + 0x20u + 0xau, 1u);
                    put32(texture187(0) + 0x18u, 2u);
                    put32(kData_Word_SharedTexUsers_t187, users);
                    put32(kData_Word_SharedTexBits_t187, 0x40u);
                    put32(kData_Ptr_SharedTex_t187, texture187(0));
                    invoke<&Common_DropSharedTexture_C00286>(w.env, guest, kAddr_Common_DropSharedTexture_C00286);
                    const bool last = users == 1u;
                    EXPECT187(get32(kData_Word_SharedTexUsers_t187), users - 1u);
                    EXPECT187(get32(texture187(0) + 0x18u), last ? 1u : 2u);
                    EXPECT187(get32(table + 0x20u + 4u), last ? 0u : 4u);
                    EXPECT187(get32(kData_Word_SharedTexBits_t187), last ? 0xffffffffu : 0x40u);
                }
        }

        // ------------------------------------------------------------ C03820, C03821
        constexpr uint32_t kTable187 = 0x00650000u, kSlots187 = 0x00651000u, kGens187 = 0x00652000u, kNode187 = 0x00653000u,
                           kEvent187 = 0x00655000u, kArgs187 = 0x00656000u;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint64_t kEventSize187 = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint64_t kEventSize187 = 0x138u;
#else
        constexpr uint64_t kEventSize187 = 0xf8u;
#endif

        // node 1 of the table holds the eight thumbnail entries; entry i has id 1 (entry 2: -1) and Cg node i.
        void eventWorld()
        {
            initCgPool();
            std::memset(mem(kTable187), 0, 0x6000u);
            put32(kTable187 + 4u, kSlots187);
            put32(kTable187 + 8u, kSlots187 + 16u);
            put32(kTable187 + 0x14u, kGens187);
            for (uint32_t k = 0; k < 4u; ++k)
            {
                put32(kSlots187 + 4u * k, k == 1u ? kNode187 : kNode187 + 0x1000u);
                put32(kGens187 + 4u * k, 0x10u + k);
            }
            put32(kData_Ptr_EventHandles_t187, kTable187);
            put32(kData_Ptr_EventModeObj_t187, kEvent187);
            put32(kEvent187 + 0x20u, (0x11u << 16) | 1u);
            put32(kNode187 + 0x48u, kOther);
            for (uint32_t i = 0; i < 8u; ++i)
            {
                put32(kNode187 + 0x50u + 0x10u * i, i == 2u ? 0xffffffffu : 1u);
                put32(kNode187 + 0x58u + 0x10u * i, cgNode(i));
                put32(kNode187 + 0x4cu + 0x10u * i, 0x55u);
            }
        }

        bool entryReleased(uint32_t i)
        {
            return get32(kNode187 + 0x50u + 0x10u * i) == 0xffffffffu && get32(kNode187 + 0x58u + 0x10u * i) == 0u &&
                   get32(kNode187 + 0x4cu + 0x10u * i) == 0u;
        }

        void eventCases()
        {
            for (bool guest : {false, true})
                for (uint64_t flags : {0ull, 1ull, 0x100000000ull})
                    for (int64_t count : {int64_t{0}, int64_t{1}, int64_t{2}, int64_t{0x100000001}, int64_t{-1}})
                    {
                        World w;
                        eventWorld();
                        put32(kArgs187, 3u);
                        const uint64_t r = invoke<&Game_EventModeReleaseThumbnailCommand_C03820>(
                            w.env, guest, kAddr_Game_EventModeReleaseThumbnailCommand_C03820, uint64_t{1}, uint64_t{2}, flags, count,
                            gptr<uint32_t>(kArgs187));
                        const bool act = count == 1 && flags == 0u;
                        EXPECT187(r, count != 1 ? 4u : 0u);
                        for (uint32_t i = 0; i < 8u; ++i)
                            EXPECT187(entryReleased(i), act && i == 3u);
                        EXPECT187(releasedCg().size(), act ? 1u : 0u);

                        eventWorld();
                        const uint64_t all = invoke<&Game_EventModeReleaseThumbnailsCommand_C03821>(
                            w.env, guest, kAddr_Game_EventModeReleaseThumbnailsCommand_C03821, uint64_t{1}, uint64_t{2}, flags, count);
                        const bool actAll = count == 0 && flags == 0u;
                        EXPECT187(all, count != 0 ? 4u : 0u);
                        for (uint32_t i = 0; i < 8u; ++i)
                            EXPECT187(get32(kNode187 + 0x58u + 0x10u * i), actAll && i != 2u ? 0u : cgNode(i));
                        EXPECT187(releasedCg().size(), actAll ? 7u : 0u);
                    }
        }

        // The two objects are made when their pointers are null: the same heap as the model's calls.
        void eventLazyCases()
        {
            for (bool guest : {false, true})
                for (bool all : {false, true})
                {
                    World w;
                    initCgPool();
                    initHeap();
                    std::memset(mem(0u), 0, 0x200u);
                    for (uint32_t i = 0; i < 8u; ++i) // the node of a fresh table is null: its entries read as empty
                        put32(0x50u + 0x10u * i, 0xffffffffu);
                    put32(kData_Ptr_EventHandles_t187, 0u);
                    put32(kData_Ptr_EventModeObj_t187, 0u);
                    const auto before = heapImage();
                    put32(kArgs187, 9u);
                    if (all)
                        invoke<&Game_EventModeReleaseThumbnailsCommand_C03821>(
                            w.env, guest, kAddr_Game_EventModeReleaseThumbnailsCommand_C03821, uint64_t{1}, uint64_t{2}, uint64_t{0},
                            int64_t{0});
                    else
                        invoke<&Game_EventModeReleaseThumbnailCommand_C03820>(
                            w.env, guest, kAddr_Game_EventModeReleaseThumbnailCommand_C03820, uint64_t{1}, uint64_t{2}, uint64_t{0},
                            int64_t{1}, gptr<uint32_t>(kArgs187));
                    const uint32_t table = get32(kData_Ptr_EventHandles_t187);
                    const uint32_t event = get32(kData_Ptr_EventModeObj_t187);
                    GA2T_CHECK(table != 0u && event != 0u && table != event);
                    if (table == 0u || event == 0u)
                        continue;
                    const auto after = heapImage();
                    const std::vector<uint8_t> tableImage(mem(table), mem(table) + 0x144cu);
                    const std::vector<uint8_t> eventImage(mem(event), mem(event) + kEventSize187);
                    restoreHeap(before);
                    const gptr<void> modelTable = C00059(0x144cu);
                    Common_InitRaHandleTables_C00077(modelTable);
                    put32(kData_Ptr_EventHandles_t187, modelTable.addr); // the pointer lies inside the heap image window
                    const gptr<void> modelEvent = C00059(kEventSize187);
                    AdvMode_CEventMode_CEventMode(modelEvent);
                    EXPECT187(table, modelTable.addr);
                    EXPECT187(event, modelEvent.addr);
                    const auto model = heapImage();
                    GA2T_CHECK(model == after);
                    for (size_t i = 0, shown = 0; i < model.size() && shown < 12u; ++i)
                        if (model[i] != after[i])
                        {
                            ++shown;
                            std::fprintf(stderr, "t187 heap byte %zx: got %02x want %02x\n", i, after[i], model[i]);
                        }
                    GA2T_CHECK(std::vector<uint8_t>(mem(table), mem(table) + 0x144cu) == tableImage);
                    GA2T_CHECK(std::vector<uint8_t>(mem(event), mem(event) + kEventSize187) == eventImage);
                }
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------ C06858
        constexpr uint32_t kList187 = 0x00660000u, kUnits187 = 0x00670000u, kUnit187 = kUnits187 + 0x1000u * 100u;
        uint32_t unit187(uint32_t i) { return kUnits187 + 0x1000u * i; }

        void retargetWorld(uint32_t self)
        {
            std::memset(mem(kList187), 0, 0x400u);
            std::memset(mem(kUnits187), 0, 0x1000u * 101u);
            put32(kData_Ptr_UnitList_t187, kList187);
            put32(kList187 + 0x54cu, 1u);
            put32(self + 0x168u, 0x100u);
            put32(self + 0x5ecu, 3u); // the aim update then only computes the radius
            const uint32_t current = unit187(90); // the current target
            put32(self + 0x2fcu, current);
            put32(self + 0x300u, current);
            put32(current + 0x364u, 1u);
            put32(current + 0x1d0u, 1u);
            put32(current + 0x168u, 10u); // its radius is the float at +0x680
            putFloat(current + 0x680u, 2.0f);
            putFloat(self + 0x34cu, 50.0f);
        }

        // unit i at distance d (along x) with radius factor `factor`, listed in the target's flag array
        void place(uint32_t self, uint32_t i, float d, float factor, bool listed)
        {
            const uint32_t u = unit187(i);
            put32(kList187 + 0x174u + 4u * i, u);
            put32(u + 0x168u, 3u);
            put32(u + 0x364u, 1u);
            putFloat(u + 0x180u, d);
            putFloat(u + 0x18cu, 1.0f);
            putFloat(u + 0x7f0u, factor);
            put32(get32(self + 0x300u) + 0x374u + 4u * i, listed ? 1u : 0u);
        }

        void retargetCases()
        {
            constexpr uint32_t self = kUnit187;
            for (bool guest : {false, true})
            {
                for (int which = 0; which < 4; ++which) // no target, dead word, health 0, health -1
                    for (uint32_t again : {0u, 1u})
                    {
                        World w;
                        retargetWorld(self);
                        const uint32_t target = unit187(90);
                        if (which == 0)
                            put32(self + 0x300u, 0u);
                        else if (which == 1)
                            put32(target + 0x364u, 0u);
                        else
                            put32(target + 0x1d0u, which == 2 ? 0u : 0xffffffffu);
                        for (uint32_t o : {0x2f4u, 0x2f8u, 0x5ecu, 0x1fcu, 0x304u})
                            put32(self + o, 0x77u);
                        put32(self + 0x1f4u, again);
                        put64(kStack - 0x20u, 0xabababababababab);
                        invoke<&Game_UnitRetarget_C06858>(w.env, guest, kAddr_Game_UnitRetarget_C06858, gptr<void>(self), 0.5f);
                        for (uint32_t o : {0x2f4u, 0x2f8u, 0x5ecu, 0x1fcu})
                            EXPECT187(get32(self + o), 0u);
                        EXPECT187(get32(self + 0x300u), self);
                        EXPECT187(get32(self + 0x2fcu), self);
                        EXPECT187(get32(self + 0x304u), 0x77u);
                        EXPECT187(get32(self + 0x36cu + 4u) != 0u, again != 0u);
                        GA2T_CHECK(!guest || w.env.preserved());
                    }
                // margin = distance - 2 * factor, threshold 50
                for (float eligible : {49.0f, 55.0f, 56.0f})
                {
                    World w;
                    retargetWorld(self);
                    place(self, 5u, 10.0f, 1.0f, false); // not listed
                    place(self, 9u, 80.0f, 1.0f, true);  // too far
                    place(self, 11u, eligible, 3.0f, true); // margin = eligible - 6
                    place(self, 13u, 10.0f, 1.0f, true);
                    invoke<&Game_UnitRetarget_C06858>(w.env, guest, kAddr_Game_UnitRetarget_C06858, gptr<void>(self), 0.5f);
                    const uint32_t want = eligible - 6.0f < 50.0f ? 11u : 13u;
                    EXPECT187(get32(self + 0x2fcu), unit187(want));
                    EXPECT187(get32(self + 0x300u), unit187(90));
                    EXPECT187(get32(self + 0x304u), 1u);
                    EXPECT187(get32(self + 0x2f4u), 5u);
                    // the tail call: the aim update's frame saves ra
                    EXPECT187(get64(kStack - 0x110u + 0xf0u), guest ? kReturn : get(w.env.ctx, 31u));
                    GA2T_CHECK(!guest || w.env.preserved());
                }
                { // the only candidate is the current target; nothing changes, the aim is still updated
                    World w;
                    retargetWorld(self);
                    place(self, 7u, 10.0f, 1.0f, true);
                    const uint32_t current = unit187(7);
                    put32(self + 0x2fcu, current);
                    put32(current + 0x168u, 10u);
                    putFloat(current + 0x680u, 2.0f);
                    put32(current + 0x1d0u, 1u);
                    put64(kStack - 0x20u, 0xabababababababab);
                    invoke<&Game_UnitRetarget_C06858>(w.env, guest, kAddr_Game_UnitRetarget_C06858, gptr<void>(self), 0.5f);
                    EXPECT187(get32(self + 0x2fcu), current);
                    EXPECT187(get32(self + 0x304u), 0u);
                    GA2T_CHECK(get64(kStack - 0x20u) != 0xababababababababull);
                }
            }
        }
#endif

        // ------------------------------------------------------------ C04872
        constexpr uint32_t kList4872 = 0x00660000u, kNode4872 = 0x00661000u;
        uint32_t listNode(uint32_t i) { return kNode4872 + 0x100u * i; }

        void listCases()
        {
            for (bool guest : {false, true})
                for (uint32_t n : {0u, 3u})
                    for (uint64_t index : {0ull, 1ull, 2ull, 3ull, 100ull, 0x100000001ull})
                        for (bool give : {false, true})
                        {
                            World w;
                            text(kData_Str_ClumpFramesA_t187, "A %s;");
                            text(kData_Str_ClumpFramesB_t187, "b");
                            text(kData_Str_ClumpRange_t187, "R %d %d;");
                            std::memset(mem(kList4872), 0, 0x80u);
                            const uint32_t head = kList4872 + 0x50u;
                            put32(head, n == 0u ? head : listNode(0) + 0x10u);
                            put32(kList4872 + 0x58u, n);
                            for (uint32_t i = 0; i < n; ++i)
                            {
                                put32(listNode(i) + 0x10u, i + 1u == n ? head : listNode(i + 1u) + 0x10u);
                                put32(listNode(i), texture187(i));
                            }
                            for (uint32_t i = 0; i < 4u; ++i)
                                put32(texture187(i) + 0x18u, 2u);
                            const uint32_t texture = give ? texture187(3) : 0u;
                            const uint64_t r = invoke<&Axl_SetListTexture_C04872>(w.env, guest, kAddr_Axl_SetListTexture_C04872,
                                                                                  gptr<void>(kList4872), index, gptr<void>(texture));
                            const bool hit = index < n;
                            EXPECT187(r, hit ? 1u : 0u);
                            for (uint32_t i = 0; i < n; ++i)
                            {
                                const bool target = hit && index == i;
                                EXPECT187(get32(listNode(i)), target ? texture : texture187(i));
                                EXPECT187(get32(texture187(i) + 0x18u), target ? 1u : 2u);
                            }
                            EXPECT187(get32(texture187(3) + 0x18u), hit && give ? 3u : 2u);
                            const std::string want = hit ? std::string()
                                                         : "A b;R " + std::to_string(static_cast<int32_t>(index)) + " " +
                                                               std::to_string(static_cast<int32_t>(n) - 1) + ";";
                            GA2T_CHECK(w.out() == want);
                            if (w.out() != want)
                                std::fprintf(stderr, "got '%s' want '%s'\n", w.out().c_str(), want.c_str());
                        }
        }

        // ------------------------------------------------------------ C00198
        void spriteCases()
        {
            for (bool guest : {false, true})
                for (uint64_t blend : {0ull, 1ull, 0x100000000ull})
                {
                    World w;
                    openPacket();
                    const uint32_t entry = kBss187 - 0x2cc0u;
                    put16(entry, 0x123u);
                    put16(entry + 4u, 0x457u);
                    const float x = 0x123 * 0.0625f, y = 0x457 * 0.0625f;
                    const float a[9] = {10.5f, 20.25f, 110.0f, 220.75f, 1.0f, 2.5f, 33.0f, 44.5f, 0.75f};
                    if (guest)
                        put32(kStack, floatBitsOf(a[8]));
                    invoke<&Common_DrawTexturedSprite_C00198>(w.env, guest, kAddr_Common_DrawTexturedSprite_C00198, blend, a[0], a[1],
                                                              a[2], a[3], a[4], a[5], a[6], a[7], a[8]);
                    const uint32_t sp = kStack - 0xd0u;
                    const auto fix = [](float f) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(f))); };
                    const uint64_t depth = 0x00ffffff00000000ull;
                    const uint64_t want[12] = {
                        blend != 0u ? 0x156u : 0x116u, 0u,
                        (fix(a[8] * 128.0f) << 24) | 0x3f80000000808080ull, 1u,
                        fix(a[4] * 16.0f) | (fix(a[5] * 16.0f) << 16), 3u,
                        fix((a[0] + x) * 16.0f) | (fix((a[1] + y) * 16.0f) << 16) | depth, 5u,
                        fix(a[6] * 16.0f) | (fix(a[7] * 16.0f) << 16), 3u,
                        fix((a[2] + x) * 16.0f) | (fix((a[3] + y) * 16.0f) << 16) | depth, 5u};
                    for (uint32_t i = 0; i < 12u; ++i)
                        EXPECT187(get64(sp + 0x10u + 8u * i), want[i]);
                    // the list reaches the packet
                    bool found = false;
                    for (uint32_t at = kPacket; at < kPacket + 0x100u; at += 0x10u)
                        found = found || quad(at, 5u, want[10]);
                    GA2T_CHECK(found);
                }
        }

        // ------------------------------------------------------------ C04761
        constexpr uint32_t kPipeline187 = 0x00662000u, kRecords187 = 0x00663000u;

        void primWorld(uint64_t selected)
        {
            openPacket();
            put32(kBss187 - 0x370u, kPipeline187);
            std::memset(mem(kPipeline187), 0, 0x80u);
            put32(kPipeline187 + 0x34u, stubAddress(0));
            put32(kPipeline187 + 0x2cu, stubAddress(1));
            put32(kPipeline187 + 0x1cu, stubAddress(1));
            put32(kPipeline187 + 0x30u, stubAddress(1));
            put32(kPipeline187 + 0x74u, stubAddress(2));
            put32(kPipeline187 + 0x20u, stubAddress(3));
            std::memset(mem(kData_Obj_PrimState_t187), 0, 0x20u);
            put32(kData_Obj_PrimState_t187, 0x00664000u);
            put32(kData_Obj_PrimState_t187 + 4u, kRecords187);
            put32(kData_Obj_PrimState_t187 + 8u, 0x100u);
            put32(kData_Obj_PrimState_t187 + 0x10u, 3u);
            put32(kData_Obj_PrimState_t187 + 0x14u, 2u);
            put32(kData_Obj_PrimBlock_t187 + 0x1d1cu, 0x4321u);
            std::memset(mem(kRecords187), 0xaa, 0x80u);
            const uint32_t words = kBss187 - 0x2dd0u + 0xd0u; // the selected words
            // selectors 6, 7, 8, 0xb, 9 are the bits of `selected`; 5 and 4 follow
            const uint32_t offsets[7] = {0x11cu, 0x120u, 0x124u, 0x130u, 0x128u, 0x114u, 0x118u};
            for (uint32_t i = 0; i < 7u; ++i)
                put32(words + offsets[i], (selected >> i) & 1u ? 1u : 2u * ((selected >> (7u + i)) & 1u));
            put32(kData_Obj_PrimBlock_t187 + 0x1d24u, 0u);
            put32(kData_Obj_PrimBlock_t187 + 0x1d28u, 0u);
            put32(kData_Word_2cf784, 0u);
            put32(kData_Word_2cf788, 0u);
        }

        uint32_t primBits(uint64_t selected, uint64_t prim)
        {
            uint32_t bits = (selected & 1u) != 0u ? 2u : 1u;
            if ((selected & 3u) == 3u)
                bits |= 4u;
            bits |= (selected & 4u ? 0x800u : 0u) | (selected & 8u ? 0x100u : 0u) | (selected & 16u ? 0x80u : 0u);
            if (prim == 2u || prim == 0x12u)
                bits |= 0x200u;
            if (prim == 0x23u)
                bits |= 0x1000u;
            return bits;
        }

        void primRecord(uint64_t prim)
        {
            const uint32_t entry = kRecords187 + 2u * 20u;
            EXPECT187(get32(entry), static_cast<uint32_t>(prim));
            EXPECT187(get32(entry + 4u), 0u);
            EXPECT187(get32(entry + 8u), 0x00664000u + 3u * 0x70u);
            EXPECT187(get32(entry + 0xcu), 0u);
            EXPECT187(get32(entry + 0x10u), prim & 0xfu);
            EXPECT187(get32(entry - 4u), 0xaaaaaaaau);
            EXPECT187(get32(entry + 0x14u), 0xaaaaaaaau);
            EXPECT187(get32(kData_Obj_PrimBlock_t187 + 0x1d24u), static_cast<uint32_t>(prim));
        }

        void primCommit(int64_t result, uint32_t count)
        {
            EXPECT187(get32(kData_Obj_PrimState_t187 + 8u), result < 0 ? 0x100u : count < 0x100u ? count : 0x100u);
            EXPECT187(get32(kData_Obj_PrimState_t187 + 0xcu), result < 0 ? 0u : 0x4321u);
            EXPECT187(get32(kData_Obj_PrimBlock_t187 + 0x1d28u), result < 0 ? 0u : static_cast<uint32_t>(result));
        }

        void writeCount187(unsigned stub, R5900Context *ctx)
        {
            if (stub == 3u)
                put32(static_cast<uint32_t>(get(*ctx, 5u)), static_cast<uint32_t>(stubs().peekAddress));
        }

        void primCases()
        {
            const uint64_t selections[] = {0u, 1u, 2u, 3u, 4u, 8u, 16u, 31u, 31u | 0x20u, 31u | 0x40u, 31u | 0x60u, 0x3f80u};
            const uint64_t prims[] = {0u, 2u, 0x12u, 0x23u, 0x35u, 0x100000002ull};
            for (uint64_t selected : selections)
                for (uint64_t prim : prims)
                {
                    World w;
                    primWorld(selected);
                    put32(kBss187 - 0x2dd0u, 0u);
                    stubs().results[2] = {prim == 0x35u ? 0u : 5u};
                    stubs().results[3] = {prim == 2u ? ~0ull : 7u};
                    stubs().effect = writeCount187;
                    stubs().peekAddress = prim == 0u ? 0x200u : 0x80u; // the count the last callee stores (and peeks)
                    Axl_BeginPrimitive_C04761(prim);
                    const auto &seen = stubs().seen;
                    EXPECT187(seen.size(), 6u);
                    if (seen.size() != 6u)
                        continue;
                    const unsigned order[6] = {0u, 1u, 1u, 1u, 2u, 3u};
                    for (unsigned i = 0; i < 6u; ++i)
                        EXPECT187(seen[i].stub, order[i]);
                    EXPECT187(seen[0].a0, primBits(selected, prim));
                    const uint32_t mode = (selected & 0x40u) != 0u ? ((selected & 0x20u) != 0u ? 3u : 2u)
                                          : (selected & 0x20u) != 0u ? 1u
                                                                     : 0u;
                    // words 5 and 4 may also hold 2 (the high bits): only nonzero counts
                    if ((selected >> 12) == 0u)
                        EXPECT187(get32(kPipeline187 + 0x10u), mode);
                    EXPECT187(seen[4].a0, kPacket);
                    EXPECT187(seen[4].a1, prim);
                    EXPECT187(seen[4].a2, 1u);
                    EXPECT187(seen[5].a0, prim);
                    EXPECT187(seen[5].a1, kStack - 0x40u + 0x1cu);
                    EXPECT187(packetBase(), prim == 0x35u ? kPacket : kPacket + 20u);
                    primRecord(prim);
                    primCommit(prim == 2u ? -1 : 7, prim == 0u ? 0x200u : 0x80u);
                }
        }

        void primDeferredCases()
        {
            for (bool guest : {false, true})
                for (uint64_t prim : {5ull, 0x23ull})
                    for (int failing = 0; failing < 3; ++failing) // none, the primitive's owner, the state's owner
                    {
                        World w;
                        primWorld(3u);
                        text(kData_Str_PrimWarning_t187, "W %s;");
                        text(kData_Str_PrimFunction_t187, "f");
                        text(kData_Str_PrimInvalid_t187, "P;");
                        text(kData_Str_PrimState_t187, "S;");
                        put32(kBss187 - 0x2dd0u, 1u);
                        put32(kData_DeferredPacket_t171, 0u);
                        const uint32_t state = primBits(3u, prim);
                        put32(kData_Word_2cf784, failing == 1 ? 0x999u : 0u);
                        put32(kData_Word_2cf788, failing == 2 ? 0x999u : 0u);
                        stubs().results[2] = {5u};
                        stubs().results[3] = {7u, 7u};
                        stubs().effect = writeCount187;
                        stubs().peekAddress = 0x80u;
                        invoke<&Axl_BeginPrimitive_C04761>(w.env, guest, kAddr_Axl_BeginPrimitive_C04761, prim);
                        const auto &seen = stubs().seen;
                        const std::string want = failing == 0 ? "" : failing == 1 ? "W f;P;" : "W f;S;";
                        GA2T_CHECK(w.out() == want);
                        if (w.out() != want)
                            std::fprintf(stderr, "got '%s' want '%s'\n", w.out().c_str(), want.c_str());
                        if (failing == 0)
                        { // the set up call alone, then the record
                            EXPECT187(seen.size(), 2u);
                            EXPECT187(get32(kData_Word_2cf784), static_cast<uint32_t>(prim));
                            EXPECT187(get32(kData_Word_2cf788), state);
                            EXPECT187(packetBase(), kPacket);
                        }
                        else
                        { // the deferred state ends and the call is repeated without it
                            EXPECT187(seen.size(), 6u);
                            EXPECT187(get32(kBss187 - 0x2dd0u) & 1u, 0u);
                        }
                        if (!seen.empty())
                            EXPECT187(seen[0].a0, state);
                        primRecord(prim);
                        primCommit(7, 0x80u);
                        GA2T_CHECK(!guest || w.env.preserved());
                    }
        }

        // ------------------------------------------------------------ C00524
        constexpr uint32_t kObject524 = 0x00664000u, kInfo524 = 0x00664100u, kClump524 = 0x00664200u, kColors524 = 0x00664400u,
                           kContext524 = 0x00664500u, kModel524 = 0x00665000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kLimits524 = 0x2da3e8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kLimits524 = 0x2f6bf8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kLimits524 = 0x2dbf68u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kLimits524 = 0x304e78u;
#else
        constexpr uint32_t kLimits524 = 0x2f7cf8u;
#endif

        void modelCases()
        {
            for (bool guest : {false, true})
                for (int32_t counter : {-1, 9, 10, 11})
                    for (int8_t index : {int8_t{0}, int8_t{-1}, int8_t{3}})
                    {
                        World w;
                        openPacket();
                        const uint32_t sp = kStack - 0x2e0u, block = kData_Obj_CgDrawDefaults_t187;
                        std::memset(mem(kObject524), 0, 0x1000u);
                        std::memset(mem(sp), 0x5e, 0x2e0u);
                        put32(kObject524, kInfo524);
                        put32(kInfo524 + 4u, 3u);
                        put32(kLimits524 + 12u, 10u);
                        put32(kInfo524 + 8u, static_cast<uint32_t>(counter));
                        *mem(kInfo524 + 0x18u) = static_cast<uint8_t>(index);
                        put32(kInfo524 + 0x10u + 4u * index, kClump524);
                        put32(kClump524 + 0xcu, 1u); // no pipeline: only the call tag of its words
                        for (uint32_t o = 0x14u; o <= 0x3cu; o += 4u)
                            putFloat(kObject524 + o, 0.25f * static_cast<float>(o));
                        put32(kObject524 + 0x10u, 0x804020c8u);
                        for (uint32_t o = 0; o < 0x1a0u; o += 4u)
                            putFloat(block + o, static_cast<float>(o) + 0.5f);
                        put32(kData_Ptr_CgDrawColors_t187, kColors524);
                        for (uint32_t o = 0; o < 0x40u; o += 4u)
                            put32(kColors524 + o, 0x11110000u + o);
                        const uint32_t screen = kData_AxlBss - 0x2460u;
                        put32(screen + 8u, 640u);
                        put32(screen + 0xcu, 448u);
                        put32(kData_Ptr_CgDrawContext_t187, kContext524);
                        put32(kContext524 + 0xcu, kContext524 + 0x40u);

                        invoke<&Common_DrawModelObject_C00524>(w.env, guest, kAddr_Common_DrawModelObject_C00524, gptr<void>(kObject524));
                        const bool draw = counter >= 10;
                        EXPECT187(get32(kContext524 + 0x58u), draw ? 0xffffffffu : 0u);
                        EXPECT187(packetBase() != kPacket, draw);
                        GA2T_CHECK(!guest || w.env.preserved());
                        if (!draw)
                        {
                            EXPECT187(get32(sp + 0x50u), 0x5e5e5e5eu);
                            continue;
                        }
                        GA2T_CHECK(std::memcmp(mem(sp + 0x50u), mem(block), 0xc0u) == 0);
                        GA2T_CHECK(std::memcmp(mem(sp + 0x110u), mem(block + 0x190u), 0x10u) == 0);
                        GA2T_CHECK(std::memcmp(mem(sp + 0x120u), mem(block + 0x180u), 0x10u) == 0);
                        // the identity with z 100
                        for (uint32_t i = 0; i < 16u; ++i)
                            EXPECT187(get32(sp + 0x200u + 4u * i), i == 14u ? floatBitsOf(100.0f) : i % 5u == 0u ? 0x3f800000u : 0u);
                        // the colour floats over the first 16 bytes of the colour block
                        const float unit = floatOf(0x3b808080u);
                        const float channels[4] = {0x40, 0x20, 0xc8, 0x80};
                        for (uint32_t i = 0; i < 4u; ++i)
                            EXPECT187(get32(sp + 0x240u + 4u * i), floatBitsOf(channels[i] * unit));
                        for (uint32_t o = 0x10u; o < 0x40u; o += 4u)
                            EXPECT187(get32(sp + 0x240u + o), 0x11110000u + o);
                        // the model matrix and the projection, built again from the listing's rules
                        const gptr<float> model(kModel524);
                        sceVu0UnitMatrix(model);
                        put32(kModel524, get32(kObject524 + 0x38u));
                        put32(kModel524 + 0x14u, get32(kObject524 + 0x3cu));
                        const auto angle = [](uint32_t o) {
                            float f;
                            std::memcpy(&f, mem(kObject524 + o), 4);
                            return Axl_WrapAngle(f);
                        };
                        sceVu0RotMatrixZ(model, model, angle(0x34u));
                        sceVu0RotMatrixX(model, model, angle(0x2cu));
                        sceVu0RotMatrixY(model, model, angle(0x30u));
                        put32(kModel524 + 0x30u, get32(kObject524 + 0x14u));
                        put32(kModel524 + 0x34u, get32(kObject524 + 0x18u));
                        GA2T_CHECK(std::memcmp(mem(sp + 0x10u), mem(kModel524), 0x40u) == 0);
                        const float left = 0x800 - 320, top = 0x800 - 224;
                        // the screen pair is in the block of defaults (+0x180): the projection reads it, then it is put back
                        GA2T_CHECK(block + 0x180u == kData_AxlTab + 0x210u);
                        Axl_SetTablePair(left - 1.0f, top - 1.0f);
                        Axl_SetupProjectionMatrices(gptr<void>(kModel524 + 0x100u), 1.0f, 1.0f, 1.0f, left, top, 1.0f,
                                                    floatOf(0x477ffa00u), 1.0f, floatOf(0x47c35000u));
                        Axl_SetTablePair(0x180 + 0.5f, 0x184 + 0.5f);
                        GA2T_CHECK(std::memcmp(mem(sp + 0x130u), mem(kModel524 + 0x100u), 0xc0u) == 0);
                        GA2T_CHECK(std::memcmp(mem(kData_AxlTab + 0x90u), mem(block), 0x40u) == 0);
                        // the screen pair and the default matrices are back at the end
                        EXPECT187(get32(block + 0x180u), floatBitsOf(0x180 + 0.5f));
                        EXPECT187(get32(block + 0x184u), floatBitsOf(0x184 + 0.5f));
                        // the clump's call tag
                        bool tag = false;
                        for (uint32_t at = kPacket; at < kPacket + 0x1000u; at += 0x10u)
                            tag = tag || (get32(at) == 0x50000000u && get32(at + 4u) == kClump524 + 0x20u);
                        GA2T_CHECK(tag);
                    }
        }
    }

    int runW187Release()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        releaseCase<&Game_ReleaseSlotObject_C01052>(kAddr_Game_ReleaseSlotObject_C01052, 0x10cu, 8u, 0x150u);
#else
        releaseCase<&Game_ReleaseSlotObject_C01052>(kAddr_Game_ReleaseSlotObject_C01052, 0x9cu, 4u, 0xc4u);
        releaseCase<&Game_ReleaseSlotObject_C01074>(kAddr_Game_ReleaseSlotObject_C01074, 0xe0u, 6u, 0x114u);
        releaseCase<&Game_ReleaseSlotObject_C01084>(kAddr_Game_ReleaseSlotObject_C01084, 0xbcu, 6u, 0xecu);
#endif
        wakeCases();
        sharedCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW187Release);

    int runW187Game()
    {
        const int before = counters().failures;
        eventCases();
        eventLazyCases();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        retargetCases();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW187Game);

    int runW187Draw()
    {
        const int before = counters().failures;
        listCases();
        spriteCases();
        primCases();
        primDeferredCases();
        modelCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW187Draw);
}
GA2_END_DISC_NS
