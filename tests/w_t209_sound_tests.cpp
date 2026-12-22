// t209: the sound command that queues a long value (C04355) and the wait for a pending multistream entry (C04419). Both
// run on an EE thread; the model runs the listing's callees and stores from the same state and the two memory images
// are compared.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_wave_t209.h"
#include "w_t194_support.h"

#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t194test;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kVsync = 0x002cf77cu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kVsync = 0x002ebd7cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kVsync = 0x002d127cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kVsync = 0x002f9e7cu;
#else
        constexpr uint32_t kVsync = 0x002ece3cu;
#endif
        constexpr uint32_t kReports = 0x00660000u, kEntries = 0x00640000u, kModeWord = 0x00648000u,
                           kTickWord = 0x00649000u;

        std::vector<uint8_t> image()
        {
            std::memset(mem(kReports), 0, 0xa0u); // the model's stream reports (the native keeps them in its frame)
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kSp - 0x1000u, 0, 0x1100u); // the dead stack
            return out;
        }

        void sameImage(const std::vector<uint8_t> &got, const std::vector<uint8_t> &want, int line)
        {
            size_t first = got.size();
            if (got != want)
                for (size_t i = 0; i < got.size() && first == got.size(); ++i)
                    if (got[i] != want[i])
                        first = i;
            if (first != got.size())
                std::fprintf(stderr, "t209 line %d: memory differs first at 0x%zx: %02x want %02x\n", line, first,
                             got[first], want[first]);
            GA2T_CHECK(got == want);
        }

        void seedSound(PS2Runtime &runtime)
        {
            seedPrinter(runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 7u);
            seedPackets(0u); // a flush's RPC finds no packet and returns at once
            seedClient(kData_Obj_SndRpcClient_t185);
            putText(kData_Str_SndStartError_t209, "E;");
            putText(kData_Str_SndStartPrevious_t209, "P%d;");
            putText(kData_Str_SndStartMustEnd_t209, "M;");
            putText(kData_Str_SndAddLongError_t209, "L;");
            putText(kData_Str_SndAddFull_t209, "F;");
        }

        // ---------------------------------------------------------------- C04355
        void commandCases()
        {
            struct Case
            {
                uint32_t value, pending, full;
                const char *printed;
            };
            const Case cases[] = {{0x1234abcdu, 0xffffffffu, 0u, ""},
                                  {0x80007fffu, 0xffffffffu, 0xffffu, ""},
                                  {0xfedc0001u, 0xffffffffu, 2u, ""},
                                  {0xfedc0002u, 0xffffffffu, 0x0101u, ""},
                                  {0x1234abcdu, 0xffffffffu, 1u, "L;F;"},
                                  {0x1234abcdu, 0x80000005u, 0u, "E;P-2147483643;M;"},
                                  {0x1234abcdu, 0u, 1u, "E;P0;M;L;F;"}};
            static_assert(kData_Word_SndCmd_t209 == kData_Word_SndCmd_t185);
            for (const Case &c : cases)
            {
                const auto seed = [&](PS2Runtime &runtime) {
                    seedSound(runtime);
                    put32(kData_Word_SndCmd_t209, c.pending);
                    put32(kData_Word_SndCmdCount_t209, 6u);
                    putHalf(kData_Half_SndCmdFull_t209, c.full);
                    for (uint32_t i = 0; i < 32u; ++i)
                        putHalf(kData_Buf_SndCmdData_t209 + 2u * i, 0x5a00u + i);
                };
                std::vector<uint8_t> got, want;
                std::string gotText, wantText;
                uint32_t gotResult = 1u, wantResult = 2u;
                {
                    World world;
                    seed(world.runtime);
#ifdef runNative
                    ::origcheck::readOnlyData();
#endif
                    world.run(
                        [&](R5900Context &ctx, PS2Runtime &rt) {
                            gotResult = static_cast<uint32_t>(enter<&Game_SoundCommand32_C04355>(
                                kAddr_Game_SoundCommand32_C04355, ctx, rt, {c.value}));
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    got = image();
                    gotText = printed();
                }
                {
                    World world;
                    seed(world.runtime);
#ifdef runNative
                    ::origcheck::readOnlyData();
#endif
                    world.run(
                        [&](R5900Context &ctx, PS2Runtime &) {
                            set(ctx, 29u, kSp);
                            ::ga2::g_env.ctx = &ctx;
                            (void)C04410();
                            *mem(kData_Byte_SndFlag_t209) = 1u;
                            put32(kData_Word_SndLastValue_t209, c.value);
                            const auto print = [](uint32_t text, uint64_t a1) {
                                (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(text), a1, 0u, 0u, 0u, 0u, 0u,
                                                                          0u);
                            };
                            if (c.pending != 0xffffffffu)
                            {
                                print(kData_Str_SndStartError_t209, 0u);
                                print(kData_Str_SndStartPrevious_t209,
                                      static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(c.pending))));
                                print(kData_Str_SndStartMustEnd_t209, 0u);
                            }
                            else
                            {
                                put32(kData_Word_SndCmd_t209, 0x32u);
                                put32(kData_Word_SndCmdCount_t209, 0u);
                            }
                            if (c.full == 1u)
                            {
                                print(kData_Str_SndAddLongError_t209, 0u);
                                print(kData_Str_SndAddFull_t209, 0u);
                            }
                            else
                            {
                                const uint32_t count = get32(kData_Word_SndCmdCount_t209);
                                putHalf(kData_Buf_SndCmdData_t209 + 2u * count, c.value >> 16);
                                put32(kData_Word_SndCmdCount_t209, count + 2u);
                                putHalf(kData_Buf_SndCmdData_t209 + 2u * (count + 1u), c.value & 0xffffu);
                            }
                            (void)Game_SoundEndCommand_C04224();
                            wantResult = static_cast<uint32_t>(C04409());
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    want = image();
                    wantText = printed();
                }
                sameImage(got, want, __LINE__);
                GA2T_CHECK(gotResult == wantResult);
                GA2T_CHECK(gotText == wantText && gotText == c.printed);
                uint32_t byte = got[kData_Byte_SndFlag_t209];
                GA2T_CHECK(byte == 1u);
                uint32_t last;
                std::memcpy(&last, got.data() + kData_Word_SndLastValue_t209, 4u);
                GA2T_CHECK(last == c.value);
            }
        }

        // ---------------------------------------------------------------- C04419
        const uint32_t kState = kData_State_Ms_t209;

        decltype(::ga2::abi::g_checkpointService) g_real209 = nullptr;
        unsigned g_replies209 = 0u;
        // The IOP's reply interrupt: it clears the "sent" word a flush leaves at 1.
        void reply209()
        {
            if (get32(kData_Word_2cdc18) == 1u)
            {
                put32(kData_Word_2cdc18, 0u);
                ++g_replies209;
            }
        }
        // A flush busy-waits while the previous one is unanswered, so the reply must also come from the checkpoint.
        bool service209(PS2Runtime &runtime, R5900Context *ctx)
        {
            reply209();
            return ctx && runtime.hasFunction(ctx->pc) ? g_real209(runtime, ctx) : true;
        }

        struct Wait
        {
            const char *name;
            uint32_t pending = 1u;
            uint8_t busy0 = 0u, ignored = 0u, busy1 = 0u; // bytes +4, +5, +6 of the report
            uint8_t streamState = 0u;                     // 0: byte +0x11 of the second report is zero
            bool timer = false;
            uint64_t start = 0x100u;
            bool cancelInStop = false;                    // the entry is dropped while command 9 runs
            std::function<void(unsigned)> step;           // runs while the caller sleeps in its k-th vertical sync wait
            unsigned waits = 1u;
            unsigned sends = 1u;                          // SIF RPCs sent, from the listings of C04419 and C04262
            bool completes = true;
        };

        void seedWait(PS2Runtime &runtime, const Wait &w)
        {
            seedSound(runtime);
            putText(kData_Str_SndStartError_t185, "S;");
            putText(kData_Str_SndStartPrevious_t185, "Q%d;");
            putText(kData_Str_SndStartMustEnd_t185, "T;");
            std::memset(mem(kState), 0, 0x200u);
            std::memset(mem(kEntries), 0xaa, 4u * 0xb8u);
            put32(kState + 0x1a8u, kEntries);
            put32(kState + 0x1b4u, 2u);
            put32(kState + 0x1d0u, w.pending);
            put64(kState + 0x1e8u, w.start);
            put32(kData_Word_2ce0f4_t85, 4u);
            *mem(kData_Byte_2ce0d0_t85) = w.busy0;
            *mem(kData_Byte_2ce0d2_t85) = w.ignored;
            *mem(kData_Byte_2ce0d1_t85) = w.busy1;
            *mem(kData_Bytes_7ed708_t85 + 2u) = w.streamState;
            put32(kData_Word_2cdc5c, 0x89u);
            put32(kData_StateBlock_7f8d20 + 0x94u, w.timer ? 0u : 0xffffffffu);
            put32(kData_StateBlock_7f8d20 + 0x98u, kModeWord);
            put32(kData_StateBlock_7f8d20 + 0x98u + 4u, kTickWord);
            put32(kData_StateBlock_7f8d20 + 0x98u + 0x18u, 0xffffffffu);
            put32(kModeWord, 0x82u);
            put32(kTickWord, 0x00012345u);
            if (w.cancelInStop)
            {
                put32(kData_Word_SndCmd_t185, 5u);
                printHook() = [](PS2Runtime &) { put32(kState + 0x1d0u, 0xffffffffu); };
            }
        }

        // The listing's callees and stores for one call.
        void model(const Wait &w)
        {
            if (static_cast<int32_t>(get32(kState + 0x1d0u)) < 0)
                return;
            for (;;)
            {
                (void)Game_SoundGetStreamInfo_C04258(static_cast<int32_t>(get32(kState + 0x1b4u)), gptr<void>(kReports));
                if ((get32(kReports + 4u) & 0x00ff00ffu) != 0u)
                {
                    (void)Game_SoundResetStep_C04262();
                    (void)Game_SoundFlushIOPCommand_C04241(0u);
                }
                else
                {
                    (void)Game_SoundCommand9_C04231(static_cast<int32_t>(Axl_GetGlobalWord_2cdc5c()), 0u);
                    (void)Game_SoundFlushIOPCommand_C04241(0u);
                    if (static_cast<int32_t>(get32(kState + 0x1d0u)) >= 0)
                    {
                        (void)Game_SoundGetStreamInfo_C04258(static_cast<int32_t>(get32(kState + 0x1b4u)),
                                                             gptr<void>(kReports + 0x50u));
                        if (*mem(kReports + 0x61u) == 0u)
                        {
                            const uint32_t entry = kEntries + get32(kState + 0x1d0u) * 0xb8u;
                            if (w.timer)
                            {
                                const gptr<void> timer(kData_StateBlock_7f8d20 + 0x98u);
                                const uint64_t since = Timer_ReadTicks(timer) - w.start;
                                const float time = Timer_ConvertTicksFolded(since, Axl_GetLow2BitsOfIndirectWord(timer));
                                std::memcpy(mem(entry + 0xb4u), &time, 4u);
                            }
                            put32(entry + 0x80u, 3u);
                            put32(kState + 0x1d0u, 0xffffffffu);
                        }
                    }
                }
                (void)Game_C04835();
                if (static_cast<int32_t>(get32(kState + 0x1d0u)) < 0)
                    break;
            }
        }

        // Runs `body` with a thread that answers each vertical sync wait after step(k).
        // Every send is answered exactly once, whatever the timing: at a checkpoint, in the vertical sync wait, or after
        // the run for the last one. So `replies` is the number of sends and both runs end with the word clear.
        std::vector<uint8_t> runWait(const Wait &w, bool useModel, unsigned &waits, unsigned &replies, std::string &text)
        {
            World world;
            seedWait(world.runtime, w);
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            const int sema = world.semaphore(0);
            put32(kVsync, static_cast<uint32_t>(sema));
            bool done = false;
            unsigned turns = 0u;
            g_replies209 = 0u;
            const auto service = ::ga2::abi::g_checkpointService;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    if (::ga2::abi::g_checkpointService != &service209)
                    {
                        g_real209 = ::ga2::abi::g_checkpointService;
                        ::ga2::abi::g_checkpointService = &service209;
                    }
                    if (useModel)
                    {
                        set(ctx, 29u, kSp);
                        ::ga2::g_env.ctx = &ctx;
                        model(w);
                    }
                    else
                        (void)enter<&Game_WaitPendingStreamEntry_C04419>(kAddr_Game_WaitPendingStreamEntry_C04419, ctx,
                                                                         rt, {});
                    done = true;
                },
                [&](R5900Context &, PS2Runtime &rt) {
                    while (!done && turns < 8u && world.waiters(sema) == 1u)
                    {
                        reply209();
                        if (w.step)
                            w.step(turns);
                        ++turns;
                        rt.eeScheduler().signalSemaphore(sema, false);
                        rt.eeScheduler().transferIfRequested(false);
                    }
                },
                2);
            if (::ga2::abi::g_checkpointService == &service209)
                ::ga2::abi::g_checkpointService = service;
            reply209();
            replies = g_replies209;
            GA2T_CHECK(done);
            waits = turns;
            text = printed();
            printHook() = nullptr;
            return image();
        }

        void waitCases()
        {
            std::vector<Wait> cases;
            cases.push_back({.name = "not pending", .pending = 0x80000000u, .waits = 0u, .sends = 0u, .completes = false});
            cases.push_back({.name = "stops, no timer"});
            cases.push_back({.name = "stops, timer", .timer = true});
            cases.push_back({.name = "timer before its start", .pending = 3u, .timer = true, .start = 0xffffffff00000000ull});
            cases.push_back({.name = "byte +5 alone is not busy", .pending = 0u, .ignored = 1u});
            cases.push_back({.name = "still playing", .streamState = 1u,
                             .step = [](unsigned k) {
                                 if (k == 0u)
                                     *mem(kData_Bytes_7ed708_t85 + 2u) = 0u;
                             },
                             .waits = 2u, .sends = 2u});
            // byte +4 is also the mode byte of C04262 (and byte +5 its skip byte): it sends 0x37 and 0x35 first
            cases.push_back({.name = "busy byte +4", .busy0 = 1u,
                             .step = [](unsigned k) {
                                 if (k == 0u)
                                     *mem(kData_Byte_2ce0d0_t85) = 0u;
                             },
                             .waits = 2u, .sends = 4u});
            cases.push_back({.name = "busy byte +6", .busy1 = 0x80u,
                             .step = [](unsigned k) {
                                 if (k == 0u)
                                     *mem(kData_Byte_2ce0d1_t85) = 0u;
                             },
                             .waits = 2u, .sends = 2u});
            cases.push_back({.name = "dropped during the wait", .busy0 = 1u,
                             .step = [](unsigned) { put32(kState + 0x1d0u, 0xfffffffeu); },
                             .sends = 3u, .completes = false});
            cases.push_back({.name = "dropped while stopping", .cancelInStop = true, .completes = false});
            for (const Wait &w : cases)
            {
                unsigned gotWaits = 99u, wantWaits = 98u;
                std::string gotText, wantText;
                unsigned gotReplies = 99u, wantReplies = 98u;
                const auto got = runWait(w, false, gotWaits, gotReplies, gotText);
                const auto want = runWait(w, true, wantWaits, wantReplies, wantText);
                const int failures = counters().failures;
                sameImage(got, want, __LINE__);
                GA2T_CHECK(gotWaits == w.waits && wantWaits == w.waits);
                GA2T_CHECK(gotText == wantText);
                GA2T_CHECK(gotReplies == w.sends && wantReplies == w.sends);
                uint32_t mark;
                std::memcpy(&mark, got.data() + kEntries + (w.pending & 3u) * 0xb8u + 0x80u, 4u);
                GA2T_CHECK(mark == (w.completes ? 3u : 0xaaaaaaaau));
                uint32_t time;
                std::memcpy(&time, got.data() + kEntries + (w.pending & 3u) * 0xb8u + 0xb4u, 4u);
                GA2T_CHECK((time != 0xaaaaaaaau) == (w.completes && w.timer));
                if (counters().failures != failures)
                    std::fprintf(stderr, "t209 wait case: %s (%u waits, %u/%u sends, '%s')\n", w.name, gotWaits, gotReplies,
                                 wantReplies, gotText.c_str());
            }
        }
    }

    int runW209Sound()
    {
        const int before = counters().failures;
        commandCases();
        waitCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW209Sound);
}
GA2_END_DISC_NS
