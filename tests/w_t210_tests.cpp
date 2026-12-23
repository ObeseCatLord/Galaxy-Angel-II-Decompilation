// t210 tests of the sound, movie, SDK and library functions (C06705/C00700, C00706, C00707, C00479, C05422, C05425,
// C05427, C05170, C05184, C05617). Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t210.h"
#include "w_t194_support.h"

#include <cstdlib>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kFlags = 0x7878u, kArgument = 0x7810u, kZero = 0x7890u, kTime = 0x7888u;
        constexpr uint32_t kState = 0x7840u, kBusy = 0x7844u, kFirst = 0x7818u, kSecond = 0x7830u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFlags = 0x83b8u, kArgument = 0x8350u, kZero = 0x83d0u, kTime = 0x83c8u;
        constexpr uint32_t kState = 0x8380u, kBusy = 0x8384u, kFirst = 0x8358u, kSecond = 0x8370u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlags = 0xd8b8u, kArgument = 0xd850u, kZero = 0xd8d0u, kTime = 0xd8c8u;
        constexpr uint32_t kState = 0xd880u, kBusy = 0xd884u, kFirst = 0xd858u, kSecond = 0xd870u;
#else
        constexpr uint32_t kFlags = 0xabb8u, kArgument = 0xab50u, kZero = 0xabd0u, kTime = 0xabc8u;
        constexpr uint32_t kState = 0xab80u, kBusy = 0xab84u, kFirst = 0xab58u, kSecond = 0xab70u;
#endif
        constexpr uint32_t kManager = 0x00640000u;

        // the sound driver's command buffer, unlocked and empty
        void seedSound210(World &world)
        {
            seedPrinter(world.runtime);
            putText(kData_Str_SndStartError_t185, "E0\n");
            putText(kData_Str_SndStartPrevious_t185, "E1 %d\n");
            putText(kData_Str_SndStartMustEnd_t185, "E2\n");
            putText(kData_Str_SndAddError_t185, "E9\n");
            putText(kData_Str_SndAddFull_t185, "F\n");
            putText(kData_Str_SndFlushBusy_t185, "");
            putText(kData_Str_SndFlushDone_t185, "");
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndRpcSent_t185, 0u);
            seedPackets(16u);
            seedClient(kData_Obj_SndRpcClient_t185);
        }

        // the command record at `offset` of the buffer
        bool record210(uint32_t offset, uint32_t command, std::initializer_list<uint16_t> data)
        {
            const uint32_t record = kData_Buf_SndCmd_t185 + offset;
            bool good = half(record + 4u) == command && half(record + 6u) == data.size();
            uint32_t at = record + 8u;
            for (const uint16_t v : data)
            {
                good = good && half(at) == v;
                at += 2u;
            }
            return good;
        }

        void stopCases()
        {
            struct Case
            {
                uint32_t flags, limit;
                int32_t argument;
                bool stops, sends;
            };
            const Case cases[]{{0u, 100u, 5, false, false},
                               {0xfffffff7u, 100u, 5, false, false},
                               {0x8u, 0u, 5, true, false},          // the command refuses the value: still stops
                               {0xfu, 100u, 7, true, true},
                               {0xffffffffu, 100u, -1, true, true}}; // the word is sign-extended
            for (const Case &c : cases)
            {
                World world;
                seedSound210(world);
                std::memset(mem(kManager), 0xc3, 0xe000u);
                put32(kManager + kFlags, c.flags);
                put32(kManager + kArgument, static_cast<uint32_t>(c.argument));
                put32(kData_Word_SndValueLimit_t190, c.limit);
                put32(kData_Word_SndCmdCount_t185, 0u);
                put64(kData_AxlBss + 0x25c8u, 0x1122334455667788ull);
                int32_t result = 99;
                onThread(world, [&](R5900Context &x, PS2Runtime &rt) {
#if GA2_DISC_IS(ZETTAI)
                    result = static_cast<int32_t>(enter<&Common_StopFlaggedSound_C06705>(
                        kAddr_Common_StopFlaggedSound_C06705, x, rt, {kManager}));
#else
                    result = static_cast<int32_t>(enter<&Common_StopFlaggedSound_C00700>(
                        kAddr_Common_StopFlaggedSound_C00700, x, rt, {kManager}));
#endif
                });
                GA2T_CHECK(result == (c.stops ? 1 : 0));
                GA2T_CHECK(get32(kManager + kFlags) == (c.stops ? (c.flags & ~0xcu) : c.flags));
                GA2T_CHECK(get32(kManager + kZero) == (c.stops ? 0u : 0xc3c3c3c3u));
                GA2T_CHECK(get64(kManager + kTime) == (c.stops ? 0x1122334455667788ull : 0xc3c3c3c3c3c3c3c3ull));
                if (c.sends)
                    GA2T_CHECK(record210(0u, 0x2eu, {static_cast<uint16_t>(c.argument)}));
            }
        }

        template <auto Fn>
        void pairCases(uint32_t entry, uint32_t number, bool whenBusy)
        {
            struct Case
            {
                int32_t state;
                uint32_t busy, first, second;
            };
            const Case cases[]{{-1, 0u, 3u, 4u}, {-1, 1u, 3u, 4u}, {0, 0u, 3u, 4u},  {0, 1u, 3u, 4u},
                               {5, 0u, 9u, 8u},  {5, 1u, 9u, 8u},  {0, 0u, 3u, 7u},  {0, 1u, 3u, 7u},
                               {0, 0u, 6u, 6u},  {0, 1u, 6u, 6u}};
            for (const Case &c : cases)
            {
                World world;
                seedSound210(world);
                put32(kManager + kState, static_cast<uint32_t>(c.state));
                put32(kManager + kBusy, c.busy);
                put32(kManager + kFirst, c.first);
                put32(kManager + kSecond, c.second);
                put32(kData_Word_SndCmdCount_t185, 0u);
                put32(kData_Word_SndCmdOffset_t185, 0u);
                std::memset(mem(kData_Buf_SndCmd_t185), 0, 0x100u);
                onThread(world, [&](R5900Context &x, PS2Runtime &rt) { (void)enter<Fn>(entry, x, rt, {kManager}); });
                const bool runs = c.state >= 0 && (c.busy != 0u) == whenBusy;
                if (!runs)
                {
                    GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 0u && get32(kManager + kBusy) == c.busy);
                    continue;
                }
                GA2T_CHECK(get32(kManager + kBusy) == (whenBusy ? 0u : 1u));
                const uint16_t a = static_cast<uint16_t>(c.first), b = static_cast<uint16_t>(c.second);
                if (c.first + 1u == c.second)
                    GA2T_CHECK(record210(0u, number, {a, b}));
                else if (c.first == c.second + 1u)
                    GA2T_CHECK(record210(0u, number, {b, a}));
                else
                    GA2T_CHECK(record210(0u, number, {a, a}));
                // one record for neighbours, two otherwise
                const bool neighbours = c.first + 1u == c.second || c.first == c.second + 1u;
                std::vector<uint8_t> got(mem(kData_Buf_SndCmd_t185), mem(kData_Buf_SndCmd_t185) + 0x40u);
                const uint32_t length = get32(kData_Word_SndCmdOffset_t185);

                World model;
                seedSound210(model);
                put32(kData_Word_SndCmdCount_t185, 0u);
                put32(kData_Word_SndCmdOffset_t185, 0u);
                std::memset(mem(kData_Buf_SndCmd_t185), 0, 0x100u);
                onThread(model, [&](R5900Context &x, PS2Runtime &rt) {
                    const auto send = [&](uint64_t p, uint64_t q) {
                        if (whenBusy)
                            (void)enter<&Game_SoundCommand66_C04283>(kAddr_Game_SoundCommand66_C04283, x, rt, {p, q});
                        else
                            (void)enter<&Game_SoundCommand65_C04282>(kAddr_Game_SoundCommand65_C04282, x, rt, {p, q});
                    };
                    if (neighbours)
                        send(c.first < c.second ? c.first : c.second, c.first < c.second ? c.second : c.first);
                    else
                    {
                        send(c.first, c.first);
                        send(c.second, c.second);
                    }
                });
                GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == length);
                GA2T_CHECK(std::memcmp(got.data(), mem(kData_Buf_SndCmd_t185), got.size()) == 0);
            }
        }

        void movieCases()
        {
            for (const int32_t id : {-1, 77})
            {
                World world;
                put32(kData_Word_MovieThreadId_t187, static_cast<uint32_t>(id));
                put32(kData_Word_MovieThread_t210, static_cast<uint32_t>(id));
                put32(kData_Word_MovieWakeFlag_t187, 0u);
                put32(kData_Word_MovieState_t187, 0u);
                put32(kData_Word_Movie6670_t210, 5u);
                put32(kData_Word_Movie6674_t210, 6u);
                put32(kData_Word_Movie667c_t210, 7u);
                put32(kData_Word_Movie6680_t210, 8u);
                put32(kData_Word_Movie6684_t210, 9u);
                int32_t result = 0, want = 1;
                onThread(world, [&](R5900Context &x, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&Common_ResetMovieState_C00479>(
                        kAddr_Common_ResetMovieState_C00479, x, rt, {}));
                    want = Common_StoreGlobalWord_C05041(0u);
                });
                GA2T_CHECK(result == want);
                GA2T_CHECK(get32(kData_Word_Movie6670_t210) == 0xffffffffu);
                GA2T_CHECK(get32(kData_Word_MovieThread_t210) == 0xffffffffu);
                GA2T_CHECK(get32(kData_Word_Movie6674_t210) == 0u && get32(kData_Word_Movie667c_t210) == 0u);
                GA2T_CHECK(get32(kData_Word_Movie6680_t210) == 0u && get32(kData_Word_Movie6684_t210) == 0u);
            }
        }

        constexpr uint32_t kSend0 = 0x00622000u, kSend1 = 0x00624000u, kRecords0 = 0x00626000u,
                           kRecords1 = 0x00627000u;

        // the Scream command queue held back, so that a command is only written to the send buffer
        void seedScream210()
        {
            seedPackets(4u);
            seedClient(kData_Sif_ClientScream_t200);
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, kSend0);
            put32(kData_Ptr_ScreamSend_t200 + 4u, kSend1);
            std::memset(mem(kSend0), 0xcc, 0x1200u);
            std::memset(mem(kRecords0), 0xcc, 0x1100u);
            put32(kSend0, 0u);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0x800u);
            put32(kData_Ptr_ScreamRecords_t200, kRecords0);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecords1);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamPending_t200, 0u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
        }

        void screamCases()
        {
            const uint32_t at = kSend0 + 0x1000u - 0x800u;
            for (const uint32_t which : {0x14u, 0x42u, 0x15u})
            {
                World world;
                seedScream210();
                int32_t result = 99;
                onThread(world, [&](R5900Context &x, PS2Runtime &rt) {
                    if (which == 0x14u)
                        result = static_cast<int32_t>(
                            enter<&Sce_ScreamCommand14_C05422>(kAddr_Sce_ScreamCommand14_C05422, x, rt, {}));
                    else if (which == 0x42u)
                        result = static_cast<int32_t>(enter<&Sce_ScreamCommand42_C05425>(
                            kAddr_Sce_ScreamCommand42_C05425, x, rt, {0x89abcdefu}));
                    else
                        result = static_cast<int32_t>(enter<&Sce_ScreamCommand15_C05427>(
                            kAddr_Sce_ScreamCommand15_C05427, x, rt,
                            {0x01020304u, 0x00345678u, 0x123456789abcdef0ull}));
                });
                const uint32_t size = which == 0x14u ? 0u : 4u;
                GA2T_CHECK(result == 0 && get32(kSend0) == 1u);
                GA2T_CHECK(half(at) == which && half(at + 2u) == size);
                if (which != 0x14u)
                    GA2T_CHECK(get32(at + 4u) == (which == 0x42u ? 0x89abcdefu : 0x01020304u));
                GA2T_CHECK(get32(kData_Word_ScreamFree_t200) == 0x800u - 4u - size);
                GA2T_CHECK(get32(kRecords0) == (which == 0x15u ? 0x00345678u : 0u));
                GA2T_CHECK(get64(kRecords0 + 8u) == (which == 0x15u ? 0x123456789abcdef0ull : 0u));
            }
        }

        void padEndCases()
        {
            const uint32_t client = kData_Sif_ClientPad_t186, packet = kData_Buf_PadPacket_t186;
            {
                World world;
                put32(kData_Word_PadEndState_t210, 0u);
                int32_t result = 99;
                onThread(world, [&](R5900Context &x, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&scePadEnd>(kAddr_scePadEnd, x, rt, {}));
                });
                GA2T_CHECK(result == 1);
            }
            struct Case
            {
                uint32_t answer;
                bool refused;
            };
            for (const Case &c : {Case{1u, false}, Case{0u, false}, Case{7u, false}, Case{1u, true}})
            {
                World world;
                seedPackets(4u);
                seedClient(client);
                put32(kData_Word_PadEndState_t210, 3u);
                put32(kData_Word_PadEndState2_t210, 9u);
                put32(kData_Word_PadDmaCallback_t186, 0x00123400u);
                // the command handler table that 0x80000019 is removed from
#if GA2_DISC_IS(ZETTAI)
                constexpr uint32_t kHandlers = 0x008309e4u;
#elif GA2_DISC_IS(MUGEN_1)
                constexpr uint32_t kHandlers = 0x0054e524u;
#elif GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t kHandlers = 0x00832664u;
#elif GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kHandlers = 0x0055cda4u;
#else
                constexpr uint32_t kHandlers = 0x0054f9a4u;
#endif
                constexpr uint32_t kTable = 0x00648000u;
                put32(kHandlers, kTable);
                put32(kTable + 0x19u * 12u, 0x00111100u);
                int32_t result = 99;
                uint32_t request = 0u;
                const int turns = served(
                    world, client,
                    [&](R5900Context &x, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&scePadEnd>(kAddr_scePadEnd, x, rt, {}));
                    },
                    [&](int turn) {
                        freePackets();
                        if (turn == 0 && c.refused)
                            put32(kData_Obj_SifRpcPackets_t175 + 8u, 0u); // no packet for the second request
                        if (turn == 1)
                        {
                            request = get32(packet);
                            put32(packet + 0xcu, c.answer);
                        }
                    });
                GA2T_CHECK(turns == (c.refused ? 1 : 2));
                GA2T_CHECK(get32(kData_Word_PadDmaCallback_t186) == 0u);
                GA2T_CHECK(result == (c.refused ? 0 : static_cast<int32_t>(c.answer)));
                GA2T_CHECK(get32(kData_Word_PadEndState_t210) == (!c.refused && c.answer == 1u ? 0u : 3u));
                GA2T_CHECK(get32(kData_Word_PadEndState2_t210) == (c.refused ? 9u : 0u));
                GA2T_CHECK(get32(kTable + 0x19u * 12u) == (c.refused ? 0x00111100u : 0u));
                if (!c.refused)
                    GA2T_CHECK(request == 0xfu);
            }
        }

        void padButtonCases()
        {
            const uint32_t client = kData_Sif_ClientPad_t186, packet = kData_Buf_PadPacket_t186;
            constexpr uint32_t kBuffer = 0x00650000u;
            for (const uint32_t answer : {0u, 1u, 2u})
            {
                World world;
                seedPackets(4u);
                seedClient(client);
                const uint32_t entry = kData_Ptr_PadDmaTable_t190 + 2u * 0x1cu + 1u * 0x70u; // port 1, slot 2
                std::memset(mem(entry), 0, 0x1cu);
                put32(entry, kBuffer);
                put32(entry + 0x10u, 1u);
                std::memset(mem(kBuffer), 0x66, 0x100u);
                put32(kBuffer + 0x58u, 1u);
                put32(kBuffer + 0xd8u, 0u);
                int32_t result = 99;
                uint32_t words[4] = {0u, 0u, 0u, 0u};
                const int turns = served(
                    world, client,
                    [&](R5900Context &x, PS2Runtime &rt) {
                        result = static_cast<int32_t>(
                            enter<&scePadSetButtonInfo>(kAddr_scePadSetButtonInfo, x, rt, {1u, 2u, 0xfffu}));
                    },
                    [&](int) {
                        freePackets();
                        for (uint32_t i = 0; i < 4u; ++i)
                            words[i] = get32(packet + 4u * i);
                        put32(packet + 0x10u, answer);
                    });
                GA2T_CHECK(turns == 1 && result == static_cast<int32_t>(answer));
                GA2T_CHECK(words[0] == 0xau && words[1] == 1u && words[2] == 2u && words[3] == 0xfffu);
                // the request state goes to 2 only for an answer of 1
                GA2T_CHECK(*mem(kBuffer + 0x71u) == (answer == 1u ? 2u : 0x66u));
            }
            World world;
            seedPackets(0u);
            seedClient(client);
            int32_t result = 99;
            onThread(world, [&](R5900Context &x, PS2Runtime &rt) {
                result = static_cast<int32_t>(
                    enter<&scePadSetButtonInfo>(kAddr_scePadSetButtonInfo, x, rt, {0u, 0u, 1u}));
            });
            GA2T_CHECK(result == 0);
        }

        // origcheck's run of the recompiled original: its calls through pointers run the registered handler and are not
        // effects; the native's replay takes them from the script instead and does not run them
        bool original210()
        {
#ifdef runNative
            return std::getenv("ORIGCHECK_NATIVE") == nullptr;
#else
            return false;
#endif
        }
        std::vector<std::pair<uint32_t, uint64_t>> g_exits210;
        template <uint32_t Number>
        void exitFunction210(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_exits210.push_back({Number, Number == 9u ? get(*ctx, 4u) : 0u});
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        // a call through a pointer as the kernel replay expects it: the target and, when given, the first argument (only
        // the arguments the native passes are compared; the callee does not run)
        Effect call210(uint32_t target, uint64_t a0 = 0u)
        {
            Effect e;
            e.kind = Effect::Call;
            e.addr = target;
            e.args.assign(24u, 0u);
            e.args[0] = a0;
            return e;
        }

        // the registered functions (last first, block by block), the cleanup function with the reent, then the end of
        // the program with the status; the last is only seen as the kernel calls it makes
        void exitCases()
        {
            constexpr uint32_t kReent = 0x00660000u, kBlockA = 0x00661000u, kBlockB = 0x00662000u,
                               kFunctions = 0x002bfc00u;
            for (const bool cleanup : {false, true})
            {
                World world;
                if (!world.ram)
                    return;
                put32(kData_Ptr_Reent_t210, kReent);
                put32(kReent + 0x148u, kBlockA);
                put32(kReent + 0x3cu, cleanup ? kFunctions + 0x100u : 0u);
                put32(kBlockA, kBlockB);
                put32(kBlockA + 4u, 2u);
                put32(kBlockA + 8u, kFunctions);
                put32(kBlockA + 12u, kFunctions + 0x40u);
                put32(kBlockB, 0u);
                put32(kBlockB + 4u, 1u);
                put32(kBlockB + 8u, kFunctions + 0x80u);
                world.runtime.registerFunction(kFunctions, &exitFunction210<1u>);
                world.runtime.registerFunction(kFunctions + 0x40u, &exitFunction210<2u>);
                world.runtime.registerFunction(kFunctions + 0x80u, &exitFunction210<3u>);
                world.runtime.registerFunction(kFunctions + 0x100u, &exitFunction210<9u>);
                g_exits210.clear();
                R5900Context &c = world.ctx;
                constexpr uint32_t status = 0x42u;
                set(c, 29u, kSp);
                set(c, 31u, kReturnTo);
                for (unsigned r = 4u; r < 12u; ++r)
                    set(c, r, 0x7100u + r);
                // block A's two functions, the last first, then block B's one, then the cleanup function with the reent
                std::vector<Effect> script;
                if (!original210())
                {
                    script = {call210(kFunctions + 0x40u), call210(kFunctions), call210(kFunctions + 0x80u)};
                    if (cleanup)
                        script.push_back(call210(kFunctions + 0x100u, kReent));
                }
                script.push_back(K(0x7f, status, 0x7105u, 0x7106u, 0x7107u, 0x1000u));
                script.push_back(K(0x82, status, 0x7105u, 0x7106u, 0x7107u));
                script.push_back(K(0x04, status, 0x7105u, 0x7106u, 0x7107u));
                bool ended = false;
                GA2T_CHECK(replayKernel(world, script, [&] {
                    try
                    {
                        (void)enter<&Libc_exit_C05617>(kAddr_Libc_exit_C05617, c, world.runtime, {status});
                    }
                    catch (const ::ga2::diff::ReplayError &)
                    {
                        ended = true;
                    }
                }));
                GA2T_CHECK(ended);
                if (original210())
                {
                    std::vector<std::pair<uint32_t, uint64_t>> want{{2u, 0u}, {1u, 0u}, {3u, 0u}};
                    if (cleanup)
                        want.push_back({9u, kReent});
                    GA2T_CHECK(g_exits210 == want);
                }
                else
                    GA2T_CHECK(g_exits210.empty());
            }
        }
    }

    int runW210Sdk()
    {
        const int before = ::ga2test::counters().failures;
        installArena();
        stopCases();
        pairCases<&Common_QueueSoundPair65_C00706>(kAddr_Common_QueueSoundPair65_C00706, 0x65u, false);
        pairCases<&Common_QueueSoundPair66_C00707>(kAddr_Common_QueueSoundPair66_C00707, 0x66u, true);
        movieCases();
        screamCases();
        padEndCases();
        padButtonCases();
        exitCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW210Sdk);
}
GA2_END_DISC_NS
