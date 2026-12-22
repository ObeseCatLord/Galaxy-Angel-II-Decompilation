// t204 tests: the bare sound commands, the sound stream object, the panel retirement and the CD stream stop. Expected
// values from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t204.h"
#include "w_t194_support.h"

#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace sound204
    {
        using namespace t194test;

        constexpr uint32_t kSelf = 0x00600000u, kEntries = 0x00610000u, kRecords = 0x00620000u, kServerAddr = 0x00020000u,
                           kCommand = 0x00030000u;

        void seedRpc(std::initializer_list<uint32_t> clients)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries), 0, 0x1000u);
            put32(table, 7u);
            put32(table + 4u, kEntries);
            put32(table + 8u, 64u);
            put32(kData_Word_SifCmdData_t157, kCommand);
            for (const uint32_t client : clients)
            {
                std::memset(mem(client), 0, 0x40u);
                put32(client + 0x14u, kServerAddr);
                put32(client + 0x24u, 0x11223344u);
            }
        }

        struct Call
        {
            uint32_t client;
            uint32_t words[6]; // the send buffer of the client's service
        };
        // Plays the IOP: every time the caller sleeps on one of the clients' semaphores the call is recorded, `reply` puts
        // the answer in place and the semaphore is signalled. Progress lives in `calls`: the thread may restart.
        std::vector<Call> serve(World &world, const Body &body, std::initializer_list<uint32_t> clients,
                                const std::function<void(const Call &, size_t)> &reply)
        {
            std::vector<Call> calls;
            const std::vector<uint32_t> list(clients);
            world.run(
                body,
                [&](R5900Context &, PS2Runtime &rt) {
                    for (bool served = true; served;)
                    {
                        served = false;
                        for (const uint32_t client : list)
                        {
                            const int id = static_cast<int32_t>(get32(client + 8u));
                            const auto *semaphore = id > 0 ? rt.eeScheduler().semaphore(id) : nullptr;
                            if (!semaphore || semaphore->waiters.size() != 1u)
                                continue;
                            Call call{client, {}};
                            const uint32_t send = client == kData_Obj_SdRemoteClient_t185 ? kData_Buf_SdRemote_t185 + 4u
                                                  : client == kData_Sif_ClientWord_t186   ? kData_Buf_RpcWordSend_t186
                                                                                          : kData_Obj_IopHeapSend_t187;
                            for (uint32_t i = 0; i < 6u; ++i)
                                call.words[i] = get32(send + 4u * i);
                            calls.push_back(call);
                            reply(call, calls.size() - 1u);
                            put32(client + 8u, 0u);
                            served = true;
                            rt.eeScheduler().signalSemaphore(id, false);
                            rt.eeScheduler().transferIfRequested(false);
                            break;
                        }
                    }
                },
                2);
            return calls;
        }

        // ------------------------------------------------------------------------------------------ C04310 C04311 C04338
        template <auto Fn>
        void command(uint32_t entry, uint32_t number, bool pending)
        {
            World world;
            seedPrinter(world.runtime);
            putText(kData_Str_SndStartError_t185, "SE\n");
            putText(kData_Str_SndStartPrevious_t185, "SP %d\n");
            putText(kData_Str_SndStartMustEnd_t185, "SM\n");
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, pending ? 5u : 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, pending ? 1u : 9u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 7u);
            putHalf(kData_Buf_SndCmdData_t185, 0x7777u);
            putHalf(kData_Half_SndCmdFull_t185, 0u);
            seedPackets(0u);
            seedClient(kData_Obj_SndRpcClient_t185);
            uint64_t result = 99u;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) { result = enter<Fn>(entry, ctx, rt, {}); },
                [](R5900Context &, PS2Runtime &) {}, 2);
            GA2T_CHECK(static_cast<uint32_t>(result) == 0xffffffffu); // C04409's -1
            GA2T_CHECK(printed() == (pending ? "SE\nSP 5\nSM\n" : ""));
            const uint32_t record = kData_Buf_SndCmd_t185;
            GA2T_CHECK(half(record + 4u) == (pending ? 5u : number));
            GA2T_CHECK(half(record + 6u) == (pending ? 1u : 0u));
            GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == (pending ? 3u : 2u));
            GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu && get32(kData_Word_SndCmdSerial_t185) == 8u);
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
        }

        void commandCases()
        {
            for (const bool pending : {false, true})
            {
                command<&Game_SoundCommandA_C04310>(kAddr_Game_SoundCommandA_C04310, 0xau, pending);
                command<&Game_SoundCommandB_C04311>(kAddr_Game_SoundCommandB_C04311, 0xbu, pending);
                command<&Game_SoundCommand3C_C04338>(kAddr_Game_SoundCommand3C_C04338, 0x3cu, pending);
            }
        }

        // ------------------------------------------------------------------------------------------ C05060
        void seedStream()
        {
            std::memset(mem(kSelf), 0x5a, 0x100u);
            putHalf(kSelf + 4u, 1u);
            seedRpc({kData_Obj_SdRemoteClient_t185, kData_Obj_IopHeapClient_t187, kData_Sif_ClientWord_t186});
            std::memset(mem(kData_Buf_SdRemote_t185), 0, 0x40u);
            std::memset(mem(kData_Buf_StreamZero_t204), 0x77, 0x800u);
            put32(kData_Word_IopHeapReady_t187, 0x80000000u);
#if GA2_DISC_IS(EIGOU_1)
            put32(kData_Flag_SoundFixedIop_t204, 0u);
#endif
        }

        void initCase(uint32_t fixed)
        {
            World world;
            seedStream();
            uint32_t ring = 0u, zeroes = 0u;
#if GA2_DISC_IS(EIGOU_1)
            put32(kData_Flag_SoundFixedIop_t204, fixed);
            if (fixed != 0u)
            {
                ring = 0x28900u + fixed;
                zeroes = 0x28100u + fixed;
            }
#else
            static_cast<void>(fixed);
#endif
            const bool fails = static_cast<int32_t>(ring) < 0 || static_cast<int32_t>(zeroes) < 0;
            if (!fails)
            {
                std::vector<uint8_t> dirty(0x800u, 0x99u);
                GA2T_CHECK(world.runtime.writeIopMemory(zeroes, dirty.data(), 0x800u));
            }
            // answers: the first four are halved (arithmetically), the next two are kept
            const uint32_t answers[6] = {0x80000006u, 0x2469u, 0x1000u, 0xfffffffeu, 0x80000001u, 0x12345u};
            uint64_t result = 99u;
            size_t reads = 0;
            const std::vector<Call> calls = serve(
                world,
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    result = enter<&Game_SoundStreamInit_C05060>(kAddr_Game_SoundStreamInit_C05060, ctx, rt,
                                                                 {kSelf, 0x111u, 0x222u, 0x4000u});
                },
                {kData_Obj_SdRemoteClient_t185}, [&](const Call &call, size_t n) {
                    put32(kData_Buf_SdRemote_t185, n < 6u ? answers[n] : 0x20u);
                    if (n == 3u)
                        putHalf(kSelf + 4u, 2u); // read again before each of the last two reads
                    if (n == 4u)
                        putHalf(kSelf + 4u, 3u);
                    reads = n;
                    static_cast<void>(call);
                });
            static_cast<void>(reads);
            GA2T_CHECK(static_cast<uint32_t>(result) == (fails ? 0u : 1u));
            GA2T_CHECK(get32(kSelf + 0x34u) == 0x111u && get32(kSelf + 0x40u) == 0x222u && get32(kSelf + 0x4cu) == 0x4000u);
            GA2T_CHECK(get32(kSelf + 0x48u) == ring);
            if (fails)
            {
                GA2T_CHECK(calls.empty());
                GA2T_CHECK(get32(kSelf + 0x5cu) == (static_cast<int32_t>(ring) < 0 ? 0x5a5a5a5au : zeroes));
                GA2T_CHECK(get32(kSelf + 0x60u) == 0x5a5a5a5au);
                for (const uint32_t offset : {0x0u, 0x30u, 0x38u, 0x3cu, 0x44u, 0x50u, 0x54u, 0x58u})
                    GA2T_CHECK(get32(kSelf + offset) == 0u);
                return;
            }
            GA2T_CHECK(get32(kSelf + 0x5cu) == zeroes);
            std::vector<uint8_t> sent(0x800u, 0x33u), blank(0x800u, 0u);
            GA2T_CHECK(world.runtime.readIopMemory(zeroes, sent.data(), 0x800u));
            GA2T_CHECK(sent == blank);
            GA2T_CHECK(calls.size() >= 6u);
            if (calls.size() < 6u)
                return;
            const uint32_t registers[6] = {0x1180u, 0x1280u, 0x1181u, 0x1281u, 0x2u | 0xf80u, 0x3u | 0x1080u};
            for (uint32_t i = 0; i < 6u; ++i)
                GA2T_CHECK(calls[i].words[0] == registers[i]);
            GA2T_CHECK(get32(kSelf + 0x60u) == 0xc0000003u && get32(kSelf + 0x68u) == 0x1234u &&
                       get32(kSelf + 0x64u) == 0x800u && get32(kSelf + 0x6cu) == 0xffffffffu);
            GA2T_CHECK(get32(kSelf + 0x70u) == 0x80000001u && get32(kSelf + 0x74u) == 0x12345u);
        }

#if !GA2_DISC_IS(EIGOU_1)
        // a negative answer of either allocation returns 0 before the transfer
        void allocationFails(uint32_t which)
        {
            World world;
            seedStream();
            put32(kData_Word_IopHeapReady_t187, 0u);
            uint64_t result = 99u;
            const std::vector<Call> calls = serve(
                world,
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    result = enter<&Game_SoundStreamInit_C05060>(kAddr_Game_SoundStreamInit_C05060, ctx, rt,
                                                                 {kSelf, 0x111u, 0x222u, 0x4000u});
                },
                {kData_Obj_IopHeapClient_t187, kData_Obj_SdRemoteClient_t185},
                [&](const Call &, size_t n) { put32(kData_Obj_IopHeapReceive_t187, n == which ? 0x80000010u : 0x40000u); });
            GA2T_CHECK(static_cast<uint32_t>(result) == 0u);
            GA2T_CHECK(calls.size() == which + 1u);
            GA2T_CHECK(!calls.empty() && calls[0].words[0] == 0x4000u);
            GA2T_CHECK(calls.size() < 2u || calls[1].words[0] == 0x800u);
            GA2T_CHECK(get32(kSelf + 0x48u) == (which == 0u ? 0x80000010u : 0x40000u));
            GA2T_CHECK(get32(kSelf + 0x5cu) == (which == 0u ? 0x5a5a5a5au : 0x80000010u));
            GA2T_CHECK(get32(kSelf + 0x60u) == 0x5a5a5a5au);
        }
#endif

        // ------------------------------------------------------------------------------------------ C05061
        void freeCase(uint32_t fixed)
        {
            World world;
            seedStream();
            put32(kData_Word_PadRpcReady_t186, 0u);
            put32(kSelf + 0x48u, 0x00041000u);
            put32(kSelf + 0x5cu, 0x00042000u);
            bool skipped = false;
#if GA2_DISC_IS(EIGOU_1)
            put32(kData_Flag_SoundFixedIop_t204, fixed);
            skipped = fixed != 0u;
#else
            static_cast<void>(fixed);
#endif
            uint64_t result = 99u;
            const std::vector<Call> calls = serve(
                world,
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    result = enter<&Game_SoundStreamFree_C05061>(kAddr_Game_SoundStreamFree_C05061, ctx, rt, {kSelf});
                },
                {kData_Sif_ClientWord_t186},
                [&](const Call &, size_t) { put32(kData_Buf_RpcWordReceive_t186, 0x55u); });
            GA2T_CHECK(result == 1u);
            GA2T_CHECK(calls.size() == (skipped ? 0u : 2u));
            if (calls.size() == 2u)
                GA2T_CHECK(calls[0].words[0] == 0x00041000u && calls[1].words[0] == 0x00042000u);
        }

        // ------------------------------------------------------------------------------------------ C05065
        void resetCase()
        {
            World world;
            seedStream();
            put32(kSelf + 0x48u, 0x100u);
            put32(kSelf + 0x5cu, 0x2000u);
            uint64_t result = 99u;
            const std::vector<Call> calls = serve(
                world,
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    result = enter<&Game_SoundStreamReset_C05065>(kAddr_Game_SoundStreamReset_C05065, ctx, rt, {kSelf});
                },
                {kData_Obj_SdRemoteClient_t185},
                [&](const Call &, size_t n) { put32(kData_Buf_SdRemote_t185, n == 0u ? 0x00123456u : 0x80005150u); });
            GA2T_CHECK(calls.size() == 3u);
            GA2T_CHECK(result == 0xffffffff80005150ull);
            for (const uint32_t offset : {0x0u, 0x30u, 0x38u, 0x3cu, 0x44u, 0x50u, 0x54u, 0x58u})
                GA2T_CHECK(get32(kSelf + offset) == 0u);
            GA2T_CHECK(get32(kSelf + 0x34u) == 0x5a5a5a5au && get32(kSelf + 0x4cu) == 0x5a5a5a5au);
        }

        // ------------------------------------------------------------------------------------------ C03459
        void retireCases()
        {
            constexpr uint32_t kId = 0x00001234u;
            for (const uint32_t at : {0u, 2u, 3u}) // 3: no slot has the id
            {
                World world;
                std::memset(mem(kSelf), 0, 0x200u);
                std::memset(mem(kRecords), 0, 0x400u);
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    put32(kSelf + 0x50u + 8u * i, kRecords + 0x100u * i);
                    put32(kRecords + 0x100u * i + 8u, i == at ? kId : 7u + i);
                }
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        // nonzero in the upper word only: the record moves to the outgoing word
                        (void)enter<&Game_RetirePanelSlotById_C03459>(kAddr_Game_RetirePanelSlotById_C03459, ctx, rt,
                                                                      {kSelf, kId, 0x100000000ull});
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    GA2T_CHECK(get32(kSelf + 0x50u + 8u * i) == (i == at ? 0u : kRecords + 0x100u * i));
                    GA2T_CHECK(get32(kSelf + 0x54u + 8u * i) == (i == at ? kRecords + 0x100u * i : 0u));
                }
            }
        }

        // ------------------------------------------------------------------------------------------ C05228
        void stopCases()
        {
            const uint32_t client = kData_Sif_ClientCdStream_t195, block = kData_Buf_CdStreamSend_t195;
            for (const int32_t level : {-1, 0, 1})
            {
                World world;
                seedPrinter(world.runtime);
                const int sema = world.semaphore(1);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_Word_CdNcmdSema_t107, 1u);
                put32(kData_Word_CdScmdSema_t107, 1u);
                put32(kData_Word_CdRcmdSema_t107, 1u);
                put32(kData_Word_CdNcmdSema_t190, static_cast<uint32_t>(sema));
                put32(kData_Word_CdNcmdBound_t190, 0u);
                put32(kData_Word_CdBusy_t173, 0u);
                putText(kData_Str_CdNcmdBusy_t190, "busy|");
                putText(kData_Str_CdStreamStop_t204, "stop|");
                putText(kData_Str_CdStreamCall_t195, "call|");
                putText(kData_Str_CdStreamCmd_t195, "cmd|");
                putText(kData_Str_CdStreamEnd_t195, "end|");
                seedRpc({client});
                std::memset(mem(block), 0xaa, 0x20u);
                const uint8_t mode[3]{0x11u, 0x22u, 0x33u};
                std::memcpy(mem(kData_Obj_CdStreamMode_t204), mode, 3u);
                put32(kData_Word_CdVerbose_t173, static_cast<uint32_t>(level));
                put32(kData_Word_StreamBusy_t204, 0x55u);
                uint64_t result = 99u;
                uint32_t asked[5]{};
                size_t served = 0u;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        result = enter<&Game_CdStreamStop_C05228>(kAddr_Game_CdStreamStop_C05228, ctx, rt, {});
                    },
                    [&](R5900Context &, PS2Runtime &rt) {
                        const int id = static_cast<int32_t>(get32(client + 8u));
                        const auto *semaphore = id > 0 ? rt.eeScheduler().semaphore(id) : nullptr;
                        if (served != 0u || !semaphore || semaphore->waiters.size() != 1u)
                            return;
                        ++served;
                        for (uint32_t i = 0; i < 5u; ++i)
                            asked[i] = get32(block + 4u * i);
                        put32(kData_Buf_CdStreamReceive_t195, 0x77u);
                        rt.eeScheduler().signalSemaphore(id, false);
                    },
                    2);
                GA2T_CHECK(served == 1u && result == 0x77u);
                GA2T_CHECK(asked[0] == 0u && asked[1] == 0u && asked[2] == 0u && asked[3] == 7u && asked[4] == 0xaa332211u);
                GA2T_CHECK(get32(kData_Word_StreamBusy_t204) == 0u);
                // sceCdStream reads the same level word and adds its own three messages
                GA2T_CHECK(printed() == (level > 0 ? "stop|call|cmd|end|" : ""));
            }
        }
    }

    int runW204Sound()
    {
        using namespace sound204;
        const int before = counters().failures;
        commandCases();
        initCase(0u);
#if GA2_DISC_IS(EIGOU_1)
        initCase(0x1000u);
        initCase(0x80000000u);
        initCase(0xfffd7800u);
#else
        allocationFails(0u);
        allocationFails(1u);
#endif
        freeCase(0u);
        freeCase(0x1000u);
        resetCase();
        retireCases();
        stopCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW204Sound);
}
GA2_END_DISC_NS
