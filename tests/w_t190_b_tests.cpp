// t190 tests: the natives that wait on the kernel, SIF or hardware: the sound commands, the CD command pre-checks, the
// loader and file service bindings and the MPEG flush jump. See w_t169_support.h for what the fixture observes.
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t81.h"
#include "w_t176_support.h"

#include <chrono>
#include <string>
#include <thread>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;

    namespace
    {
        constexpr uint32_t kServer = 0x00020000u, kCmdBuffer = 0x00030000u, kEntries = 0x00610000u, kRunning = 0x00616000u;
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        std::string g_printed190;
        std::function<void()> g_atPrint190; // run at the end of each printed line, by natives and originals alike

        void captureEmit190(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const char c = static_cast<char>(get(*ctx, 6u) & 0xffu);
            if (c != '\0')
                g_printed190.push_back(c);
            if (c == '\n' && g_atPrint190)
                g_atPrint190();
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void text190(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        uint32_t half190(uint32_t at)
        {
            uint16_t h;
            std::memcpy(&h, mem(at), 2);
            return h;
        }
        void putHalf190(uint32_t at, uint32_t v)
        {
            const uint16_t h = static_cast<uint16_t>(v);
            std::memcpy(mem(at), &h, 2);
        }
        uint32_t byte190(uint32_t at) { return *mem(at); }

        void seedPrinter190(PS2Runtime &runtime)
        {
            constexpr uint32_t tables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
            const uint32_t base = tables[GA2_DISC];
            for (unsigned i = 0u; i < 89u; ++i)
                put32(base + i * 4u, kFormatter + 0x7ccu);
            put32(base + 4u * static_cast<uint32_t>('d' - ' '), kFormatter + 0x364u);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            runtime.registerFunction(kFormatter + 0x59cu, &captureEmit190);
            runtime.registerFunction(kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>);
            runtime.registerFunction(kAddr_Libc_EmitBufferedDiagnosticChar_C05842, &captureEmit190);
            g_printed190.clear();
            g_atPrint190 = nullptr;
        }

        // `slots` free packet slots; the client's server and record id
        void seedRpc190(uint32_t client, uint32_t slots)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries), 0, 0x800u);
            put32(table, 7u);
            put32(table + 4u, kEntries);
            put32(table + 8u, slots);
            put32(kData_Word_SifCmdData_t157, kCmdBuffer);
            std::memset(mem(client), 0, 0x30u);
            put32(client + 0x14u, kServer);
        }

        // A native entered by address cannot be switched away at a delay loop (nothing is registered at its pc to resume),
        // so its due checkpoint is only noted; registered code is served as usual.
        decltype(::ga2::abi::g_checkpointService) g_realService190 = nullptr;
        bool service190(PS2Runtime &runtime, R5900Context *ctx)
        {
            return ctx && runtime.hasFunction(ctx->pc) ? g_realService190(runtime, ctx) : true;
        }

        // Runs `body` on the waiter thread; each of its blocking RPC waits on `client` is answered by `answer(k)`.
        void served190(World &world, uint32_t client, unsigned waits, const Body &body,
                       const std::function<void(unsigned)> &answer)
        {
            unsigned seen = 0;
            bool done = false;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    if (::ga2::abi::g_checkpointService != &service190)
                    {
                        g_realService190 = ::ga2::abi::g_checkpointService;
                        ::ga2::abi::g_checkpointService = &service190;
                    }
                    body(c, rt);
                    done = true;
                },
                [&](R5900Context &, PS2Runtime &rt) {
                    // A transfer to the waiter may restart this thread at its entry: how far it got is in `seen`.
                    while (!done && seen < waits)
                    {
                        const int id = static_cast<int32_t>(get32(client + 8u));
                        if (world.waiters(id) != 1u)
                            break;
                        answer(seen++);
                        rt.eeScheduler().signalSemaphore(id, false);
                        rt.eeScheduler().transferIfRequested(false); // the waiter runs up to its next wait
                    }
                },
                2);
            GA2T_CHECK(done && seen == waits);
        }

        // ------------------------------------------------------------------------------------------ sound commands
        void seedSound190(PS2Runtime &runtime)
        {
            seedPrinter190(runtime);
            text190(kData_Str_SndStartError_t185, "E0\n");
            text190(kData_Str_SndStartPrevious_t185, "E1 %d\n");
            text190(kData_Str_SndStartMustEnd_t185, "E2\n");
            text190(kData_Str_SndAddError_t185, "E9\n");
            text190(kData_Str_SndAddFull_t185, "F\n");
            text190(kData_Str_SndFlushBusy_t185, "");
            text190(kData_Str_SndFlushDone_t185, "");
            text190(kData_Str_SndResetStart_t190, "R0\n");
            text190(kData_Str_SndResetAgain_t190, "R1\n");
            text190(kData_Str_SndResetWarnA_t190, "W0\n");
            text190(kData_Str_SndResetWarnB_t190, "W1\n");
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndRpcSent_t185, 0u);
            seedRpc190(kData_Obj_SndRpcClient_t185, 16u);
        }

        // the record at halfword 0 of the command buffer
        bool record190(uint32_t command, std::initializer_list<uint16_t> data)
        {
            const uint32_t record = kData_Buf_SndCmd_t185;
            bool good = half190(record + 4u) == command && half190(record + 6u) == data.size();
            uint32_t at = record + 8u;
            for (const uint16_t v : data)
            {
                good = good && half190(at) == v;
                at += 2u;
            }
            if (!good)
                std::fprintf(stderr, "t190 record: got %x count %x data %x %x %x\n", half190(record + 4u),
                             half190(record + 6u), half190(record + 8u), half190(record + 10u), half190(record + 12u));
            return good;
        }

        template <class Fn>
        void onThread190(World &world, Fn body)
        {
            world.run(body, [](R5900Context &, PS2Runtime &) {}, 2);
        }
        bool unlocked190() { return get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu; }

        void pairCases()
        {
            struct Case
            {
                uint32_t id;
                int16_t a, b;
                uint32_t previous;
                bool full;
            };
            const Case cases[] = {{0u, 0x1234, -2, 0xffffffffu, false},  {0x2fu, -32768, 32767, 0xffffffffu, false},
                                  {0x10001u, 5, 6, 0xffffffffu, false},  {0x30u, 5, 6, 0xffffffffu, false},
                                  {0xffffu, 5, 6, 0xffffffffu, false},   {3u, 7, 8, 5u, false},
                                  {3u, 7, 8, 0xffffffffu, true}};
            for (const Case &c : cases)
            {
                World world;
                seedSound190(world.runtime);
                put32(kData_Word_SndCmd_t185, c.previous);
                put32(kData_Word_SndCmdCount_t185, 0u);
                putHalf190(kData_Half_SndCmdFull_t185, c.full ? 1u : 0u);
                const uint32_t voice = c.id & 0xffffu;
                put32(kData_PairTab250 + 4u * (voice & 0x3fu), 0u);
                int32_t result = 99;
                onThread190(world, [&](R5900Context &x, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&Game_SoundSetVoicePair_C04228>(
                        kAddr_Game_SoundSetVoicePair_C04228, x, rt,
                        {c.id, static_cast<uint64_t>(static_cast<int64_t>(c.a)), static_cast<uint64_t>(static_cast<int64_t>(c.b))}));
                });
                GA2T_CHECK(unlocked190());
                if (voice >= 0x30u)
                {
                    GA2T_CHECK(result == -1 && g_printed190.empty() && get32(kData_Word_SndCmdCount_t185) == 0u);
                    continue;
                }
                GA2T_CHECK(result == 0);
                GA2T_CHECK(half190(kData_PairTab190 + 2u * voice) == static_cast<uint16_t>(c.a));
                GA2T_CHECK(half190(kData_PairTab1F0 + 2u * voice) == static_cast<uint16_t>(c.b));
                const std::string start = c.previous == 0xffffffffu ? "" : "E0\nE1 5\nE2\n";
                const std::string added = c.full ? "E9\nF\nE9\nF\nE9\nF\n" : "";
                GA2T_CHECK(g_printed190 == start + added);
                const uint32_t command = c.previous == 0xffffffffu ? 2u : c.previous;
                if (c.full)
                    GA2T_CHECK(record190(command, {}));
                else
                    GA2T_CHECK(record190(command, {static_cast<uint16_t>(voice), static_cast<uint16_t>(c.a),
                                                   static_cast<uint16_t>(c.b)}));
            }
        }

        void stopCases()
        {
            struct Case
            {
                int64_t id;
                uint32_t mapped; // the byte of the table for id - 0x40
                bool queued;
                uint32_t voice;
                uint32_t previous;
            };
            const Case cases[] = {{-1, 0u, false, 0u, 0xffffffffu},
                                  {static_cast<int64_t>(0x8000000000000001ull), 0u, false, 0u, 0xffffffffu},
                                  {0, 0u, true, 0u, 0xffffffffu},
                                  {0x3f, 0u, true, 0x3fu, 0xffffffffu},
                                  {0x3f, 0u, true, 0x3fu, 5u},
                                  {0x40, 9u, true, 9u, 0xffffffffu},
                                  {0x6f, 0x2eu, true, 0x2eu, 0xffffffffu},
                                  {0x41, 0xffu, false, 0u, 0xffffffffu},
                                  {0x70, 3u, false, 0u, 0xffffffffu},
                                  {0x100000000ll, 3u, false, 0u, 0xffffffffu}};
            for (const Case &c : cases)
            {
                World world;
                seedSound190(world.runtime);
                put32(kData_Word_SndCmd_t185, c.previous);
                put32(kData_Word_SndCmdCount_t185, 0u);
                const uint32_t key = static_cast<uint32_t>(c.id) - 0x40u;
                if (c.id >= 0x40 && c.id < 0x100)
                    *mem(kData_Buf_SndVoiceMap_t190 + key) = static_cast<uint8_t>(c.mapped);
                int32_t result = 99;
                onThread190(world, [&](R5900Context &x, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&Game_SoundStopVoice_C04230>(
                        kAddr_Game_SoundStopVoice_C04230, x, rt, {static_cast<uint64_t>(c.id)}));
                });
                GA2T_CHECK(result == (c.queued ? 0 : -1) && unlocked190());
                if (!c.queued)
                {
                    GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu && get32(kData_Word_SndCmdOffset_t185) == 0u);
                    continue;
                }
                GA2T_CHECK(byte190(kData_Buf_SndVoiceState_t190 + c.voice) == 3u);
                if (c.id >= 0x40)
                    GA2T_CHECK(byte190(kData_Buf_SndVoiceMap_t190 + key) == 0xffu);
                GA2T_CHECK(g_printed190 == (c.previous == 0xffffffffu ? "" : "E0\nE1 5\nE2\n"));
                GA2T_CHECK(record190(c.previous == 0xffffffffu ? 5u : c.previous, {static_cast<uint16_t>(c.voice)}));
            }
        }

        void limitCases()
        {
            struct Case
            {
                int64_t value;
                uint32_t limit, previous;
                bool queued;
            };
            const Case cases[] = {{2, 3u, 0xffffffffu, true},           {3, 3u, 0xffffffffu, false},
                                  {-5, 3u, 0xffffffffu, true},          {0x100000000ll, 3u, 0xffffffffu, false},
                                  {-1, 0x80000000u, 0xffffffffu, false}, {0x12345, 0x20000u, 5u, true}};
            for (const Case &c : cases)
            {
                World world;
                seedSound190(world.runtime);
                put32(kData_Word_SndCmd_t185, c.previous);
                put32(kData_Word_SndCmdCount_t185, 0u);
                put32(kData_Word_SndValueLimit_t190, c.limit);
                int32_t result = 99;
                onThread190(world, [&](R5900Context &x, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&Game_SoundCommand2E_C04325>(
                        kAddr_Game_SoundCommand2E_C04325, x, rt, {static_cast<uint64_t>(c.value)}));
                });
                GA2T_CHECK(result == (c.queued ? 0 : -1) && unlocked190());
                if (!c.queued)
                {
                    GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu && g_printed190.empty());
                    continue;
                }
                GA2T_CHECK(g_printed190 == (c.previous == 0xffffffffu ? "" : "E0\nE1 5\nE2\n"));
                GA2T_CHECK(record190(c.previous == 0xffffffffu ? 0x2eu : c.previous, {static_cast<uint16_t>(c.value)}));
            }
        }

        void seedReset190(PS2Runtime &runtime, uint32_t mode, uint32_t argument, uint32_t skip, uint32_t result)
        {
            seedSound190(runtime);
            *mem(kData_Byte_SndResetMode_t190) = static_cast<uint8_t>(mode);
            *mem(kData_Byte_SndResetArg_t190) = static_cast<uint8_t>(argument);
            *mem(kData_Byte_SndResetSkip_t190) = static_cast<uint8_t>(skip);
            put32(kData_Word_SndResetResult_t190, result);
            put32(kData_Word_SndResetSaved_t190, 0u);
            put32(kData_Word_SndResetValue_t190, 0x80001234u);
        }
        std::string warning190(uint32_t argument, uint32_t result)
        {
            return result == 1u && argument == 0u ? "W0\nW1\n" : "";
        }

        void resetCases()
        {
            for (const uint32_t mode : {0u, 2u, 0xffu})
                for (const uint32_t argument : {0u, 1u, 7u})
                    for (const uint32_t previous : {0u, 1u})
                    {
                        World world;
                        seedReset190(world.runtime, mode, argument, 0u, previous);
                        put32(kData_Word_SndResetSaved_t190, 9u);
                        int32_t result = 99;
                        onThread190(world, [&](R5900Context &x, PS2Runtime &rt) {
                            result = static_cast<int32_t>(enter<&Game_SoundResetStep_C04262>(
                                kAddr_Game_SoundResetStep_C04262, x, rt, {}));
                        });
                        GA2T_CHECK(result == (argument == 1u ? -2 : static_cast<int32_t>(0x80001234u)));
                        GA2T_CHECK(g_printed190 == warning190(argument, previous));
                        GA2T_CHECK(get32(kData_Word_SndResetSaved_t190) == 0u &&
                                   get32(kData_Word_SndResetResult_t190) == argument);
                        GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
                    }
            struct Case
            {
                uint32_t skip, argument, saved;
                bool busy, pending;
            };
            const Case cases[] = {{0u, 0u, 0u, false, false}, {1u, 0u, 4u, false, false}, {0u, 1u, 4u, true, false},
                                  {1u, 0u, 0u, true, false},  {0u, 0u, 4u, false, true}};
            for (const Case &c : cases)
            {
                World world;
                seedReset190(world.runtime, 1u, c.argument, c.skip, 1u);
                put32(kData_Word_SndResetSaved_t190, c.saved);
                if (c.pending)
                    put32(kData_Word_SndCmd_t185, 5u);
                const uint32_t client = kData_Obj_SndRpcClient_t185;
                if (c.busy) // the previous call still running: the first flushes give up until it ends
                {
                    put32(client, kRunning);
                    put32(client + 4u, 9u);
                    put32(kRunning + 0x18u, 9u);
                    put32(kRunning + 0x10u, 1u);
                }
                int32_t result = 99;
                std::thread iop; // ends the previous call a while later, for natives and originals alike
                if (c.busy)
                    iop = std::thread([at = mem(kRunning + 0x10u)] {
                        std::this_thread::sleep_for(std::chrono::milliseconds(100));
                        std::memset(at, 0, 4u);
                    });
                served190(
                    world, client, c.skip == 0u ? 2u : 1u,
                    [&](R5900Context &x, PS2Runtime &rt) {
                        result = static_cast<int32_t>(
                            enter<&Game_SoundResetStep_C04262>(kAddr_Game_SoundResetStep_C04262, x, rt, {}));
                    },
                    [&](unsigned k) {
                        GA2T_CHECK(half190(kData_Buf_SndRpcSend_t185 + 4u) ==
                                   (k != 0u ? 0x35u : c.pending ? 5u : 0x37u));
                        put32(kData_Word_SndRpcSent_t185, 0u);
                        put32(client, 0u); // the reply frees the call's packet: the client is idle again
                    });
                if (iop.joinable())
                    iop.join();
                GA2T_CHECK(result == -1 && unlocked190());
                std::string want = c.saved == 0u ? "R0\n" : "";
                if (c.pending)
                    want += "E0\nE1 5\nE2\n";
                if (c.skip == 0u)
                    want += "R1\n";
                want += warning190(c.argument, 1u);
                GA2T_CHECK(g_printed190 == want);
                GA2T_CHECK(get32(kData_Word_SndResetSaved_t190) == 1u &&
                           get32(kData_Word_SndResetResult_t190) == c.argument);
            }
        }

        // the service id of the bind request now waiting (sid at +0x20 of the newest packet that has one)
        bool asked190(uint32_t service)
        {
            for (uint32_t i = 0; i < 16u; ++i)
                for (uint32_t o = 0x14u; o <= 0x30u; o += 4u)
                    if (get32(kEntries + 0x40u * i + o) == service)
                        return true;
            return false;
        }

        // ------------------------------------------------------------------------------------------ CD pre-checks
        struct Cd
        {
            bool scmd;
            uint32_t sema, number, bound, client, service, busyText, bindText;
        };
        enum class Path
        {
            Taken,      // the semaphore is not free
            Running,    // a command is still running
            Bound,      // already bound
            Binds,      // binds at once
            NoServer,   // the first answer has no server yet
            NoPacket,   // the first bind fails
        };

        void cdCase(const Cd &cd, Path path, uint32_t debug)
        {
            World world;
            seedPrinter190(world.runtime);
            seedRpc190(cd.client, path == Path::NoPacket ? 0u : 8u);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 1u);
            put32(kData_Word_CdRcmdSema_t107, 1u);
            const int sema = world.semaphore(path == Path::Taken ? 0 : 1);
            put32(cd.sema, static_cast<uint32_t>(sema));
            put32(cd.number, 0x11u);
            put32(cd.bound, path == Path::Bound ? 0u : 0xffffffffu);
            put32(kData_Word_CdDebug_t190, debug);
            text190(cd.busyText, "B %d %d\n");
            text190(cd.bindText, "N\n");
            const uint32_t syncClient = kData_Obj_CdSCmdClient_t173;
            std::memset(mem(syncClient), 0, 0x30u);
            put32(kData_Word_CdBusy_t173, 0u);
            if (path == Path::Running)
            {
                if (cd.scmd)
                {
                    put32(syncClient, kRunning);
                    put32(syncClient + 4u, 9u);
                    put32(kRunning + 0x18u, 9u);
                    put32(kRunning + 0x10u, 1u);
                }
                else
                    put32(kData_Word_CdBusy_t173, 1u);
            }
            const unsigned waits = path == Path::Binds || path == Path::NoPacket ? 1u : path == Path::NoServer ? 2u : 0u;
            int32_t result = 99;
            served190(
                world, cd.client, waits,
                [&](R5900Context &x, PS2Runtime &rt) {
                    if (path == Path::NoPacket) // a slot is free once the failure has been printed
                        g_atPrint190 = [] { put32(kData_Obj_SifRpcPackets_t175 + 8u, 8u); };
                    result = static_cast<int32_t>(cd.scmd ? enter<&_sceCd_scmd_prechk>(kAddr__sceCd_scmd_prechk, x, rt, {0x22u})
                                                          : enter<&_sceCd_ncmd_prechk>(kAddr__sceCd_ncmd_prechk, x, rt, {0x22u}));
                },
                [&](unsigned k) {
                    GA2T_CHECK(asked190(cd.service));
                    if (path != Path::NoServer || k == 1u)
                        put32(cd.client + 0x24u, 0x00123400u);
                });
            const bool ok = path != Path::Taken && path != Path::Running;
            GA2T_CHECK(result == (ok ? 1 : 0));
            GA2T_CHECK(get32(cd.number) == (path == Path::Taken ? 0x11u : 0x22u));
            GA2T_CHECK(world.count(sema) == (path == Path::Running ? 1 : 0));
            GA2T_CHECK(get32(cd.bound) == (ok ? 0u : 0xffffffffu));
            std::string want;
            if (debug != 0u && static_cast<int32_t>(debug) > 0)
            {
                if (path == Path::Taken)
                    want = "B 34 17\n";
                if (path == Path::NoPacket)
                    want = "N\n";
            }
            GA2T_CHECK(g_printed190 == want);
        }

        void cdCases()
        {
            static_assert(kData_Word_CdNcmdSema_t190 != kData_Word_CdScmdSema_t190);
            const Cd both[] = {{false, kData_Word_CdNcmdSema_t190, kData_Word_CdNcmdNumber_t190, kData_Word_CdNcmdBound_t190,
                                kData_Sif_ClientCdNcmd_t190, 0x80000595u, kData_Str_CdNcmdBusy_t190, kData_Str_CdNcmdBind_t190},
                               {true, kData_Word_CdScmdSema_t190, kData_Word_CdScmdNumber_t190, kData_Word_CdScmdBound_t190,
                                kData_Sif_ClientCdScmd_t190, 0x80000593u, kData_Str_CdScmdBusy_t190, kData_Str_CdScmdBind_t190}};
            for (const Cd &cd : both)
                for (const Path path : {Path::Taken, Path::Running, Path::Bound, Path::Binds, Path::NoServer, Path::NoPacket})
                    for (const uint32_t debug : {0u, 1u, 0xffffffffu})
                    {
                        if ((path == Path::Running || path == Path::Bound || path == Path::NoServer ||
                             path == Path::NoPacket) && debug != 1u)
                            continue;
                        cdCase(cd, path, debug);
                    }
        }

        // ------------------------------------------------------------------------------------------ _lf_bind
        void loaderCases()
        {
            const uint32_t client = kData_Sif_ClientLf_t190;
            {
                World world;
                seedRpc190(client, 0u);
                put32(kData_Word_LfBound_t190, 0u);
                int32_t result = 99;
                served190(
                    world, client, 0u,
                    [&](R5900Context &x, PS2Runtime &rt) { result = static_cast<int32_t>(enter<&_lf_bind>(kAddr__lf_bind, x, rt, {})); },
                    [](unsigned) {});
                GA2T_CHECK(result == 0 && get32(client + 8u) == 0u);
            }
            { // no packet for the bind
                World world;
                seedRpc190(client, 0u);
                put32(kData_Word_LfBound_t190, 0xffffffffu);
                int32_t result = 99;
                served190(
                    world, client, 0u,
                    [&](R5900Context &x, PS2Runtime &rt) { result = static_cast<int32_t>(enter<&_lf_bind>(kAddr__lf_bind, x, rt, {})); },
                    [](unsigned) {});
                GA2T_CHECK(result == -1 && get32(kData_Word_LfBound_t190) == 0xffffffffu);
            }
            for (const bool late : {false, true})
                for (const uint32_t slots : {1u, 8u})
                {
                    if (late && slots == 1u)
                        continue;
                    World world;
                    seedRpc190(client, slots);
                    put32(kData_Word_LfBound_t190, 0xffffffffu);
                    put32(kData_Word_LfReply_t190, 0x77u);
                    const bool calls = slots > 1u; // the one slot is taken by the bind: the call itself fails
                    const unsigned binds = late ? 2u : 1u;
                    int32_t result = 99;
                    served190(
                        world, client, binds + (calls ? 1u : 0u),
                        [&](R5900Context &x, PS2Runtime &rt) {
                            result = static_cast<int32_t>(enter<&_lf_bind>(kAddr__lf_bind, x, rt, {}));
                        },
                        [&](unsigned k) {
                            if (k + 1u == binds)
                            {
                                GA2T_CHECK(asked190(0x80000006u));
                                put32(client + 0x24u, 0x00123400u);
                            }
                            else if (k == binds)
                                put32(kData_Buf_LfReceive_t190, 0x9abcdef0u);
                        });
                    GA2T_CHECK(result == (calls ? 0 : -65537));
                    GA2T_CHECK(get32(kData_Word_LfBound_t190) == 0u);
                    GA2T_CHECK(get32(kData_Word_LfReply_t190) == (calls ? 0x9abcdef0u : 0x77u));
                }
        }

        // ------------------------------------------------------------------------------------------ sceFsInit
        void fileInitCases()
        {
            constexpr uint32_t kTable = 0x00620000u;
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kHandlers[]{0x00273e38u, 0x00274328u};
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kHandlers[]{0x0028fa38u, 0x0028ff28u};
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kHandlers[]{0x002758f8u, 0x00275de8u};
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kHandlers[]{0x0029c7b8u, 0x0029cca8u};
#else
            constexpr uint32_t kHandlers[]{0x00290ab8u, 0x00290fa8u};
#endif
            const uint32_t client = kData_Sif_ClientFs_t190;
            struct Case
            {
                bool packets, late;
                uint32_t version, status;
            };
            const Case cases[] = {{false, false, 0u, 0x00010001u}, {true, false, 2u, 0x00010001u},
                                  {true, true, 1u, 0x00010001u},   {true, false, 3u, 0u}};
            for (const Case &c : cases)
            {
                World world;
                seedRpc190(client, c.packets ? 8u : 0u);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_SifCmdTableSys_t81, kTable);
                const int sema = world.semaphore(1);
                put32(kData_Word_FsSema_t190, static_cast<uint32_t>(sema));
                put32(kData_Word_FsCmdPair_t190, 0x55u);
                put32(kData_Word_FsCmdPair_t190 + 4u, 0x55u);
                for (uint32_t i = 0; i < 0x210u; i += 4u)
                    put32(kData_Table_FsIob_t190 + i, 0x66u);
                put32(kData_Word_FsInitDone_t190, 7u);
                put32(kData_Word_FsInitVersion2_t190, 7u);
                put32(kData_Word_FsInitReply_t190, 7u);
                const unsigned binds = c.late ? 2u : 1u;
                int32_t result = 99;
                uint32_t status = 99u;
                served190(
                    world, client, c.packets ? binds + 1u : 0u,
                    [&](R5900Context &x, PS2Runtime &rt) {
                        x.cop0_status = c.status;
                        result = static_cast<int32_t>(enter<&sceFsInit>(kAddr_sceFsInit, x, rt, {}));
                        status = x.cop0_status;
                    },
                    [&](unsigned k) {
                        if (k + 1u == binds)
                        {
                            GA2T_CHECK(asked190(0x80000001u));
                            put32(client + 0x24u, 0x00123400u);
                        }
                        else if (k == binds)
                        {
                            put32(kData_Buf_FsInitReceive_t190, 0xfeed0001u);
                            put32(kData_Buf_FsInitReceive_t190 + 4u, c.version);
                        }
                    });
                GA2T_CHECK(result == (c.packets ? 0 : -22) && status == (c.packets ? c.status | 0x00010000u : c.status)); // the RPC calls leave EIE set
                GA2T_CHECK(get32(kData_Word_FsCmdPair_t190) == 0u && get32(kData_Word_FsCmdPair_t190 + 4u) == 0u);
                GA2T_CHECK(get32(kTable + 0x11u * 12u) == kHandlers[0] &&
                           get32(kTable + 0x11u * 12u + 4u) == kData_Buf_FsCmdData_t190);
                GA2T_CHECK(get32(kTable + 0x13u * 12u) == kHandlers[1] &&
                           get32(kTable + 0x13u * 12u + 4u) == kData_Word_FsCmdPair_t190);
                if (!c.packets)
                {
                    GA2T_CHECK(get32(kData_Word_FsInitDone_t190) == 7u && get32(kData_Table_FsIob_t190 + 4u) == 0x66u);
                    continue;
                }
                bool cleared = true; // the 32 entries; what follows the table belongs to the call
                for (uint32_t i = 0; i < 0x200u; i += 4u)
                    cleared = cleared && get32(kData_Table_FsIob_t190 + i) == ((i & 0xfu) == 4u ? 0u : 0x66u);
                GA2T_CHECK(cleared && world.count(sema) == 1);
                GA2T_CHECK(get32(kData_Buf_FsInitSend_t190) == kData_Buf_FsInitArea_t190 &&
                           get32(kData_Buf_FsInitSend_t190 + 4u) == kData_Buf_FsInitArea_t190 + 0x440u);
                GA2T_CHECK(get32(kData_Word_FsInitReply_t190) == 0xfeed0001u && get32(kData_Word_FsInitDone_t190) == 1u);
                GA2T_CHECK(get32(kData_Word_FsInitVersion2_t190) == (c.version == 2u ? 1u : 0u));
            }
        }

        // ------------------------------------------------------------------------------------------ C05328
        void flushCases190()
        {
            constexpr uint32_t kDecoder = 0x00641000u, kCtrl = 0x10002010u, kCmd = 0x10002000u;
            struct Case
            {
                uint64_t command;
                uint32_t issued, kind, quiet;
            };
            const Case cases[] = {{0u, 0x40000000u, 0x40000000u, 0u}, {0x100000000ull, 0x40000000u, 0x40000000u, 1u}};
            for (const Case &c : cases)
            {
                World world;
                std::memset(mem(kDecoder), 0x5a, 0x1000u);
                Effect idle = L(kCmd, 0x80001234u);
                idle.bytes = 8u;
                int32_t result = 0;
                onThread190(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                    GA2T_CHECK(world.replay({L(kCtrl, 0u), S(kCmd, c.issued), idle}, [&] {
                        result = static_cast<int32_t>(enter<&Sce_MpegFlushBuffer_C05328>(
                            kAddr_Sce_MpegFlushBuffer_C05328, ctx, rt, {kDecoder, c.command}));
                    }));
                });
                GA2T_CHECK(result == static_cast<int32_t>(0x80001234u));
                GA2T_CHECK(get32(kDecoder + 0x828u) == c.quiet && get32(kDecoder + 0x848u) == 0x80001234u);
            }
        }
    }

    int runW190Sound()
    {
        const int before = counters().failures;
        pairCases();
        stopCases();
        limitCases();
        resetCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW190Sound);

    int runW190Services()
    {
        const int before = counters().failures;
        cdCases();
        loaderCases();
        fileInitCases();
        flushCases190();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW190Services);
} // namespace tests
GA2_END_DISC_NS
