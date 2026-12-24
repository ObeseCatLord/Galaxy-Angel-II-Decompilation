// t237: the voice slot helpers, the pool and lookup leaves, CModel's draw method and the movie request release.
// Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t207.h"
#include "ga2/data_addr_wave_t210.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_t237_support.h"

#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t237test;

    namespace
    {
        void seedManagerVtable237(World &world)
        {
            world.runtime.registerFunction(kStubA, &stub237);
            calls().clear();
            put32(kData_Word_VoiceManager_t237, kMgr);
            put32(kMgr, kVtable);
            put32(kMgr + 4u, 1u);
            putHalf(kVtable + 0x20u, 0x10u);
            put32(kVtable + 0x24u, kStubA);
            for (uint32_t i = 0; i < 360u; ++i)
                put32(kData_Table_ScreamGroupVolume_t227 + 4u * i, 0x7000u + i);
        }

        // ------------------------------------------------------------------------------------------- C00695
        void musicCases237()
        {
            constexpr uint32_t kObj = perDisc237(0x7810u, 0xab50u, 0x8350u, 0xd850u, 0xab50u);
            World world;
            seedPrinter(world.runtime);
            std::memset(mem(kSelf), 0, 0xe000u);
            put32(kSelf + 8u, 3u);
            put32(kSelf + 0xa0u + 0xcu + 0x9cu, 2u); // entry 1 is stereo
            const uint32_t object = kSelf + kObj;
            put32(object + 0x30u, 5u);
            put32(object + 0x38u, 0x11u);
            put32(object + 0x3cu, 0x22u);
            int32_t none = 77, done = 77;
            go(world, [&](R5900Context &, PS2Runtime &) {
                none = Game_SwitchBgmAtFullVolume_C00695(gptr<void>(kSelf), 0, 0x1234u, 0.5f, 0.25f);
                done = Game_SwitchBgmAtFullVolume_C00695(gptr<void>(kSelf), 1, 0x100001234ull, 0.5f, 0.25f);
            });
            GA2T_CHECK(none == 0 && done == 1);
            GA2T_CHECK(get32(object + 0x54u) == 1u && get32(object + 0x58u) == 0x3fffu);
            GA2T_CHECK(get32(object + 0x5cu) == 0x3fffu && get32(object + 0x60u) == 0x1234u);
            GA2T_CHECK(get32(object + 0x64u) == 0x3e800000u && get32(object + 0x70u) == 0x3f000000u);
            GA2T_CHECK(get32(object + 0x40u) == 0x11u && get32(object + 0x44u) == 0x22u);
        }

        // ------------------------------------------------------------------------------------------- C00831
        void updateSlotCases237()
        {
            {
                World world;
                seedScream(world);
                put32(kSelf, 0u);
                int32_t r = 77;
                go(world, [&](R5900Context &, PS2Runtime &) { r = Game_UpdateVoiceSlot_C00831(gptr<void>(kSelf)); });
                GA2T_CHECK(r == 0 && scream().empty());
            }
            for (const uint32_t clip : {0xffffffffu, 0x00030009u})
            {
                World world;
                seedScream(world);
                seedManagerVtable237(world);
                stubResult() = 0x51u;
                put32(kSelf, kEntry);
                seedEntry(kEntry, 0x100u, 0x4242u, 2u);
                put32(kEntry + 0x10u, clip);
                put32(kEntry + 0x14u, 0x1414u);
                put32(kEntry + 0x18u, 3u);
                put32(kEntry + 0x1cu, 0x1c1cu);
                put32(kEntry + 0x20u, 0x2020u);
                int32_t r = 77;
                go(world, [&](R5900Context &, PS2Runtime &) { r = Game_UpdateVoiceSlot_C00831(gptr<void>(kSelf)); });
                GA2T_CHECK(r == static_cast<int32_t>(kEntry));
                const auto sent = scream();
                if (clip == 0xffffffffu)
                { // released only
                    GA2T_CHECK(sent.size() == 1u && commandIs(sent[0], 0x11u, {0x4242u}));
                    GA2T_CHECK(get32(kEntry + 8u) == 5u && calls().empty());
                }
                else
                { // released, then started
                    GA2T_CHECK(sent.size() == 2u && commandIs(sent[0], 0x11u, {0x4242u}));
                    GA2T_CHECK(sent.size() == 2u &&
                               commandIs(sent[1], 0xdu, {0x51u, 9u, 0x1414u, 0x7003u, 0x1c1cu, 0x2020u}));
                    GA2T_CHECK(calls().size() == 1u && calls()[0][0] == sx(kMgr + 0x10u));
                }
            }
        }

        // ------------------------------------------------------------------------------------ C00832, C00815
        void markCases237()
        {
            struct Case
            {
                uint32_t flags, state, after;
                bool command;
            };
            const Case resume[] = {{0x107u, 2u, 0x101u, true}, {0x105u, 2u, 0x101u, false}};
            for (const Case &k : resume)
            {
                World world;
                seedScream(world);
                put32(kSelf, kEntry);
                seedEntry(kEntry, k.flags, 0x55u, k.state);
                go(world, [&](R5900Context &, PS2Runtime &) { Game_ResumeVoiceSlot_C00832(gptr<void>(kSelf)); });
                GA2T_CHECK(get32(kEntry) == k.after);
                const auto sent = scream();
                GA2T_CHECK(sent.size() == (k.command ? 1u : 0u));
                if (k.command && !sent.empty())
                    GA2T_CHECK(commandIs(sent[0], 0x10u, {0x55u}));
            }
            const Case pause[] = {{0u, 0u, 4u, false},      // idle
                                  {0u, 2u, 2u, true},       // playing
                                  {0u, 5u, 4u, false},      // stopped
                                  {0x100u, 5u, 0x102u, true}}; // stopped with bit 8
            for (const Case &k : pause)
            {
                World world;
                seedScream(world);
                put32(kSelf, kEntry);
                seedEntry(kEntry, k.flags, 0x66u, k.state);
                go(world, [&](R5900Context &, PS2Runtime &) { Game_PauseVoiceSlot_C00815(gptr<void>(kSelf)); });
                GA2T_CHECK(get32(kEntry) == k.after);
                const auto sent = scream();
                GA2T_CHECK(sent.size() == (k.command ? 1u : 0u));
                if (k.command && !sent.empty())
                    GA2T_CHECK(commandIs(sent[0], 0xfu, {0x66u}));
            }
            World world;
            seedScream(world);
            put32(kSelf, 0u);
            go(world, [&](R5900Context &, PS2Runtime &) {
                Game_ResumeVoiceSlot_C00832(gptr<void>(kSelf));
                Game_PauseVoiceSlot_C00815(gptr<void>(kSelf));
            });
            GA2T_CHECK(scream().empty() && get32(kSelf) == 0u);
        }

        // ------------------------------------------------------------------------------------------- C00814
        void startSlotCases237()
        {
            { // nothing free: the slot stays empty
                World world;
                seedScream(world);
                seedManagerVtable237(world);
                seedEntryPool(0u);
                put32(kSelf, 0u);
                int32_t r = 77;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    r = Game_StartVoiceSlot_C00814(gptr<void>(kSelf), 7, 0x300u, 10, 4u, 5u);
                });
                GA2T_CHECK(r == 0 && get32(kSelf) == 0u && scream().empty());
            }
            struct Angle
            {
                int64_t in;
                uint32_t stored;
            };
            const Angle angles[] = {{10, 10u}, {-1, 359u}, {-721, 359u}, {360, 0u}, {725, 5u}, {0x100000005ll, 0xfffffe9du}};
            for (const Angle &k : angles)
            {
                World world;
                seedScream(world);
                seedManagerVtable237(world);
                seedEntryPool(1u);
                put32(kData_Obj_SoundList_t227 + 4u, 0u); // no list node: C00806 stops after the release
                std::memset(mem(kEntry), 0x7e, 0x40u);
                put32(kSelf, 0u);
                int32_t r = 77;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    r = Game_StartVoiceSlot_C00814(gptr<void>(kSelf), 7, 0x300u, k.in, 0x44u, 0x55u);
                });
                GA2T_CHECK(r == static_cast<int32_t>(kEntry) && get32(kSelf) == kEntry);
                GA2T_CHECK(get32(kEntry + 0x10u) == 7u && get32(kEntry + 0x14u) == 0x300u);
                GA2T_CHECK(get32(kEntry + 0x18u) == k.stored);
                GA2T_CHECK(get32(kEntry + 0x1cu) == 0x44u && get32(kEntry + 0x20u) == 0x55u);
            }
            { // a slot with an entry: the words are written and the entry is started
                World world;
                seedScream(world);
                seedManagerVtable237(world);
                stubResult() = 0x52u;
                put32(kSelf, kEntry);
                seedEntry(kEntry, 0x100u, 0x4242u, 2u);
                int32_t r = 77;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    r = Game_StartVoiceSlot_C00814(gptr<void>(kSelf), 0x20008, 0x300u, 3, 0x44u, 0x55u);
                });
                GA2T_CHECK(r == static_cast<int32_t>(kEntry));
                const auto sent = scream();
                GA2T_CHECK(sent.size() == 2u && commandIs(sent[0], 0x11u, {0x4242u}));
                GA2T_CHECK(sent.size() == 2u && commandIs(sent[1], 0xdu, {0x52u, 8u, 0x300u, 0x7003u, 0x44u, 0x55u}));
            }
            { // clip -1: released, the words untouched
                World world;
                seedScream(world);
                seedManagerVtable237(world);
                put32(kSelf, kEntry);
                seedEntry(kEntry, 0x100u, 0x4242u, 2u);
                put32(kEntry + 0x14u, 0x99u);
                int32_t r = 77;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    r = Game_StartVoiceSlot_C00814(gptr<void>(kSelf), -1, 0x300u, 3, 0x44u, 0x55u);
                });
                GA2T_CHECK(r == static_cast<int32_t>(kEntry) && get32(kEntry + 0x14u) == 0x99u);
                const auto sent = scream();
                GA2T_CHECK(sent.size() == 1u && commandIs(sent[0], 0x11u, {0x4242u}) && calls().empty());
            }
        }

        // ------------------------------------------------------------------------------ C00560, C00565, C00114
        void lookupCases237()
        {
            World world;
            const uint32_t pool = kData_Pool_CgNode_t237;
            put32(pool + 0xcu, 2u);
            put32(pool + 0x10u, kBlock);
            put32(kBlock, kBlock + 0x80u);
            const uint32_t head = kData_NodeList_7fb700, node = kNodes + 0x100u, table = kSelf;
            put32(head, node + 0x1cu);
            put32(node + 0x1cu, head);
            putText(node + 0x34u, "name");
            putText(kSend, "name");
            putText(kSendB, "other");
            // handle table: two slots, slot 1 holds the object, generation 2
            std::memset(mem(table), 0, 0x1600u);
            put32(table + 4u, kObject);
            put32(table + 8u, kObject + 8u);
            put32(table + 0x14u, kObject + 0x100u);
            put32(kObject, 0u);
            put32(kObject + 4u, kObject + 0x200u);
            put32(kObject + 0x100u, 1u);
            put32(kObject + 0x104u, 2u);
            put32(kRecords, 0x1111u);
            put32(kRecords + 4u, 0x2222u);
            uint32_t taken = 0u, found = 77u, missing = 77u;
            int32_t stale = 77, empty = 77, bound = 77;
            go(world, [&](R5900Context &, PS2Runtime &) {
                taken = Common_AllocCgNode_C00560().addr;
                found = Common_FindNodeByName_C00565(gptr<const char>(kSend)).addr;
                missing = Common_FindNodeByName_C00565(gptr<const char>(kSendB)).addr;
                stale = Common_RebindTaskGroup_C00114(gptr<void>(table), 0x00030001u, gptr<const uint32_t>(kRecords));
                empty = Common_RebindTaskGroup_C00114(gptr<void>(table), 0x00010000u, gptr<const uint32_t>(kRecords));
                bound = Common_RebindTaskGroup_C00114(gptr<void>(table), 0x00020001u, gptr<const uint32_t>(kRecords));
            });
            GA2T_CHECK(taken == kBlock && get32(pool + 0xcu) == 1u && get32(pool + 0x10u) == kBlock + 0x80u);
            GA2T_CHECK(found == node && missing == 0u);
            GA2T_CHECK(stale == 0 && empty == 0 && bound == 1);
            GA2T_CHECK(get32(kObject + 0x240u) == 0x1111u && get32(kObject + 0x244u) == 0x2222u);
        }

        // ------------------------------------------------------------------------------------------- C04481
        void closeRecordCases237()
        {
            for (const uint32_t flags : {2u, 3u})
            {
                World world;
                seedPrinter(world.runtime);
                seedHeap(kDefaultHeap, kBlock);
                put32(kData_Word_AsnFreeCount_t157, 10u);
                int32_t r = 77;
                uint32_t first = 0u, next = 0u;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    first = C00059(0x40u).addr;
                    put32(kSelf + 0xcu, flags);
                    put32(kSelf + 0x10u, first);
                    put32(kSelf + 0x14u, 1u);
                    put32(kSelf + 0x18u, 2u);
                    put32(kSelf + 0x1cu, 3u);
                    r = Asn_CloseFileRecord_C04481(gptr<void>(kSelf));
                    next = C00059(0x40u).addr;
                });
                GA2T_CHECK(r == 1 && first != 0u);
                GA2T_CHECK(get32(kData_Word_AsnFreeCount_t157) == ((flags & 1u) != 0u ? 11u : 10u));
                GA2T_CHECK((next == first) == ((flags & 1u) != 0u));
                for (uint32_t at = 0xcu; at <= 0x18u; at += 4u)
                    GA2T_CHECK(get32(kSelf + at) == 0u);
                GA2T_CHECK(get32(kSelf + 0x1cu) == 0xffffffffu);
            }
        }

        // ------------------------------------------------------------------------------------------- C00399
        void modelCases237()
        {
            constexpr uint32_t kIndex = kNodes + 0x40u, kTable = kNodes + 0x80u, kRecord = kNodes + 0xc0u,
                               kGlobal = kNodes + 0x100u, kLights = kNodes + 0x200u, kViews = kNodes + 0x400u,
                               kClump = kNodes + 0x500u;
            const uint32_t shadow = kData_SlotWords_7f8df0;
            for (const uint32_t variant : {0u, 1u, 2u}) // hidden, no clump, drawn
            {
                World world;
                seedPrinter(world.runtime);
                std::memset(mem(kSelf), 0, 0x100u);
                std::memset(mem(kNodes), 0, 0x600u);
                put32(kSelf + 0xd0u, variant == 0u ? 0u : 1u);
                put32(kSelf + 0x64u, 3u);
                put32(kSelf + 0x68u, 2u);
                put32(kSelf + 0x50u, 1u);
                put32(kSelf + 0x44u, kIndex);
                put32(kSelf + 0x24u, kTable);
                put32(kIndex + 4u, kRecord);
                put32(kRecord, 2u);
                put32(kTable + 8u, kRecord + 0x10u);
                put32(kRecord + 0x14u, variant == 2u ? kClump : 0u);
                put32(kData_Ptr_Global_t237, kGlobal);
                put32(kGlobal + 8u, kGlobal + 0x20u);
                put32(kGlobal + 0x28u, kLights);
                put32(kGlobal + 0xcu, kViews);
                put32(kLights + 0x90u, 3u); // already selected
                put32(kViews + 0x18u, 2u);
                put32(shadow + 0x114u, 9u);
                put32(shadow + 0x118u, 9u);
                int32_t r = 77;
                go(world, [&](R5900Context &, PS2Runtime &) { r = CModel_vfn_2(gptr<void>(kSelf)); });
                GA2T_CHECK(r == 1);
                const uint32_t z = variant == 2u ? 0u : 9u;
                GA2T_CHECK(get32(shadow + 0x114u) == z && get32(shadow + 0x118u) == z);
                GA2T_CHECK(get32(kLights + 0x90u) == 3u && get32(kViews + 0x18u) == 2u);
            }
        }

        // ------------------------------------------------------------------------------------------- C00469
        void movieCases237()
        {
            constexpr uint32_t kRequest = kNodes + 0x40u, kMs = kNodes + 0x400u;
            struct Case
            {
                uint32_t used, kind, sound, paused; // paused: the file system's pause word
            };
            const Case cases[] = {{0u, 1u, 1u, 1u}, {1u, 0u, 1u, 2u}, {1u, 1u, 1u, 1u},
                                  {1u, 1u, 0u, 1u}, {1u, 2u, 1u, 1u}, {1u, 2u, 1u, 2u}};
            for (const Case &k : cases)
            {
                World world;
                seedSound(world);
                t157test::seedStdio();
                seedHeap(kDefaultHeap, kBlock, 0x800u);
                std::memset(mem(kRequest), 0, 0x80u);
                std::memset(mem(kMs), 0, 0x200u);
                put32(kData_Obj_PssStream_t227, 0u);
                put32(kData_Word_MovieThreadId_t187, 0xffffffffu);
                put32(kData_Word_MovieThread_t210, 0xffffffffu);
                put32(kData_Word_Movie6674_t210, 0x1234u);
                // one open-ended file entry (mode 1) with handle 0x20000
                put32(kData_Obj_MsSystem_t227 + 0x1a8u, kMs);
                put32(kData_Obj_MsSystem_t227 + 0x1acu, 1u);
                put32(kMs + 0x80u, 1u);
                put32(kMs + 0x84u, 0x20000u);
                put32(kData_Obj_AxlMs_t207 + 0x1d4u, k.paused);
                put32(kSelf + 4u, kRequest);
                put32(kRequest, k.used);
                put32(kRequest + 4u, k.kind);
                put32(kRequest + 8u, 8u);
                put32(kRequest + 0x30u, 0x30u);
                put32(kRequest + 0x34u, 0xffffffffu);
                put32(kRequest + 0x4cu, k.sound != 0u ? 0x20000u : 0u);
                uint32_t a = 0u, b = 0u, next = 0u;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    a = C00059(0x40u).addr;
                    b = C00059(0x40u).addr;
                    put32(kRequest + 0x10u, a);
                    put32(kRequest + 0x18u, b);
                    Common_ReleaseMovieRequest_C00469(gptr<void>(kSelf));
                    next = C00059(0x40u).addr;
                });
                GA2T_CHECK(a != 0u && b != 0u);
                if (k.used == 0u)
                {
                    GA2T_CHECK(get32(kRequest + 0x10u) == a && get32(kRequest + 0x18u) == b);
                    GA2T_CHECK(get32(kRequest + 4u) == k.kind && get32(kRequest + 8u) == 8u);
                    continue;
                }
                GA2T_CHECK(get32(kRequest) == 0u && get32(kRequest + 4u) == 0u && get32(kRequest + 8u) == 0u);
                GA2T_CHECK(get32(kRequest + 0x30u) == (GA2_DISC_IS(EIGOU_1) ? 0u : 0x30u));
                GA2T_CHECK(get32(kRequest + 0x10u) == 0u);
                const bool full = k.kind == 1u;
                GA2T_CHECK(get32(kRequest + 0x18u) == (full ? 0u : b));
                GA2T_CHECK(get32(kData_Word_Movie6674_t210) == (full ? 0u : 0x1234u));
                const bool closed = full && k.sound != 0u;
                GA2T_CHECK(get32(kMs + 0x80u) == (closed ? 0u : 1u));
                GA2T_CHECK(get32(kRequest + 0x4cu) == (full ? 0u : 0x20000u));
                // only kind 2 with the pause word at 2 lifts the pause
                GA2T_CHECK(get32(kData_Obj_AxlMs_t207 + 0x1d4u) == (k.kind == 2u && k.paused == 2u ? 0u : k.paused));
                GA2T_CHECK(next != 0u);
            }
        }
    }

    int runW237VoiceTests()
    {
        const int before = counters().failures;
        musicCases237();
        updateSlotCases237();
        markCases237();
        startSlotCases237();
        lookupCases237();
        closeRecordCases237();
        modelCases237();
        movieCases237();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW237VoiceTests);
}
GA2_END_DISC_NS
