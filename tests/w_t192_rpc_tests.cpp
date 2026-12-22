// t192 tests: the natives that talk to the IOP: the SPU2 block transfer, sceMcMkdir, the file search, the disk ready
// query and the sound commands. See w_t169_support.h for the threads.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t89.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t192.h"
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
        constexpr uint32_t kEntries192 = 0x00610000u, kText192 = 0x00612000u, kOut192 = 0x00614000u, kServer192 = 0x00020000u,
                           kCmdBuffer192 = 0x00030000u, kFormatter192 = kAddr_Libc_DiagnosticFormatter_C05841;
        std::string g_printed192;
        std::function<void()> g_onBindError192; // run when the refused bind's message has been printed

        // whether the recompiled originals serve the calls (origcheck.py, outside its native baseline run)
        bool originals192()
        {
#ifdef runNative
            return std::getenv("ORIGCHECK_NATIVE") == nullptr;
#else
            return false;
#endif
        }

        void captureEmit192(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const char c = static_cast<char>(get(*ctx, 6u) & 0xffu);
            if (c != '\0')
                g_printed192.push_back(c);
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
            if (c == '|' && g_printed192.ends_with("bind|") && g_onBindError192)
                g_onBindError192();
        }
        void text192(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        uint32_t half192(uint32_t at)
        {
            uint16_t h;
            std::memcpy(&h, mem(at), 2);
            return h;
        }
        void putHalf192(uint32_t at, uint32_t v)
        {
            const uint16_t h = static_cast<uint16_t>(v);
            std::memcpy(mem(at), &h, 2);
        }

        // the diagnostic printer with %d only
        void printer192(PS2Runtime &runtime)
        {
            constexpr uint32_t tables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
            const uint32_t base = tables[GA2_DISC];
            for (unsigned i = 0u; i < 89u; ++i)
                put32(base + i * 4u, kFormatter192 + 0x7ccu);
            put32(base + 4u * static_cast<uint32_t>('d' - ' '), kFormatter192 + 0x364u);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            runtime.registerFunction(kFormatter192 + 0x59cu, &captureEmit192);
            runtime.registerFunction(kFormatter192, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>);
            runtime.registerFunction(kAddr_Libc_EmitBufferedDiagnosticChar_C05842, &captureEmit192);
            g_printed192.clear();
            g_onBindError192 = nullptr;
        }
        std::string number192(uint32_t v) { return std::to_string(static_cast<int32_t>(v)); }

        // `slots` free packets for sceSifCallRpc; a client bound to a server
        void rpc192(uint32_t client, uint32_t slots)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries192), 0, 0x400u);
            put32(table, 7u);
            put32(table + 4u, kEntries192);
            put32(table + 8u, slots);
            put32(kData_Word_SifCmdData_t157, kCmdBuffer192);
            std::memset(mem(client), 0, 0x40u);
            put32(client + 0x14u, kServer192);
            put32(client + 0x24u, 0x11223344u);
        }
        bool packet192(uint32_t packet, uint32_t function, uint32_t sendBytes, uint32_t receive, uint32_t receiveBytes)
        {
            return get32(packet + 0x20u) == function && get32(packet + 0x24u) == sendBytes && get32(packet + 0x28u) == receive &&
                   get32(packet + 0x2cu) == receiveBytes;
        }

        // Plays the IOP: every time the caller sleeps on the client's semaphore the next reply is made and it is signalled.
        using Replies = std::vector<std::function<void()>>;
        Body server192(World &world, uint32_t client, Replies replies, size_t *served)
        {
            return [&world, client, replies = std::move(replies), served](R5900Context &c, PS2Runtime &) {
                ::ga2::g_env.ctx = &c;
                // the thread can start again from its entry after a switch: *served holds the position
                while (*served < replies.size())
                {
                    int id = 0;
                    bool waiting = false;
                    for (unsigned tries = 0; tries < 2000000u && !waiting; ++tries) // the caller has the higher priority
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

        // ------------------------------------------------------------------------------------------ C05063
        void blockTransferCases()
        {
            const uint32_t client = kData_Obj_SdRemoteClient_t185, buf = kData_Buf_SdRemote_t185, self = kText192;
            for (const int32_t size : {0, 0x3ff, 0x400, 0x12345, -1, -0x400, -0x401})
            {
                World world;
                rpc192(client, 2u);
                std::memset(mem(buf), 0, 0x40u);
                std::memset(mem(self), 0x66, 0x60u);
                putHalf192(self + 4u, 0x8001u);
                put32(self + 0x48u, 0x80100000u);
                put32(self + 0x4cu, static_cast<uint32_t>(size));
                put32(self + 0x54u, 0x90000010u);
                int32_t result = 1234;
                size_t served = 0u;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        set(c, 11u, 0x1122334455667788ull);
                        result = static_cast<int32_t>(enter<&Sound_StartBlockTransfer_C05063>(
                            kAddr_Sound_StartBlockTransfer_C05063, c, rt, {self}));
                    },
                    server192(world, client, {[&] { put32(buf, 0x5150u); }}, &served), 2);
                // block 1 waits for the reply and returns its first word
                GA2T_CHECK(served == 1u && result == 0x5150);
                GA2T_CHECK(get32(buf + 4u) == 0x8001u && get32(buf + 8u) == 0x13u && get32(buf + 0xcu) == 0x80100000u);
                GA2T_CHECK(get32(buf + 0x10u) == static_cast<uint32_t>((size / 1024) * 1024));
                GA2T_CHECK(get32(buf + 0x14u) == 0x10100010u && get32(buf + 0x18u) == 0x55667788u);
                GA2T_CHECK(get32(kEntries192 + 0x20u) == 0x80e0u);
                GA2T_CHECK(get32(self) == 2u && get32(self + 0x4cu) == static_cast<uint32_t>(size));
            }
        }

        // ------------------------------------------------------------------------------------------ C05346
        void mkdirCases()
        {
            const uint32_t client = kData_Sif_ClientNamed_t186, send = kData_Buf_NamedSend_t186;
            struct Case
            {
                uint32_t bound, slots;
                int32_t free, result;
            };
            for (const Case &k : {Case{1u, 2u, 1, 0}, Case{0u, 2u, 1, -100}, Case{1u, 2u, 0, -200}, Case{1u, 0u, 1, -91}})
            {
                World world;
                rpc192(client, k.slots);
                put32(client + 0x24u, k.bound);
                const int sema = world.semaphore(k.free);
                put32(kData_Word_NamedSema_t186, static_cast<uint32_t>(sema));
                put32(kData_Word_NamedState_t186, 9u);
                text192(kText192, "dir");
                std::memset(mem(send), 0x5a, 0x420u);
                int32_t result = 1234;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&sceMcMkdir>(kAddr_sceMcMkdir, c, rt, {1u, 2u, kText192}));
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                GA2T_CHECK(result == k.result);
                GA2T_CHECK(get32(kData_Word_NamedState_t186) == (k.result == 0 ? 0xbu : 9u));
                if (k.result == 0)
                    GA2T_CHECK(get32(send) == 1u && get32(send + 4u) == 2u && get32(send + 8u) == 0x40u);
            }
        }

        // the library's semaphores exist and the SIF is initialised: the set up calls of both disc calls do nothing
        void library192(PS2Runtime &runtime)
        {
            printer192(runtime);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 2u);
            put32(kData_Word_CdRcmdSema_t107, 3u);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            std::memset(mem(kData_Obj_CdNCmdClient_t173), 0, 0x40u);
            std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x40u);
            put32(kData_Word_CdBusy_t173, 0u);
        }

        // ------------------------------------------------------------------------------------------ C05205
        struct Search
        {
            uint32_t pathLength; // characters before the NUL (>= 0x100: cut)
            int32_t debug;
            uint32_t bindAttempts; // 0: already bound; 1: bound at once; 2: the server is not there the first time
            bool refuseFirst;      // no packet for the first bind: the request fails and is retried after the delay
            uint32_t semaphore, cdBusy, slots;
            int32_t result;
        };
        void searchCases()
        {
            const uint32_t client = kData_Sif_ClientCdSearch_t192, block = kData_Buf_CdSearchSend_t192,
                           answer = kData_Buf_CdSearchReceive_t192;
            const Search cases[] = {
                {3u, 1, 0u, false, 1u, 0u, 2u, 0x123},    {0u, 0, 0u, false, 1u, 0u, 2u, 7},
                {0xffu, 1, 0u, false, 1u, 0u, 2u, 1},     {0x100u, 1, 0u, false, 1u, 0u, 2u, 1},
                {0x120u, 0, 0u, false, 1u, 0u, 2u, -5},   {3u, 1, 1u, false, 1u, 0u, 2u, 1},
                {3u, 1, 2u, false, 1u, 0u, 2u, 1},        {3u, 1, 1u, true, 1u, 0u, 2u, 1},
                {3u, 0, 1u, true, 1u, 0u, 2u, 1},         {3u, 1, 0u, false, 0u, 0u, 2u, 0},
                {3u, 1, 0u, false, 1u, 1u, 2u, 0},        {3u, 1, 0u, false, 1u, 0u, 0u, 0},
            };
            for (const Search &k : cases)
            {
                // the original never calls the checkpoint service, so it cannot get out of a silent refused bind
                if (originals192() && k.refuseFirst && k.debug <= 0)
                    continue;
                World world;
                library192(world.runtime);
                text192(kData_Str_CdSearchBindErr_t192, "bind|");
                text192(kData_Str_CdSearchCmd_t192, "cmd %d|");
                text192(kData_Str_CdSearchName_t192, "name %d|");
                text192(kData_Str_CdSearchSize_t192, "size %d|");
                text192(kData_Str_CdSearchLbn_t192, "lbn %d|");
                rpc192(client, k.refuseFirst ? 0u : k.slots);
                const int sema = world.semaphore(static_cast<int>(k.semaphore));
                put32(kData_Word_CdSearchSema_t192, static_cast<uint32_t>(sema));
                put32(kData_Word_CdSearchBusy_t192, 0x44u);
                put32(kData_Word_CdBusy_t173, k.cdBusy);
                put32(kData_Word_CdDebug_t192, static_cast<uint32_t>(k.debug));
                put32(kData_Word_CdSearchBound_t192, k.bindAttempts != 0u ? 0xffffffffu : 0u);
                if (k.bindAttempts != 0u)
                    put32(client + 0x24u, 0u);
                std::memset(mem(block), 0xaa, 0x130u);
                std::memset(mem(kText192), 0xbb, 0x200u);
                for (uint32_t i = 0; i < k.pathLength; ++i)
                    *mem(kText192 + i) = static_cast<uint8_t>(1u + i % 200u);
                *mem(kText192 + k.pathLength) = 0u;
                std::memset(mem(kOut192), 0xcc, 0x40u);
                size_t served = 0u;
                Replies replies;
                for (uint32_t i = 1u; i <= k.bindAttempts; ++i)
                    replies.push_back([&, i] {
                        if (i == k.bindAttempts)
                            put32(client + 0x24u, 0x1234u);
                        GA2T_CHECK(get32(kEntries192 + 0x20u) == 0x80000597u);
                        std::memset(mem(kEntries192), 0, 0x40u);
                    });
                std::vector<uint8_t> sentBlock;
                replies.push_back([&] {
                    GA2T_CHECK(packet192(kEntries192, 0u, 0x12cu, answer, 4u));
                    GA2T_CHECK(get32(kData_Word_CdSearchBusy_t192) == 1u);
                    sentBlock.assign(mem(block), mem(block) + 0x130u);
                    for (uint32_t i = 0; i < 9u; ++i) // the server's record over the block's start
                        put32(block + 4u * i, 0x01010100u + i);
                    put32(answer, static_cast<uint32_t>(k.result));
                });
                int32_t result = 1234;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        // the delay loops run without the dispatcher (the checkpoint service only runs the action)
                        if (k.refuseFirst && k.debug > 0) // the message of the refused bind frees the packet
                            g_onBindError192 = [&] { put32(kData_Obj_SifRpcPackets_t175 + 8u, k.slots); };
                        // (the original needs the real dispatcher: a due checkpoint it cannot clear never ends)
                        if (!originals192() && (k.refuseFirst || k.bindAttempts > 1u))
                            ::t176test::onWait(rt, [&] {
                                if (k.refuseFirst && k.debug <= 0) // nothing printed: the native delay loop frees it
                                    put32(kData_Obj_SifRpcPackets_t175 + 8u, k.slots);
                            });
                        result = static_cast<int32_t>(
                            enter<&sceCdLayerSearchFile>(kAddr_sceCdLayerSearchFile, c, rt, {kOut192, kText192, 0x80000001u}));
                    },
                    server192(world, client, replies, &served), 2);

                const bool taken = k.semaphore != 0u, searched = taken && k.cdBusy == 0u, sent = searched && k.slots != 0u;
                GA2T_CHECK(result == (sent ? k.result : 0));
                GA2T_CHECK(get32(kData_Word_CdSearchBusy_t192) == (taken ? 1u : 0x44u));
                GA2T_CHECK(world.count(sema) == (taken ? 1 : 0));
                GA2T_CHECK(served == (sent ? k.bindAttempts + 1u : 0u));
                if (searched && k.slots != 0u)
                    GA2T_CHECK(get32(kData_Word_CdSearchBound_t192) == 0u);
                if (!sent)
                {
                    GA2T_CHECK(get32(kOut192) == 0xccccccccu);
                    continue;
                }
                const uint32_t stored = k.pathLength >= 0x100u ? 0x100u : k.pathLength + 1u;
                for (uint32_t i = 0; i < stored; ++i)
                {
                    const uint8_t want = i == 0xffu && k.pathLength >= 0x100u ? 0u : *mem(kText192 + i);
                    GA2T_CHECK(sentBlock[0x24u + i] == want);
                }
                GA2T_CHECK(stored == 0x100u || sentBlock[0x24u + stored] == 0xaau);
                const auto word = [&](uint32_t o) {
                    uint32_t v;
                    std::memcpy(&v, sentBlock.data() + o, 4);
                    return v;
                };
                GA2T_CHECK(word(0x124u) == block && word(0x128u) == 0x80000001u && word(0x12cu) == 0xaaaaaaaau);
                for (uint32_t i = 0; i < 9u; ++i)
                    GA2T_CHECK(get32(kOut192 + 4u * i) == 0x01010100u + i);
                GA2T_CHECK(get32(kOut192 + 0x24u) == 0xccccccccu);
                std::string want;
                if (k.debug > 0)
                {
                    if (k.refuseFirst)
                        want += "bind|";
                    want += "cmd " + number192(block + 0x24u) + "|name " + number192(kOut192 + 8u) + "|size " +
                            number192(0x01010101u) + "|lbn " + number192(0x01010100u) + "|";
                }
                GA2T_CHECK(g_printed192 == want);
                if (g_printed192 != want)
                    std::fprintf(stderr, "C05205 got '%s' want '%s'\n", g_printed192.c_str(), want.c_str());
            }
        }

        // ------------------------------------------------------------------------------------------ C05213
        struct Ready
        {
            uint64_t mode;
            int32_t debug;
            uint32_t bindAttempts;
            bool refuseFirst, enabled;
            uint32_t semaphore, drive, slots; // drive: the S command client has a call under way
            int32_t result;
        };
        void readyCases()
        {
            const uint32_t client = kData_Sif_ClientCdReady_t192, send = kData_Buf_CdReadySend_t192,
                           answer = kData_Buf_CdReadyReceive_t192;
            const Ready cases[] = {
                {1u, 1, 0u, false, true, 1u, 0u, 2u, 2},
                {8u, 0, 0u, false, false, 1u, 0u, 2u, 6},
                {0x123456780ull, 1, 1u, false, true, 1u, 0u, 2u, -7},
                {2u, 1, 2u, false, true, 1u, 0u, 2u, 2},
                {2u, 1, 1u, true, false, 1u, 0u, 2u, 2},
                {8u, 1, 0u, false, true, 0u, 0u, 2u, 0},          // semaphore busy
                {8u, 1, 0u, false, true, 1u, 1u, 2u, 0},          // drive busy
                {9u, 1, 0u, false, true, 1u, 1u, 2u, 0},
                {8u, 1, 0u, false, false, 1u, 1u, 2u, 0},         // drive busy, interrupts off
                {0x100000008ull, 1, 0u, false, true, 1u, 1u, 2u, 0},
                {8u, 1, 0u, false, true, 1u, 0u, 0u, 0},          // no packet: the call fails
                {1u, 1, 0u, false, true, 1u, 0u, 0u, 0},
            };
            for (const Ready &k : cases)
            {
                World world;
                library192(world.runtime);
                text192(kData_Str_CdReadyOld_t192, "old|");
                text192(kData_Str_CdReadyBindErr_t192, "bind|");
                text192(kData_Str_CdReadyEnded_t192, "ended|");
                rpc192(client, k.refuseFirst ? 0u : k.slots);
                const int sema = world.semaphore(static_cast<int>(k.semaphore));
                put32(kData_Word_CdReadySema_t192, static_cast<uint32_t>(sema));
                put32(kData_Word_CdReadyFlag_t192, 0x44u);
                put32(kData_Word_CdDebug_t192, static_cast<uint32_t>(k.debug));
                put32(kData_Word_CdReadyBound_t192, k.bindAttempts != 0u ? 0xffffffffu : 0u);
                if (k.bindAttempts != 0u)
                    put32(client + 0x24u, 0u);
                if (k.drive != 0u) // a packet with a call under way: bit 0 of +0x10, record id +0x18 as the client's +4
                {
                    constexpr uint32_t packet = 0x00616000u;
                    put32(kData_Obj_CdSCmdClient_t173, packet);
                    put32(kData_Obj_CdSCmdClient_t173 + 4u, 0x31u);
                    put32(packet + 0x10u, 3u);
                    put32(packet + 0x18u, 0x31u);
                }
                put32(send, 0x99u);
                size_t served = 0u;
                Replies replies;
                for (uint32_t i = 1u; i <= k.bindAttempts; ++i)
                    replies.push_back([&, i] {
                        if (i == k.bindAttempts)
                            put32(client + 0x24u, 0x1234u);
                        GA2T_CHECK(get32(kEntries192 + 0x20u) == 0x8000059au);
                        std::memset(mem(kEntries192), 0, 0x40u);
                    });
                replies.push_back([&] {
                    GA2T_CHECK(packet192(kEntries192, 0u, 4u, answer, 4u));
                    GA2T_CHECK(get32(send) == static_cast<uint32_t>(k.mode));
                    put32(answer, static_cast<uint32_t>(k.result));
                });
                int32_t result = 1234;
                uint32_t status = 0u;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        c.cop0_status = k.enabled ? 0x00010001u : 0x00000001u;
                        // the delay loops run without the dispatcher (the checkpoint service only runs the action)
                        if (k.refuseFirst && k.debug > 0) // the message of the refused bind frees the packet
                            g_onBindError192 = [&] { put32(kData_Obj_SifRpcPackets_t175 + 8u, k.slots); };
                        // (the original needs the real dispatcher: a due checkpoint it cannot clear never ends)
                        if (!originals192() && (k.refuseFirst || k.bindAttempts > 1u))
                            ::t176test::onWait(rt, [&] {
                                if (k.refuseFirst && k.debug <= 0) // nothing printed: the native delay loop frees it
                                    put32(kData_Obj_SifRpcPackets_t175 + 8u, k.slots);
                            });
                        result = static_cast<int32_t>(
                            enter<&sceCdDiskReady_old>(kAddr_sceCdDiskReady_old, c, rt, {k.mode}));
                        status = c.cop0_status;
                    },
                    server192(world, client, replies, &served), 2);

                const bool taken = k.semaphore != 0u, sent = taken && k.drive == 0u && k.slots != 0u;
                const int32_t want = sent ? k.result : !taken ? 6 : k.mode == 8u ? -1 : 6;
                GA2T_CHECK(result == want);
                if (result != want)
                    std::fprintf(stderr, "C05213 mode %llx got %d want %d\n", static_cast<unsigned long long>(k.mode), result, want);
                GA2T_CHECK(get32(kData_Word_CdReadyFlag_t192) == 1u);
                if (!sent) // a sleep in the call hands the CPU over, and the kernel returns with interrupts on
                    GA2T_CHECK(((status >> 16) & 1u) == (k.enabled ? 1u : 0u));
                GA2T_CHECK(world.count(sema) == (taken ? 1 : 0));
                GA2T_CHECK(served == (sent ? k.bindAttempts + 1u : 0u));
                std::string printed;
                if (k.debug > 0)
                {
                    printed = "old|";
                    if (k.refuseFirst)
                        printed += "bind|";
                    if (sent)
                        printed += "ended|";
                }
                GA2T_CHECK(g_printed192 == printed);
            }
        }

        // ------------------------------------------------------------------------------------------ sound commands
        const char *const kSound192[] = {"start|", "previous %d|", "mustend|", "add|",     "full|",  "addlong|",
                                         "resize|", "range %d|",    "limit|",   "larger %d %d|"};
        void sound192(PS2Runtime &runtime)
        {
            printer192(runtime);
            const uint32_t strings[]{kData_Str_SndStartError_t185,    kData_Str_SndStartPrevious_t185,
                                     kData_Str_SndStartMustEnd_t185,  kData_Str_SndAddError_t185,
                                     kData_Str_SndAddFull_t185,       kData_Str_SndAddLongError_t192,
                                     kData_Str_SndResizeError_t192,   kData_Str_SndStreamRange_t192,
                                     kData_Str_SndStreamLimit_t192,   kData_Str_SndSizeLarger_t192};
            for (unsigned i = 0; i < 10u; ++i)
                text192(strings[i], kSound192[i]);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            putHalf192(kData_Half_SndCmdFull_t185, 0u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0, 0x80u);
            std::memset(mem(kData_Buf_SndCmdData_t185), 0, 0x80u);
        }

        // a command pending from before (number 7 with one halfword), or a full buffer
        enum class State : uint32_t
        {
            Idle,
            Pending,
            Full
        };
        void arrange192(State state)
        {
            if (state == State::Pending)
            {
                put32(kData_Word_SndCmd_t185, 7u);
                put32(kData_Word_SndCmdCount_t185, 1u);
                putHalf192(kData_Buf_SndCmdData_t185, 0x7777u);
            }
            if (state == State::Full)
                putHalf192(kData_Half_SndCmdFull_t185, 1u);
        }
        // Checks the messages and the record C04224 wrote for command `number` with halfwords `data`.
        void sent192(State state, uint32_t number, const std::vector<uint16_t> &data, const std::vector<bool> &isLong)
        {
            std::string messages;
            std::vector<uint16_t> all;
            if (state == State::Pending)
            {
                messages = "start|previous 7|mustend|";
                all.push_back(0x7777u);
                number = 7u;
            }
            if (state == State::Full)
                for (const bool wide : isLong)
                    messages += wide ? "addlong|full|" : "add|full|";
            else
                all.insert(all.end(), data.begin(), data.end());
            GA2T_CHECK(g_printed192 == messages);
            if (g_printed192 != messages)
                std::fprintf(stderr, "sound got '%s' want '%s'\n", g_printed192.c_str(), messages.c_str());
            const uint32_t record = kData_Buf_SndCmd_t185;
            GA2T_CHECK(half192(record + 4u) == number && half192(record + 6u) == all.size());
            for (uint32_t i = 0; i < all.size(); ++i)
                GA2T_CHECK(half192(record + 8u + 2u * i) == all[i]);
            GA2T_CHECK(half192(record + 8u + 2u * static_cast<uint32_t>(all.size())) == 0u);
            GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
            GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == all.size() + 2u);
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
        }
        void untouched192()
        {
            GA2T_CHECK(g_printed192.empty() && get32(kData_Word_SndCmd_t185) == 0xffffffffu);
            GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 0u && half192(kData_Buf_SndCmd_t185 + 4u) == 0u);
        }
        std::vector<uint16_t> longs192(std::initializer_list<uint32_t> words)
        {
            std::vector<uint16_t> out;
            for (const uint32_t w : words)
            {
                out.push_back(static_cast<uint16_t>(w >> 16));
                out.push_back(static_cast<uint16_t>(w));
            }
            return out;
        }
        template <auto Fn>
        uint64_t command192(World &world, uint32_t entry, std::initializer_list<uint64_t> args)
        {
            uint64_t result = 0x7777u;
            world.run([&](R5900Context &c, PS2Runtime &rt) { result = enter<Fn>(entry, c, rt, args); },
                      [](R5900Context &, PS2Runtime &) {}, 2);
            return result;
        }
        constexpr State kStates[]{State::Idle, State::Pending, State::Full};

        void resizeCases()
        {
            struct Case
            {
                uint64_t stream, size;
                uint32_t original, minimum;
                int32_t result;
                uint32_t minimumAfter;
                const char *error; // the range message, or the size one
            };
            const Case cases[] = {
                {2u, 0x800u, 0x1000u, 0x900u, 0, 0x800u, nullptr},
                {0u, 0x800u, 0x800u, 0x800u, 0, 0x800u, nullptr},
                {3u, 0x900u, 0x1000u, 0x800u, 0, 0x800u, nullptr},
                {1u, 0x12345u, 0x80000000u, 0x80000000u, 0, 0x12345u, nullptr},
                {4u, 1u, 0x1000u, 0x900u, -1, 0x900u, "range"},
                {0x100000000ull, 1u, 0x1000u, 0x900u, -1, 0x900u, "range"},
                {2u, 0x1001u, 0x1000u, 0x900u, -1, 0x900u, "size"},
                {2u, 0x100000000ull, 0x1000u, 0x900u, -1, 0x900u, "size"},
            };
            for (const Case &k : cases)
                for (const State state : kStates)
                    {
                        World world;
                        sound192(world.runtime);
                        arrange192(state);
                        const uint32_t offset = static_cast<uint32_t>(k.stream) * 4u;
                        put32(kData_Word_SndMaxStreams_t192, 4u);
                        for (uint32_t i = 0; i < 6u; ++i)
                        {
                            put32(kData_Tbl_SndOrigSize_t192 + 4u * i, k.original);
                            put32(kData_Tbl_SndSize_t192 + 4u * i, 0x55u);
                            put32(kData_Tbl_SndMinSize_t192 + 4u * i, k.minimum);
                        }
                        const uint64_t got = command192<&Game_SoundResizeStreamBuffer_C04237>(
                            world, kAddr_Game_SoundResizeStreamBuffer_C04237, {k.stream, k.size});
                        GA2T_CHECK(got == static_cast<uint64_t>(static_cast<int64_t>(k.result)));
                        if (k.error)
                        {
                            const std::string messages =
                                std::string(k.error) == "range"
                                    ? "resize|range " + number192(static_cast<uint32_t>(k.stream)) + "|limit|"
                                    : "resize|larger " + number192(static_cast<uint32_t>(k.size)) + " " + number192(k.original) + "|";
                            GA2T_CHECK(g_printed192 == messages);
                            if (g_printed192 != messages)
                                std::fprintf(stderr, "C04237 got '%s' want '%s'\n", g_printed192.c_str(), messages.c_str());
                            for (uint32_t i = 0; i < 6u; ++i)
                                GA2T_CHECK(get32(kData_Tbl_SndSize_t192 + 4u * i) == 0x55u);
                            GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 0u);
                            continue;
                        }
                        for (uint32_t i = 0; i < 6u; ++i)
                        {
                            GA2T_CHECK(get32(kData_Tbl_SndSize_t192 + 4u * i) ==
                                       (4u * i == offset ? static_cast<uint32_t>(k.size) : 0x55u));
                            GA2T_CHECK(get32(kData_Tbl_SndMinSize_t192 + 4u * i) == (4u * i == offset ? k.minimumAfter : k.minimum));
                        }
                        std::vector<uint16_t> data{static_cast<uint16_t>(k.stream)};
                        for (const uint16_t h : longs192({static_cast<uint32_t>(k.size)}))
                            data.push_back(h);
                        sent192(state, 0x47u, data, {false, true});
                    }
        }

        void command1cCases()
        {
            struct Case
            {
                uint32_t value0;
                uint64_t value1;
                uint32_t key;
                int32_t result;
            };
            const Case cases[] = {{0x12345678u, 0x9abcdef0u, 0x9abcdef0u, -1},
                                  {0x80000001u, 0xffffffff9abcdef0ull, 0x9abcdef0u, 0},
                                  {5u, 0x1234u, 0x1234u, 0},
                                  {5u, 0x100001234ull, 0x1234u, -1}};
            constexpr uint32_t kTable = 0x00618000u;
            for (const Case &k : cases)
                for (const State state : kStates)
                {
                    World world;
                    sound192(world.runtime);
                    arrange192(state);
                    std::memset(mem(kTable), 0, 0x40u);
                    put32(kData_TablePtr_C04411_t89, kTable);
                    put32(kData_TableCount_C04411_t89, 1u);
                    put32(kTable, k.key);
                    const uint64_t got = command192<&Game_SoundCommand1C_C04245>(
                        world, kAddr_Game_SoundCommand1C_C04245, {k.value0, k.value1});
                    GA2T_CHECK(got == static_cast<uint64_t>(static_cast<int64_t>(k.result)));
                    GA2T_CHECK(get32(kTable + 0xcu) == (k.result == 0 ? k.value0 : 0u));
                    sent192(state, 0x1cu, longs192({k.value0, static_cast<uint32_t>(k.value1)}), {true, true});
                }
        }

        void command29Cases()
        {
            for (const State state : kStates)
            {
                World world;
                sound192(world.runtime);
                arrange192(state);
                const uint64_t got = command192<&Game_SoundCommand29_C04250>(
                    world, kAddr_Game_SoundCommand29_C04250, {0x11112222u, 0x80003333u, 0x4444ffffu});
                GA2T_CHECK(got == ~0ull);
                sent192(state, 0x29u, longs192({0x11112222u, 0x80003333u, 0x4444ffffu}), {true, true, true});
            }
        }

        template <auto Fn>
        void rangeCases(uint32_t entry, uint32_t number)
        {
            struct Case
            {
                uint64_t first, second;
                int32_t result;
            };
            const Case cases[] = {{0u, 0u, 0},       {3u, 0x2fu, 0},     {0x2fu, 0x2fu, 0},           {0x30u, 0x31u, -1},
                                  {~0ull, 1u, -1},   {0x100000000ull, 1u, -1},                        {1u, 0x30u, -2},
                                  {1u, ~0ull, -2},   {1u, 0x100000002ull, -2},                        {5u, 4u, -3},
                                  {0x2fu, 0u, -3}};
            for (const Case &k : cases)
                for (const State state : kStates)
                {
                    World world;
                    sound192(world.runtime);
                    arrange192(state);
                    const uint64_t got = command192<Fn>(world, entry, {k.first, k.second});
                    GA2T_CHECK(got == static_cast<uint64_t>(static_cast<int64_t>(k.result)));
                    if (k.result == 0)
                        sent192(state, number,
                                {static_cast<uint16_t>(k.first), static_cast<uint16_t>(k.second)}, {false, false});
                    else
                    {
                        GA2T_CHECK(g_printed192.empty() && get32(kData_Word_SndCmdOffset_t185) == 0u);
                        GA2T_CHECK(get32(kData_Word_SndCmd_t185) == (state == State::Pending ? 7u : 0xffffffffu));
                    }
                }
        }

        void command14Cases()
        {
            for (const uint32_t index : {0u, 3u})
                for (const State state : kStates)
                {
                    World world;
                    sound192(world.runtime);
                    arrange192(state);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        put32(kData_Tbl_SndSlotFirst_t192 + 4u * i, 0x100u + i);
                        put32(kData_Tbl_SndSlotSecond_t192 + 4u * i, 0x200u + i);
                    }
                    const uint64_t got =
                        command192<&Game_SoundCommand14_C04307>(world, kAddr_Game_SoundCommand14_C04307, {index});
                    GA2T_CHECK(got == ~0ull);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        GA2T_CHECK(get32(kData_Tbl_SndSlotFirst_t192 + 4u * i) == (i == index ? 0u : 0x100u + i));
                        GA2T_CHECK(get32(kData_Tbl_SndSlotSecond_t192 + 4u * i) == (i == index ? 0u : 0x200u + i));
                    }
                    sent192(state, 0x14u, {static_cast<uint16_t>(index)}, {false});
                }
        }
    }

    int runW192Rpc()
    {
        const int before = ::ga2test::counters().failures;
        blockTransferCases();
        mkdirCases();
        searchCases();
        readyCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW192Rpc);

    int runW192Sound()
    {
        const int before = ::ga2test::counters().failures;
        resizeCases();
        command1cCases();
        command29Cases();
        rangeCases<&Game_SoundCommand65_C04282>(kAddr_Game_SoundCommand65_C04282, 0x65u);
        rangeCases<&Game_SoundCommand66_C04283>(kAddr_Game_SoundCommand66_C04283, 0x66u);
        command14Cases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW192Sound);
}
GA2_END_DISC_NS
