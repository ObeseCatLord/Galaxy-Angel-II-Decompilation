// t206: the Scream command wrappers (C05389, C05390, C05396, C05392, C05408), the sound thread start (C04274), the
// music stream release, close, fade-out and play (C04443, C00694, C06709, C04430). Expected values come from the
// listings; the queue fixture follows w_t200_sdk_tests.cpp.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t162.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t206.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kSend206 = 0x00622000u, kSendB206 = 0x00624000u, kRecords206a = 0x00626000u,
                           kRecords206b = 0x00627000u, kSelfS = 0x00a00000u, kInfoS = 0x00a20000u,
                           kHeaderS = 0x00a21000u, kEntriesMs = 0x00a22000u;

        void readOnlyS()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        // The command queue and its client, idle; printf to a string stream.
        void seedSoundS(World &world)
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

        // Runs `body` as a guest thread with the context installed.
        template <class Body>
        void inThread(World &world, Body body)
        {
            onThread(world, [&](R5900Context &c, PS2Runtime &) {
                readOnlyS();
                ::ga2::g_env.ctx = &c;
                    set(c, 29u, kSp);
                body(c);
            });
        }

        std::vector<uint8_t> imageS()
        {
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kSp - 0x2000u, 0, 0x2100u); // the dead stack
            return out;
        }

        // ------------------------------------------------------------------- C05389, C05390, C05396, C05392, C05408
        void seedScreamS(World &world)
        {
            t185test::seedStdout();
            seedPrinter(world.runtime);
            seedPackets(4u);
            seedClient(kData_Sif_ClientScream_t200);
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, kSend206);
            put32(kData_Ptr_ScreamSend_t200 + 4u, kSendB206);
            std::memset(mem(kSend206), 0xcc, 0x1200u);
            std::memset(mem(kSendB206), 0xcc, 0x1200u);
            std::memset(mem(kRecords206a), 0xcc, 0x100u);
            put32(kSend206, 3u);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0x800u);
            put32(kData_Ptr_ScreamRecords_t200, kRecords206a);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecords206b);
            put32(kData_Word_ScreamHold_t200, 1u); // held: the command is queued
            put32(kData_Word_ScreamPending_t200, 0u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
        }

        void screamCases()
        {
            struct Case
            {
                int which;
                uint32_t command;
                std::vector<uint32_t> words;
                uint64_t callback, userData;
            };
            const Case cases[] = {
                {0, 5u, {}, 0u, 0u},
                {1, 4u, {0x01020304u}, 0u, 0u},
                {2, 8u, {0x89abcdefu}, 0u, 0u},
                {3, 6u, {0x11111111u, 0x22222222u}, 0u, 0u},
                {4, 0xdu, {0xa0a0a0a0u, 0xa1a1a1a1u, 0xa2a2a2a2u, 0xa3a3a3a3u, 0xb0b0b0b0u, 0xb1b1b1b1u},
                 0x002bfd00u, 0x123456789abcdef0ull},
            };
            for (const Case &k : cases)
            {
                World world;
                seedScreamS(world);
                inThread(world, [&](R5900Context &) {
                    switch (k.which)
                    {
                    case 0: (void)Sce_ScreamCommand5_C05389(); break;
                    case 1: (void)Sce_ScreamCommand4_C05390(k.words[0]); break;
                    case 2: (void)Sce_ScreamCommand8_C05396(k.words[0]); break;
                    case 3: (void)Sce_ScreamCommand6_C05392(k.words[0], k.words[1]); break;
                    default:
                        (void)Sce_ScreamCommandD_C05408(k.words[0], k.words[1], k.words[2], k.words[3], k.words[4],
                                                        k.words[5], k.callback, k.userData);
                        break;
                    }
                });
                const uint32_t size = 4u * static_cast<uint32_t>(k.words.size());
                const uint32_t at = kSend206 + 0x1000u - 0x800u;
                GA2T_CHECK(half(at) == k.command && half(at + 2u) == size);
                for (uint32_t i = 0; i < k.words.size(); ++i)
                    GA2T_CHECK(get32(at + 4u + 4u * i) == k.words[i]);
                GA2T_CHECK(*mem(at + 4u + size) == 0xccu);
                GA2T_CHECK(get32(kSend206) == 4u);
                GA2T_CHECK(get32(kData_Word_ScreamFree_t200) == 0x800u - (size + 4u));
                GA2T_CHECK(get32(kRecords206a + 0x30u) == static_cast<uint32_t>(k.callback));
                GA2T_CHECK(get64(kRecords206a + 0x38u) == k.userData);
            }
        }

        // ------------------------------------------------------------------------------------------- C04274
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kEntry206 = 0x00215a38u, kGp206 = 0x004ee3f0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kEntry206 = 0x0022f268u, kGp206 = 0x0050bf70u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kEntry206 = 0x002174e8u, kGp206 = 0x004f0070u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEntry206 = 0x0023bf68u, kGp206 = 0x0051a7f0u;
#else
        constexpr uint32_t kEntry206 = 0x002302d8u, kGp206 = 0x0050d3f0u;
#endif
        void soundThread206(uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = 0u; }

        void threadStartCases()
        {
            struct Case
            {
                uint32_t priority, guard;
                int16_t verbose;
            };
            const Case cases[] = {{100u, 0xffffffffu, 0}, {100u, 7u, 1}, {100u, 0xffffffffu, 1}, {100u, 0x51u, 0},
                                  {200u, 0xffffffffu, 0}};
            for (const Case &k : cases)
            {
                World world;
                seedSoundS(world);
                world.runtime.registerFunction(kEntry206, &soundThread206);
                const bool fails = k.priority > 127u;
                putText(kData_Str_SndAlready_t206, "already|");
                putText(kData_Str_SndAlreadyId_t206, "id=%d|");
                putText(kData_Str_SndAlreadyEnd_t206, "end|");
                putText(kData_Str_SndRingA_t206, "a|");
                putText(kData_Str_SndRingB_t206, "b|");
                putText(kData_Str_SndNoThreadA_t206, "no|");
                putText(kData_Str_SndNoThreadB_t206, "thread|");
                put32(kData_Word_SndGuard_t206, k.guard);
                putHalf(kData_Half_SndMode_t206, static_cast<uint32_t>(k.verbose));
                put32(kData_Word_SndRingIndex_t206, 5u);
                put32(kData_Word_SndCmdOffset_t185, 0u);
                std::memset(mem(kData_Buf_SndCmd_t185), 0x11, 0x20u);
                std::memset(mem(kData_Buf_SndRing_t206), 0xee, 0x20u);
                put32(kData_Buf_SndThreadState_t206 + 0x14u, 9u);
                put32(kData_Buf_SndThreadState_t206 + 0x18u, 9u);
                int32_t result = 1234;
                inThread(world, [&](R5900Context &) {
                    result = Game_StartSoundThread_C04274(k.priority, 0x00a30000u, 0x4000u);
                });
                GA2T_CHECK(result == (fails ? -1 : 0));
                GA2T_CHECK(get32(kData_Word_SndStack_t206) == 0x00a30000u);
                const int32_t id = static_cast<int32_t>(get32(kData_Word_SndStack_t206 + 4u));
                GA2T_CHECK(fails ? id <= 0 : id > 0);
                const uint32_t param = kSp - 0x40u;
                GA2T_CHECK(get32(param + 4u) == kEntry206 && get32(param + 8u) == 0x00a30000u);
                GA2T_CHECK(get32(param + 0xcu) == 0x4000u && get32(param + 0x10u) == kGp206);
                GA2T_CHECK(get32(param + 0x14u) == k.priority);
                GA2T_CHECK(get32(kData_Buf_SndThreadState_t206 + 0x14u) == (fails ? 0u : 1u));
                GA2T_CHECK(get32(kData_Buf_SndThreadState_t206 + 0x18u) == (fails ? 9u : 0u));
                const std::string text = printed();
                if (fails)
                {
                    GA2T_CHECK(text == "no|thread|");
                    GA2T_CHECK(get32(kData_Word_SndGuard_t206) == k.guard);
                    continue;
                }
                const bool first = k.guard == 0xffffffffu;
                std::string want = first ? "" : "already|id=" + std::to_string(k.guard) + "|end|";
                if (k.verbose == 1)
                    want += "a|b|a|b|";
                GA2T_CHECK(text == want);
                // StartCommand(0x51) unless one is pending, two zero halfwords (or two lines), then EndCommand: the pending
                // command with its halfwords goes to the command buffer and the pending word is -1 again
                const uint32_t command = first ? 0x51u : k.guard;
                const uint32_t queued = first ? 0u : 5u;
                const uint32_t total = queued + (k.verbose == 1 ? 0u : 2u);
                const uint32_t record = kData_Buf_SndCmd_t185;
                GA2T_CHECK(half(record + 4u) == command && half(record + 6u) == total);
                for (uint32_t i = 0; i < total; ++i)
                    GA2T_CHECK(half(record + 8u + 2u * i) == (i < queued ? 0xeeeeu : 0u));
                GA2T_CHECK(half(record + 8u + 2u * total) == 0x1111u);
                GA2T_CHECK(get32(kData_Word_SndGuard_t206) == 0xffffffffu);
                GA2T_CHECK(get32(kData_Word_SndRingIndex_t206) == 0u);
                GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == total + 2u);
            }
        }

        // The music stream state: the file table (entry 0) and the slot mask.
        void seedMsS(uint32_t handle, uint32_t mode)
        {
            std::memset(mem(kData_MsState_t200), 0, 0x200u);
            std::memset(mem(kEntriesMs), 0, 0x200u);
            put32(kData_MsState_t200 + 0x1a8u, kEntriesMs);
            put32(kData_MsState_t200 + 0x1acu, 1u);
            put32(kEntriesMs + 0x84u, handle);
            put32(kEntriesMs + 0x80u, mode);
        }

        // ------------------------------------------------------------------------------------------- C04443
        void releaseCases()
        {
            struct Case
            {
                int32_t stream, slot;
                uint32_t file;
            };
            const Case cases[] = {{-1, -1, 0u}, {-1, 2, 0u},  {3, -1, 0u},      {3, 2, 0x20000u},
                                  {8, -1, 0u},  {40, -1, 0u}, {0x40, 2, 0x20000u}};
            for (const Case &k : cases)
            {
                World world;
                seedSoundS(world);
                seedMsS(0x20000u, 3u);
                put32(kData_Table_MsSlotMask_t206, 0xffffffffu);
                put32(kData_Table_MsSlotMask_t206 + 4u, 0xffffffffu);
                put32(kData_Table_MsSlotMask_t206 + 0x10u, 8u);
                std::memset(mem(kSelfS), 0x33, 0x20u);
                put32(kSelfS, static_cast<uint32_t>(k.stream));
                put32(kSelfS + 8u, static_cast<uint32_t>(k.slot));
                put32(kSelfS + 0x14u, k.file);
                uint32_t result = 99u;
                inThread(world, [&](R5900Context &) { result = Game_ReleaseMsStream_C04443(gptr<void>(kSelfS)); });
                GA2T_CHECK(result == (k.stream < 0 ? 0u : 1u));
                GA2T_CHECK(get32(kSelfS + 0xcu) == (k.slot >= 0 ? 0u : 0x33333333u));
                GA2T_CHECK(get32(kSelfS + 0x10u) == (k.slot >= 0 ? 0u : 0x33333333u));
                GA2T_CHECK(get32(kSelfS + 0x14u) == 0u);
                GA2T_CHECK(get32(kEntriesMs + 0x80u) == (k.file != 0u ? 0u : 3u)); // the file was closed
                GA2T_CHECK(get32(kSelfS + 4u) == (k.stream < 0 ? 0x33333333u : 0u));
                GA2T_CHECK(get32(kSelfS) == (k.stream < 0 ? static_cast<uint32_t>(k.stream) : 0xffffffffu));
                const uint64_t mask = k.stream >= 0 && k.stream < 8 ? ~(1ull << k.stream) : ~0ull;
                GA2T_CHECK(get64(kData_Table_MsSlotMask_t206) == mask);
            }
        }

        // ------------------------------------------------------------------------------------------- C00694
        void closeCases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kStream = 0x780cu;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kStream = 0x834cu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kStream = 0xd84cu;
#else
            constexpr uint32_t kStream = 0xab4cu;
#endif
            for (const uint32_t handle : {0u, 0x20000u, 0x30000u})
            {
                World world;
                seedSoundS(world);
                seedMsS(0x20000u, 3u);
                std::memset(mem(kSelfS + kStream - 0x10u), 0x44, 0x20u);
                put32(kSelfS + kStream, handle);
                int32_t result = 99;
                inThread(world, [&](R5900Context &) { result = Game_CloseBgmStream_C00694(gptr<void>(kSelfS)); });
                GA2T_CHECK(result == (handle == 0x20000u ? 1 : 0));
                GA2T_CHECK(get32(kSelfS + kStream) == 0u);
                GA2T_CHECK(get32(kSelfS + kStream - 4u) == 0x44444444u && get32(kSelfS + kStream + 4u) == 0x44444444u);
                GA2T_CHECK(get32(kEntriesMs + 0x80u) == (handle == 0x20000u ? 0u : 3u));
            }
        }

#if GA2_DISC_IS(ZETTAI)
        // ------------------------------------------------------------------------------------------- C06709
        void fadeOutCases()
        {
            struct Case
            {
                uint32_t busy, flags;
                float value;
                uint32_t stream;
                int voice;
            };
            const Case cases[] = {
                {0u, 0u, 2.5f, 0u, 5},  {0u, 2u, 1.0f, 0u, 5},       {0u, 1u, 2.5f, 0x20000u, 5},
                {0u, 4u, 2.5f, 0u, 5},  {1u, 0u, 2.5f, 0x20000u, 5}, {0u, 0u, 0.0f, 0x20000u, 5},
                {0u, 1u, -1.0f, 0u, 6}, {0u, 5u, 2.5f, 0u, -1},
            };
            for (const Case &k : cases)
            {
                World world;
                seedSoundS(world);
                seedMsS(0x20000u, 3u);
                std::memset(mem(kSelfS + 0x7800u), 0x55, 0xa0u);
                put32(kSelfS + 0x780cu, k.stream);
                put32(kSelfS + 0x7810u, static_cast<uint32_t>(k.voice));
                put32(kSelfS + 0x7844u, k.busy);
                put32(kSelfS + 0x7848u, 0x1111u);
                put32(kSelfS + 0x784cu, 0x2222u);
                put32(kSelfS + 0x7878u, k.flags);
                std::memset(mem(kData_Buf_SndVoiceState_t190), 0, 0x40u);
                std::vector<uint32_t> want(0x28u);
                for (uint32_t i = 0; i < want.size(); ++i)
                    want[i] = get32(kSelfS + 0x7800u + 4u * i);
                const auto word = [&](uint32_t at) -> uint32_t & { return want[(at - 0x7800u) / 4u]; };
                word(0x7864u) = 0xffffffffu;
                const bool fade = k.busy == 0u && (k.flags & 4u) == 0u && k.value > 0.0f;
                if (fade && (k.flags & 1u) == 0u)
                {
                    word(0x787cu) = 0u;
                    word(0x7880u) = floatBitsOf(k.value);
                    word(0x7878u) = 1u;
                    word(0x7850u) = 0x1111u;
                    word(0x7854u) = 0x2222u;
                    word(0x7858u) = 0u;
                    word(0x785cu) = 0u;
                }
                else if (!fade)
                {
                    word(0x7840u) = 0xffffffffu;
                    word(0x7878u) = 0u;
                    word(0x7844u) = 0u;
                    word(0x780cu) = 0u;
                }
                inThread(world, [&](R5900Context &) { Game_FadeOutBgm_C06709(gptr<void>(kSelfS), k.value); });
                for (uint32_t i = 0; i < want.size(); ++i)
                    GA2T_CHECK(get32(kSelfS + 0x7800u + 4u * i) == want[i]);
                GA2T_CHECK(*mem(kData_Buf_SndVoiceState_t190 + 5u) == (!fade && k.voice == 5 ? 3u : 0u));
                GA2T_CHECK(*mem(kData_Buf_SndVoiceState_t190 + 6u) == (!fade && k.voice == 6 ? 3u : 0u));
                GA2T_CHECK(get32(kEntriesMs + 0x80u) == (!fade && k.stream != 0u ? 0u : 3u));
            }
        }
#endif

        // ------------------------------------------------------------------------------------------- C04430
        void playCases()
        {
            constexpr uint32_t kRate = 48000u, kBlock = 0x800u, kScratch = 0x00a23000u;
            for (const uint64_t once : {0ull, 1ull, 0x100000000ull})
                for (const uint32_t old : {0u, 0x20000u})
                {
                    std::vector<uint8_t> images[2];
                    for (int model = 0; model < 2; ++model)
                    {
                        World world;
                        seedSoundS(world);
                        seedMsS(0x20000u, old != 0u ? 3u : 0u);
                        std::memset(mem(kSelfS), 0, 0x40u);
                        put32(kSelfS, 2u);                  // the stream
                        put32(kSelfS + 4u, 4u * kBlock);    // its buffer: just enough
                        put32(kSelfS + 8u, 0x100u);         // voice bits
                        put32(kSelfS + 0x14u, old);
                        put32(kSelfS + 0x18u, 7u);          // the channel block
                        put32(kSelfS + 0x20u, 0x200u);
                        put32(kSelfS + 0x24u, 0x77u);
                        std::memset(mem(kInfoS), 0, 0x100u);
                        put32(kInfoS + 4u, 0x1234u);
                        put32(kInfoS + 0x84u, 0x4444u);
                        put32(kInfoS + 0x88u, 0x5555u);
                        put32(kInfoS + 0x8cu, 0x6666u);
                        put32(kInfoS + 0x90u, 0x7777u);
                        put32(kInfoS + 0x94u, kHeaderS);
                        put32(kInfoS + 0x9cu, 2u);
                        put32(kHeaderS, 0x40u);
                        put32(kHeaderS + 4u, (0x4000u << 8) | 1u);
                        put32(kHeaderS + 8u, 2u);
                        put32(kHeaderS + 0xcu, kRate);
                        put32(kHeaderS + 0x10u, kBlock);
                        put32(kData_Word_SndMaxStreams_t192, 8u);
                        put32(kData_Tbl_SndOrigSize_t192 + 8u, 0x10000u);
                        int32_t result = 99;
                        inThread(world, [&](R5900Context &) {
                            if (model == 0)
                            {
                                result = Game_PlayStereoStream_C04430(gptr<void>(kSelfS), gptr<void>(kInfoS), 0x123u, 0x456u,
                                                                      0x1000u, once);
                                return;
                            }
                            (void)Sound_GetMIHInfo_C04253(gptr<void>(kHeaderS), gptr<void>(kScratch), 0u);
                            std::memset(mem(kScratch), 0, 0x40u);
                            if (old != 0u)
                                (void)AxlMsFileClose(old);
                            const uint32_t stream =
                                static_cast<uint32_t>(Game_SoundOpenLogicalFile_C04421(gptr<uint32_t>(kInfoS)));
                            put32(kSelfS + 0x14u, stream);
                            const uint32_t id = (stream & 0xffffu) | 0x10000000u;
                            const int32_t rate = Common_ShiftedDiv48000(static_cast<int32_t>(kRate));
                            (void)Game_SoundCommand29_C04250(id, 0x6666u, 0x7777u);
                            (void)Game_SoundResizeStreamBuffer_C04237(2, 4u * kBlock);
                            (void)Game_SoundCommandStream_C04225(id, 2, 0x1100u, 0x123u, 0u, static_cast<uint32_t>(rate),
                                                                 once == 0u ? 1u : 0u, 0u, 0u);
                            (void)Game_SoundCommand2B_C04251(2, 0u, kBlock);
                            (void)Game_SoundCommand2C_C04252(7, 2u, 0x1200u, 1u, 0u, 0x456u, 0x77u);
                            (void)Game_SoundCommand63_C04254(2, 0x4000);
                            result = 1;
                        });
                        GA2T_CHECK(result == 1);
                        GA2T_CHECK(t185test::printed().empty());
                        images[model] = imageS();
                    }
                    GA2T_CHECK(images[0] == images[1]);
                }
        }
    }

    int runW206Sound()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        screamCases();
        threadStartCases();
        releaseCases();
        closeCases();
#if GA2_DISC_IS(ZETTAI)
        fadeOutCases();
#endif
        playCases();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW206Sound);
}
GA2_END_DISC_NS
