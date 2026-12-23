// t226: the sound commands (C04280, C04273, C04346, C04293), closing the fast load server (C04277) and the remote driver's
// callback shutdown (C05236). Thread calls are answered through system call overrides; each native is compared with the
// callees of its listing run by hand from the same state, the messages and results written out.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/data_addr_wave_t84.h"
#include "ga2/data_addr_wave_t226.h"
#include "w_t194_support.h"

#include <cstring>
#include <string>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w226s
    {
        using ::ga2::gptr;
        using namespace t194test;

        constexpr uint32_t kOverrideEnd = 0x002bf900u, kOverrideDelete = 0x002bf940u;
        std::vector<std::pair<unsigned, uint32_t>> g_kernel; // (call, a0)
        int32_t g_endResult = 0, g_deleteResult = 0;

        void endThread(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_kernel.emplace_back(0x25u, static_cast<uint32_t>(get(*ctx, 4u)));
            set(*ctx, 2u, static_cast<uint64_t>(static_cast<int64_t>(g_endResult)));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void deleteThread(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_kernel.emplace_back(0x21u, static_cast<uint32_t>(get(*ctx, 4u)));
            set(*ctx, 2u, static_cast<uint64_t>(static_cast<int64_t>(g_deleteResult)));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        struct Run
        {
            std::vector<uint8_t> memory;
            std::string text;
            uint64_t result = 0;
            std::vector<std::pair<unsigned, uint32_t>> kernel;
        };

        void seedSound(PS2Runtime &runtime)
        {
            seedPrinter(runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 7u);
            seedPackets(0u); // an RPC finds no packet and returns at once
            seedClient(kData_Obj_SndRpcClient_t185);
            putText(kData_Str_SndStartError_t185, "E;");
            putText(kData_Str_SndStartPrevious_t185, "P%d;");
            putText(kData_Str_SndStartMustEnd_t185, "M;");
            putText(kData_Str_SndAddError_t185, "D%d,%d;");
            putText(kData_Str_SndAddFull_t185, "O;");
            putText(kData_Str_CloseFastLoadError_t226, "C;");
            putText(kData_Str_CloseFastLoadNotStarted_t226, "n;");
            putText(kData_Str_RemoveRpcFailed_t226, "r;");
            putText(kData_Str_TerminateFailed_t226, "t;");
            putText(kData_Str_DeleteFailed_t226, "d;");
            putText(kData_Str_PriorityError_t226, "Q;");
            putText(kData_Str_PriorityRange_t226, "q%d;");
            putText(kData_Str_PriorityValues_t226, "v;");
            putText(kData_Str_IgnorePitchError_t226, "I;");
            putText(kData_Str_StreamChannelRange_t226, "i%d;");
            putText(kData_Str_StreamLimit_t226, "L;");
            putText(kData_Str_MibError_t226, "B;");
            putText(kData_Str_StreamRange_t226, "s%d;");
            putText(kData_Str_StreamValues_t226, "V;");
            putText(kData_Str_StreamNotAllocated_t226, "a%d;");
            putText(kData_Str_MibRequired_t226, "R%d;");
            putText(kData_Str_MibAllocated_t226, "A%d;");
            putHalf(kData_Half_SndCmdFull_t185, 0u);
            for (uint32_t i = 0; i < 32u; ++i)
                putHalf(kData_Buf_SndCmdData_t185 + 2u * i, 0x5a00u + i);
        }

        template <class Seed, class Body>
        Run run(Seed seed, Body body)
        {
            Run out;
            World world;
            seedSound(world.runtime);
            seed();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            g_kernel.clear();
            world.runtime.registerFunction(kOverrideEnd, &endThread);
            world.runtime.registerFunction(kOverrideDelete, &deleteThread);
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    rt.setEeSyscallOverride(world.ram, 0x25u, kOverrideEnd);
                    rt.setEeSyscallOverride(world.ram, 0x21u, kOverrideDelete);
                    out.result = body(ctx, rt);
                },
                [](R5900Context &, PS2Runtime &) {}, 2);
            out.memory.assign(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.memory.data() + kSp - 0x1000u, 0, 0x1100u); // the dead stack
            out.text = printed();
            out.kernel = g_kernel;
            return out;
        }

        // a word of the memory as the run left it (the World's arena is gone when run() returns)
        uint32_t after(const Run &r, uint32_t at)
        {
            uint32_t value = 0u;
            std::memcpy(&value, r.memory.data() + at, 4u);
            return value;
        }

        void modelContext(R5900Context &ctx)
        {
            set(ctx, 29u, kSp);
            ::ga2::g_env.ctx = &ctx;
        }
        void print(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u)
        {
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u);
        }
        void modelStart(uint32_t command)
        {
            if (get32(kData_Word_SndCmd_t185) != 0xffffffffu)
            {
                print(kData_Str_SndStartError_t185);
                print(kData_Str_SndStartPrevious_t185,
                      static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(get32(kData_Word_SndCmd_t185)))));
                print(kData_Str_SndStartMustEnd_t185);
                return;
            }
            put32(kData_Word_SndCmd_t185, command);
            put32(kData_Word_SndCmdCount_t185, 0u);
        }
        void modelAdd(uint32_t halfword, uint64_t a1, uint64_t a2)
        {
            if (half(kData_Half_SndCmdFull_t185) == 1u)
            {
                print(kData_Str_SndAddError_t185, a1, a2);
                print(kData_Str_SndAddFull_t185);
                return;
            }
            const uint32_t count = get32(kData_Word_SndCmdCount_t185);
            putHalf(kData_Buf_SndCmdData_t185 + 2u * count, halfword);
            put32(kData_Word_SndCmdCount_t185, count + 1u);
        }

        struct Queued
        {
            uint32_t pending, full;
        };
        auto seedQueue(const Queued &q)
        {
            return [q] {
                put32(kData_Word_SndCmd_t185, q.pending);
                put32(kData_Word_SndCmdCount_t185, 6u);
                putHalf(kData_Half_SndCmdFull_t185, q.full);
            };
        }

        void compare(const Run &got, const Run &want, const std::string &text, int line)
        {
            if (got.memory != want.memory)
            {
                size_t i = 0;
                while (got.memory[i] == want.memory[i])
                    ++i;
                std::fprintf(stderr, "t226 line %d: first difference at %zx\n", line, i);
            }
            GA2T_CHECK(got.memory == want.memory);
            GA2T_CHECK(got.result == want.result);
            if (got.text != text || want.text != text)
                std::fprintf(stderr, "t226 line %d: text '%s' model '%s'\n", line, got.text.c_str(), want.text.c_str());
            GA2T_CHECK(got.text == text && want.text == text);
            GA2T_CHECK(got.kernel == want.kernel);
        }

        // ---------------------------------------------------------------- C04280
        void priorityCases()
        {
            struct Case
            {
                uint64_t priority;
                uint32_t ready, pending, full;
                const char *text;
            };
            const Case cases[] = {
                {0x7fu, 1u, 0xffffffffu, 0u, "Q;q127;v;"},
                {0x100000005ull, 1u, 0xffffffffu, 0u, "Q;q5;v;"}, // the whole register is compared
                {0x7eu, 0u, 0xffffffffu, 0u, ""},
                {5u, 2u, 0xffffffffu, 0u, ""},
                {0x7eu, 1u, 0xffffffffu, 0u, ""},
                {9u, 1u, 0x11u, 0u, "E;P17;M;"},
                {9u, 1u, 0xffffffffu, 1u, "D1,9;O;"},
            };
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    seedQueue({c.pending, c.full})();
                    put32(kData_Word_SndAreaSet_t194, c.ready);
                    put32(kData_Half_SndReverbDepth_t194, 0x12345678u);
                };
                const bool refused = !(c.priority < 0x7fu);
                const Run got = run(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&Game_SoundSetThreadPriority_C04280>(kAddr_Game_SoundSetThreadPriority_C04280, ctx, rt,
                                                                      {c.priority});
                });
                const Run want = run(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                    modelContext(ctx);
                    if (refused)
                    {
                        print(kData_Str_PriorityError_t226);
                        print(kData_Str_PriorityRange_t226, c.priority);
                        print(kData_Str_PriorityValues_t226);
                        return ~uint64_t{0};
                    }
                    (void)C04410();
                    if (c.ready != 1u)
                        put32(kData_Half_SndReverbDepth_t194, static_cast<uint32_t>(c.priority));
                    else
                    {
                        modelStart(0x62u);
                        modelAdd(static_cast<uint32_t>(c.priority), 1u, c.priority);
                        (void)Game_SoundEndCommand_C04224();
                    }
                    (void)C04409();
                    return 0u;
                });
                compare(got, want, c.text, __LINE__);
                GA2T_CHECK(got.result == (refused ? ~uint64_t{0} : 0u));
            }
        }

        // ---------------------------------------------------------------- C04273
        void ignorePitchCases()
        {
            struct Case
            {
                uint64_t stream;
                int32_t count;
                uint32_t pending, full;
                const char *text;
                bool refused;
            };
            const Case cases[] = {
                {4u, 4, 0xffffffffu, 0u, "I;i4;L;", true},
                {0x100000000ull, 4, 0xffffffffu, 0u, "I;i0;L;", true},
                {3u, 4, 0xffffffffu, 0u, "", false},
                {~uint64_t{0}, 4, 0xffffffffu, 0u, "", false}, // signed compare
                {3u, -1, 0xffffffffu, 0u, "I;i3;L;", true},
                {2u, 4, 0x21u, 0u, "E;P33;M;", false},
                {2u, 4, 0xffffffffu, 1u, "D1,2;O;", false},
            };
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    seedQueue({c.pending, c.full})();
                    put32(kData_Word_StreamCount_t226, static_cast<uint32_t>(c.count));
                };
                const Run got = run(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&Game_SoundStreamIgnoreVagPitch_C04273>(kAddr_Game_SoundStreamIgnoreVagPitch_C04273, ctx, rt,
                                                                         {c.stream});
                });
                const Run want = run(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                    modelContext(ctx);
                    if (c.refused)
                    {
                        print(kData_Str_IgnorePitchError_t226);
                        print(kData_Str_StreamChannelRange_t226, c.stream);
                        print(kData_Str_StreamLimit_t226);
                        return ~uint64_t{0};
                    }
                    (void)C04410();
                    modelStart(0x4eu);
                    const int16_t value = static_cast<int16_t>(c.stream);
                    modelAdd(static_cast<uint32_t>(c.stream), 1u, static_cast<uint64_t>(static_cast<int64_t>(value)));
                    (void)Game_SoundEndCommand_C04224();
                    (void)C04409();
                    return 0u;
                });
                compare(got, want, c.text, __LINE__);
                GA2T_CHECK(got.result == (c.refused ? ~uint64_t{0} : 0u));
            }
        }

        // ---------------------------------------------------------------- C04346
        void command46Cases()
        {
            struct Case
            {
                uint32_t first, second, pending, full;
                const char *text;
            };
            const Case cases[] = {{0x1234u, 0xabcd8001u, 0xffffffffu, 0u, ""},
                                  {7u, 8u, 0x80000005u, 0u, "E;P-2147483643;M;"},
                                  {7u, 0xfffeu, 0xffffffffu, 1u, "D7,0;O;D-2,0;O;"}};
            for (const Case &c : cases)
            {
                const auto seed = seedQueue({c.pending, c.full});
                const Run got = run(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&Game_SoundCommand46_C04346>(kAddr_Game_SoundCommand46_C04346, ctx, rt, {c.first, c.second});
                });
                const Run want = run(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                    modelContext(ctx);
                    (void)C04410();
                    modelStart(0x46u);
                    for (const uint32_t v : {c.first, c.second})
                        modelAdd(v, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int16_t>(v))), 0u);
                    (void)Game_SoundEndCommand_C04224();
                    return static_cast<uint64_t>(static_cast<int64_t>(C04409()));
                });
                compare(got, want, c.text, __LINE__);
            }
        }

        // ---------------------------------------------------------------- C04293
        void bufferSizeCases()
        {
            struct Case
            {
                uint64_t stream, size;
                uint32_t count, recorded;
                const char *text;
                int32_t result;
            };
            const Case cases[] = {
                {9u, 16u, 1u, 32u, "B;s9;L;", -1},            // above the count, below 0x30
                {0x30u, 16u, 1u, 32u, "B;s48;V;", -1},        // above, not below 0x30
                {0x2fu, 16u, 1u, 32u, "B;s47;L;", -1},
                {2u, 16u, 1u, 0u, "B;a2;", -1},               // no record
                {2u, 16u, 1u, 32u, "", 0},                    // exactly the recorded size
                {8u, 16u, 1u, 32u, "s8;L;", 0},               // the count itself passes here; C04238 reports it
                {2u, 16u, 2u, 32u, "B;R64;A32;", -1},         // larger
                {2u, 8u, 1u, 32u, "", 0},                     // smaller: resized first
                {2u, 0x100000010ull, 1u, 32u, "", 0},         // only the low word of the size counts
            };
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    seedQueue({0xffffffffu, 0u})();
                    put32(kData_Word_StreamCount_t226, 8u);
                    put32(kData_Arr_StreamSize_t226 + 4u * static_cast<uint32_t>(c.stream), c.recorded);
                };
                const uint32_t bytes = static_cast<uint32_t>(c.size) * c.count * 2u;
                const Run got = run(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&Game_SoundSetMibBufferSizes_C04293>(kAddr_Game_SoundSetMibBufferSizes_C04293, ctx, rt,
                                                                      {c.stream, c.size, c.count});
                });
                const Run want = run(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                    modelContext(ctx);
                    set(ctx, 29u, kSp - 0x30u);
                    if (8 < static_cast<int64_t>(c.stream))
                    {
                        print(kData_Str_MibError_t226);
                        print(kData_Str_StreamRange_t226, c.stream);
                        print(c.stream < 0x30u ? kData_Str_StreamLimit_t226 : kData_Str_StreamValues_t226);
                        return ~uint64_t{0};
                    }
                    if (c.recorded == 0u)
                    {
                        print(kData_Str_MibError_t226);
                        print(kData_Str_StreamNotAllocated_t226, c.stream);
                        return ~uint64_t{0};
                    }
                    if (bytes < c.recorded)
                        (void)Game_SoundResizeStreamBuffer_C04237(static_cast<int64_t>(c.stream), bytes);
                    else if (bytes != c.recorded)
                    {
                        print(kData_Str_MibError_t226);
                        print(kData_Str_MibRequired_t226, bytes);
                        print(kData_Str_MibAllocated_t226, c.recorded);
                        return ~uint64_t{0};
                    }
                    (void)C04238(static_cast<int64_t>(c.stream), c.size);
                    return 0u;
                });
                compare(got, want, c.text, __LINE__);
                GA2T_CHECK(got.result == static_cast<uint64_t>(static_cast<int64_t>(c.result)));
            }
        }

        // ---------------------------------------------------------------- C04277
        void closeFastLoadCases()
        {
            struct Case
            {
                uint32_t running;
                bool served;
                int32_t ended, deleted;
                const char *text;
                int32_t result;
            };
            const Case cases[] = {{0u, true, 0, 0, "C;n;", -1}, {2u, true, 0, 0, "C;n;", -1}, {1u, false, 0, 0, "C;r;", -1},
                                  {1u, true, -1, 0, "C;t;", -1}, {1u, true, -2, -1, "C;d;", -1}, {1u, true, 0, 0, "", 0}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    g_endResult = c.ended;
                    g_deleteResult = c.deleted;
                    put32(kData_Obj_SndStreamState_t194 + 0x14u, c.running);
                    put32(kData_Obj_FastLoadQueue_t226 + 8u, c.served ? kData_Obj_FastLoadServer_t226 : 0u);
                    put32(kData_Obj_FastLoadServer_t226 + 0x38u, 0x1234u);
                    put32(kData_Word_FastLoadThread_t226, 0x17u);
                };
                const Run got = run(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&Game_SoundCloseFastLoad_C04277>(kAddr_Game_SoundCloseFastLoad_C04277, ctx, rt, {});
                });
                const Run want = run(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                    modelContext(ctx);
                    set(ctx, 29u, kSp - 0x20u);
                    const auto fail = [](uint32_t reason, bool locked) {
                        print(kData_Str_CloseFastLoadError_t226);
                        print(reason);
                        if (locked)
                            (void)C04409();
                        return ~uint64_t{0};
                    };
                    if (c.running != 1u)
                        return fail(kData_Str_CloseFastLoadNotStarted_t226, false);
                    (void)C04410();
                    (void)Game_SoundSetMode_C04276(0u);
                    (void)Game_SoundFlushIOPCommand_C04241(0u);
                    if (sceSifRemoveRpc(uint64_t{kData_Obj_FastLoadServer_t226}, gptr<void>(kData_Obj_FastLoadQueue_t226)).addr == 0u)
                        return fail(kData_Str_RemoveRpcFailed_t226, true);
#if GA2_DISC_IS(EIGOU_2)
                    const int32_t ended = TerminateThread_C07392(0x17u);
#else
                    const int32_t ended = TerminateThread_C05754(0x17u);
#endif
                    if (ended == -1)
                        return fail(kData_Str_TerminateFailed_t226, true);
                    if (DeleteThread(0x17u) == -1)
                        return fail(kData_Str_DeleteFailed_t226, true);
                    put32(kData_Obj_SndStreamState_t194 + 0x14u, 0u);
                    (void)C04409();
                    return 0u;
                });
                compare(got, want, c.text, __LINE__);
                GA2T_CHECK(got.result == static_cast<uint64_t>(static_cast<int64_t>(c.result)));
                GA2T_CHECK(after(got, kData_Obj_SndStreamState_t194 + 0x14u) == (c.result == 0 ? 0u : c.running));
            }
        }

        // ---------------------------------------------------------------- C05236
        void callbackQuitCases()
        {
            struct Case
            {
                uint32_t thread;
                bool served, queued;
                int32_t ended, deleted, result;
            };
            const Case cases[] = {{0xffffffffu, true, true, 0, 0, -1}, {0x80000000u, true, true, 0, 0, -1},
                                  {0u, true, true, 0, 0, 0},           {5u, false, true, 0, 0, -1},
                                  {5u, true, false, 0, 0, -1},         {5u, true, true, -1, 0, -1},
                                  {5u, true, true, 0, -1, -1},         {5u, true, true, 3, 7, 0}};
            for (const Case &c : cases)
            {
                const uint32_t handlers[9] = {kData_Word_SdRemoteHandlerA_t185, kData_Word_SdRemoteHandlerB_t185,
                                              kData_Word_SdRemoteHandlerC_t185, kData_Word_SdRemoteArgA_t185,
                                              kData_Word_SdRemoteArgB_t185,     kData_Word_SdRemoteArgC_t185,
                                              kData_Word_SdRemoteGpA_t185,      kData_Word_SdRemoteGpB_t185,
                                              kData_Word_SdRemoteGpC_t185};
                const auto seed = [&] {
                    g_endResult = c.ended;
                    g_deleteResult = c.deleted;
                    for (const uint32_t at : handlers)
                        put32(at, 0x55u);
                    put32(kData_Word_SdCallbackThread_t226, c.thread);
                    put32(kData_Obj_SdCallbackQueue_t226 + 8u, c.served ? kData_Obj_SdCallbackServer_t226 : 0u);
                    put32(kData_Obj_SdCallbackServer_t226 + 0x38u, 0x1234u);
                    put32(kData_RpcQueueHead_832400 + 0x28u, c.queued ? kData_Obj_SdCallbackQueue_t226 : 0u);
                    put32(kData_Obj_SdCallbackQueue_t226 + 0x14u, 0x4321u);
                };
                const bool none = static_cast<int32_t>(c.thread) < 0;
                const Run got = run(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&sceSdRemoteCallbackQuit>(kAddr_sceSdRemoteCallbackQuit, ctx, rt, {});
                });
                GA2T_CHECK(got.result == static_cast<uint64_t>(static_cast<int64_t>(c.result)));
                GA2T_CHECK(after(got, kData_Word_SdCallbackThread_t226) == (none ? c.thread : 0xffffffffu));
                for (const uint32_t at : handlers)
                    GA2T_CHECK(after(got, at) == (none ? 0x55u : 0u));
                if (none)
                    GA2T_CHECK(got.kernel.empty());
                else
                {
                    const std::vector<std::pair<unsigned, uint32_t>> want = {{0x25u, c.thread}, {0x21u, c.thread}};
                    GA2T_CHECK(got.kernel == want);
                    GA2T_CHECK(after(got, kData_Obj_SdCallbackQueue_t226 + 8u) == (c.served ? 0x1234u : 0u));
                    GA2T_CHECK(after(got, kData_RpcQueueHead_832400 + 0x28u) == (c.queued ? 0x4321u : 0u));
                    // the last driver call is 0xe630, with what the caller's a2.. registers held
                    GA2T_CHECK(after(got, kData_Buf_SdRemote_t185) != 0x8170u);
                }
            }
        }
    }

    int runW226Sound()
    {
        const int before = ga2test::counters().failures;
        w226s::priorityCases();
        w226s::ignorePitchCases();
        w226s::command46Cases();
        w226s::bufferSizeCases();
        w226s::closeFastLoadCases();
        w226s::callbackQuitCases();
        return ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW226Sound);
}
GA2_END_DISC_NS
