// t195 tests: the semaphore leaf, the libcdvd, load-file, SCREAM and pad calls. See w_t169_support.h for the threads.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t21.h"
#include "w_t160_support.h"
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
        constexpr uint32_t kEntries195 = 0x00610000u, kText195 = 0x00612000u, kOut195 = 0x00614000u,
                           kServer195 = 0x00020000u, kCmdBuffer195 = 0x00030000u,
                           kFormatter195 = kAddr_Libc_DiagnosticFormatter_C05841;
        std::string g_printed195;
        std::function<void()> g_onText195; // run after each '|' of the diagnostic printer

        void captureEmit195(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const char c = static_cast<char>(get(*ctx, 6u) & 0xffu);
            if (c != '\0')
                g_printed195.push_back(c);
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
            if (c == '|' && g_onText195)
                g_onText195();
        }
        void text195(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

        void printer195(PS2Runtime &runtime)
        {
            constexpr uint32_t tables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
            const uint32_t base = tables[GA2_DISC];
            for (unsigned i = 0u; i < 89u; ++i)
                put32(base + i * 4u, kFormatter195 + 0x7ccu);
            put32(base + 4u * static_cast<uint32_t>('d' - ' '), kFormatter195 + 0x364u);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            runtime.registerFunction(kFormatter195 + 0x59cu, &captureEmit195);
            runtime.registerFunction(kFormatter195, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>);
            runtime.registerFunction(kAddr_Libc_EmitBufferedDiagnosticChar_C05842, &captureEmit195);
            g_printed195.clear();
            g_onText195 = nullptr;
        }

        // `slots` free packets for sceSifCallRpc; a client bound to a server
        void rpc195(uint32_t client, uint32_t slots)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries195), 0, 0x400u);
            put32(table, 7u);
            put32(table + 4u, kEntries195);
            put32(table + 8u, slots);
            put32(kData_Word_SifCmdData_t157, kCmdBuffer195);
            std::memset(mem(client), 0, 0x40u);
            put32(client + 0x14u, kServer195);
            put32(client + 0x24u, 0x11223344u);
        }

        using Replies = std::vector<std::function<void()>>;
        // Plays the IOP: every time the caller sleeps on the client's semaphore the next reply is made and it is signalled.
        Body server195(World &world, uint32_t client, Replies replies, size_t *served)
        {
            return [&world, client, replies = std::move(replies), served](R5900Context &c, PS2Runtime &) {
                ::ga2::g_env.ctx = &c;
                // the thread can start again from its entry after a switch: *served holds the position
                while (*served < replies.size())
                {
                    int id = 0;
                    bool waiting = false;
                    for (unsigned tries = 0; tries < 2000000u && !waiting; ++tries)
                    {
                        id = static_cast<int32_t>(get32(client + 8u));
                        const auto *semaphore = id > 0 ? world.runtime.eeScheduler().semaphore(id) : nullptr;
                        waiting = semaphore && semaphore->waiters.size() == 1u;
                        if (!waiting)
                            ::ga2::abi::spin(64u);
                    }
                    if (!waiting)
                        break;
                    replies[*served]();
                    ++*served;
                    ::ga2::g_env.ctx = &c;
                    (void)SignalSema(static_cast<uint64_t>(id));
                }
            };
        }

        // ------------------------------------------------------------------------------------------ C05892
        void signalCases()
        {
            for (const int32_t start : {0, 3})
            {
                World world;
                const int sema = world.semaphore(start);
                put32(kData_Word_FsSema_t107, static_cast<uint32_t>(sema));
                const int32_t result = Sce_SignalFioSema_C05892();
                GA2T_CHECK(result == sema && world.count(sema) == start + 1);
            }
            { // a bad id: SignalSema's error comes back
                World world;
                put32(kData_Word_FsSema_t107, 0x7fffu);
                GA2T_CHECK(Sce_SignalFioSema_C05892() < 0);
            }
        }

        // the library state both libcdvd calls need: initialised, semaphores, nothing running
        void cdLibrary195(World &world, uint32_t boundWord, int *sema, uint32_t semaWord, bool free)
        {
            printer195(world.runtime);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 1u);
            put32(kData_Word_CdRcmdSema_t107, 1u);
            *sema = world.semaphore(free ? 1 : 0);
            put32(semaWord, static_cast<uint32_t>(*sema));
            put32(boundWord, 0u);
            std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x30u);
            put32(kData_Word_CdBusy_t173, 0u);
            text195(kData_Str_CdScmdBusy_t190, "");
            text195(kData_Str_CdNcmdBusy_t190, "");
        }

        // ------------------------------------------------------------------------------------------ C05218
        void statusCases()
        {
            const uint32_t client = kData_Sif_ClientCdStatus_t195, answer = kData_Buf_CdReadyReceive_t192;
            struct Case
            {
                bool free;
                uint32_t slots;
                int32_t debug, reply;
            };
            for (const Case &k : {Case{false, 4u, 0, 1}, Case{true, 0u, 2, 1}, Case{true, 4u, 0, 0x55}, Case{true, 4u, 1, 6},
                                  Case{true, 4u, 2, -7}, Case{true, 4u, 3, 0x12}, Case{true, 4u, -1, 2}})
            {
                World world;
                int sema = 0;
                cdLibrary195(world, kData_Word_CdScmdBound_t190, &sema, kData_Word_CdScmdSema_t190, k.free);
                put32(kData_Word_CdDebug_t190, static_cast<uint32_t>(k.debug));
                text195(kData_Str_CdStatus_t195, "status|");
                rpc195(client, k.slots);
                size_t served = 0u;
                Replies replies;
                if (k.free && k.slots != 0u)
                    replies.push_back([&] {
                        GA2T_CHECK(get32(kEntries195 + 0x20u) == 0xcu && get32(kEntries195 + 0x24u) == 0u);
                        GA2T_CHECK(get32(kEntries195 + 0x28u) == answer && get32(kEntries195 + 0x2cu) == 4u);
                        put32(answer, static_cast<uint32_t>(k.reply));
                    });
                int32_t result = 1234;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&sceCdStatus>(kAddr_sceCdStatus, c, rt, {}));
                    },
                    server195(world, client, replies, &served), 2);
                const bool sent = k.free && k.slots != 0u;
                GA2T_CHECK(result == (sent ? k.reply : -1));
                GA2T_CHECK(served == (sent ? 1u : 0u));
                GA2T_CHECK(world.count(sema) == (k.free ? 1 : 0));
                GA2T_CHECK(g_printed195 == (sent && k.debug >= 2 ? "status|" : ""));
            }
        }

        // ------------------------------------------------------------------------------------------ C05231
        void streamCases()
        {
            const uint32_t client = kData_Sif_ClientCdStream_t195, block = kData_Buf_CdStreamSend_t195,
                           answer = kData_Buf_CdStreamReceive_t195;
            struct Case
            {
                bool free;
                uint32_t slots;
                int32_t debug;
                uint32_t mode;
                bool quietenAfterFirst; // the first message lowers the debug level
                const char *printed;
            };
            const Case cases[] = {
                {false, 4u, 0, 0u, false, ""},
                {true, 4u, 0, 0u, false, ""},
                {true, 4u, 0, kText195, false, ""},
                {true, 4u, 1, kText195, false, "call|cmd|end|"},
                {true, 4u, 1, 0u, false, "call|cmd|end|"},
                {true, 4u, 1, kText195, true, "call|"},
                {true, 0u, 1, kText195, false, "call|cmd|"},
                {true, 0u, 0, 0u, false, ""},
            };
            for (const Case &k : cases)
            {
                World world;
                int sema = 0;
                cdLibrary195(world, kData_Word_CdNcmdBound_t190, &sema, kData_Word_CdNcmdSema_t190, k.free);
                put32(kData_Word_CdDebug_t190, static_cast<uint32_t>(k.debug));
                text195(kData_Str_CdStreamCall_t195, "call|");
                text195(kData_Str_CdStreamCmd_t195, "cmd|");
                text195(kData_Str_CdStreamEnd_t195, "end|");
                if (k.quietenAfterFirst)
                    g_onText195 = [] { put32(kData_Word_CdDebug_t190, 0u); };
                rpc195(client, k.slots);
                std::memset(mem(block), 0xaa, 0x20u);
                const uint8_t mode[3]{0x11u, 0x22u, 0x33u};
                std::memcpy(mem(kText195), mode, 3u);
                size_t served = 0u;
                Replies replies;
                if (k.free && k.slots != 0u)
                    replies.push_back([&] {
                        GA2T_CHECK(get32(kEntries195 + 0x20u) == 9u && get32(kEntries195 + 0x24u) == 0x14u);
                        GA2T_CHECK(get32(kEntries195 + 0x28u) == answer && get32(kEntries195 + 0x2cu) == 4u);
                        GA2T_CHECK(get32(block) == 0x01020304u && get32(block + 4u) == 0x10u &&
                                   get32(block + 8u) == 0x00800000u && get32(block + 0xcu) == 5u);
                        GA2T_CHECK(get32(block + 0x10u) == (k.mode != 0u ? 0xaa332211u : 0xaaaaaaaau));
                        put32(answer, 0x77u);
                    });
                int32_t result = 1234;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&sceCdStream>(kAddr_sceCdStream, c, rt,
                                                                          {0x01020304u, 0x10u, 0x00800000u, 5u, k.mode}));
                    },
                    server195(world, client, replies, &served), 2);
                const bool sent = k.free && k.slots != 0u;
                GA2T_CHECK(result == (sent ? 0x77 : 0));
                GA2T_CHECK(served == (sent ? 1u : 0u));
                GA2T_CHECK(world.count(sema) == (k.free ? 1 : 0));
                GA2T_CHECK(g_printed195 == k.printed);
            }
        }

        // A busy wait lets no other thread run, so the IOP acts from the checkpoint the wait holds at its back edge. A
        // recompiled original only goes on once the runtime's own service has served the due checkpoint; a native goes on
        // by itself (t176test::onWait).
        std::function<void()> g_iop195;
        decltype(::ga2::abi::g_checkpointService) g_service195 = nullptr;
        bool checkpoint195(PS2Runtime &runtime, R5900Context *ctx)
        {
            if (g_iop195)
                g_iop195();
            return g_service195 ? g_service195(runtime, ctx) : true;
        }
        bool originals195()
        {
#ifdef runNative
            return std::getenv("ORIGCHECK_NATIVE") == nullptr;
#else
            return false;
#endif
        }

        // ------------------------------------------------------------------------------------------ C05448
        void screamCases()
        {
            const uint32_t client = kData_Sif_ClientQueue_t186, send = kData_Buf_ScreamRpcSend_t195,
                           receive = kData_Obj_ScreamRpcReceive_t195;
            constexpr uint32_t kSend0 = 0x00620000u, kSend1 = 0x00621000u, kList0 = 0x00622000u, kList1 = 0x00623000u,
                               kServe = 0x00624000u, kSource = 0x00625000u;
            struct Case
            {
                int64_t size;
                bool pending, busy, quiet;
                uint32_t queued, hold;
            };
            const Case cases[] = {
                {0, false, false, true, 0u, 0u},  {6, false, false, true, 0u, 0u}, {1, true, false, true, 0u, 0u},
                {4, false, true, true, 0u, 0u},   {4, false, true, false, 0u, 0u}, {3, false, false, true, 2u, 0u},
                {3, false, false, true, 2u, 1u},  {0, true, true, true, 1u, 0u},
            };
            for (const Case &k : cases)
            {
                World world;
                t160test::seedPrintf();
                text195(kData_Str_QueueBusy_t186, "busy");
                rpc195(client, 4u);
                put32(client + 4u, 0x55u);
                if (k.busy)
                { // the client's last call still runs
                    put32(client, kServe);
                    put32(kServe + 0x18u, 0x55u);
                    put32(kServe + 0x10u, 1u);
                }
                put32(kData_Word_RpcPending_t159, k.pending ? kServe + 0x100u : 0u);
                put32(kData_Word_RpcIndex_t159, 0u);
                put32(kData_Word_RpcQuiet_t159, 1u);
                put32(kData_Word_QueueQuiet_t186, k.quiet ? 1u : 0u);
                put32(kData_Word_ScreamLoadPending_t190, 0u);
                put32(kData_Word_ScreamBatchDone_t190, 0u);
                put32(kData_Word_ScreamHold_t190, k.hold);
                put32(kData_Word_QueueIndex_t186, 0u);
                put32(kData_Ptr_QueueSend_t186, kSend0);
                put32(kData_Ptr_QueueSend_t186 + 4u, kSend1);
                put32(kData_Ptr_QueueReceive_t186, kList0);
                put32(kData_Ptr_QueueReceive_t186 + 4u, kList1);
                put32(kData_Word_QueueFree_t186, 0x100u);
                put32(kData_Word_QueueFree_t186 + 4u, 0x200u);
                put32(kSend0, k.queued);
                put32(kSend1, 0u);
                put32(kData_Ptr_ScreamRecords_t190, kList0 + 0x100u);
                put32(kData_Ptr_ScreamRecords_t190 + 4u, kList1 + 0x100u);
                std::memset(mem(send), 0xaa, 0x20u);
                std::memset(mem(receive), 0xbb, 0x20u);
                for (uint32_t i = 0; i < 16u; ++i)
                    *mem(kSource + i) = static_cast<uint8_t>(0x40u + i);
                int32_t result = 1234;
                bool replied = false;
                uint32_t sent[4]{};
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        // the IOP ends the old request, then answers ours; for the original it wakes itself again until it has
                        g_iop195 = [&] {
                            if (!replied && originals195())
                                rt.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 64u);
                            if (get32(kData_Word_RpcPending_t159) == kServe + 0x100u)
                            {
                                put32(kData_Word_RpcPending_t159, 0u);
                                return;
                            }
                            // the IOP also answers a command queue sent while we wait
                            const uint32_t list = get32(kData_Word_RpcPending_t159);
                            if (list == kList0 || list == kList1)
                                for (uint32_t i = 0; i < 3u; ++i)
                                    put32(list + 4u * i, 0xffffffffu);
                            const uint32_t packet = get32(client);
                            if (!replied && get32(kEntries195 + 0x20u) == 0x42u)
                            {
                                replied = true;
                                for (uint32_t i = 0; i < 4u; ++i)
                                    sent[i] = get32(kEntries195 + 0x20u + 4u * i);
                                put32(receive, 0xffffffffu);
                                put32(receive + 8u, 0xffffffffu);
                                put32(receive + 4u, 0x1234abcdu);
                            }
                            // a busy message that is due is printed before the old request ends
                            if (packet != 0u && (!k.busy || k.quiet || !t160test::printed().empty()))
                                put32(packet + 0x10u, 0u);
                        };
                        if (originals195())
                        {
                            g_service195 = ::ga2::abi::g_checkpointService;
                            ::ga2::abi::g_checkpointService = &checkpoint195;
                            rt.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u);
                        }
                        else
                            ::t176test::onWait(rt, g_iop195);
                        result = static_cast<int32_t>(enter<&Sce_ScreamSendAndWait_C05448>(
                            kAddr_Sce_ScreamSendAndWait_C05448, c, rt, {0x42u, static_cast<uint64_t>(k.size), kSource}));
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                g_iop195 = nullptr;
                GA2T_CHECK(replied && result == 0x1234abcd);
                GA2T_CHECK(sent[0] == 0x42u && sent[1] == static_cast<uint32_t>(k.size));
                GA2T_CHECK(sent[2] == receive && sent[3] == 0xcu);
                for (uint32_t i = 0; i < 8u; ++i)
                    GA2T_CHECK(*mem(send + i) == (static_cast<int64_t>(i) < k.size ? 0x40u + i : 0xaau));
                const bool flushed = k.queued != 0u && k.hold == 0u;
                GA2T_CHECK(get32(kData_Word_QueueIndex_t186) == (flushed ? 1u : 0u));
                const std::string out = t160test::printed();
                GA2T_CHECK(k.busy && !k.quiet ? out.rfind("busy", 0u) == 0u : out.empty());
            }
        }

        // ------------------------------------------------------------------------------------------ C05941, C05948
        void moduleCases()
        {
            const uint32_t client = kData_Sif_ClientLf_t190, block = kData_Buf_LfReceive_t190;
            constexpr uint32_t kArgs = 0x00630000u, kPath = 0x00631000u, kResult = 0x00632000u;
            struct Case
            {
                bool buffer;   // the module image form
                int64_t length;
                uint32_t args; // offset from kArgs; ~0: null
                uint32_t slots;
                bool notBound, mixed;
            };
            constexpr uint32_t kNone = 0xffffffffu;
            const Case cases[] = {
                {true, 5, 0u, 4u, false, false},       {true, 0xfc, 0u, 4u, false, false},
                {true, 0xfd, 0u, 4u, false, false},    {true, 0x200, 1u, 4u, false, false},
                {true, 7, kNone, 4u, false, false},    {true, 5, 0u, 0u, false, false},
                {true, 5, 0u, 4u, true, false},        {true, 5, 0u, 4u, false, true},
                {false, 5, 0u, 4u, false, false},      {false, 0xfc, 3u, 4u, false, false},
                {false, 0xfd, 0u, 4u, false, false},   {false, 0x100000000ll, 2u, 4u, false, false},
                {false, 9, kNone, 4u, false, false},   {false, 5, 0u, 0u, false, false},
                {false, 5, 0u, 4u, true, false},       {false, 5, 0u, 4u, false, true},
            };
            for (const Case &k : cases)
            {
                World world;
                printer195(world.runtime);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                rpc195(client, k.notBound ? 0u : k.slots);
                put32(kData_Word_LfBound_t190, k.notBound ? 0xffffffffu : 0u);
                put32(kData_Word_834068, k.mixed ? 1u : 0u);
                put32(kData_Word_2d2518, k.mixed ? 2u : 0u);
                put32(kData_Word_2d25dc, kText195);
                put32(kText195, k.mixed ? 3u : 0u);
                std::memset(mem(block), 0xaa, 0x200u); // the client follows the block
                for (uint32_t i = 0; i < 0x120u; ++i)
                    *mem(kArgs + i) = static_cast<uint8_t>(1u + i % 250u);
                std::memcpy(mem(kPath), "host:mod", 9u);
                put32(kResult, 0x5555u);
                const uint32_t args = k.args == kNone ? 0u : kArgs + k.args;
                const bool refused = k.notBound || k.mixed, sent = !refused && k.slots != 0u;
                size_t served = 0u;
                std::vector<uint8_t> was(0x200u);
                Replies replies;
                if (sent)
                    replies.push_back([&] {
                        GA2T_CHECK(get32(kEntries195 + 0x20u) == (k.buffer ? 6u : 2u));
                        GA2T_CHECK(get32(kEntries195 + 0x24u) == 0x200u && get32(kEntries195 + 0x28u) == block &&
                                   get32(kEntries195 + 0x2cu) == 8u);
                        std::memcpy(was.data(), mem(block), was.size());
                        put32(block, 0x31u);
                        put32(block + 4u, 0x62u);
                    });
                int32_t result = 1234;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        const uint64_t length = static_cast<uint64_t>(k.length);
                        if (k.buffer)
                            result = static_cast<int32_t>(enter<&_sceSifLoadModuleBuffer>(
                                kAddr__sceSifLoadModuleBuffer, c, rt, {0x00123400u, length, args, kResult}));
                        else
                            result = static_cast<int32_t>(enter<&_sceSifLoadModule>(
                                kAddr__sceSifLoadModule, c, rt, {kPath, length, args, kResult, 2u}));
                    },
                    server195(world, client, replies, &served), 2);
                const int32_t want = k.notBound ? -65536 : k.mixed ? -65540 : sent ? 0x31 : -65537;
                GA2T_CHECK(result == want);
                GA2T_CHECK(served == (sent ? 1u : 0u));
                GA2T_CHECK(get32(kResult) == (sent ? 0x62u : 0x5555u));
                if (!sent)
                    continue;
                const auto word = [&](uint32_t o) {
                    uint32_t v;
                    std::memcpy(&v, was.data() + o, 4u);
                    return v;
                };
                const uint32_t copied = args == 0u ? 0u : k.length >= 0xfd ? 0xfcu : static_cast<uint32_t>(k.length);
                if (k.buffer)
                    GA2T_CHECK(word(0u) == 0x00123400u && word(4u) == copied);
                else
                {
                    GA2T_CHECK(word(0u) == copied);
                    GA2T_CHECK(std::memcmp(was.data() + 8u, "host:mod\0\0\0\0", 12u) == 0 && was[0x103u] == 0u);
                }
                for (uint32_t i = 0; i < copied; ++i)
                    GA2T_CHECK(was[0x104u + i] == *mem(args + i));
                const uint8_t after = args == 0u && !k.buffer ? 0u : 0xaau;
                if (copied < 0xfcu)
                    GA2T_CHECK(was[0x104u + copied] == after);
            }
        }

        // ------------------------------------------------------------------------------------------ C05177
        void padStateCases()
        {
            constexpr uint32_t kBuffer = 0x00640000u;
            struct Case
            {
                int32_t port, slot;
                uint32_t open, first, second;
                uint64_t state;
                bool enabled;
            };
            for (const Case &k : {Case{0, 0, 0u, 1u, 2u, 1u, true}, Case{0, 0, 1u, 1u, 2u, 0x1234567812ull, true},
                                  Case{1, 2, 7u, 5u, 2u, 0x2u, true}, Case{1, 0, 1u, 2u, 2u, 0x80u, false},
                                  Case{0, 3, 1u, 0xffffffffu, 0u, 3u, true}})
            {
                World world;
                const uint32_t entry =
                    kData_Ptr_PadDmaTable_t190 + static_cast<uint32_t>(k.slot) * 0x1cu + static_cast<uint32_t>(k.port) * 0x70u;
                std::memset(mem(entry), 0, 0x1cu);
                put32(entry, kBuffer);
                put32(entry + 0x10u, k.open);
                std::memset(mem(kBuffer), 0x66, 0x100u);
                put32(kBuffer + 0x58u, k.first);
                put32(kBuffer + 0xd8u, k.second);
                world.ctx.cop0_status = k.enabled ? 0x00010001u : 1u;
                const uint32_t status = world.ctx.cop0_status;
                const int32_t result = static_cast<int32_t>(enter<&scePadSetReqState>(
                    kAddr_scePadSetReqState, world.ctx, world.runtime,
                    {static_cast<uint64_t>(k.port), static_cast<uint64_t>(k.slot), k.state}));
                const uint32_t half = static_cast<int32_t>(k.first) < static_cast<int32_t>(k.second) ? 0x80u : 0u;
                GA2T_CHECK(result == (k.open != 0u ? 1 : 0));
                GA2T_CHECK(*mem(kBuffer + half + 0x71u) == (k.open != 0u ? static_cast<uint8_t>(k.state) : 0x66u));
                GA2T_CHECK(*mem(kBuffer + (half ^ 0x80u) + 0x71u) == 0x66u);
                GA2T_CHECK(world.ctx.cop0_status == status);
            }
        }
    }

    int runW195Sdk()
    {
        const int before = ::ga2test::counters().failures;
        installArena();
        signalCases();
        statusCases();
        streamCases();
        screamCases();
        moduleCases();
        padStateCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW195Sdk);
}
GA2_END_DISC_NS
