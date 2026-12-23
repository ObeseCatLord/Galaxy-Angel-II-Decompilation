// t215: the voice, sound, stream and file functions: C00652, C00658, C00805, C00807, C01364, C04353, C04413 (AxlMsInit),
// C05022, C05113 and C06698 / C00686. Where a function is mostly a sequence of calls, the native is compared over guest
// memory with a model that makes the listing's calls; else the written words are checked.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t162.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t138.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t206.h"
#include "ga2/data_addr_wave_t215.h"
#include "w_t185_support.h"
#include "w_t207_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t207test;

    namespace
    {
        constexpr uint32_t kSend215 = 0x00622000u, kSendB215 = 0x00624000u, kRecordsA215 = 0x00626000u,
                           kRecordsB215 = 0x00627000u, kSelf215s = 0x00a00000u, kHeader215s = 0x00a21000u,
                           kStreams215 = 0x00a22000u, kEntry215s = 0x00a23000u, kRing215 = 0x00a24000u,
                           kData215 = 0x00a25000u;

        void seedSound215(World &world)
        {
            seedPrinter(world.runtime);
            t185test::seedStdout();
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndRpcSent_t185, 0u);
            seedPackets(0u);
            seedClient(kData_Obj_SndRpcClient_t185);
        }

        // the multistream state: one file table entry (handle 0x20000)
        void seedMs215(uint32_t mode)
        {
            std::memset(mem(kData_MsState_t200), 0, 0x200u);
            std::memset(mem(kStreams215), 0, 0x200u);
            put32(kData_MsState_t200 + 0x1a8u, kStreams215);
            put32(kData_MsState_t200 + 0x1acu, 1u);
            put32(kStreams215 + 0x84u, 0x20000u);
            put32(kStreams215 + 0x80u, mode);
        }

        // the Scream driver's command blocks, held so that a command is queued
        void seedScream215(World &world)
        {
            t185test::seedStdout();
            seedPrinter(world.runtime);
            seedPackets(4u);
            seedClient(kData_Sif_ClientScream_t200);
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, kSend215);
            put32(kData_Ptr_ScreamSend_t200 + 4u, kSendB215);
            std::memset(mem(kSend215), 0xcc, 0x1200u);
            std::memset(mem(kSendB215), 0xcc, 0x1200u);
            std::memset(mem(kRecordsA215), 0xcc, 0x100u);
            put32(kSend215, 3u);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0x800u);
            put32(kData_Ptr_ScreamRecords_t200, kRecordsA215);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecordsB215);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamPending_t200, 0u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
        }

        template <class Body>
        void inThread215(World &world, Body body)
        {
            onThread(world, [&](R5900Context &c, PS2Runtime &) {
                readOnly207();
                c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                set(c, 29u, kSp);
                set(c, 28u, kGp207[GA2_DISC]);
                ::ga2::g_env.ctx = &c;
                body();
            });
        }

        // ------------------------------------------------------------------------------------------- C00805
        void startVoiceCases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kCallback = 0x0012f238u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kCallback = 0x0012f8f8u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kCallback = 0x0012fc10u;
#else
            constexpr uint32_t kCallback = 0x0012fab0u;
#endif
            struct Case
            {
                uint32_t flags, state;
                int32_t result;
                bool sends;
            };
            const Case cases[] = {{8u, 4u, 8, false},   {0u, 5u, 3, false},  {0u, 0u, 3, false},
                                  {0x101u, 4u, 0, true}, {0u, 3u, 0, true}};
            for (const Case &k : cases)
            {
                World world;
                seedScream215(world);
                for (uint32_t i = 0; i < 10u; ++i)
                    put32(kEntry215s + 4u * i, 0x1000u + i);
                put32(kEntry215s, k.flags);
                put32(kEntry215s + 8u, k.state);
                put32(kEntry215s + 0x18u, 3u);
                put32(kData_Table_ScreamGroupVolume_t215 + 12u, 0x3f0u);
                int32_t result = 99;
                inThread215(world, [&] { result = Game_StartVoiceEntry_C00805(0u, gptr<void>(kEntry215s)); });
                const uint32_t at = kSend215 + 0x800u;
                if (!k.sends)
                {
                    GA2T_CHECK(result == k.result);
                    GA2T_CHECK(get32(kSend215) == 3u && get32(kEntry215s) == k.flags);
                    GA2T_CHECK(get32(kEntry215s + 0x24u) == 0x1009u);
                    continue;
                }
                GA2T_CHECK(get32(kEntry215s) == (k.flags | 0x88u));
                GA2T_CHECK(get32(kEntry215s + 0xcu) == 0u && get32(kEntry215s + 0x24u) == 0u);
                GA2T_CHECK(half(at) == 0x1du && half(at + 2u) == 0x18u);
                const uint32_t words[] = {0x1001u, 0x1009u, 0x1005u, 0x3f0u, 0x1007u, 0x1008u};
                for (uint32_t i = 0; i < 6u; ++i)
                    GA2T_CHECK(get32(at + 4u + 4u * i) == words[i]);
                GA2T_CHECK(get32(kRecordsA215 + 0x30u) == kCallback);
                GA2T_CHECK(get64(kRecordsA215 + 0x38u) == kEntry215s);
            }
        }

        // ------------------------------------------------------------------------------------------- C00807
        void releaseVoiceCases()
        {
            constexpr uint32_t kSlot = kSelf215s, kEntry = kEntry215s, kMgr = kSelf215s + 0x100u,
                               kActive = kSelf215s + 0x200u, kNode = kSelf215s + 0x300u, kObject = kSelf215s + 0x400u;
            const uint32_t lists = kData_Obj_VoiceEntryLists_t215;
            const auto seed = [&](World &world, uint32_t flags, uint32_t sound) {
                seedScream215(world);
                std::memset(mem(kSelf215s), 0, 0x500u);
                std::memset(mem(kEntry), 0, 0x80u);
                std::memset(mem(lists), 0, 0x20u);
                put32(kSlot, kEntry);
                put32(kEntry, flags);
                put32(kEntry + 4u, sound);
                put32(kEntry + 8u, 2u);
            };
            const auto run = [](World &world, uint64_t detach) {
                int32_t result = 99;
                inThread215(world, [&] {
                    result = Game_ReleaseVoiceEntry_C00807(gptr<void>(kMgr), gptr<void>(kSlot), detach);
                });
                return result;
            };
            { // no entry
                World world;
                seed(world, 0u, 0u);
                put32(kSlot, 0u);
                GA2T_CHECK(run(world, 1u) == 0);
            }
            { // busy, detach in the upper word only
                World world;
                seed(world, 8u, 0x1234u);
                GA2T_CHECK(run(world, 0x100000000ull) == 0);
                GA2T_CHECK(get32(kSlot) == 0u && get32(kEntry) == 0x19u && get32(kSend215) == 3u);
            }
            { // busy, kept: queued again with the entry's words
                World world;
                seed(world, 8u, 0u);
                for (uint32_t i = 0; i < 5u; ++i)
                    put32(kEntry + 0x10u + 4u * i, 0x2000u + i);
                put32(kMgr + 4u, 1u);
                put32(lists, kNode);
                put32(lists + 0xcu, lists + 0xcu);
                put32(lists + 0x10u, lists + 0xcu);
                put32(lists + 0x18u, 1u);
                put32(kNode, lists);
                put32(kNode + 4u, lists);
                put32(kNode + 8u, kObject);
                GA2T_CHECK(run(world, 0u) == 1);
                GA2T_CHECK(get32(kEntry) == 0x19u && get32(kSlot) == kObject && get32(lists + 0x18u) == 0u);
                GA2T_CHECK(get32(kObject + 0x10u) == 0x2000u);
                for (uint32_t i = 1; i < 5u; ++i)
                    GA2T_CHECK(get32(kObject + 0x10u + 4u * i) == 0x2000u + i);
            }
            for (const uint64_t detach : {0ull, 0x100000000ull}) // a sound is stopped
            {
                World world;
                seed(world, 2u, 0x1234u);
                GA2T_CHECK(run(world, detach) == (detach == 0u ? 1 : 0));
                const uint32_t at = kSend215 + 0x800u;
                GA2T_CHECK(half(at) == 0x11u && half(at + 2u) == 4u && get32(at + 4u) == 0x1234u);
                GA2T_CHECK(get32(kEntry + 4u) == 0u && get32(kEntry + 8u) == 5u);
                GA2T_CHECK(get32(kEntry) == (detach == 0u ? 2u : 0x12u));
                GA2T_CHECK(get32(kSlot) == (detach == 0u ? kEntry : 0u));
            }
            { // idle, kept
                World world;
                seed(world, 0u, 0u);
                GA2T_CHECK(run(world, 0u) == 1);
                GA2T_CHECK(get32(kSlot) == kEntry && get32(kEntry + 8u) == 2u);
            }
            { // idle with bit 8: only flagged
                World world;
                seed(world, 0x100u, 0u);
                GA2T_CHECK(run(world, 1u) == 0);
                GA2T_CHECK(get32(kSlot) == 0u && get32(kEntry) == 0x110u && get32(kEntry + 8u) == 5u);
            }
            // idle: a node goes from the free list (+0xc) to the list at +4, while the count is not 0x100
            struct Move
            {
                uint32_t active, count;
                bool empty, moves;
            };
            const Move moves[] = {{kActive, 1u, false, true}, {0u, 1u, false, false}, {kActive, 0x100u, false, false},
                                  {kActive, 1u, true, false}};
            for (const Move &k : moves)
            {
                World world;
                seed(world, 0u, 0u);
                const uint32_t sentinel = lists + 0xcu;
                put32(lists + 4u, k.active);
                put32(lists + 0x18u, k.count);
                put32(sentinel, k.empty ? sentinel : kNode);
                put32(sentinel + 4u, k.empty ? sentinel : kNode);
                put32(kNode, sentinel);
                put32(kNode + 4u, sentinel);
                put32(kActive, kActive);
                put32(kActive + 4u, kActive);
                GA2T_CHECK(run(world, 1u) == 0);
                GA2T_CHECK(get32(kSlot) == 0u && get32(kEntry + 8u) == 5u);
                GA2T_CHECK(get32(lists + 0x18u) == k.count + (k.moves ? 1u : 0u));
                GA2T_CHECK(get32(kNode + 8u) == (k.moves ? kEntry : 0u));
                GA2T_CHECK(get32(kActive) == (k.moves ? kNode : kActive));
                GA2T_CHECK(get32(kActive + 4u) == (k.moves ? kNode : kActive));
                if (k.moves)
                {
                    GA2T_CHECK(get32(kNode) == kActive && get32(kNode + 4u) == kActive);
                    GA2T_CHECK(get32(sentinel) == sentinel && get32(sentinel + 4u) == sentinel);
                }
            }
        }

        // ------------------------------------------------------------------------------------------- C00652
        void playFreeCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kRecords = 0xd0u;
#else
            constexpr uint32_t kRecords = 0xa8u;
#endif
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kPan = 0x002bae40u, kOutput = 0x002b68e4u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kPan = 0x002d7340u, kOutput = 0x002d2de4u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kPan = 0x002bc940u, kOutput = 0x002b83e4u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kPan = 0x002e53c0u, kOutput = 0x002e0e64u;
#else
            constexpr uint32_t kPan = 0x002d83c0u, kOutput = 0x002d3e64u;
#endif
            const uint32_t self = kSelf215s, bank = self + 8u;
            const auto record = [&](uint32_t i) { return self + kRecords + 0x48u * i; };
            const auto seed = [&](World &world) {
                seedSound215(world);
                seedMs215(3u); // no free file: the play fails after the record is filled
                putText(kData_Str_ErrFmtMs_t162, "e|");
                putText(kData_Str_MsOpenLogical_t198, "o");
                putText(kData_Str_MsOpenedMax_t198, "m|");
                std::memset(mem(self), 0, 0x400u);
                std::memset(mem(kHeader215s), 0, 0x200u);
                put32(bank + 0x94u, kHeader215s);
                put32(bank + 0x9cu, 2u);
                put32(kHeader215s, 0x40u);
                put32(kHeader215s + 4u, (0x4000u << 8) | 1u);
                put32(kHeader215s + 8u, 4u); // four sounds
                put32(kData_Word_2ce400, 0u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    put32(record(i) + 0x24u, 2u);
                    put32(record(i) + 0x2cu, 0x100u); // no voice id: busy
                }
                put32(kData_Word_SndMaxStreams_t192, 8u);
            };
            const auto run = [&](World &world, int64_t number, int32_t volume) {
                uint32_t result = 99u;
                inThread215(world, [&] {
                    result = Common_PlaySoundOnFreeStream_C00652(gptr<void>(self), number, volume, 1, 0u);
                });
                return result;
            };
            const auto untouched = [&] {
                bool same = true;
                for (uint32_t i = 0; i < 4u; ++i)
                    same = same && get32(record(i) + 4u) == 0u && get32(record(i) + 8u) == 0u;
                return same;
            };
            { // not a bank
                World world;
                seed(world);
                put32(bank + 0x9cu, 1u);
                GA2T_CHECK(run(world, 0, 100) == 0u && untouched());
            }
            // a World runs its scheduler once: one per call
            for (const int64_t number : {-1ll, -0x100000000ll, 0x100000000ll, 0x7fffffffll})
            {
                World world;
                seed(world);
                GA2T_CHECK(run(world, number, 100) == 0u);
                GA2T_CHECK(untouched());
            }
            { // every record busy and none both marked and faded below 1.125
                World world;
                seed(world);
                put32(record(0u), 1u);
                put32(record(1u), 2u);
                put32(record(2u), 3u);
                put32(record(2u) + 0xcu, floatBitsOf(1.125f));
                GA2T_CHECK(run(world, 0, 100) == 0u && untouched());
                GA2T_CHECK(get32(record(2u)) == 3u);
            }
            // the last marked record is stopped and taken; the volumes by output mode
            struct Volume
            {
                uint32_t mode;
                float first, second;
                int32_t left, right;
            };
            const Volume volumes[] = {{0u, -0.5f, 0.25f, -500, 250},
                                      {1u, -0.5f, 0.25f, -250, 62},
                                      {2u, -0.5f, 0.25f, -1000, 250},
                                      {2u, 0.25f, -0.5f, 250, -1000}};
            for (const Volume &k : volumes)
            {
                World world;
                seed(world);
                put32(kOutput, k.mode);
                put32(kPan + 8u, floatBitsOf(k.first));
                put32(kPan + 12u, floatBitsOf(k.second));
                for (const uint32_t i : {0u, 2u})
                {
                    put32(record(i), 3u);
                    put32(record(i) + 0xcu, floatBitsOf(0.5f));
                }
                put32(record(2u) + 8u, 0x00000107u);
                GA2T_CHECK(run(world, 3, 1000) == 0u);
                GA2T_CHECK(get32(record(0u)) == 3u && get32(record(0u) + 4u) == 0u);
                GA2T_CHECK(get32(record(2u)) == 0u);
                GA2T_CHECK(get32(record(2u) + 4u) == 3u && get32(record(2u) + 8u) == 0x00000207u);
                GA2T_CHECK(get32(record(2u) + 0x10u) == 1000u && get32(record(2u) + 0x14u) == 1u);
                GA2T_CHECK(static_cast<int32_t>(get32(record(2u) + 0x18u)) == k.left);
                GA2T_CHECK(static_cast<int32_t>(get32(record(2u) + 0x1cu)) == k.right);
                GA2T_CHECK(*mem(kData_Buf_SndVoiceState_t190 + 2u) == 3u); // the stopped voice
                GA2T_CHECK(t185test::printed() == "e|m|");
            }
            { // a free file: an idle record (bit 1 of the mask, table byte 0) plays; the counter wraps to 1
                World world;
                seed(world);
                seedMs215(0u);
                put32(kData_Word_2ce400, 2u);
                *mem(kData_Table_2ce130 + 1u) = 0u;
                put32(record(1u) + 0x2cu, 1u);
                put32(record(1u) + 8u, 0xffffff05u);
                put32(bank + 0x8cu, 0x6666u);
                put32(kData_Word_2cdc60, 0x4321u);
                put64(kData_AxlBss + 0x25c8u, 0x123456789ull);
                GA2T_CHECK(run(world, 0, 100) == 0x00000105u);
                GA2T_CHECK(get32(record(1u)) == 1u && get32(record(1u) + 0x20u) == 0x4321u);
                GA2T_CHECK(get64(record(1u) + 0x40u) == 0x123456789ull);
                GA2T_CHECK(get32(record(0u) + 8u) == 0u);
            }
#if GA2_DISC_IS(EIGOU_1)
            // eigou-1: a pause sends a changed set of group parameters (+0xb0.. against +0xc0..) and ends with +0xa8 clear
            for (const uint64_t pause : {0ull, 0x100000000ull})
            {
                World world;
                seed(world);
                put32(self + 0xb0u, 3u);
                put32(self + 0xb4u, 50u);
                put32(self + 0xb8u, 7u);
                put32(self + 0xbcu, 9u);
                put32(record(0u), 3u);
                inThread215(world, [&] {
                    (void)Common_PlaySoundOnFreeStream_C00652(gptr<void>(self), 0, 100, 1, pause);
                });
                const bool sent = pause != 0u;
                GA2T_CHECK(get32(self + 0xa8u) == 0u);
                GA2T_CHECK(get32(self + 0xc0u) == (sent ? 3u : 0u) && get32(self + 0xc4u) == (sent ? 16383u : 0u));
                GA2T_CHECK(get32(self + 0xc8u) == (sent ? 7u : 0u) && get32(self + 0xccu) == (sent ? 9u : 0u));
            }
#endif
        }

        // Scream command 0x18 (C04306) for a pause, else 0x19 (C04305), with the low half of the record's voice id
        // (+0x2c). The play then finds no file, so this is the only command queued. All discs' listings call these two
        // with lw 0xd4 off the record (eigou-1: off its own record offset, and +0xa8 picks).
        void pauseCommandCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kRecords = 0xd0u;
#else
            constexpr uint32_t kRecords = 0xa8u;
#endif
            const uint32_t self = kSelf215s, bank = self + 8u, chosen = self + kRecords;
            struct Case
            {
                uint64_t pause;
                uint32_t marked, command; // marked: eigou-1's +0xa8 before the call
            };
#if GA2_DISC_IS(EIGOU_1)
            const Case cases[] = {{0u, 0u, 0x19u}, {0u, 1u, 0x18u}};
#else
            const Case cases[] = {{0u, 0u, 0x19u}, {1u, 0u, 0x18u}, {0x100000000ull, 0u, 0x18u}};
#endif
            for (const Case &k : cases)
            {
                World world;
                seedSound215(world);
                seedMs215(3u);
                putText(kData_Str_ErrFmtMs_t162, "e|");
                putText(kData_Str_MsOpenLogical_t198, "o");
                putText(kData_Str_MsOpenedMax_t198, "m|");
                std::memset(mem(self), 0, 0x400u);
                std::memset(mem(kHeader215s), 0, 0x200u);
                put32(bank + 0x94u, kHeader215s);
                put32(bank + 0x9cu, 2u);
                put32(kHeader215s, 0x40u);
                put32(kHeader215s + 4u, (0x4000u << 8) | 1u);
                put32(kHeader215s + 8u, 4u);
                put32(kData_Word_2ce400, 0u);
                put32(chosen, 3u);
                put32(chosen + 0xcu, floatBitsOf(0.5f));
                put32(chosen + 0x24u, 2u);
                put32(chosen + 0x2cu, 0x12345u);
                for (uint32_t i = 1; i < 4u; ++i)
                    put32(chosen + 0x48u * i + 0x2cu, 0x100u);
#if GA2_DISC_IS(EIGOU_1)
                put32(self + 0xa8u, k.marked);
#endif
                put32(kData_Word_SndCmdOffset_t185, 0u);
                put32(kData_Word_SndMaxStreams_t192, 8u);
                std::memset(mem(kData_Buf_SndCmd_t185), 0x11, 0x20u);
                inThread215(world, [&] {
                    (void)Common_PlaySoundOnFreeStream_C00652(gptr<void>(self), 0, 100, 0, k.pause);
                });
                const uint32_t record = kData_Buf_SndCmd_t185;
                // every voice reads as busy, so the marked record is stopped first (C04230: command 5, stream object 2)
                GA2T_CHECK(half(record + 4u) == 5u && half(record + 6u) == 1u && half(record + 8u) == 2u);
                GA2T_CHECK(half(record + 10u) == k.command && half(record + 12u) == 1u);
                GA2T_CHECK(half(record + 14u) == 0x2345u && half(record + 16u) == 0x1111u);
                GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 6u);
                GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
            }
        }

        // ------------------------------------------------------------------------------------------- C00658
        void releaseManagerCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kFirst = 0xf4u;
#else
            constexpr uint32_t kFirst = 0xccu;
#endif
            const auto seed = [](World &world) {
                seedSound215(world);
                seedMs215(3u);
                std::memset(mem(kSelf215s), 0, 0x400u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    const uint32_t stream = kSelf215s + kFirst + 0x48u * i;
                    put32(stream, 0xffffffffu);
                    put32(stream + 8u, 0xffffffffu);
                    put32(stream + 0x14u, 0x40u + i);
                }
            };
            same207(
                seed, [](R5900Context &, PS2Runtime &) { return uint64_t{Game_ReleaseVoiceManager_C00658(gptr<void>(kSelf215s))}; },
                [](R5900Context &, PS2Runtime &) {
                    Common_ActivateAllSlots(gptr<void>(kSelf215s));
                    for (uint32_t i = 0; i < 4u; ++i)
                        (void)Game_ReleaseMsStream_C04443(gptr<void>(kSelf215s + kFirst + 0x48u * i));
                    return uint64_t{C00662(gptr<void>(kSelf215s))};
                },
                __LINE__);
        }

        // ------------------------------------------------------------------------------------------- C01364
        void fadeEventCases()
        {
            constexpr uint32_t kManager = kSelf215s;
            for (const uint64_t event : {4ull, 3ull, 0x100000004ull})
            {
                const auto seed = [](World &world) {
                    seedSound215(world);
                    seedMs215(3u);
                    std::memset(mem(kManager), 0, 0xe000u);
                    put32(kData_Word_BgmManager_t215, kManager);
                };
                same207(
                    seed,
                    [&](R5900Context &, PS2Runtime &) {
                        Game_FadeBgmOnEvent_C01364(1u, 2u, event);
                        return uint64_t{0};
                    },
                    [&](R5900Context &, PS2Runtime &) {
                        if (event == 4u)
                        {
                            // zettai 0x153758 calls 0x128748; mugen-1 0x157678, mugen-2 0x154048, eigou-1 0x159628 and
                            // eigou-2 0x1584e8 call C00705
#if GA2_DISC_IS(ZETTAI)
                            Game_FadeOutBgm_C06709(gptr<void>(kManager), 0.5f);
#else
                            Common_BgmMgrStop_C00705(gptr<void>(kManager), 0.5f);
#endif
                        }
                        return uint64_t{0};
                    },
                    __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------- C04353
        void streamParameterCases()
        {
            const auto seed = [](World &world) {
                seedSound215(world);
                putText(kData_Str_SoundBadModeA_t215, "A|");
                putText(kData_Str_SoundBadModeB_t215, "B|");
            };
            for (const uint64_t mode : {0x7eull, 0x7full, 0x7dull, 0x7bull})
                for (const uint64_t value : {0ull, 5ull, 0x100000000ull})
                    same207(
                        seed,
                        [&](R5900Context &, PS2Runtime &) {
                            return static_cast<uint64_t>(Game_SoundStreamWithParameter_C04353(mode, 2, 0x12345u, value));
                        },
                        [&](R5900Context &, PS2Runtime &) {
                            (void)C04410();
                            const uint32_t parameter = static_cast<uint32_t>(value);
                            if (value != 0u && mode == 0x7eu)
                                (void)Game_SoundCommand31_C04354(parameter);
                            if (value != 0u && mode == 0x7fu)
                                (void)Game_SoundCommandE_C04309(parameter);
                            if (value != 0u && mode == 0x7du)
                                (void)Game_SoundCommand32_C04355(parameter);
                            const int64_t result =
                                Game_SoundCommandStream_C04225(0x12345u, 2, 0u, 0u, 0u, 0u, mode, 0u, 0u);
                            (void)C04409();
                            return static_cast<uint64_t>(result);
                        },
                        __LINE__);
            for (const uint64_t mode : {0x7cull, 0ull, 0x10000007eull})
            {
                World world;
                seed(world);
                int64_t result = 99;
                inThread215(world, [&] { result = Game_SoundStreamWithParameter_C04353(mode, 2, 1u, 5u); });
                GA2T_CHECK(result == -2);
                GA2T_CHECK(printed() == "A|B|");
                GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
            }
        }

        // ------------------------------------------------------------------------------------------- C05022
        void pumpCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kRingAt = 0x88u, kFileAt = 0x8cu;
#else
            constexpr uint32_t kRingAt = 0x84u, kFileAt = 0x88u;
#endif
            const uint32_t base = kData_Obj_PssStream_t215;
            struct Case
            {
                uint32_t flags, remaining, chunk;
                bool reads;
            };
            const Case cases[] = {{0u, 100u, 0x800u, false}, {1u, 0u, 0x800u, false},
                                  {1u, 0x80000000u, 0x800u, false}, {1u, 100u, 0x2000u, false},
                                  {2u, 100u, 0x800u, false}, {3u, 0u, 0x800u, false}, {1u, 0x4000u, 0x1000u, true},
                                  {3u, 0x4000u, 0x800u, true}};
            for (const Case &k : cases)
            {
                const auto seed = [&](World &world) {
                    seedPrinter(world.runtime);
                    std::memset(mem(base), 0, 0x200u);
                    std::memset(mem(kRing215), 0, 0x40u);
                    put32(base + kRingAt, kRing215);
                    put32(kRing215, kData215);
                    put32(kRing215 + 0xcu, 0x1000u);
                    put32(base + kFileAt, 1u);         // a file descriptor's object
                    put32(base + kFileAt + 0x30u, 5u); // not open: the read fails
                    put32(base + 0x190u, k.remaining);
                    put32(base + 0x1b0u, 7u);
                    put32(base + 0x1b8u, k.chunk);
                };
                // with flag bit 1 alone (or nothing to read) the ring is empty, so the demultiplexer is not called
                if ((k.flags & 2u) != 0u && k.reads)
                    continue;
                same207(
                    seed,
                    [&](R5900Context &, PS2Runtime &) {
                        return static_cast<uint64_t>(Game_PumpPssStream_C05022(1u, k.flags));
                    },
                    [&](R5900Context &, PS2Runtime &) {
                        if (!k.reads)
                            return uint64_t{1};
                        const int32_t got = Sce_StreamFileRead_C05116(gptr<void>(base + kFileAt), gptr<void>(kData215),
                                                                      static_cast<int64_t>(k.chunk), 1u);
                        if (got == -1)
                        {
                            put32(base + 0x1b0u, 0u);
                            return uint64_t{0};
                        }
                        Common_RingAdvance(gptr<void>(kRing215), got);
                        put32(base + 0x190u, k.remaining - static_cast<uint32_t>(got));
                        return uint64_t{1};
                    },
                    __LINE__);
            }
        }

        // A small program stream (pack header, a video and an audio PES packet, the end code) in the ring and one handler
        // for both ids: the real demultiplexer runs. Reads go to the CD path with the stream library not started, so
        // sceCdStRead answers 0 sectors. The read's error word and the disc check's error flag are one word: set, the read
        // is -1. With the S command channel busy sceCdStatus answers -1 and the check passes; served, it answers 1 and the
        // check fails.
        constexpr uint32_t kHandler215 = 0x002bfe00u, kDecoder215 = kSelf215s + 0x100u, kTable215s = kSelf215s + 0x200u;
        uint32_t g_demuxCalls215 = 0u;
        void demuxHandler215(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++g_demuxCalls215;
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void pumpStreamCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kRingAt = 0x88u, kFileAt = 0x8cu;
#else
            constexpr uint32_t kRingAt = 0x84u, kFileAt = 0x88u;
#endif
            const uint32_t base = kData_Obj_PssStream_t215;
            static constexpr uint8_t stream[] = {
                0x00, 0x00, 0x01, 0xBA, 0x44, 0x00, 0x04, 0x00, 0x04, 0x01, 0x01, 0x89, 0xC3, 0xF8, // pack
                0x00, 0x00, 0x01, 0xE0, 0x00, 0x0A, 0x80, 0x00, 0x00, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6,
                0x00, 0x00, 0x01, 0xC0, 0x00, 0x08, 0x80, 0x00, 0x00, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4,
                0x00, 0x00, 0x01, 0xB9};
            constexpr uint32_t length = sizeof stream, consumed = length - 4u;
            struct Case
            {
                uint32_t flags, error;
                bool noDisc;
                int32_t result;
                uint32_t calls;
            };
            const Case cases[] = {
                {2u, 0u, false, 1, 2u}, // the demultiplexer alone
                {3u, 0u, false, 1, 2u}, // an empty read, the disc check passes, then the demultiplexer
                {3u, 1u, false, 0, 0u}, // the read returns -1
                {1u, 1u, false, 0, 0u},
                {3u, 0u, true, 0, 0u}, // the disc check fails
            };
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                world.runtime.registerFunction(kHandler215, &demuxHandler215);
                g_demuxCalls215 = 0u;
                std::memset(mem(base), 0, 0x200u);
                std::memset(mem(kRing215), 0, 0x40u);
                std::memset(mem(kData215), 0, 0x100u);
                std::memcpy(mem(kData215), stream, length);
                std::memset(mem(kDecoder215), 0, 0x300u);
                put32(base + kRingAt, kRing215);
                put32(kRing215, kData215);
                put32(kRing215 + 4u, length); // head: the filled part starts at the ring's first byte
                put32(kRing215 + 8u, length);
                put32(kRing215 + 0xcu, 0x100u);
                put32(base + 0x48u, kDecoder215); // the decoder object is at base + 8, its state pointer at +0x40
                put32(kDecoder215 + 0x60u, kTable215s);
                put32(kDecoder215 + 0x64u, 2u);
                for (uint32_t i = 0; i < 2u; ++i)
                {
                    const uint32_t record = kTable215s + 0x20u * i;
                    put64(record, i == 0u ? 0xE000000000ull : 0xC000000000ull);
                    put64(record + 8u, 0xFF00000000ull);
                    put32(record + 0x10u, kHandler215);
                }
                std::memset(mem(kData_Tab_2ee680_t138), 0, 16u);
                put32(base + 0x190u, 1000u);
                put32(base + 0x194u, 1000u);
                put32(base + 0x1b0u, 7u);
                put32(base + 0x1b8u, 0x80u);
                put32(kData_Word_CdStreamInit_t203, 0u);
                put32(kData_Word_CdStreamDebug_t203, 0u);
                put32(kData_Word_CdStreamError_t205, k.error);
                put32(kData_Word_CdVerbose_t173, 0u);
                put32(kData_Word_CdNcmdSema_t107, 1u);
                put32(kData_Word_CdScmdSema_t107, 1u);
                put32(kData_Word_CdRcmdSema_t107, 1u);
                put32(kData_Word_CdScmdSema_t190, static_cast<uint32_t>(world.semaphore(k.noDisc ? 1 : 0)));
                int32_t result = 99;
                if (!k.noDisc)
                    inThread215(world, [&] { result = Game_PumpPssStream_C05022(0u, k.flags); });
                else
                {
                    put32(kData_Word_SifRpcInitialized_t187, 1u);
                    put32(kData_Word_CdScmdBound_t190, 0u);
                    put32(kData_Word_CdBusy_t173, 0u);
                    put32(kData_Word_CdDebug_t190, 0u);
                    put32(kData_Word_CdDebug_t192, 0u);
                    std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x30u);
                    seedPackets(4u);
                    seedClient(kData_Sif_ClientCdStatus_t195);
                    const int turns = served(
                        world, kData_Sif_ClientCdStatus_t195,
                        [&](R5900Context &c, PS2Runtime &) {
                            readOnly207();
                            c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                            set(c, 29u, kSp);
                            set(c, 28u, kGp207[GA2_DISC]);
                            ::ga2::g_env.ctx = &c;
                            result = Game_PumpPssStream_C05022(0u, k.flags);
                        },
                        [&](int) { put32(kData_Buf_CdReadyReceive_t192, 1u); });
                    GA2T_CHECK(turns == 1);
                }
                const bool demuxed = k.calls != 0u;
                GA2T_CHECK(result == k.result);
                GA2T_CHECK(g_demuxCalls215 == k.calls);
                GA2T_CHECK(get32(base + 0x1b0u) == (k.error != 0u ? 0u : 7u));
                GA2T_CHECK(get32(base + 0x190u) == 1000u);
                GA2T_CHECK(get32(base + 0x194u) == (demuxed ? 1000u - consumed : 1000u));
                GA2T_CHECK(get32(kRing215 + 8u) == (demuxed ? length - consumed : length));
                GA2T_CHECK(get32(kRing215 + 4u) == length);
            }
        }

        // ------------------------------------------------------------------------------------------- C05113
        void closeSourceCases()
        {
            constexpr uint32_t kSource = kSelf215s;
            for (const uint32_t kind : {0u, 1u})
                for (const uint32_t suppress : {0u, 1u})
                {
                    const auto seed = [&](World &world) {
                        seedPrinter(world.runtime);
                        put32(kData_Word_SifRpcInitialized_t187, 1u);
                        put32(kData_Word_CdNcmdSema_t107, 1u);
                        put32(kData_Word_CdNcmdSema_t190, static_cast<uint32_t>(world.semaphore(0))); // busy
                        put32(kData_Word_CdVerbose_t173, 0u);
                        put32(kData_Word_PadRpcReady_t186, 1u);
                        seedPackets(0u);
                        seedClient(kData_Sif_ClientWord_t186);
                        put32(kData_Buf_RpcWordSend_t186, 0x55u);
#if GA2_DISC_IS(EIGOU_1)
                        put32(kData_Word_StreamStopSuppress_t215, suppress);
#endif
                        std::memset(mem(kSource), 0, 0x40u);
                        put32(kSource, kind);
                        put32(kSource + 0x2cu, 0x99u);
                        put32(kSource + 0x30u, 5u);
                    };
                    same207(
                        seed,
                        [](R5900Context &, PS2Runtime &) {
                            return static_cast<uint64_t>(Game_CloseSoundSource_C05113(gptr<void>(kSource)));
                        },
                        [&](R5900Context &, PS2Runtime &) {
                            if (kind == 0u)
                            {
                                (void)Game_CdStreamStop_C05228();
                                (void)sceCdStStop();
                                bool send = true;
#if GA2_DISC_IS(EIGOU_1)
                                send = suppress == 0u;
#endif
                                if (send)
                                    (void)Sce_RpcCallWordForward_C05931(0x99u);
                            }
                            else
                                (void)sceClose(5u);
                            return uint64_t{1};
                        },
                        __LINE__);
                }
        }

        // ----------------------------------------------------------------------------------- C06698 / C00686
        void startBgmCases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kObj = 0x7810u, kEntries = 0x3c0cu;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kObj = 0x8350u, kEntries = 0x41acu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kObj = 0xd850u, kEntries = 0x6c2cu;
#else
            constexpr uint32_t kObj = 0xab50u, kEntries = 0x55acu;
#endif
            constexpr uint32_t self = kSelf215s, kBlock = 0x800u, kInfoHeader = kHeader215s + 0x100u;
            struct Case
            {
                int32_t index;
                uint32_t whole;
                uint64_t once;
                float fade;
                uint32_t kind;
            };
            const Case cases[] = {{0, 0u, 0u, 0.0f, 0u}, {1, 1u, 1u, 2.0f, 0u},
                                  {1, 0u, 0x100000000ull, -1.0f, 1u}, {0, 1u, 0u, 0.0f, 2u}};
            for (const Case &k : cases)
            {
                const uint32_t offset = static_cast<uint32_t>(k.index) * 0xa0u, info = self + offset + 0xcu,
                               entry = self + offset + kEntries;
                const uint32_t left = 0x1235u, right = 0xfffffcffu; // -769: the halves round towards zero
                const auto seed = [&](World &world) {
                    seedSound215(world);
                    seedMs215(0u);
                    std::memset(mem(self), 0, 0xe000u);
                    put32(self, k.whole);
                    put32(self + kObj, 2u);
                    put32(self + kObj + 4u, 4u * kBlock);
                    put32(self + kObj + 8u, 0x100u);
                    put32(self + kObj + 0x18u, 7u);
                    put32(self + kObj + 0x20u, 0x200u);
                    put32(self + kObj + 0x24u, 0x77u);
                    for (const uint32_t at : {info, entry})
                    {
                        put32(at + 4u, 0x1234u);
                        put32(at + 0x84u, 0x4444u);
                        put32(at + 0x88u, 0x5555u);
                        put32(at + 0x8cu, 0x6666u);
                        put32(at + 0x90u, 0x7777u);
                        put32(at + 0x94u, kInfoHeader);
                        put32(at + 0x9cu, at == info ? 2u : k.kind);
                    }
                    put32(kInfoHeader, 0x40u);
                    put32(kInfoHeader + 4u, (0x4000u << 8) | 1u);
                    put32(kInfoHeader + 8u, 2u);
                    put32(kInfoHeader + 0xcu, 48000u);
                    put32(kInfoHeader + 0x10u, kBlock);
                    put32(kData_Word_SndMaxStreams_t192, 8u);
                    put32(kData_Tbl_SndOrigSize_t192 + 8u, 0x10000u);
                    put32(kData_Word_2cdc60, 0x4321u);
                    put64(kData_AxlBss + 0x25c8u, 0x123456789ull);
                };
                const auto native = [&](R5900Context &, PS2Runtime &) {
#if GA2_DISC_IS(ZETTAI)
                    return Game_StartBgmEntry_C06698(gptr<void>(self), k.index, left, right, k.once, k.fade);
#else
                    return Game_StartBgmEntry_C00686(gptr<void>(self), k.index, left, right, k.once, k.fade);
#endif
                };
                const auto model = [&](R5900Context &, PS2Runtime &) {
                    const uint32_t o = self + kObj;
                    (void)Game_CloseBgmStream_C00694(gptr<void>(self));
                    if (0.0f < k.fade)
                    {
                        put32(o + 0x48u, left);
                        put32(o + 0x4cu, right);
                        put32(o + 0x6cu, 0u);
                        put32(o + 0x70u, floatBitsOf(k.fade));
                        put32(o + 0x68u, 2u);
                        for (const uint32_t at : {0x38u, 0x3cu, 0x40u, 0x44u})
                            put32(o + at, 0u);
                    }
                    else
                    {
                        for (const uint32_t at : {0x38u, 0x40u, 0x48u})
                            put32(o + at, left);
                        for (const uint32_t at : {0x3cu, 0x44u, 0x4cu})
                            put32(o + at, right);
                        for (const uint32_t at : {0x68u, 0x6cu, 0x70u})
                            put32(o + at, 0u);
                    }
                    (void)Game_PlayStereoStream_C04430(gptr<void>(o), gptr<void>(info), get32(o + 0x38u),
                                                       get32(o + 0x3cu), 0x10000u, k.once);
                    const uint32_t firstId = get32(o + 8u), secondId = get32(o + 0x20u);
                    const int32_t l = static_cast<int32_t>(get32(o + 0x38u)), r = static_cast<int32_t>(get32(o + 0x3cu));
                    if (k.whole != 0u)
                    {
                        (void)Game_SoundSetVoicePair_C04228(firstId, static_cast<int16_t>(l), 0);
                        (void)Game_SoundSetVoicePair_C04228(secondId, 0, static_cast<int16_t>(r));
                    }
                    else
                    {
                        (void)Game_SoundSetVoicePair_C04228(firstId, static_cast<int16_t>(l / 2), 0);
                        (void)Game_SoundSetVoicePair_C04228(secondId, static_cast<int16_t>(r / 2), 0);
                    }
#if GA2_DISC_IS(EIGOU_1)
                    (void)C04305(get32(o + 8u));
#endif
                    if (k.kind == 2u)
                    {
                        const int32_t file = Game_SoundOpenLogicalFile_C04421(gptr<uint32_t>(entry));
                        const uint32_t id = AxlMsFileGetFileId(static_cast<uint32_t>(file));
                        put32(o - 4u, static_cast<uint32_t>(file));
                        (void)Game_SoundCommand29_C04250(id, 0x6666u, 0x7777u);
                        (void)C04264(static_cast<int64_t>(static_cast<int32_t>(get32(o))), sx207(id), 1u);
                        (void)Sound_GetMIHInfo_C04253(gptr<void>(kInfoHeader), gptr<void>(kScratch207), 0u);
                        (void)C04255(static_cast<int64_t>(static_cast<int32_t>(get32(o))),
                                     sx207(get32(kScratch207 + 0x1cu)));
                    }
                    put32(o + 0x30u, static_cast<uint32_t>(k.index));
                    put32(o + 0x54u, 0xffffffffu);
                    put32(o + 0x34u, 0u);
                    put32(o + 0x50u, 0x4321u);
                    put32(o + 0x80u, 0u);
                    put64(o + 0x78u, 0x123456789ull);
                    return uint64_t{0x123456789ull};
                };
                same207(seed, native, model, __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------- C04413
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kSoundEntry215 = 0x00215a38u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kSoundEntry215 = 0x0022f268u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSoundEntry215 = 0x002174e8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSoundEntry215 = 0x0023bf68u;
#else
        constexpr uint32_t kSoundEntry215 = 0x002302d8u;
#endif
        void soundThread215(uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = 0u; }

        void msInitCases()
        {
            struct Case
            {
                int64_t count, master;
                int32_t mode;
                uint32_t first, second;
            };
            const Case cases[] = {{2, 10, 0, 0x3ffu, 0u}, {0, 30, 1, 0x00ffffffu, 0x3fu},
                                  {3, 24, 2, 0x00ffffffu, 0u}};
            for (const Case &k : cases)
            {
                constexpr uint32_t entries = kStreams215 + 0x1000u;
                const uint32_t client = kData_Obj_SndRpcClient_t185, system = kData_Obj_MsSystem_t215;
                const auto run = [&](bool native, std::vector<uint8_t> &image) {
                    World world;
                    readOnly207();
                    seedSound215(world);
                    seedPackets(4u);
                    put32(kData_Word_SifRpcInitialized_t187, 1u);
                    world.runtime.registerFunction(kSoundEntry215, &soundThread215);
                    std::memset(mem(entries), 0x66, 0x400u);
                    bool done = false;
                    const auto body = [&](R5900Context &c, PS2Runtime &) {
                        set(c, 29u, kSp);
                        set(c, 28u, kGp207[GA2_DISC]);
                        ::ga2::g_env.ctx = &c;
                        if (native)
                            (void)AxlMsInit(k.count, gptr<void>(entries), 0x11u, 0x22u, k.master, 0x33u, 0x44u, 100u,
                                            k.mode);
                        else
                        {
                            (void)Game_SoundInitCommands_C04223();
                            (void)Common_ResetSoundState_C04312();
                            if (k.mode == 1 || k.mode == 2)
                                (void)C04317(static_cast<uint32_t>(k.mode));
                            (void)Game_SoundCommandC_C04232(0u, static_cast<uint32_t>(k.count), 0u);
                            (void)C04317(5u);
                            (void)Game_SoundCommand72_C04300(k.first, k.second);
                            (void)C04234(static_cast<uint64_t>(k.count));
                            if (Game_StartSoundThread_C04274(100u, kData_Buf_SoundThreadStack_t215, 0x8000u) == 0)
                            {
                                (void)Game_SoundSetMode_C04276(1u);
                                (void)Game_SoundSetMode_C04276(4u);
                            }
                            (void)Game_SoundFlushIOPCommand_C04241(0u);
                            put32(system + 0x10u, 0x22u);
                            put32(system + 0x14u, static_cast<uint32_t>(k.master));
                            put32(system + 0x1cu, 0x44u);
                            put32(system + 0x20u, 0x33u);
                            put32(system + 0x1d0u, 0xffffffffu);
                            put32(system + 0x1b0u, 0u);
                            put64(system, 0u);
                            put64(system + 8u, 0u);
                            put32(system + 0x18u, 0x33u);
                            put32(system + 0x1a8u, entries);
                            put32(system + 0x1acu, static_cast<uint32_t>(k.count));
                            put32(system + 0x1ccu, 0xffffffffu);
                            for (uint32_t i = 0; i < static_cast<uint32_t>(k.count); ++i)
                            {
                                const uint32_t record = entries + 0xb8u * i;
                                put32(record + 0x84u, i | 0x10000u);
                                for (const uint32_t at : {0x80u, 0xacu, 0xb0u, 0xb4u})
                                    put32(record + at, 0u);
                            }
                            (void)Game_OpenStreamSlot_C04417(gptr<void>(system + 0x1b4u), 0x11u, 0u);
                            AxlMsAudioInit();
                            (void)Game_SoundFlushIOPCommand_C04241(0u);
                        }
                        done = true;
                    };
                    // The simulated IOP: every send sleeps on the client's semaphore (mode 0), so each one is a turn here.
                    // The bind gets a server; a call also gets what the RPC's end function (not native) would do, clearing
                    // the flag C04241 waits on before its next send.
                    const int turns = served(world, client, body, [&](int turn) {
                        const uint32_t packet = get32(client);
                        if (turn == 0)
                        {
                            GA2T_CHECK(get32(packet + 0x20u) == 0x12345u);
                            put32(client + 0x24u, 0x11223344u);
                        }
                        else
                        {
                            GA2T_CHECK(get32(packet + 0x20u) == 0u);
                            GA2T_CHECK(get32(kData_Word_SndRpcSent_t185) == 1u);
                            put32(kData_Word_SndRpcSent_t185, 0u);
                        }
                        freePackets();
                    });
                    GA2T_CHECK(turns == 3); // the bind and the two flushes
                    GA2T_CHECK(done);
                    image.assign(mem(0u), mem(0u) + 0x2000000u);
                    std::memset(image.data() + kSp - 0x3000u, 0, 0x3100u);
                };
                std::vector<uint8_t> got, want;
                run(true, got);
                run(false, want);
                size_t i = 0;
                while (i < got.size() && got[i] == want[i])
                    ++i;
                if (i != got.size())
                    std::fprintf(stderr, "t215 AxlMsInit: first difference at %zx\n", i);
                GA2T_CHECK(i == got.size());
            }
        }
    }

    int runW215Small()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        startVoiceCases();
        releaseVoiceCases();
        playFreeCases();
        pauseCommandCases();
        releaseManagerCases();
        fadeEventCases();
        streamParameterCases();
        pumpCases();
        pumpStreamCases();
        closeSourceCases();
        startBgmCases();
        msInitCases();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW215Small);
}
GA2_END_DISC_NS
