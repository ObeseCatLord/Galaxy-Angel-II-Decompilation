// t202: sceLseek / sceRead, the libcdvd stream and read commands and the two libmpeg routines. The expected words follow the
// listings. See w_t194_support.h for the threads.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t114.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t202.h"
#include "w_t191_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
void Libc_EmitDiagnosticMemoryEntry();

namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        uint64_t sx202(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // ------------------------------------------------------------------------------------------ C05901, C05902
        struct Step202
        {
            std::function<int()> semaphore;
            std::function<void()> act;
        };
        // `body` on the waiter; the IOP side acts each time the waiter sleeps on the step's semaphore.
        int run202(World &world, Body body, const std::vector<Step202> &steps)
        {
            int done = 0;
            world.run(
                body,
                [&](R5900Context &c, PS2Runtime &rt) {
                    while (done < static_cast<int>(steps.size()))
                    {
                        const int id = steps[static_cast<size_t>(done)].semaphore();
                        if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                            return;
                        steps[static_cast<size_t>(done)].act();
                        ++done;
                        ::ga2::g_env.ctx = &c;
                        (void)SignalSema(static_cast<uint64_t>(id));
                    }
                },
                2);
            return done;
        }

        void fileCases()
        {
            struct Case
            {
                uint64_t fd;
                uint32_t initDone, flags, slots, reply;
                int freeSlot; // of the no-wait table, -1: none
                int32_t want;
            };
            constexpr int32_t kBytes = 0x1234;
            const Case cases[] = {
                {32u, 1u, 3u, 4u, 1u, -1, -9},                     // no such descriptor
                {0x100000005ull, 1u, 3u, 4u, 1u, -1, -9},          // the whole register is compared
                {5u, 0u, 3u, 4u, 1u, -1, -9},                      // the file system is not up
                {5u, 1u, 0u, 4u, 1u, -1, -9},                      // not open
                {5u, 1u, 3u, 4u, 1u, -1, kBytes},                  // waits for the result
                {31u, 1u, 0x20000001u, 4u, 0x80000000u, -1, kBytes}, // no write-back
                {0u, 1u, 3u, 4u, 0u, -1, -11},                     // the IOP refuses
                {5u, 1u, 0x8001u, 4u, 1u, 3, 0},                   // no wait, a free table word
                {5u, 1u, 0x8001u, 4u, 1u, -1, 0},                  // no wait, the table is full
                {5u, 1u, 0x20008001u, 4u, 0u, 31, -11},            // no wait, refused
                {5u, 1u, 0x8001u, 0u, 7u, 0, 0},                   // no wait, no packet: the old reply word decides
                {5u, 1u, 0x8001u, 0u, 0u, 0, -11},
            };
            for (const bool read : {false, true})
                for (const Case &k : cases)
                {
                    World world;
                    seedPrinter(world.runtime);
                    seedPackets(k.slots);
                    const uint32_t client = kData_FsClient_t202, send = kData_FsSend_t202, receive = kData_FsReceive_t202,
                                   table = kData_FsNowaitTable_t202;
                    seedClient(client);
                    std::memset(mem(send), 0x5a, 0x40u);
                    const int iob = world.semaphore(1), fio = world.semaphore(1), noWaitSema = world.semaphore(1);
                    put32(kData_Word_2d25c8_t106, static_cast<uint32_t>(iob));
                    put32(kData_Word_FsSema_t107, static_cast<uint32_t>(fio));
                    put32(kData_FsNowaitSema_t202, static_cast<uint32_t>(noWaitSema));
                    put32(kData_FsInitDone_t202, k.initDone);
                    for (int i = 0; i < 32; ++i)
                        put32(table + 4u * static_cast<uint32_t>(i), i == k.freeSlot ? 0xffffffffu : 0x1000u + i);
                    const uint32_t fd = static_cast<uint32_t>(k.fd) & 0x1fu;
                    const uint32_t entry = kData_FsIobTable_t202 + 16u * fd;
                    put32(entry, 0x77u);
                    put32(entry + 4u, k.flags);
                    put32(receive, k.slots == 0u ? k.reply : 0x55u);

                    const bool opens = k.want != -9;
                    const bool noWait = (k.flags & 0x8000u) != 0u;
                    const uint32_t frame = kSp - (read ? 0xe0u : 0xc0u);
                    int request = 0;
                    std::vector<Step202> steps;
                    const auto requestId = [&] {
                        const uint32_t sent = get32(send);
                        return static_cast<int>((sent & 0x80000000u) != 0u ? 0u - sent : sent);
                    };
                    if (opens && k.slots != 0u)
                        steps.push_back({[&] { return static_cast<int>(get32(client + 8u)); },
                                         [&] {
                                             request = requestId();
                                             const uint32_t id = static_cast<uint32_t>(request);
                                             GA2T_CHECK(get32(kPackets + 0x20u) == (read ? 2u : 4u));
                                             GA2T_CHECK(get32(kPackets + 0x24u) == (read ? 0x20u : 0x1cu));
                                             GA2T_CHECK(get32(kPackets + 0x28u) == receive && get32(kPackets + 0x2cu) == 4u);
                                             const uint32_t negated = noWait && k.freeSlot >= 0 ? 0u - id : id;
                                             GA2T_CHECK(get32(send) == negated && get32(send + 4u) == frame + 0x30u);
                                             GA2T_CHECK(get32(send + 8u) == 4u && get32(send + 0xcu) == 0x77u);
                                             if (read)
                                             {
                                                 GA2T_CHECK(get32(send + 0x10u) == 0x00400040u && get32(send + 0x14u) == 0x222u);
                                                 GA2T_CHECK(get32(send + 0x1cu) == fd && get32(send + 0x18u) == 0x5a5a5a5au);
                                             }
                                             else
                                             {
                                                 GA2T_CHECK(get32(send + 0x10u) == 0xfffffff0u && get32(send + 0x14u) == 2u);
                                                 GA2T_CHECK(get32(send + 0x18u) == fd && get32(send + 0x1cu) == 0x5a5a5a5au);
                                             }
                                             const auto *s = world.runtime.eeScheduler().semaphore(request);
                                             GA2T_CHECK(s && s->maxCount == 1 && s->count == 0 &&
                                                        s->option == (read ? kData_StrReadSema_t202 : kData_StrLseekSema_t202));
                                             if (noWait && k.freeSlot >= 0)
                                                 GA2T_CHECK(get32(table + 4u * static_cast<uint32_t>(k.freeSlot)) == id);
                                             put32(receive, k.reply);
                                             freePackets();
                                         }});
                    if (opens && !noWait && k.reply != 0u)
                        steps.push_back({[&] { return request; }, [&] { put32(frame + 0x30u, static_cast<uint32_t>(kBytes)); }});
                    int32_t result = 1234;
                    const int acted = run202(
                        world,
                        [&](R5900Context &c, PS2Runtime &rt) {
                            if (read)
                                result = static_cast<int32_t>(
                                    enter<&sceRead>(kAddr_sceRead, c, rt, {k.fd, 0x00400040u, 0x222u}));
                            else
                                result = static_cast<int32_t>(
                                    enter<&sceLseek>(kAddr_sceLseek, c, rt, {k.fd, 0xfffffffffffffff0ull, 2u}));
                        },
                        steps);
                    GA2T_CHECK(acted == static_cast<int>(steps.size()));
                    GA2T_CHECK(result == k.want);
                    GA2T_CHECK(world.count(iob) == 1 && world.count(fio) == 1 && world.count(noWaitSema) == 1);
                    if (!opens)
                    {
                        GA2T_CHECK(get32(send) == 0x5a5a5a5au);
                        continue;
                    }
                    if (request == 0)
                        request = requestId();
                    GA2T_CHECK(request > 0 && world.runtime.eeScheduler().semaphore(request) == nullptr);
                    for (int i = 0; i < 32; ++i)
                    {
                        const uint32_t word = get32(table + 4u * static_cast<uint32_t>(i));
                        GA2T_CHECK(word == (noWait && i == k.freeSlot ? static_cast<uint32_t>(request) : 0x1000u + i));
                    }
                }
        }

        // ------------------------------------------------------------------------------------------ libcdvd
        void cdSeed202(World &world, int *command, bool free)
        {
            seedPrinter(world.runtime);
            seedPackets(4u);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 1u);
            put32(kData_Word_CdRcmdSema_t107, 1u);
            *command = world.semaphore(free ? 1 : 0);
            put32(kData_Word_CdNcmdSema_t190, static_cast<uint32_t>(*command));
            put32(kData_Word_CdNcmdBound_t190, 0u);
            put32(kData_Word_CdNcmdNumber_t190, 0x11u);
            put32(kData_Word_CdDebug_t190, 0u);
            put32(kData_Word_CdBusy_t173, 0u);
            seedClient(kData_CdNcmdClient_t202);
        }

        void streamCases()
        {
            const uint32_t client = kData_Sif_ClientCdStream_t195, block = kData_Buf_CdStreamSend_t195,
                           answer = kData_Buf_CdStreamReceive_t195, mode = 0x00620000u;
            struct Case
            {
                bool start;
                bool free;
                uint64_t mode;
            };
            const Case cases[] = {{false, true, 0u},    {false, false, 0u}, {true, true, mode},
                                  {true, true, 0u},     {true, false, mode}};
            for (const Case &k : cases)
            {
                World world;
                int command = 0;
                cdSeed202(world, &command, k.free);
                seedClient(client);
                std::memset(mem(block), 0xaa, 0x20u);
                const uint8_t drive[3]{0x11u, 0x22u, 0x33u}, init[3]{0x44u, 0x55u, 0x66u};
                std::memcpy(mem(mode), drive, 3u);
                std::memcpy(mem(kData_CdStInitBlock_t202), init, 3u);
                put32(kData_CdStMode_t202, 0x99u);
                int32_t result = 1234;
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        if (k.start)
                            result = static_cast<int32_t>(
                                enter<&sceCdStStart>(kAddr_sceCdStStart, c, rt, {0x4567u, k.mode}));
                        else
                            result = static_cast<int32_t>(
                                enter<&sceCdStInit>(kAddr_sceCdStInit, c, rt, {0x50u, 0x60u, 0x00800000u}));
                    },
                    [&](int) {
                        GA2T_CHECK(get32(kPackets + 0x20u) == 9u && get32(kPackets + 0x24u) == 0x14u);
                        GA2T_CHECK(get32(block) == (k.start ? 0x4567u : 0x50u) && get32(block + 4u) == (k.start ? 0u : 0x60u));
                        GA2T_CHECK(get32(block + 8u) == (k.start ? 0u : 0x00800000u));
                        GA2T_CHECK(get32(block + 0xcu) == (k.start ? 1u : 5u));
                        const uint32_t bytes = !k.start ? 0xaa665544u : k.mode != 0u ? 0xaa332211u : 0xaaaaaaaau;
                        GA2T_CHECK(get32(block + 0x10u) == bytes);
                        GA2T_CHECK(get32(kData_CdStMode_t202) == (k.start ? 1u : 0u));
                        put32(answer, 0x77u);
                        freePackets();
                    });
                GA2T_CHECK(turns == (k.free ? 1 : 0) && result == (k.free ? 0x77 : 0));
                GA2T_CHECK(get32(kData_CdStMode_t202) == (k.start ? 1u : 0u));
                GA2T_CHECK(world.count(command) == (k.free ? 1 : 0));
            }
        }

        void readCases()
        {
            constexpr uint32_t kMode = 0x00620000u, kBuffer = 0x00800000u;
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kEnd = 0x0024bac8u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kEnd = 0x002656c8u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kEnd = 0x0024d578u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kEnd = 0x00272440u;
#else
            constexpr uint32_t kEnd = 0x00266738u;
#endif
            struct Case
            {
                uint32_t flags, ready; // ready: the drive's answer to the ready check
                bool free, busy;
                uint32_t slots;
                uint8_t kind;
                int32_t debug;
                int32_t want;
                const char *printed;
            };
            const Case cases[] = {
                {0u, 6u, true, false, 4u, 0u, 0, 0, ""},          // the drive is not ready
                {0u, 2u, true, false, 4u, 1u, 0, 1, ""},          {1u, 6u, true, false, 4u, 2u, 1, 1, "call|end|"},
                {3u, 6u, true, false, 4u, 0u, 0, 1, ""},          {1u, 6u, false, false, 4u, 0u, 0, 0, ""},
                {1u, 6u, true, true, 4u, 0u, 0, 0, ""},           {1u, 6u, true, false, 0u, 0u, 0, 0, ""},
                {1u, 6u, true, false, 0u, 3u, 2, 0, "call|"},     {0xfffffffeu, 6u, true, false, 4u, 0u, -1, 0, ""},
            };
            for (const Case &k : cases)
            {
                World world;
                int command = 0;
                cdSeed202(world, &command, k.free);
                const uint32_t client = kData_CdNcmdClient_t202, send = kData_CdReadSend_t202,
                               bufferA = kData_CdReadBufA_t202, bufferB = kData_CdReadBufB_t202;
                const bool check = (k.flags & 1u) == 0u;
                seedPackets(check ? 4u : k.slots);
                put32(kData_Word_CdDebug_t190, static_cast<uint32_t>(k.debug));
                put32(kData_CdFlags_t202, k.flags);
                put32(kData_CdReadFlagA_t202, 0x55u);
                if (k.busy)
                    put32(kData_CdReadFlagB_t202, 1u);
                putText(kData_StrCdReadCall_t202, "call|");
                putText(kData_StrCdReadEnd_t202, "end|");
                putText(kData_Str_CdNcmdBusy_t190, "");
                const uint8_t drive[3]{0x11u, 0x22u, k.kind};
                std::memcpy(mem(kMode), drive, 3u);
                std::memset(mem(send), 0xaa, 0x20u);
                put32(bufferB, 0x99u);
                const uint32_t receive = kData_Buf_CdNcmdReceive_t198;
                int32_t result = 1234;
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(
                            enter<&sceCdRead>(kAddr_sceCdRead, c, rt, {0x1234u, 3u, kBuffer, kMode}));
                    },
                    [&](int) {
                        GA2T_CHECK(get32(kPackets + 0x20u) == 0xeu);
                        put32(receive, k.ready);
                        freePackets();
                    });
                GA2T_CHECK(turns == (check ? 1 : 0));
                GA2T_CHECK(result == k.want);
                GA2T_CHECK(printed() == k.printed);
                const bool reached = !(check && k.ready == 6u) && k.free && !k.busy;
                if (!reached)
                {
                    GA2T_CHECK(get32(send) == 0xaaaaaaaau && get32(bufferB) == 0x99u && get32(kData_CdReadFlagA_t202) == 0x55u);
                    continue;
                }
                GA2T_CHECK(get32(send) == 0x1234u && get32(send + 4u) == 3u && get32(send + 8u) == kBuffer);
                GA2T_CHECK(get32(send + 0xcu) == (0xaa002211u | (static_cast<uint32_t>(k.kind) << 16u)));
                GA2T_CHECK(get32(send + 0x10u) == bufferA && get32(send + 0x14u) == bufferB);
                GA2T_CHECK(get32(bufferB) == 0u);
                GA2T_CHECK(get32(kData_Word_CdNcmdNumber_t190) == 4u);
                const bool sent = k.want == 1;
                GA2T_CHECK(get32(kData_CdReadFlagA_t202) == (sent ? 1u : 0u));
                GA2T_CHECK(get32(kData_CdReadFlagB_t202) == (sent ? 1u : 0u));
                GA2T_CHECK(world.count(command) == (sent ? 0 : 1)); // the command stays taken until the reply
                if (sent)
                {
                    // the packet of the read is the second one when the drive was asked first (the first is free again)
                    const uint32_t packet = get32(client);
                    GA2T_CHECK(get32(packet + 0x20u) == 1u && get32(packet + 0x24u) == 0x18u);
                    GA2T_CHECK(get32(packet + 0x28u) == 0u && get32(packet + 0x2cu) == 0u && get32(packet + 0x30u) == 1u);
                    GA2T_CHECK(get32(client + 0x1cu) == kEnd && get32(client + 0x20u) == bufferA);
                    GA2T_CHECK(get32(client + 8u) == 0xffffffffu);
                }
            }
        }

        // ------------------------------------------------------------------------------------------ libmpeg
        constexpr uint32_t kCtrl = 0x10002010u, kCmd = 0x10002000u, kBp = 0x10002020u, kTop = 0x10002030u;
        constexpr uint32_t kDec = 0x00650000u, kMpeg = 0x00652000u, kOwn = 0x00653000u, kTable = 0x00653100u,
                           kReqA = 0x00654000u, kReqB = 0x00654100u, kReqC = 0x00654200u, kCallback = 0x002bfbc0u,
                           kAddressAt = 0x00655000u, kIncrementAt = 0x00655010u, kClearedAt = 0x00655020u;

        struct Message
        {
            uint32_t event, address;
            std::string text;
        };
        std::vector<Message> g_messages;
        void messageCallback(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t event = static_cast<uint32_t>(get(*ctx, 5u));
            const uint32_t text = get32(event + 4u);
            g_messages.push_back({get32(event), text, reinterpret_cast<const char *>(mem(text))});
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void mpegSeed202(World &world)
        {
            seedPrinter(world.runtime);
            constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
            for (uint32_t offset : {0u, 0x14u, 0x4cu}) // the formatter's in-memory emitter, which sceSnprintf enters
                world.runtime.registerFunction(kFormatter + 0xd18u + offset,
                                               &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>);
            world.runtime.registerFunction(kCallback, &messageCallback);
            g_messages.clear();
            std::memset(mem(kDec), 0, 0x1000u);
            std::memset(mem(kOwn), 0, 0x200u);
            put32(kOwn + 0x40u, kTable);
            put32(kTable + 0xcu, kCallback);
            put32(kDec + 0x868u, kOwn);
            put32(kDec + 0xcu, 1u);
        }

        void seedRequest202(uint32_t request, uint32_t tag, uint32_t time)
        {
            std::memset(mem(request), 0, 0x100u);
            put32(request + 4u, 16u);
            put32(request + 8u, 16u);
            put32(request + 0x18u, time);
            for (uint32_t o = 0x44u; o <= 0x60u; o += 4u)
                put32(request + o, tag + o);
        }

        void flushCases()
        {
            struct Case
            {
                uint32_t held, ready, error, order;
                int32_t want;
            };
            const Case cases[] = {{0u, 1u, 0u, 3u, 0}, {1u, 0u, 0u, 3u, 0}, {1u, 1u, 1u, 3u, 1},
                                  {2u, 1u, 0u, 3u, 1}, {1u, 1u, 0u, 1u, 1}, {1u, 1u, 0u, 2u, 1}};
            for (const Case &k : cases)
            {
                World world;
                mpegSeed202(world);
                std::memset(mem(kMpeg), 0, 0x48u);
                put32(kMpeg + 0x40u, kDec);
                put32(kMpeg + 8u, 0x7777u);
                put32(kDec + 4u, k.held);
                put32(kDec + 8u, k.ready);
                put32(kDec + 0x130u, k.error);
                put32(kDec + 0x184u, k.order);
                put32(kDec + 0x128u, 0x120u);
                put32(kDec + 0xc0u, 0x20u);
                put32(kDec + 0xf0u, 32u);
                put32(kDec + 0xf4u, 32u);
                put32(kDec + 0x1ccu, kReqC);
                put32(kDec + 0x1dcu, kReqA);
                put32(kDec + 0x1ecu, kReqB);
                seedRequest202(kReqA, 0xa0000u, 0x111u);
                seedRequest202(kReqB, 0xb0000u, 0x222u);
                seedRequest202(kReqC, 0xc0000u, 0x333u);
                int32_t result = 1234;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&_sceMpegFlush>(kAddr__sceMpegFlush, c, rt, {kMpeg}));
                });
                GA2T_CHECK(result == k.want);
                if (k.want == 0)
                {
                    GA2T_CHECK(get32(kMpeg + 8u) == 0x7777u && get32(kDec + 4u) == k.held && get32(kDec + 0xc8u) == 0u);
                    continue;
                }
                GA2T_CHECK(get32(kMpeg + 8u) == 0x100u && get32(kDec + 4u) == 0u && get32(kDec + 0x130u) == 0u);
                if (k.error != 0u)
                {
                    GA2T_CHECK(g_messages.size() == 1u && g_messages[0].event == 0u &&
                               g_messages[0].address == kData_StrMpegSecondField_t202);
                    GA2T_CHECK(get32(kDec + 0xc8u) == 0u);
                }
                else
                {
                    GA2T_CHECK(g_messages.empty());
                    // the pictures put out: the frame request, or the two field requests in the order of +0x184
                    const uint32_t earlier = k.order == 3u ? 0xc0000u : k.order == 2u ? 0xa0000u : 0xb0000u;
                    const uint32_t later = k.order == 3u ? 0xc0000u : k.order == 2u ? 0xb0000u : 0xa0000u;
                    GA2T_CHECK(get32(kDec + 0xc8u) == earlier + 0x44u && get32(kDec + 0xccu) == later + 0x48u);
                }
            }
        }

        Effect wide202(uint32_t address, uint64_t value)
        {
            Effect e = L(address, static_cast<uint32_t>(value));
            e.bytes = 8u;
            e.lo = value;
            return e;
        }
        // one IPU command through C05328 / C05304's own store: the wait, the command, the 64-bit answer
        void command202(std::vector<Effect> &script, uint32_t command, uint32_t answer)
        {
            append(script, {L(kCtrl, 0u), S(kCmd, command), wide202(kCmd, answer)});
        }

        void sliceCases()
        {
            struct Case
            {
                uint32_t cached;            // the peeked word at entry
                uint32_t flushed;           // != 0: one byte is skipped first and this is the word then
                uint32_t stop;              // +0x878
                std::vector<uint32_t> more; // the words of the extra-information bits
                uint32_t increment;         // the decoded address increment code, 0: an error
                int32_t want;
            };
            const Case cases[] = {
                {0x00000105u, 0u, 0u, {}, 5u, 0},
                {0xaabbccddu, 0x000001afu, 0u, {}, 2u, 0},                     // the last slice code
                {0x00000101u, 0u, 0u, {0x80000000u, 0x80000000u, 0u}, 3u, 0},  // one extra-information byte, then none
                {0x00000102u, 0u, 1u, {0x80000000u, 0x80000000u, 0x80000000u, 0x80000000u, 0u}, 1u, 0},
                {0x00000103u, 0u, 0u, {}, 0u, 1},
                {0x000001b0u, 0u, 0u, {}, 1u, 2},
                {0x00000100u, 0u, 0u, {}, 1u, 2},
                {0xaabbccddu, 0u, 1u, {}, 1u, 2},                              // stopped before a start code
            };
            for (const Case &k : cases)
            {
                World world;
                mpegSeed202(world);
                put32(kDec + 0x84cu, 0x20u);
                put32(kDec + 0x848u, k.cached);
                put32(kDec + 0x878u, k.stop);
                put32(kDec + 0x13cu, 10u);
                put32(kDec + 0x12cu, 0x55u);
                put32(kDec + 0x1c0u, 0x55u);
                put32(kDec + 0x1c4u, 0x55u);
                putText(kData_StrSliceRange_t202, "r %d");
                putText(kData_StrSliceError_t202, "slice");
                putText(kData_Str_MbIncrement_t198, "increment");
                put32(kAddressAt, 0x55u);
                put32(kIncrementAt, 0x55u);
                std::memset(mem(kClearedAt), 0xaa, 0x24u);

                std::vector<Effect> script{L(kCtrl, 0u), L(kBp, 0x40u)}; // already on a byte boundary
                uint32_t word = k.cached;
                if (k.flushed != 0u)
                {
                    command202(script, 0x40000008u, k.flushed);
                    word = k.flushed;
                }
                const bool slice = word - 0x101u < 0xafu;
                if (slice)
                {
                    command202(script, 0x40000020u, 0x98000000u); // the header: the quantiser code 19 on top
                    const uint32_t first = k.more.empty() ? 0u : k.more[0];
                    command202(script, 0x40000005u, first);
                    command202(script, 0x40000001u, k.more.empty() ? 0u : k.more[1]);
                    if (first != 0u)
                    {
                        command202(script, 0x40000001u, 0u);
                        command202(script, 0x40000007u, k.more[2]);
                        uint32_t cache = k.more[2]; // one more byte for each set bit
                        for (size_t i = 3;; ++i)
                        {
                            command202(script, 0x40000001u, 0u);
                            if ((cache & 0x80000000u) == 0u)
                                break;
                            cache = k.more[i];
                            command202(script, 0x40000008u, cache);
                        }
                    }
                    append(script, {L(kCtrl, 0u), S(kCmd, 0x30000000u), wide202(kCmd, k.increment), L(kBp, 0u),
                                    wide202(kTop, 0u)});
                }
                put32(kDec + 0x868u, 0u); // no owner: the messages go to the formatter
                t191test::PrintSpy spy(world.runtime);
                int32_t result = 1234;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    GA2T_CHECK(world.replay(script, [&] {
                        result = static_cast<int32_t>(enter<&_sceMpegSliceA0>(
                            kAddr__sceMpegSliceA0, c, rt, {kDec, 0xdeadu, kAddressAt, kIncrementAt, kClearedAt}));
                    }));
                });
                GA2T_CHECK(result == k.want);
                if (k.want == 0)
                {
                    GA2T_CHECK(get32(kDec + 0x1c4u) == 19u && get32(kDec + 0x1c0u) == 1u);
                    GA2T_CHECK(get32(kAddressAt) == ((word & 0xffu) - 1u) * 10u + k.increment - 1u);
                    GA2T_CHECK(get32(kIncrementAt) == 1u && t191test::prints().empty());
                    GA2T_CHECK(allBytes(kClearedAt, 0x20u, 0u) && get32(kClearedAt + 0x20u) == 0xaaaaaaaau);
                    continue;
                }
                GA2T_CHECK(get32(kAddressAt) == 0x55u && get32(kDec + 0x1c0u) == 0x55u && allBytes(kClearedAt, 0x24u, 0xaau));
                if (k.want == 1)
                {
                    GA2T_CHECK(get32(kIncrementAt) == 1u && get32(kDec + 0x12cu) == 1u);
                    // the decoder's own error (formatted, then printed), then the slice's, printed as it is
                    GA2T_CHECK(t191test::prints().size() == 3u && t191test::prints()[2].format == kData_Str_2ee6e0_t91 &&
                               static_cast<uint32_t>(t191test::prints()[2].first) == kData_StrSliceError_t202);
                }
                else
                {
                    GA2T_CHECK(get32(kIncrementAt) == 0x55u && get32(kDec + 0x12cu) == 0u);
                    GA2T_CHECK(!t191test::prints().empty() && t191test::prints()[0].format == kData_StrSliceRange_t202 &&
                               static_cast<uint32_t>(t191test::prints()[0].first) == word);
                }
            }
        }
    }

    int runW202Files()
    {
        const int before = counters().failures;
        fileCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW202Files);

    int runW202Disc()
    {
        const int before = counters().failures;
        streamCases();
        readCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW202Disc);

    int runW202Mpeg()
    {
        const int before = counters().failures;
        flushCases();
        sliceCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW202Mpeg);
}
GA2_END_DISC_NS
