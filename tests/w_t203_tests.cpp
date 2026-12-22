// t203: the small routines and the SDK ones (C00958, C05464, C04312, C04580, C05949, C05115, C05074, C05219, C05227,
// C05374). See w_t169_support.h for the threads.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t167.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/data_addr_wave_t21.h"
#include "w_t160_support.h"
#include "w_t173_support.h"
#include "w_t176_support.h"

#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;

    namespace
    {
        constexpr uint32_t kEntries203 = 0x00610000u, kText203 = 0x00612000u, kServer203 = 0x00020000u,
                           kCmdBuffer203 = 0x00030000u, kFormatter203 = kAddr_Libc_DiagnosticFormatter_C05841;

        bool originals203()
        {
#ifdef runNative
            return std::getenv("ORIGCHECK_NATIVE") == nullptr;
#else
            return false;
#endif
        }

        // Every diagnostic: its format and the first four words of its argument list.
        struct Print203
        {
            uint32_t format;
            uint64_t args[4];
        };
        std::vector<Print203> g_prints203;
        void formatterSpy203(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            Print203 p{static_cast<uint32_t>(get(*ctx, 7u)), {}};
            std::memcpy(p.args, mem(static_cast<uint32_t>(get(*ctx, 8u))), sizeof p.args);
            g_prints203.push_back(p);
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void spy203(PS2Runtime &runtime)
        {
            g_prints203.clear();
            runtime.registerFunction(kFormatter203, &formatterSpy203);
        }

        // `slots` free packets for sceSifCallRpc and sceSifBindRpc; a client bound to a server
        void rpc203(uint32_t client, uint32_t slots)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries203), 0, 0x400u);
            put32(table, 7u);
            put32(table + 4u, kEntries203);
            put32(table + 8u, slots);
            put32(kData_Word_SifCmdData_t157, kCmdBuffer203);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            std::memset(mem(client), 0, 0x40u);
            put32(client + 0x14u, kServer203);
            put32(client + 0x24u, 0x11223344u);
        }

        // Runs `body` above a writer that calls `reply` each time the body sleeps on the client's semaphore. A DelayThread
        // of the body gets its alarm here too and is counted.
        std::function<void(PS2Runtime &)> &turn203()
        {
            static std::function<void(PS2Runtime &)> step;
            return step;
        }
        void turnThread203(uint8_t *, R5900Context *ctx, PS2Runtime *rt)
        {
            turn203()(*rt);
            ctx->pc = kWriterPc;
        }
        void served203(World &world, uint32_t client, const Body &body, std::function<void()> reply, int *delays)
        {
            w173::seedDelayThread(world.runtime);
            turn203() = [client, reply, delays](PS2Runtime &rt) {
                const int delay = static_cast<int32_t>(get32(0x00c60000u + 0xcu));
                if (const auto *waiting = delay > 0 ? rt.eeScheduler().semaphore(delay) : nullptr;
                    waiting && waiting->waiters.size() == 1u)
                {
                    if (delays)
                        ++*delays;
                    w173::seedDelayThread(rt);
                    rt.eeScheduler().signalSemaphore(delay, false);
                    return;
                }
                const int id = static_cast<int32_t>(get32(client + 8u));
                if (id <= 0)
                    return;
                const auto *sema = rt.eeScheduler().semaphore(id);
                if (!sema || sema->waiters.size() != 1u)
                    return;
                reply();
                put32(client + 8u, 0u); // the id may be given out again
                rt.eeScheduler().signalSemaphore(id, false);
            };
            world.runtime.registerFunction(kWriterPc, &turnThread203);
            world.run(body, [](R5900Context &, PS2Runtime &) {}, 2);
            turn203() = nullptr;
        }

        // the CD library's state: initialised, the command semaphores, nothing running
        void cdLibrary203(World &world, uint32_t boundWord, int *sema, uint32_t semaWord, bool free)
        {
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 1u);
            put32(kData_Word_CdRcmdSema_t107, 1u);
            *sema = world.semaphore(free ? 1 : 0);
            put32(semaWord, static_cast<uint32_t>(*sema));
            put32(boundWord, 0u);
            std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x30u);
            put32(kData_Word_CdBusy_t173, 0u);
            put32(kData_Word_CdDebug_t190, 0u);
            put32(kText203, 0u);
            std::memcpy(mem(kData_Str_CdScmdBusy_t190), "", 1u);
            std::memcpy(mem(kData_Str_CdNcmdBusy_t190), "", 1u);
        }

        // ------------------------------------------------------------------------------------------ C00958
        // The semaphores cannot be made, so sceMcInit fails; the routine returns 1 all the same.
        void mcStartCases()
        {
            for (const bool second : {false, true})
            {
                World world;
                put32(kData_Word_McSemaphore_t191, 0xffffffffu);
                put32(kData_Word_McTimerSemaphore_t191, 0x1234u);
                const uint32_t param = kSp - 0x10u - 0x90u + 0x10u;
                std::vector<Effect> script;
                Effect create;
                create.kind = Effect::Syscall;
                create.addr = 0x40u;
                create.args = {sx(param), 0u, 0u, 0u};
                create.lo = second ? 7u : ~0ull;
                script.push_back(create);
                if (second)
                {
                    create.lo = ~0ull;
                    script.push_back(create);
                    Effect drop = create;
                    drop.addr = 0x41u;
                    drop.args = {7u, 0u, 0u, 0u};
                    drop.lo = 0u;
                    script.push_back(drop);
                }
                int32_t result = 1234;
                const bool same = world.replay(script, [&] {
                    world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                    ::ga2::g_env.ctx = &world.ctx;
                    result = Common_InitMc_C00958();
                });
                GA2T_CHECK(same && result == 1);
                GA2T_CHECK(get32(kData_Word_McSemaphore_t191) == 0xffffffffu);
            }
        }

        // ------------------------------------------------------------------------------------------ C05464
        std::function<void()> g_iop203;
        decltype(::ga2::abi::g_checkpointService) g_service203 = nullptr;
        bool checkpoint203(PS2Runtime &runtime, R5900Context *ctx)
        {
            if (g_iop203)
                g_iop203();
            return g_service203 ? g_service203(runtime, ctx) : true;
        }
        // A busy wait lets no other thread run, so the IOP acts from the checkpoint the wait holds at its back edge.
        void onBusy203(PS2Runtime &rt, std::function<void()> action)
        {
            if (originals203())
            {
                g_iop203 = [&rt, action] {
                    rt.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 64u);
                    action();
                };
                g_service203 = ::ga2::abi::g_checkpointService;
                ::ga2::abi::g_checkpointService = &checkpoint203;
                rt.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u);
            }
            else
                ::t176test::onWait(rt, std::move(action));
        }
        void seedScream203(uint32_t client)
        {
            t160test::seedPrintf();
            rpc203(client, 4u);
            put32(client + 4u, 0x55u);
            put32(kData_Word_RpcPending_t159, 0u);
            put32(kData_Word_RpcIndex_t159, 0u);
            put32(kData_Word_RpcQuiet_t159, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
            put32(kData_Word_ScreamBatchDone_t190, 0u);
            put32(kData_Word_ScreamHold_t190, 0u);
            put32(kData_Word_QueueIndex_t186, 0u);
            put32(0x00622000u, 0u);
            put32(0x00623000u, 0u);
        }
        // Answers the command in the first packet once, with `value`; returns the four words sent.
        void answerScream203(bool *replied, uint32_t *sent, uint32_t value)
        {
            const uint32_t client = kData_Sif_ClientQueue_t186, receive = kData_Obj_ScreamRpcReceive_t195;
            const uint32_t packet = get32(client);
            // the packet carries the command and the size; the client names it
            if (!*replied && packet != 0u && get32(kEntries203 + 0x28u) == receive)
            {
                *replied = true;
                for (uint32_t i = 0; i < 4u; ++i)
                    sent[i] = get32(kEntries203 + 0x20u + 4u * i);
                put32(receive, 0xffffffffu);
                put32(receive + 8u, 0xffffffffu);
                put32(receive + 4u, value);
            }
            if (packet != 0u && *replied)
                put32(packet + 0x10u, 0u);
        }

        void screamCommandCases()
        {
            for (const uint32_t first : {0u, 0x89abcdefu})
            {
                World world;
                const uint32_t client = kData_Sif_ClientQueue_t186, send = kData_Buf_ScreamRpcSend_t195;
                seedScream203(client);
                put32(kData_Ptr_QueueSend_t186, 0x00620000u);
                put32(0x00620000u, 0u);
                std::memset(mem(send), 0xaa, 0x10u);
                bool replied = false;
                uint32_t sent[4]{};
                int32_t result = 1234;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        onBusy203(rt, [&] { answerScream203(&replied, sent, 0x1234abcdu); });
                        result = static_cast<int32_t>(enter<&Sce_ScreamCommand2d_C05464>(
                            kAddr_Sce_ScreamCommand2d_C05464, c, rt, {first, 0x76543210u}));
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                g_iop203 = nullptr;
                GA2T_CHECK(replied && result == 0x1234abcd);
                GA2T_CHECK(sent[0] == 0x2du && sent[1] == 8u);
                GA2T_CHECK(get32(send) == first && get32(send + 4u) == 0x76543210u && get32(send + 8u) == 0xaaaaaaaau);
            }
        }

        // ------------------------------------------------------------------------------------------ C04312
        void soundStateCases()
        {
            // the state word is the pending sound command's number; the word below it counts the command's halfwords
            const uint32_t state = kData_Word_SoundState_t203;
            for (const uint32_t value : {0xffffffffu, 0u, 9u, 0x80001234u})
                for (const bool guest : {false, true})
                {
                    World world;
                    spy203(world.runtime);
                    const bool idle = value == 0xffffffffu;
                    put32(state, value);
                    put32(state - 4u, idle ? 0x5555u : 1u);
                    put32(kData_Buf_SndCmdData_t185, 0x0000abcdu);
                    put32(kData_Word_SndCmdOffset_t185, 4u);
                    put32(kData_Word_SndCmdSerial_t185, 7u);
                    put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
                    const uint32_t record = kData_Buf_SndCmd_t185 + 8u;
                    std::memset(mem(record), 0xee, 0x10u);
                    int32_t result = 1234;
                    world.run(
                        [&](R5900Context &c, PS2Runtime &rt) {
                            if (guest)
                                result = static_cast<int32_t>(enter<&Common_ResetSoundState_C04312>(
                                    kAddr_Common_ResetSoundState_C04312, c, rt, {}));
                            else
                            {
                                set(c, 29u, kSp);
                                ::ga2::g_env.ctx = &c;
                                result = Common_ResetSoundState_C04312();
                            }
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    std::vector<Print203> mine;
                    for (const Print203 &p : g_prints203)
                        if (p.format == kData_Str_SoundInit_t203 || p.format == kData_Str_SoundState_t203 ||
                            p.format == kData_Str_SoundEnd_t203)
                            mine.push_back(p);
                    if (idle)
                        GA2T_CHECK(mine.empty());
                    else
                        GA2T_CHECK(mine.size() == 3u && mine[0].format == kData_Str_SoundInit_t203 &&
                                   mine[1].format == kData_Str_SoundState_t203 && mine[1].args[0] == sx(value) &&
                                   mine[2].format == kData_Str_SoundEnd_t203);
                    // the command was ended: number and count in the buffer, then none pending
                    const uint32_t number = idle ? 7u : value & 0xffffu, halfwords = idle ? 0u : 1u;
                    GA2T_CHECK(get32(record + 4u) == ((halfwords << 16) | number));
                    GA2T_CHECK(get32(record + 8u) == (idle ? 0xeeeeeeeeu : 0xeeeeabcdu));
                    GA2T_CHECK(get32(state) == 0xffffffffu && get32(state - 4u) == 0u);
                    GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 6u + halfwords);
                    GA2T_CHECK(get32(kData_Word_SndCmdSerial_t185) == 8u);
                    // the lock was released again
                    GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
                    (void)result;
                }
        }

        // ------------------------------------------------------------------------------------------ C04580
        void timerCases()
        {
            const uint32_t state = kData_Obj_TimerState_t203;
            for (const uint64_t kind : {2ull, 0x100000000ull, 0xffffffffffffffffull})
                for (const bool guest : {false, true})
                {
                    World world;
                    const uint32_t mode = 0x00630000u;
                    put32(state, mode);
                    put32(mode, 0x00000c03u);
                    put32(state - 4u, 0x80005555u); // negative: the release before has nothing to do
                    world.run(
                        [&](R5900Context &c, PS2Runtime &rt) {
                            if (guest)
                                (void)enter<&Common_RestartTimerState_C04580>(kAddr_Common_RestartTimerState_C04580, c, rt,
                                                                              {kind});
                            else
                            {
                                set(c, 29u, kSp);
                                ::ga2::g_env.ctx = &c;
                                Common_RestartTimerState_C04580(kind);
                            }
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    GA2T_CHECK(get32(state - 4u) == static_cast<uint32_t>(kind));
                    GA2T_CHECK(get32(mode) == 0x00000083u); // bits 10 and 11 cleared, bit 7 set
                }
        }

        // ------------------------------------------------------------------------------------------ C05949
        void loadModuleCases()
        {
            constexpr uint32_t kPath = 0x00640000u, kArgs = 0x00641000u;
            const uint32_t client = kData_Sif_ClientLf_t190, block = kData_Buf_LfReceive_t190;
            struct Case
            {
                bool notBound;
                int64_t length;
                uint32_t args; // offset, or none
            };
            constexpr uint32_t kNone = 0xffffffffu;
            for (const Case &k : {Case{false, 5, 0u}, Case{false, 9, kNone}, Case{false, 0x200, 1u}, Case{true, 5, 0u}})
            {
                World world;
                rpc203(client, k.notBound ? 0u : 4u);
                put32(kData_Word_LfBound_t190, k.notBound ? 0xffffffffu : 0u);
                put32(kData_Word_834068, 0u);
                put32(kData_Word_2d2518, 0u);
                put32(kData_Word_2d25dc, kText203);
                put32(kText203, 0u);
                std::memset(mem(block), 0xaa, 0x200u);
                for (uint32_t i = 0; i < 0x120u; ++i)
                    *mem(kArgs + i) = static_cast<uint8_t>(1u + i % 250u);
                std::memcpy(mem(kPath), "host:mod", 9u);
                const uint32_t args = k.args == kNone ? 0u : kArgs + k.args;
                std::vector<uint8_t> was(0x200u);
                int calls = 0;
                int32_t result = 1234;
                served203(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&Sce_SifLoadModule_C05949>(
                            kAddr_Sce_SifLoadModule_C05949, c, rt, {kPath, static_cast<uint64_t>(k.length), args}));
                    },
                    [&] {
                        ++calls;
                        std::memcpy(was.data(), mem(block), was.size());
                        put32(block, 0x31u);
                        put32(block + 4u, 0x62u);
                    },
                    nullptr);
                GA2T_CHECK(result == (k.notBound ? -65536 : 0x31));
                GA2T_CHECK(calls == (k.notBound ? 0 : 1));
                if (k.notBound)
                    continue;
                const uint32_t copied = args == 0u ? 0u : k.length >= 0xfd ? 0xfcu : static_cast<uint32_t>(k.length);
                uint32_t length;
                std::memcpy(&length, was.data(), 4u);
                GA2T_CHECK(length == copied && std::memcmp(was.data() + 8u, "host:mod", 9u) == 0);
                for (uint32_t i = 0; i < copied; ++i)
                    GA2T_CHECK(was[0x104u + i] == *mem(args + i));
            }
        }

        // ------------------------------------------------------------------------------------------ C05115
        void cdCheckCases()
        {
            constexpr uint32_t kSelf = 0x00640000u;
            const uint32_t client = kData_Sif_ClientCdStatus_t195, answer = kData_Buf_CdReadyReceive_t192;
            struct Case
            {
                uint32_t own;
                int32_t status;
                uint32_t flag;
                int32_t want;
            };
            for (const Case &k : {Case{1u, 1, 1u, 1}, Case{0x80000000u, 1, 1u, 1}, Case{0u, 1, 0u, 0}, Case{0u, 1, 5u, 0},
                                  Case{0u, 0, 0u, 1}, Case{0u, -1, 0u, 1}, Case{0u, 2, 1u, 0},
                                  Case{0u, 6, 0x80000000u, 0}})
                for (const bool guest : {false, true})
                {
                    World world;
                    int sema = 0;
                    cdLibrary203(world, kData_Word_CdScmdBound_t190, &sema, kData_Word_CdScmdSema_t190, true);
                    rpc203(client, 4u);
                    put32(kSelf, k.own);
                    put32(kData_Word_CdErrorFlag_t203, k.flag);
                    int calls = 0;
                    int32_t result = 1234;
                    served203(
                        world, client,
                        [&](R5900Context &c, PS2Runtime &rt) {
                            if (guest)
                                result = static_cast<int32_t>(enter<&Game_IsCdCheckPassed_C05115>(
                                    kAddr_Game_IsCdCheckPassed_C05115, c, rt, {kSelf}));
                            else
                            {
                                set(c, 29u, kSp);
                                ::ga2::g_env.ctx = &c;
                                result = Game_IsCdCheckPassed_C05115(gptr<const int32_t>(kSelf));
                            }
                        },
                        [&] {
                            ++calls;
                            put32(answer, static_cast<uint32_t>(k.status));
                        },
                        nullptr);
                    GA2T_CHECK(result == k.want);
                    GA2T_CHECK(calls == (k.own == 0u ? 1 : 0));
                }
        }

        // ------------------------------------------------------------------------------------------ C05074
        void spuCases()
        {
            constexpr uint32_t kObject = 0x00640000u;
            const uint32_t client = kData_Obj_SdRemoteClient_t185, buffer = kData_Buf_SdRemote_t185;
            for (const uint32_t half : {0u, 1u, 0xffffu})
                for (const bool guest : {false, true})
                {
                    World world;
                    rpc203(client, 16u);
                    std::memset(mem(buffer), 0, 0x40u);
                    std::memset(mem(kObject), 0, 0x80u);
                    t115test::put16(kObject + 4u, static_cast<uint16_t>(half));
                    for (uint32_t i = 0; i < 6u; ++i)
                        put32(kObject + 0x60u + 4u * i, 0x80000000u + 0x111u * (i + 1u));
                    std::vector<std::pair<uint32_t, uint32_t>> sent;
                    int32_t result = 1234;
                    served203(
                        world, client,
                        [&](R5900Context &c, PS2Runtime &rt) {
                            if (guest)
                                result = static_cast<int32_t>(enter<&Game_ApplySpuVoiceWords_C05074>(
                                    kAddr_Game_ApplySpuVoiceWords_C05074, c, rt, {kObject}));
                            else
                            {
                                set(c, 29u, kSp);
                                ::ga2::g_env.ctx = &c;
                                result = Game_ApplySpuVoiceWords_C05074(gptr<const void>(kObject));
                            }
                        },
                        [&] {
                            sent.emplace_back(get32(buffer + 4u), get32(buffer + 8u));
                            put32(buffer, 100u + static_cast<uint32_t>(sent.size()));
                            std::memset(mem(kEntries203), 0, 0x400u);
                        },
                        nullptr);
                    const std::vector<std::pair<uint32_t, uint32_t>> want{
                        {0x980u, 0x80000111u},       {0xa80u, 0x80000333u},        {0x981u, 0x80000222u},
                        {0xa81u, 0x80000444u},       {half | 0xf80u, 0x80000555u}, {half | 0x1080u, 0x80000666u}};
                    GA2T_CHECK(sent == want);
                    GA2T_CHECK(result == 106);
                }
        }

        // ------------------------------------------------------------------------------------------ C05219
        void mediaModeCases()
        {
            const uint32_t client = kData_Sif_ClientCdScmd_t203, send = kData_Buf_CdMmodeSend_t203,
                           receive = kData_Buf_CdMmodeReceive_t203;
            struct Case
            {
                bool free;
                uint32_t slots;
                int32_t mode, reply;
            };
            for (const Case &k : {Case{false, 4u, 1, 9}, Case{true, 4u, 2, 0x55}, Case{true, 4u, -3, -7}, Case{true, 0u, 4, 9}})
            {
                World world;
                int sema = 0;
                cdLibrary203(world, kData_Word_CdScmdBound_t190, &sema, kData_Word_CdScmdSema_t190, k.free);
                rpc203(client, k.slots);
                put32(client + 0x28u, 0x22u);
                put32(client + 0x2cu, 8u);
                put32(client + 0x30u, 12u);
                put32(send, 0x5555u);
                int calls = 0;
                int32_t result = 1234;
                served203(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(
                            enter<&sceCdMmode>(kAddr_sceCdMmode, c, rt, {static_cast<uint64_t>(k.mode)}));
                    },
                    [&] {
                        ++calls;
                        GA2T_CHECK(get32(kEntries203 + 0x20u) == 0x22u && get32(kEntries203 + 0x24u) == 8u);
                        GA2T_CHECK(get32(kEntries203 + 0x28u) == receive && get32(kEntries203 + 0x2cu) == 12u);
                        put32(receive, static_cast<uint32_t>(k.reply));
                    },
                    nullptr);
                const bool sent = k.free && k.slots != 0u;
                GA2T_CHECK(result == (sent ? k.reply : 0));
                GA2T_CHECK(calls == (sent ? 1 : 0));
                GA2T_CHECK(get32(send) == (k.free ? static_cast<uint32_t>(k.mode) : 0x5555u));
                GA2T_CHECK(world.count(sema) == (k.free ? 1 : 0));
            }
        }

        // ------------------------------------------------------------------------------------------ C05227
        void streamReadCases()
        {
            const uint32_t client = kData_Sif_ClientCdStream_t195, block = kData_Buf_CdStreamSend_t195,
                           answer = kData_Buf_CdStreamReceive_t195;
            constexpr uint32_t kBuffer = 0x00700000u, kErr = 0x00641000u;
            struct Case
            {
                uint64_t sectors;
                uint64_t mode;
                uint32_t init;
                int32_t debug;
                std::vector<uint32_t> answers; // (error << 16) | count
                int32_t want;
                uint32_t err;
                int delays;
            };
            const Case cases[] = {
                {10u, 1u, 0u, 0, {}, 0, 0x5555u, 0},
                {10u, 0u, 0u, 1, {}, 0, 0x5555u, 0},
                {10u, 0u, 1u, 0, {0x00030004u}, 4, 3u, 0},
                {10u, 0u, 1u, 1, {0xffff0000u}, 0, 0xffffu, 0},
                {10u, 1u, 1u, 0, {10u}, 10, 0u, 0},
                {10u, 0x100000000ull, 1u, 0, {3u, 0u, 7u}, 10, 0u, 1},
                {10u, 1u, 1u, 1, {3u, 0x00050000u}, 3, 5u, 0},
                {10u, 1u, 1u, 1, {0x00060002u, 8u}, 10, 6u, 0},
                {10u, 1u, 1u, 0, {0x00070004u, 0x00080000u}, 4, 8u, 0},
                {10u, 1u, 1u, 0, {0x0009000au}, 10, 9u, 0},
                // the count is compared as the whole register: it is never reached
                {0x100000004ull, 1u, 1u, 0, {4u, 0x00020000u}, 4, 2u, 0},
            };
            for (const Case &k : cases)
            {
                World world;
                int sema = 0;
                cdLibrary203(world, kData_Word_CdNcmdBound_t190, &sema, kData_Word_CdNcmdSema_t190, true);
                spy203(world.runtime);
                rpc203(client, 16u);
                put32(kData_Word_CdStreamDebug_t203, static_cast<uint32_t>(k.debug));
                put32(kData_Word_CdStreamInit_t203, k.init);
                put32(kErr, 0x5555u);
                size_t calls = 0u;
                uint32_t done = 0u;
                int delays = 0;
                int32_t result = 1234;
                served203(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(
                            enter<&sceCdStRead>(kAddr_sceCdStRead, c, rt, {k.sectors, kBuffer, k.mode, kErr}));
                    },
                    [&] {
                        const uint32_t count = static_cast<uint32_t>(k.sectors);
                        GA2T_CHECK(calls < k.answers.size());
                        GA2T_CHECK(get32(block + 4u) == count - done && get32(block + 8u) == kBuffer + (done << 11));
                        GA2T_CHECK(get32(block) == 0u && get32(block + 0xcu) == 2u);
                        const uint32_t word = calls < k.answers.size() ? k.answers[calls] : 0x00010000u;
                        ++calls;
                        done += word & 0xffffu;
                        put32(answer, word);
                        std::memset(mem(kEntries203), 0, 0x400u);
                    },
                    &delays);
                GA2T_CHECK(result == k.want && get32(kErr) == k.err);
                GA2T_CHECK(calls == k.answers.size());
                GA2T_CHECK(delays == k.delays);
                std::vector<Print203> mine;
                for (const Print203 &p : g_prints203)
                    if (p.format == kData_Str_CdStRead_t203 || p.format == kData_Str_CdStReadError_t203 ||
                        p.format == kData_Str_CdStReadEnd_t203)
                        mine.push_back(p);
                std::vector<uint32_t> formats;
                if (k.debug > 0)
                {
                    formats.push_back(kData_Str_CdStRead_t203);
                    if (k.init != 0u && k.mode != 0u)
                    {
                        for (const uint32_t word : k.answers)
                            if ((word >> 16) != 0u)
                                formats.push_back(kData_Str_CdStReadError_t203);
                        formats.push_back(kData_Str_CdStReadEnd_t203);
                    }
                }
                GA2T_CHECK(mine.size() == formats.size());
                for (size_t i = 0; i < mine.size() && i < formats.size(); ++i)
                    GA2T_CHECK(mine[i].format == formats[i]);
                if (!mine.empty())
                    GA2T_CHECK(mine[0].args[0] == k.sectors);
                if (mine.size() > 2u && k.answers[0] == 0x00060002u) // done, got, sectors, error
                    GA2T_CHECK(mine[1].args[0] == 2u && mine[1].args[1] == 2u && mine[1].args[2] == 10u &&
                               mine[1].args[3] == 6u);
            }
        }

        // ------------------------------------------------------------------------------------------ C05374
        void seedInit203(uint32_t slots)
        {
            seedScream203(kData_Sif_ClientScreamA_t203);
            rpc203(kData_Sif_ClientScreamA_t203, slots);
            put32(kData_Sif_ClientScreamA_t203 + 4u, 0x55u);
            std::memset(mem(kData_Sif_ClientScreamB_t203), 0, 0x40u);
            put32(kData_Word_ScreamFlagsA_t203 - 4u, 0x11111111u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kData_Word_ScreamFlagsA_t203 + 4u * i, 0x22222222u);
            put32(kData_Word_ScreamFlagsB_t203, 0x33333333u);
            put32(kData_Word_ScreamLoadPending_t190, 0x44444444u);
            put32(kData_Buf_ScreamAreaA_t203, 0x55555555u);
            put32(kData_Buf_ScreamAreaB_t203, 0x66666666u);
            for (uint32_t i = 0; i < 6u; ++i)
                put32(kData_Buf_ScreamInit_t203 + 4u * i, 0x77777777u);
        }

        void screamInitCases()
        {
            const uint32_t first = kData_Sif_ClientScreamA_t203, second = kData_Sif_ClientScreamB_t203;
            struct Case
            {
                uint32_t flags;
                int firstTries, secondTries;
            };
            for (const Case &k : {Case{0u, 1, 1}, Case{2u, 2, 1}, Case{0xfffffffdu, 1, 3}, Case{3u, 1, 1}})
            {
                World world;
                seedInit203(4u);
                int binds[2]{};
                bool replied = false;
                uint32_t sent[4]{}, block[2]{};
                uint64_t saved[9]{};
                uint32_t stage = 0u;
                turn203() = [&](PS2Runtime &rt) {
                    const uint32_t client = stage == 0u ? first : second;
                    const int id = static_cast<int32_t>(get32(client + 8u));
                    if (stage > 1u || id <= 0)
                        return;
                    const auto *sema = rt.eeScheduler().semaphore(id);
                    if (!sema || sema->waiters.size() != 1u)
                        return;
                    // the answered packet goes back to the pool (the server does that)
                    std::memset(mem(kEntries203), 0, 0x400u);
                    if (++binds[stage] == (stage == 0u ? k.firstTries : k.secondTries))
                    {
                        put32(client + 0x14u, kServer203);
                        put32(client + 0x24u, kServer203);
                        ++stage;
                    }
                    put32(client + 8u, 0u);
                    rt.eeScheduler().signalSemaphore(id, false);
                };
                world.runtime.registerFunction(kWriterPc, &turnThread203);
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        onBusy203(rt, [&] {
                            if (stage < 2u)
                                return;
                            const uint32_t client = kData_Sif_ClientQueue_t186;
                            if (!replied && get32(client) != 0u && get32(kEntries203 + 0x28u) == kData_Obj_ScreamRpcReceive_t195)
                            {
                                block[0] = get32(kData_Buf_ScreamRpcSend_t195);
                                block[1] = get32(kData_Buf_ScreamRpcSend_t195 + 4u);
                            }
                            answerScream203(&replied, sent, 1u);
                        });
                        for (unsigned r = 16u; r < 24u; ++r)
                            set(c, r, 0x1111111100000000ull + r);
                        set(c, 30u, 0x111111110000001eull);
                        (void)enter<&Sce_ScreamInit_C05374>(kAddr_Sce_ScreamInit_C05374, c, rt, {k.flags});
                        for (uint32_t i = 0; i < 9u; ++i)
                            saved[i] = get64Frame(kSp - 0xb0u + 0x20u + 0x10u * i);
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                turn203() = nullptr;
                g_iop203 = nullptr;
                GA2T_CHECK(binds[0] == k.firstTries && binds[1] == k.secondTries && replied);
                const uint32_t init = kData_Buf_ScreamInit_t203;
                GA2T_CHECK(sent[0] == 0u && sent[1] == 8u && block[0] == init && block[1] == k.flags);
                GA2T_CHECK(get32(kData_Ptr_QueueSend_t186) == kData_Buf_ScreamAreaA_t203 &&
                           get32(kData_Ptr_QueueSend_t186 + 4u) == kData_Buf_ScreamAreaB_t203);
                GA2T_CHECK(get32(kData_Ptr_QueueReceive_t186) == kData_Buf_ScreamAreaC_t203 &&
                           get32(kData_Ptr_QueueReceive_t186 + 4u) == kData_Buf_ScreamAreaD_t203);
                GA2T_CHECK(get32(kData_Ptr_ScreamRecords_t190) == kData_Buf_ScreamAreaE_t203 &&
                           get32(kData_Ptr_ScreamRecords_t190 + 4u) == kData_Buf_ScreamAreaF_t203);
                GA2T_CHECK(get32(kData_Word_QueueQuiet_t186) == ((k.flags & 2u) != 0u ? 1u : 0u));
                GA2T_CHECK(get32(kData_Word_ScreamFlagsA_t203) == 0u &&
                           get32(kData_Word_ScreamFlagsA_t203 + 4u) == 0x22222222u &&
                           get32(kData_Word_ScreamFlagsA_t203 + 8u) == 0u &&
                           get32(kData_Word_ScreamFlagsA_t203 + 12u) == 0u &&
                           get32(kData_Word_ScreamFlagsA_t203 - 4u) == 0x11111111u);
                GA2T_CHECK(get32(kData_Word_ScreamLoadPending_t190) == 0u && get32(kData_Word_ScreamFlagsB_t203) == 0u);
                GA2T_CHECK(get32(kData_Buf_ScreamAreaA_t203) == 0u && get32(kData_Buf_ScreamAreaB_t203) == 0u);
                GA2T_CHECK(get32(init) == 0u && get32(init + 0x10u) == 0u && get32(init + 4u) == 0x77777777u);
                GA2T_CHECK(get32(kData_Word_QueueFree_t186) == 0xffcu && get32(kData_Word_QueueFree_t186 + 4u) == 0xffcu);
                // fp and s7..s0 at +0x20..+0xa0
                const unsigned order[9]{30u, 23u, 22u, 21u, 20u, 19u, 18u, 17u, 16u};
                for (uint32_t i = 0; i < 9u; ++i)
                    GA2T_CHECK(saved[i] == 0x1111111100000000ull + order[i]);
            }
            // a refused bind: the message, then the routine stays for good
            for (const uint32_t flags : {0u, 2u})
            {
                World world;
                seedInit203(0u);
                std::memcpy(mem(kData_Str_ScreamBindError_t203), "no %s %d", 9u);
                std::memcpy(mem(kData_Str_ScreamSourceFile_t203), "file", 5u);
                struct Hang
                {
                };
                bool hung = false;
                unsigned looks = 0u;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        std::function<void()> look = [&] {
                            rt.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 64u);
                            if (!t160test::printed().empty() && ++looks == 8u)
                                throw Hang{};
                        };
                        onBusy203(rt, look);
                        try
                        {
                            (void)enter<&Sce_ScreamInit_C05374>(kAddr_Sce_ScreamInit_C05374, c, rt, {flags});
                        }
                        catch (const Hang &)
                        {
                            hung = true;
                        }
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                g_iop203 = nullptr;
                GA2T_CHECK(hung && t160test::printed() == "no file 216");
                GA2T_CHECK(get32(kData_Word_ScreamFlagsA_t203) == 0x22222222u);
            }
        }
    }

    int runW203Small()
    {
        const int before = counters().failures;
        mcStartCases();
        screamCommandCases();
        soundStateCases();
        timerCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW203Small);

    int runW203Sdk()
    {
        const int before = counters().failures;
        loadModuleCases();
        cdCheckCases();
        spuCases();
        mediaModeCases();
        streamReadCases();
        screamInitCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW203Sdk);
}
GA2_END_DISC_NS
