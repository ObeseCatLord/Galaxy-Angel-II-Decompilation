// t207: the Scream senders, the CD stream helpers, the MPEG header readers, the multistream pause and play, and the
// memory card step. Expected callee sequences come from the listings.
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t162.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t207.h"
#include "ga2/data_addr_wave_t5.h"
#include "ga2/data_addr_wave_t85.h"
#include "w_t185_support.h"
#include "w_t207_support.h"

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t207test;

    namespace
    {
        void text207(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

        // ------------------------------------------------------------------------------------ the Scream senders
        constexpr uint32_t kSend0 = 0x00622000u, kSend1 = 0x00624000u, kRecords0 = 0x00626000u, kRecords1 = 0x00627000u;

        void seedScream207()
        {
            t185test::seedStdout();
            seedPackets(4u);
            seedClient(kData_Sif_ClientScream_t200);
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, kSend0);
            put32(kData_Ptr_ScreamSend_t200 + 4u, kSend1);
            std::memset(mem(kSend0), 0xcc, 0x1200u);
            std::memset(mem(kRecords0), 0xcc, 0x1100u);
            put32(kSend0, 3u);
            put32(kSend1, 0u);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0x800u);
            put32(kData_Ptr_ScreamRecords_t200, kRecords0);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecords1);
            put32(kData_Word_ScreamHold_t200, 0u);
            put32(kData_Word_ScreamPending_t200, 0u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
        }

        void screamCase207(const std::function<int32_t()> &native, uint32_t command, int64_t size, uint32_t first,
                           uint32_t second, uint64_t callback, uint64_t userData, int line)
        {
            const Seed207 seed = [](World &) { seedScream207(); };
            same207(
                seed, [&](R5900Context &, PS2Runtime &) { return sx207(static_cast<uint32_t>(native())); },
                [&](R5900Context &, PS2Runtime &) {
                    put32(kScratch207, first);
                    put32(kScratch207 + 4u, second);
                    return sx207(static_cast<uint32_t>(Sce_ScreamSendCommand_C05449(
                        command, size, gptr<const uint8_t>(kScratch207), callback, userData)));
                },
                line);
            const Shot207 got = shot207(seed, [&](R5900Context &, PS2Runtime &) { return uint64_t{native() != 0}; });
            uint32_t records;
            std::memcpy(&records, got.image.data() + kSend0, 4);
            GA2T_CHECK(records == 4u); // one command queued behind the three seeded ones
        }

        void screamCases207()
        {
            const uint64_t cb = 0x002bfd00u, data = 0xfedcba9800000055ull;
            screamCase207([&] { return Sce_ScreamCommand4_C05391(0x89abcdefu, cb, data); }, 4u, 4, 0x89abcdefu, 0u, cb,
                          data, __LINE__);
            screamCase207([&] { return Sce_ScreamCommand27_C05447(0x80000001u, cb, data); }, 0x27u, 4, 0x80000001u, 0u,
                          cb, data, __LINE__);
            screamCase207([&] { return Sce_ScreamCommand16_C05403(0x11223344u, 0xf5667788u, cb, data); }, 0x16u, 8,
                          0x11223344u, 0xf5667788u, cb, data, __LINE__);
            screamCase207([] { return Sce_ScreamCommand37_C05399(0x76543210u); }, 0x37u, 4, 0x76543210u, 0u, 0u, 0u,
                          __LINE__);
            screamCase207([] { return Sce_ScreamCommand46_C05462(5u, 0xffffffffu); }, 0x46u, 8, 5u, 0xffffffffu, 0u, 0u,
                          __LINE__);
        }

        // ------------------------------------------------------------------------------------------- the CD stream
        constexpr uint32_t kCdSelf = 0x00600000u, kCdServer = 0x00020000u, kCdCommands = 0x00030000u,
                           kCdEntries = 0x00610000u;

        void seedCd207(World &world)
        {
            seedPrinter(world.runtime);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 1u);
            put32(kData_Word_CdRcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t190, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_CdNcmdSema_t190, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_CdScmdBound_t190, 0u);
            put32(kData_Word_CdNcmdBound_t190, 0u);
            put32(kData_Word_CdDebug_t190, 0u);
            std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x30u);
            put32(kData_Word_CdBusy_t173, 0u);
            std::memset(mem(kCdEntries), 0, 0x400u);
            put32(kData_Obj_SifRpcPackets_t175, 7u);
            put32(kData_Obj_SifRpcPackets_t175 + 4u, kCdEntries);
            put32(kData_Obj_SifRpcPackets_t175 + 8u, 8u);
            put32(kData_Word_SifCmdData_t157, kCdCommands);
            for (const uint32_t client :
                 {kData_Sif_ClientCdStatus_t195, kData_Obj_IopHeapClient_t187, kData_Sif_ClientCdStream_t195})
            {
                std::memset(mem(client), 0, 0x30u);
                put32(client + 0x14u, kCdServer);
                put32(client + 0x24u, 0x11223344u);
            }
            std::memset(mem(kCdSelf), 0x6b, 0x40u);
        }

        struct Reply
        {
            uint32_t client;
            std::function<void()> act;
        };

        // shot207 with the IOP played by a second thread: each time the client of the next reply sleeps on its semaphore the
        // reply is made and the semaphore signalled.
        Shot207 served207(const Seed207 &seed, const Body207 &body, const std::vector<Reply> &replies, size_t *count)
        {
            Shot207 out;
            World world;
            readOnly207();
            seed(world);
            size_t served = 0u;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    set(c, 29u, kSp);
                    set(c, 28u, kGp207[GA2_DISC]);
                    ::ga2::g_env.ctx = &c;
                    out.result = body(c, rt);
                },
                [&](R5900Context &c, PS2Runtime &) {
                    ::ga2::g_env.ctx = &c;
                    while (served < replies.size())
                    {
                        const uint32_t client = replies[served].client;
                        int id = 0;
                        bool waiting = false;
                        for (unsigned tries = 0; tries < 200000u && !waiting; ++tries)
                        {
                            id = static_cast<int32_t>(get32(client + 8u));
                            const auto *semaphore = id > 0 ? world.runtime.eeScheduler().semaphore(id) : nullptr;
                            waiting = semaphore && semaphore->waiters.size() == 1u;
                            if (!waiting)
                                ::ga2::abi::spin(64u);
                        }
                        if (!waiting)
                            break;
                        replies[served].act();
                        for (uint32_t i = 0; i < 8u; ++i) // the reply handler releases the packet
                            put32(kCdEntries + 0x40u * i + 0x10u, get32(kCdEntries + 0x40u * i + 0x10u) & ~1u);
                        ++served;
                        ::ga2::g_env.ctx = &c;
                        (void)SignalSema(static_cast<uint64_t>(id));
                    }
                },
                2);
            if (count)
                *count = served;
            out.image.assign(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.image.data() + kSp - 0x3000u, 0, 0x3100u);
            std::memset(out.image.data() + kScratch207, 0, 0x1000u);
            return out;
        }

        void statCases207()
        {
            const uint32_t answer = kData_Buf_CdStreamReceive_t195;
            for (const uint32_t word : {0u, 1u, 0x80000000u})
            {
                const Seed207 seed = [&](World &w) {
                    seedCd207(w);
                    put32(kCdSelf, word);
                };
                std::vector<Reply> replies;
                if (word == 0u)
                    replies.push_back({kData_Sif_ClientCdStream_t195, [&] { put32(answer, 0x1234u); }});
                size_t served = 99u;
                const Shot207 got = served207(
                    seed,
                    [](R5900Context &, PS2Runtime &) {
                        return sx207(static_cast<uint32_t>(Sce_CdStreamStatIfOwned_C05107(gptr<void>(kCdSelf))));
                    },
                    replies, &served);
                GA2T_CHECK(served == replies.size());
                GA2T_CHECK(got.result == (word == 0u ? 0x1234u : 0u));
                if (word == 0u)
                {
                    const Shot207 want = served207(
                        seed,
                        [](R5900Context &, PS2Runtime &) { return sx207(static_cast<uint32_t>(sceCdStStat())); }, replies,
                        nullptr);
                    GA2T_CHECK(got.result == want.result && got.image == want.image);
                }
            }
        }

        void startCases207()
        {
            struct Case
            {
                int32_t status, ready;
                uint32_t address, kept;
            };
            const Case cases[] = {
                {1, 0, 0x00812345u, 0u},
                {2, 0, 0x00812345u, 0u},
                {0x101, 0, 0x00812340u, 0u},
                {6, -1, 0x00812345u, 0u},
                {2, 0, 0x00912301u, 0x00923456u},
            };
            for (const Case &k : cases)
            {
#if !GA2_DISC_IS(EIGOU_1)
                if (k.kept != 0u)
                    continue;
#endif
                const uint32_t lbn = 0x00012345u, sectors = 0x00000987u;
                bool allocates = k.status != 1 && k.ready >= 0;
                constexpr uint32_t banks = 5u;
                uint32_t size = 0x28010u;
                uint32_t buffer = k.ready >= 0 ? k.address : 0u;
#if GA2_DISC_IS(EIGOU_1)
                size = 0x28100u;
                if (k.kept != 0u)
                {
                    allocates = false;
                    buffer = k.kept;
                }
#endif
                const Seed207 seed = [&](World &w) {
                    seedCd207(w);
                    put32(kData_Word_IopHeapReady_t187, static_cast<uint32_t>(k.ready));
                    put32(kData_Word_CdStReady_t207, 0x5151u);
#if GA2_DISC_IS(EIGOU_1)
                    put32(kData_Word_CdStBuffer_t207, k.kept);
#endif
                };
                std::vector<Reply> replies;
                replies.push_back({kData_Sif_ClientCdStatus_t195,
                                   [&] { put32(kData_Buf_CdReadyReceive_t192, static_cast<uint32_t>(k.status)); }});
                if (allocates)
                    replies.push_back({kData_Obj_IopHeapClient_t187, [&] {
                                           GA2T_CHECK(get32(kData_Obj_IopHeapSend_t187) == size);
                                           put32(kData_Obj_IopHeapReceive_t187, k.address);
                                       }});
                if (k.status != 1)
                {
                    replies.push_back({kData_Sif_ClientCdStream_t195, [&] {
                                           const uint32_t block = kData_Buf_CdStreamSend_t195;
                                           GA2T_CHECK(get32(block) == 0x50u && get32(block + 4u) == banks);
                                           GA2T_CHECK(get32(block + 8u) == (((buffer + 0xfu) >> 4) << 4) &&
                                                      get32(block + 0xcu) == 5u);
                                           put32(kData_Buf_CdStreamReceive_t195, 1u);
                                       }});
                    replies.push_back({kData_Sif_ClientCdStream_t195, [&] {
                                           const uint32_t block = kData_Buf_CdStreamSend_t195;
                                           GA2T_CHECK(get32(block) == lbn && get32(block + 0xcu) == 1u);
                                           GA2T_CHECK((get32(block + 0x10u) & 0xffffffu) == 0u);
                                           put32(kData_Buf_CdStreamReceive_t195, 1u);
                                       }});
                }
                size_t served = 0u;
                const Shot207 got = served207(
                    seed,
                    [&](R5900Context &, PS2Runtime &) {
                        return sx207(static_cast<uint32_t>(Sce_CdStreamStart_C05110(gptr<void>(kCdSelf), lbn, sectors)));
                    },
                    replies, &served);
                GA2T_CHECK(served == replies.size());
                GA2T_CHECK(got.result == (k.status == 1 ? 0u : 1u));
                const Shot207 want = served207(
                    seed,
                    [&](R5900Context &, PS2Runtime &) -> uint64_t {
                        put32(kData_Word_CdStReady_t207, 0u);
                        put32(kCdSelf, 0u);
                        if (sceCdStatus() == 1)
                            return 0u;
                        uint32_t held = k.kept;
                        if (held == 0u)
                            held = sceSifAllocIopHeap_C05928(size);
                        put32(kCdSelf + 0x2cu, held);
                        (void)sceCdStInit(0x50u, banks, ((held + 0xfu) >> 4) << 4);
                        put32(kCdSelf + 8u, lbn);
                        put32(kCdSelf + 4u, sectors);
                        put32(kCdSelf + 0xcu, sectors);
                        put32(kScratch207, 0u);
                        (void)sceCdStStart(lbn, kScratch207);
                        return 1u;
                    },
                    replies, nullptr);
                GA2T_CHECK(got.result == want.result);
                GA2T_CHECK(got.image == want.image);
            }
        }

        // ---------------------------------------------------------------------------------------- the MPEG headers
        constexpr uint32_t kDec = 0x00600000u, kOwner = 0x00602000u, kTable = 0x00603000u, kEvent = 0x002bfd00u;
        constexpr uint32_t kCmd = 0x10002000u, kCtrl = 0x10002010u, kBp = 0x10002020u;

        std::vector<uint32_t> &events207()
        {
            static std::vector<uint32_t> list;
            return list;
        }
        void eventHandler207(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            events207().push_back(get32(static_cast<uint32_t>(get(*ctx, 5u))));
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        Effect wide207(uint32_t address, uint64_t value)
        {
            Effect e = L(address, static_cast<uint32_t>(value));
            e.bytes = 8u;
            e.lo = value;
            return e;
        }
        // _sceMpegNextBit(n) leaving `left` in the bit buffer; `refill` first fetches `fresh` (the buffer was spent by a
        // matrix command), which is what the call then returns bits of
        void next207(std::vector<Effect> &script, uint32_t n, uint32_t left)
        {
            append(script, {L(kCtrl, 0u), S(kCmd, 0x40000000u | n), wide207(kCmd, left)});
        }
        void refillNext207(std::vector<Effect> &script, uint32_t n, uint32_t fresh, uint32_t left)
        {
            append(script, {L(kCtrl, 0u), S(kCmd, 0x40000000u), wide207(kCmd, fresh), S(kCmd, 0x40000000u | n),
                            wide207(kCmd, left)});
        }
        void callback207(std::vector<Effect> &script, uint32_t mpeg, uint32_t id, uint32_t argument)
        {
            // the dispatcher is a native callee under origcheck too, so the call is logged in both runs
            Effect e;
            e.kind = Effect::Call;
            e.addr = kEvent;
            e.name = "indirect call";
            e.args.resize(24u);
            e.args[0] = sx207(mpeg);
            e.args[1] = id;
            e.args[2] = sx207(argument);
            script.push_back(e);
        }

        void seedDecoder207(uint32_t first)
        {
            std::memset(mem(kDec), 0x6b, 0x900u);
            put32(kDec + 0x828u, 0u);
            put32(kDec + 0x848u, first);
            put32(kDec + 0x84cu, 0x20u);
            put32(kDec + 0x878u, 0u);
            put32(kDec + 0x868u, kOwner);
            std::memset(mem(kTable), 0, 0x1000u);
            put32(kOwner + 0x40u, kTable);
            put32(kTable + 0x858u, 1u);
            put32(kTable + 0x14cu, 1u);
        }

        void groupCases207()
        {
            struct Case
            {
                uint32_t pictures, closed, broken;
            };
            for (const Case &k : {Case{0u, 1u, 0u}, Case{0x7fffffffu, 0u, 1u}})
            {
                // the word each read finds: the last two hold the flags in their top bit
                std::vector<Effect> script;
                const uint32_t counts[8]{1u, 5u, 6u, 1u, 6u, 6u, 1u, 1u};
                for (uint32_t i = 0; i < 8u; ++i)
                {
                    uint32_t left = 0xaaaaaaaau;
                    if (i == 5u)
                        left = k.closed << 31;
                    if (i == 6u)
                        left = k.broken << 31;
                    if (i == 7u)
                        left = 0x000001b3u;
                    next207(script, counts[i], left);
                }
                append(script, {L(kCtrl, 0u), L(kBp, 0u)});
                World world;
                readOnly207();
                seedDecoder207(0xffffffffu);
                put32(kDec + 0x860u, k.pictures);
                uint32_t result = 0u;
                onThread(world, [&](R5900Context &c, PS2Runtime &) {
                    set(c, 29u, kSp);
                    set(c, 28u, kGp207[GA2_DISC]);
                    ::ga2::g_env.ctx = &c;
                    GA2T_CHECK(world.replay(script, [&] { result = Sce_MpegReadGroupHeader_C05320(gptr<void>(kDec)); }));
                });
                GA2T_CHECK(result == 0x1b3u);
                GA2T_CHECK(get32(kDec + 0xfcu) == 0u && get32(kDec + 0x864u) == 1u &&
                           get32(kDec + 0x85cu) == k.pictures + 1u && get32(kDec + 0x860u) == k.pictures);
                GA2T_CHECK(get32(kDec + 0x1b4u) == k.closed && get32(kDec + 0x1b8u) == k.broken);
            }
        }

        void sequenceCases207()
        {
            struct Case
            {
                uint32_t width, height, got30, intra, nonIntra;
                bool callbacks;
            };
            const Case cases[] = {
                {720u, 480u, 0x12345678u, 1u, 1u, false}, {640u, 0xaf0u, 0x3fffffffu, 0u, 0u, false},
                {640u, 0xaf1u, 0x1001u, 1u, 0u, true},    {16u, 16u, 0x20000000u, 0u, 1u, true},
                {320u, 240u, 0x0abcdef1u, 0u, 0u, true},
            };
            for (const Case &k : cases)
            {
                std::vector<Effect> script;
                next207(script, 0x20u, k.got30 << 2); // returns the seeded header
                if (k.height >= 0xaf1u)
                    callback207(script, kOwner, kSp - 0x80u, 0x100u);
                next207(script, 0x1eu, k.intra << 31);
                next207(script, 1u, 0x55555555u);
                const auto block = [&](uint32_t fromStream, uint32_t command, uint32_t table) {
                    if (fromStream != 0u)
                    {
                        append(script, {L(kCtrl, 0u), S(kCmd, command), L(kCtrl, 0u)});
                        return;
                    }
                    if (k.callbacks)
                        callback207(script, kOwner, kSp - 0x60u, 0x102u);
                    append(script, {L(kCtrl, 0u), S(kCmd, 0u), L(kCtrl, 0u), S(0x1000b410u, table & 0x0fffffffu),
                                    S(0x1000b420u, 4u), S(0x1000b400u, 0x101u), S(kCmd, command), L(kCtrl, 0u)});
                    if (k.callbacks)
                        callback207(script, kOwner, kSp - 0x60u, 0x103u);
                };
                block(k.intra, 0x50000000u, kData_Data_MpegIntraMatrix_t207);
                refillNext207(script, 1u, k.nonIntra << 31, 0x55555555u);
                block(k.nonIntra, 0x58000000u, kData_Data_MpegNonIntraMatrix_t207);
                // byte aligned, then the next start code is peeked after a refill
                append(script, {L(kCtrl, 0u), L(kBp, 0u), L(kCtrl, 0u), S(kCmd, 0x40000000u), wide207(kCmd, 0x1b3u)});

                World world;
                readOnly207();
                seedDecoder207((k.width << 20) | (k.height << 8) | 0x23u);
                put32(kDec + 0xcu, 1u);
                if (k.callbacks)
                {
                    for (const uint32_t id : {0u, 2u, 3u})
                    {
                        put32(kTable + id * 12u + 0xcu, kEvent);
                        put32(kTable + id * 12u + 0x10u, 0x100u + id);
                    }
                    world.runtime.registerFunction(kEvent, &eventHandler207);
                }
                text207(kData_Str_MpegVertical_t207, "tall");
                events207().clear();
                onThread(world, [&](R5900Context &c, PS2Runtime &) {
                    set(c, 29u, kSp);
                    set(c, 28u, kGp207[GA2_DISC]);
                    ::ga2::g_env.ctx = &c;
                    GA2T_CHECK(world.replay(script, [&] { _sequenceHeader(gptr<void>(kDec)); }));
                });
                GA2T_CHECK(get32(kDec + 0xe8u) == 0u);
                GA2T_CHECK(get32(kDec + 0x134u) == k.width && get32(kDec + 0x138u) == k.height);
                GA2T_CHECK(get32(kDec + 0x144u) == k.got30 >> 12 && get32(kDec + 0x148u) == ((k.got30 >> 1) & 0x3ffu));
                GA2T_CHECK(get32(kDec + 0x850u) == k.intra && get32(kDec + 0x854u) == k.nonIntra);
                GA2T_CHECK(get32(kDec + 0x828u) == 0u);
            }
        }

        // ------------------------------------------------------------------------------------------- the multistream
        std::function<void()> g_wake207;
        decltype(::ga2::abi::g_checkpointService) g_service207 = nullptr;
        // the IOP's answer to a sound buffer send: the packet is released and the end function's word cleared
        void answer207()
        {
            const uint32_t packet = get32(kData_Obj_SndRpcClient_t185);
            if (packet != 0u)
                put32(packet + 0x10u, get32(packet + 0x10u) & ~1u);
            put32(kData_Word_SndRpcSent_t185, 0u);
        }

        bool service207(PS2Runtime &runtime, R5900Context *ctx)
        {
            runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u); // stay due
            if (g_wake207)
            {
                auto act = std::move(g_wake207);
                g_wake207 = nullptr;
                act();
            }
            answer207();
#ifdef runNative
            if (std::getenv("ORIGCHECK_NATIVE") == nullptr && ctx && runtime.hasFunction(ctx->pc))
                return g_service207(runtime, ctx);
#else
            (void)runtime;
            (void)ctx;
#endif
            return true;
        }

        void answering207(PS2Runtime &runtime)
        {
            g_service207 = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &service207;
            runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u);
        }

        void seedSound207()
        {
            t185test::seedStdout();
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndRpcSent_t185, 0u);
            seedPackets(0u);
            seedClient(kData_Obj_SndRpcClient_t185);
        }

        // the semaphore C04835 waits on, with turns to spare
        void seedWait207(World &world)
        {
            constexpr uint32_t words[]{0x002cf77cu, 0x002ebd7cu, 0x002d127cu, 0x002f9e7cu, 0x002ece3cu};
            put32(words[GA2_DISC], static_cast<uint32_t>(world.semaphore(100)));
        }

        void seedPause207(World &world, uint32_t opening, uint32_t reading, uint32_t paused, uint32_t time,
                          uint32_t status)
        {
            seedSound207();
            seedWait207(world);
            std::memset(mem(kData_Obj_AxlMs_t207), 0x2e, 0x200u);
            put32(kData_Obj_AxlMs_t207 + 0x1ccu, opening);
            put32(kData_Obj_AxlMs_t207 + 0x1d0u, reading);
            put32(kData_Obj_AxlMs_t207 + 0x1d4u, paused);
            put32(kData_Obj_AxlMs_t207 + 0x1d8u, 0x777u);
            put32(kData_Word_2cdc60, time);
            *mem(kData_Byte_2cdc44_t85) = static_cast<uint8_t>(status);
            text207(kData_Str_AxlMsErrorHead_t207, "E %s|");
            text207(kData_Str_AxlMsPauseName_t207, "pause");
            text207(kData_Str_AxlMsCantPause_t207, "o=%d r=%d|");
        }

        void print207t(uint32_t format, uint64_t a1, uint64_t a2)
        {
            (void)Libc_printf(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                              0.0f, 0.0f);
        }

        void stop207()
        {
            (void)C04336();
            (void)C04337();
            (void)Game_SoundFlushIOPCommand_C04241(0u);
            put32(kData_Obj_AxlMs_t207 + 0x1d4u, 2u);
        }

        void refusedPauseCases207()
        {
            for (const auto &[opening, reading] : {std::pair<uint32_t, uint32_t>{0u, 0xffffffffu},
                                                  {0x7fffffffu, 5u},
                                                  {0xffffffffu, 0u},
                                                  {0x80000000u, 3u}})
            {
                const Seed207 seed = [&](World &w) { seedPause207(w, opening, reading, 0u, 5u, 0u); };
                for (const uint64_t pause : {uint64_t{1u}, uint64_t{0x100000000ull}})
                    same207(
                        seed,
                        [&](R5900Context &, PS2Runtime &) {
                            return sx207(static_cast<uint32_t>(AxlMsPauseSystem(pause, 0u)));
                        },
                        [&](R5900Context &, PS2Runtime &) -> uint64_t {
                            print207t(kData_Str_AxlMsErrorHead_t207, kData_Str_AxlMsPauseName_t207, 0u);
                            print207t(kData_Str_AxlMsCantPause_t207, sx207(opening), sx207(reading));
                            return 0u;
                        },
                        __LINE__);
                const Shot207 got = shot207(seed, [&](R5900Context &, PS2Runtime &) {
                    return sx207(static_cast<uint32_t>(AxlMsPauseSystem(1u, 0u)));
                });
                char want[64];
                std::snprintf(want, sizeof want, "E pause|o=%d r=%d|", static_cast<int32_t>(opening),
                              static_cast<int32_t>(reading));
                GA2T_CHECK(std::string(reinterpret_cast<const char *>(got.image.data() + t185test::kBuffer)) == want);
            }
        }

        void pauseCases207()
        {
            struct Case
            {
                uint64_t pause, how;
                uint32_t paused, time, status;
            };
            const Case cases[] = {
                {1u, 0u, 1u, 5u, 0u},          {1u, 0u, 2u, 5u, 0u},
                {1u, 1u, 0u, 0x1234u, 0u},     {1u, 0x100000000ull, 0u, 0x1234u, 0u},
                {1u, 0u, 0u, 0xffffffffu, 0u}, // the time is past time + 2 at once (it wraps)
                {0u, 0u, 0u, 5u, 0u},          {0u, 0u, 1u, 5u, 0u},
                {0u, 1u, 2u, 5u, 0u},          {0u, 0u, 2u, 5u, 0u},
                {0u, 0x100000000ull, 2u, 5u, 0u}, {0u, 0u, 3u, 5u, 0u},
            };
            for (const Case &k : cases)
            {
                const Seed207 seed = [&](World &w) {
                    seedPause207(w, 0xffffffffu, 0xffffffffu, k.paused, k.time, k.status);
                };
                same207(
                    seed,
                    [&](R5900Context &, PS2Runtime &) {
                        return sx207(static_cast<uint32_t>(AxlMsPauseSystem(k.pause, k.how)));
                    },
                    [&](R5900Context &, PS2Runtime &) -> uint64_t {
                        const uint32_t ms = kData_Obj_AxlMs_t207;
                        if (k.pause != 0u)
                        {
                            if (k.paused != 0u)
                                return 1u;
                            (void)Game_SoundSetMode_C04276(2u);
                            (void)Game_SoundCommandA_C04310();
                            put32(ms + 0x1d8u, k.time);
                            put32(ms + 0x1d4u, 1u);
                            if (k.how == 0u)
                            {
                                (void)Game_SoundGetStreamInfo_C04258(0, gptr<void>(kScratch207));
                                stop207();
                            }
                            return 1u;
                        }
                        if (k.paused == 1u)
                        {
                            (void)Game_SoundSetMode_C04276(4u);
                            (void)Game_SoundCommandB_C04311();
                            put32(ms + 0x1d4u, 0u);
                        }
                        else if (k.paused == 2u)
                        {
                            (void)Game_SoundSetMode_C04276(4u);
                            (void)Game_SoundCommandB_C04311();
                            (void)C04317(3u);
                            (void)Game_SoundCommand3C_C04338();
                            put32(ms + 0x1d4u, 0u);
                            if (k.how == 0u)
                            {
                                (void)Game_SoundCommand9_C04231(-1, 0u);
                                (void)Game_SoundFlushIOPCommand_C04241(0u);
                            }
                        }
                        return 1u;
                    },
                    __LINE__);
            }
        }

        // the wait takes one more turn: either the time is not yet past, or the status byte is still set
        void waitCases207()
        {
            struct Case
            {
                uint32_t time, status;
            };
            for (const Case &k : {Case{5u, 0u}, Case{0xffffffffu, 1u}})
            {
                const Seed207 seed = [&](World &w) {
                    seedPause207(w, 0xffffffffu, 0xffffffffu, 0u, k.time, k.status);
                };
                const auto wake = [&] {
                    if (k.status != 0u)
                        *mem(kData_Byte_2cdc44_t85) = 0u;
                    else
                        put32(kData_Word_2cdc60, 100u);
                };
                const auto turn = [] {
                    (void)Game_SoundCommand9_C04231(-1, 0u);
                    (void)Game_SoundFlushIOPCommand_C04241(0u);
                    (void)Game_C04835();
                };
                same207(
                    seed,
                    [&](R5900Context &, PS2Runtime &rt) {
                        g_wake207 = wake;
                        answering207(rt);
                        const uint64_t result = sx207(static_cast<uint32_t>(AxlMsPauseSystem(1u, 0u)));
                        ::ga2::abi::g_checkpointService = g_service207;
                        g_wake207 = nullptr;
                        return result;
                    },
                    [&](R5900Context &, PS2Runtime &rt) -> uint64_t {
                        answering207(rt);
                        (void)Game_SoundSetMode_C04276(2u);
                        (void)Game_SoundCommandA_C04310();
                        put32(kData_Obj_AxlMs_t207 + 0x1d8u, k.time);
                        put32(kData_Obj_AxlMs_t207 + 0x1d4u, 1u);
                        if (k.status != 0u)
                        {
                            (void)Game_SoundGetStreamInfo_C04258(0, gptr<void>(kScratch207));
                            *mem(kData_Byte_2cdc44_t85) = 0u;
                        }
                        turn();
                        if (k.status == 0u)
                            put32(kData_Word_2cdc60, 100u);
                        (void)Game_SoundGetStreamInfo_C04258(0, gptr<void>(kScratch207));
                        stop207();
                        ::ga2::abi::g_checkpointService = g_service207;
                        return 1u;
                    },
                    __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------ AxlMsAudioPlayFSB
        constexpr uint32_t kStream = 0x00a00000u, kBank = 0x00a01000u, kHeader = 0x00a02000u, kEntries = 0x00a03000u;

        struct Play
        {
            int32_t channel;
            uint32_t kind, header;
            int64_t number;
            uint32_t open, entryBusy, flags, streamFlags;
            uint64_t mode;
        };

        void seedPlay207(const Play &k)
        {
            seedSound207();
            const uint32_t state = kData_MsState_t162;
            put32(state + 0x1a8u, kEntries);
            put32(state + 0x1acu, 1u);
            std::memset(mem(kEntries), 0, 0x200u);
            put32(kEntries + 0x80u, k.entryBusy);
            put32(kEntries + 0x84u, 5u);
            std::memset(mem(kStream), 0x11, 0x40u);
            put32(kStream, static_cast<uint32_t>(k.channel));
            put32(kStream + 8u, k.streamFlags);
            put32(kStream + 0x14u, k.open);
            std::memset(mem(kBank), 0, 0x100u);
            put32(kBank + 4u, 0x00123450u);
            put32(kBank + 0x84u, 7u);
            put32(kBank + 0x88u, 0x2000u);
            put32(kBank + 0x8cu, 0x40000u);
            put32(kBank + 0x94u, k.header);
            put32(kBank + 0x9cu, k.kind);
            put32(kHeader, 0x11u);
            put32(kHeader + 4u, 0x22u);
            put32(kHeader + 8u, 3u);
            for (uint32_t i = 0; i < 12u; ++i)
                put32(kHeader + 0xcu + 4u * i, 0x1000u * (i + 1u));
            text207(kData_Str_AxlMsErrorHead_t207, "E %s|");
            text207(kData_Str_AxlMsPlayName_t207, "play");
            text207(kData_Str_AxlMsNotBank_t207, "not a bank|");
            text207(kData_Str_AxlMsBadNo_t207, "bad %d|");
            text207(kData_Str_AxlMsAssert_t207, "%s:%u %s %s|");
            text207(kData_Str_AxlMsFile_t207, "f");
            text207(kData_Str_AxlMsExprCh_t207, "c");
            text207(kData_Str_AxlMsExprHeader_t207, "h");
            text207(kData_Str_AxlMsExprNo_t207, "n");
        }

        uint64_t play207(const Play &k)
        {
            return sx207(static_cast<uint32_t>(
                AxlMsAudioPlayFSB(gptr<void>(kStream), gptr<void>(kBank), k.number, 0x3fffu, 0x1fffu, k.flags, k.mode)));
        }

        uint64_t playModel207(const Play &k)
        {
            if (k.kind != 2u)
            {
                print207t(kData_Str_AxlMsErrorHead_t207, kData_Str_AxlMsPlayName_t207, 0u);
                print207t(kData_Str_AxlMsNotBank_t207, 0u, 0u);
                return 0u;
            }
            if (!(k.number < 3))
            {
                print207t(kData_Str_AxlMsErrorHead_t207, kData_Str_AxlMsPlayName_t207, 0u);
                print207t(kData_Str_AxlMsBadNo_t207, static_cast<uint64_t>(k.number), 0u);
                return 0u;
            }
            (void)Common_FetchTableEntry_C04320(gptr<void>(kHeader), gptr<void>(kScratch207),
                                                static_cast<uint64_t>(k.number));
            if (k.open != 0u)
                (void)AxlMsFileClose(sx207(k.open));
            const uint32_t file = static_cast<uint32_t>(Game_SoundOpenLogicalFile_C04421(gptr<uint32_t>(kBank)));
            put32(kStream + 0x14u, file);
            if (file == 0u)
                return 0u;
            const uint32_t handle = (file & 0xffffu) | 0x10000000u;
            const uint32_t extra = static_cast<uint32_t>(
                Common_ShiftedDiv48000(static_cast<int32_t>(get32(kScratch207 + 0x18u))));
            (void)Game_SoundResizeStreamBuffer_C04237(k.channel, 0u);
            (void)Game_SoundCommand29_C04250(handle, 0x40000u + get32(kScratch207 + 0x14u), get32(kScratch207 + 0x10u));
            (void)Game_SoundCommandStream_C04225(handle, k.channel, k.streamFlags | k.flags, 0x3fffu, 0x1fffu, extra,
                                                 k.mode == 0u ? 1u : 0u, 0u, 0u);
            return 1u;
        }

        void playCases207()
        {
            const Play cases[] = {
                {0, 1u, kHeader, 0, 0u, 0u, 0u, 0u, 0u},
                {0, 2u, kHeader, 3, 0u, 0u, 0u, 0u, 0u},
                {0, 2u, kHeader, 0x100000000ll, 0u, 0u, 0u, 0u, 0u},
                {0, 2u, kHeader, 0, 0u, 0u, 0x10u, 2u, 0u},
                {1, 2u, kHeader, 2, 0u, 0u, 0x20u, 0x41u, 1u},
                {1, 2u, kHeader, 1, 0x10000005u, 0u, 0u, 0u, 0x100000000ull},
                {1, 2u, kHeader, 1, 0u, 4u, 0u, 0u, 0u},
            };
            for (const Play &k : cases)
            {
                const Seed207 seed = [&](World &) { seedPlay207(k); };
                same207(
                    seed, [&](R5900Context &, PS2Runtime &) { return play207(k); },
                    [&](R5900Context &, PS2Runtime &) { return playModel207(k); }, __LINE__);
            }
        }

        // each assertion breaks at its own word and the code goes on
        void assertCases207()
        {
            struct Case
            {
                Play play;
                uint32_t at, line;
            };
            const Case cases[] = {
                {{-1, 1u, kHeader, 0, 0u, 0u, 0u, 0u, 0u}, 0x74u, 0xaceu},
                {{0, 1u, 0u, 0, 0u, 0u, 0u, 0u, 0u}, 0xa8u, 0xacfu},
                {{0, 1u, kHeader, -1, 0u, 0u, 0u, 0u, 0u}, 0xdcu, 0xad0u},
            };
            for (const Case &k : cases)
            {
                const Shot207 got = shot207([&](World &) { seedPlay207(k.play); },
                                            [&](R5900Context &c, PS2Runtime &) {
                                                c.cop0_epc = 0u;
                                                const uint64_t result = play207(k.play);
                                                GA2T_CHECK(c.cop0_epc == kAddr_AxlMsAudioPlayFSB + k.at);
                                                return result;
                                            });
                GA2T_CHECK(got.result == 0u);
                char want[64];
                std::snprintf(want, sizeof want, "f:%u play ", k.line);
                GA2T_CHECK(std::string(reinterpret_cast<const char *>(got.image.data() + t185test::kBuffer))
                               .rfind(want, 0) == 0);
            }
        }

        // -------------------------------------------------------------------------------------------- the memory card
#if GA2_DISC_IS(ZETTAI)
        const char *const kActions207 = "XXA.CDU.XXCDUEFUXXXXXXXXXVGHUIJUXKLXXCDUXBJUAAXLMNOVPQRVSTUXVWXQXX";
#elif GA2_DISC_IS(MUGEN_1)
        const char *const kActions207 = "XXA.CDU.XXCDUEFUXXXXXXXXXVGHUIJUXKLXXCDUXBJUAAXLMNOVPQRVSTUXVWXQXXYZ";
#elif GA2_DISC_IS(MUGEN_2)
        const char *const kActions207 = "XXA.CDU.XXCDUEFUXXXXXXXXXVGHUIJUXKLXXCDUXBJUAAXLMNOVPQRVSTUXVWXQXXX";
#elif GA2_DISC_IS(EIGOU_1)
        const char *const kActions207 = "XXA.CDU.XXCDUEFUXXXXXXXXXVGHUIJUXKLXXCDUXBJUAAXLMNOVPQRVSTUXVWXQXXYZ";
#else
        const char *const kActions207 = "XXA.CDU.XXCDUEFUXXXXXXXXXVGHUIJUXKLXXCDUXBJUAAXLMNOVPQRVSTUXVWXQXXYZXCDUXXCDUABJUXA.XL";
#endif

        constexpr uint32_t kBlockData = 0x00a10000u, kRecords = 0x00a20000u, kNames = 0x00a30000u,
                           kCardCallback = 0x002bfc00u, kCalls = 0x00a40000u;

        void cardHandler207(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t n = get32(kCalls);
            put32(kCalls, n + 1u);
            put32(kCalls + 4u, static_cast<uint32_t>(get(*ctx, 4u)));
            put32(kCalls + 8u, static_cast<uint32_t>(get(*ctx, 5u)));
            put32(kCalls + 0xcu, static_cast<uint32_t>(get(*ctx, 6u)));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        struct Card
        {
            uint32_t state;
            int32_t fd;
            uint32_t index, count, found, callback;
        };

        void seedCard207(World &world, const Card &k)
        {
            seedPrinter(world.runtime);
            world.runtime.registerFunction(kCardCallback, &cardHandler207);
            seedPackets(0u);
            const int sema = world.semaphore(1);
            put32(kData_Word_McSema_t188, static_cast<uint32_t>(sema));
            put32(kData_Word_McSema_t189, static_cast<uint32_t>(sema));
            put32(kData_Word_NamedSema_t186, static_cast<uint32_t>(sema));
            for (const uint32_t client : {kData_McClient_t188, kData_Obj_McClient_t189, kData_Sif_ClientNamed_t186})
                seedClient(client);
            put32(kData_Word_McState_t207, k.state);
            put32(kData_Word_McFd_t207, static_cast<uint32_t>(k.fd));
            put32(kData_Word_McIndex_t207, k.index);
            for (uint32_t i = 0; i < 7u; ++i)
                put32(kData_Word_McInfo_t207 + 4u * i, 0x100u + i);
            put32(kData_Word_McBuffer_t207, kBlockData + 0x800u);
            const uint32_t block = kData_Obj_McBlock_t207;
            std::memset(mem(block), 0, 0x200u);
            put32(kData_Word_McSize_t207, 0x40u); // +0x1D8 of the block
            text207(block, "BASLUS");
            text207(block + 0x20u, "BASLUS/data");
            put32(block + 0x1d4u, 0x80u);
            put32(block + 0x1dcu, k.count);
            put32(block + 0x1e0u, kBlockData);
            put32(block + 0x1e4u, kBlockData + 0x400u);
            put32(block + 0x1f8u, k.callback);
            put32(block + 0x1fcu, 0xc0ffeeu);
            for (uint32_t i = 0; i < 0x1000u; ++i)
                *mem(kBlockData + i) = static_cast<uint8_t>(i * 7u + 1u);
            std::memset(mem(kRecords), 0, 0x200u);
            for (uint32_t i = 0; i < 4u; ++i)
            {
                char name[16];
                std::snprintf(name, sizeof name, "rec%u", i);
                text207(kRecords + i * 48u, name);
                put32(kRecords + i * 48u + 0x20u, kBlockData + 0x100u * i);
                put32(kRecords + i * 48u + 0x28u, 0x40u + i);
                put32(kRecords + i * 48u + 0x2cu, 0x99u);
            }
            put32(kData_Ptr_McRecords_t207, kRecords);
            put32(kData_Ptr_McEntries_t207, kNames);
            put32(kData_Word_McEntryNo_t207, 2u);
            put32(kData_Word_McRecordNo_t207, 1u);
            text207(kNames + 72u, "entry2");
            text207(kData_Str_McRoot_t207, "/");
            text207(kData_Str_McRootDir_t207, "/*");
            text207(kData_Str_McDeleteName_t207, "gone");
            const uint32_t info = kData_Obj_McWriteInfo_t207;
            text207(info + 0xcu, "other");
            put32(info + 0x10cu, kBlockData + 0x200u);
            put32(info + 0x110u, 0x60u);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            put32(kData_Ptr_McOtherName_t207, kNames + 0x100u);
            text207(kNames + 0x100u, "named");
#endif
            // the table Common_FindWordByName searches
            put32(kData_NamedTableCount_2bcaa4, k.found != 0u ? 1u : 0u);
            put32(kData_NamedTableEntries_7ea410, k.found);
            text207(kData_NamedTableEntries_7ea410 + 0x10u, "rec1");
        }

        // the callee sequence of an action, as the listing's block has it
        void cardModel207(const Card &k, char action)
        {
            const uint32_t block = kData_Obj_McBlock_t207, path = block + 0x20u, info = kData_Word_McInfo_t207,
                           fdWord = kData_Word_McFd_t207;
            const uint32_t fd = static_cast<uint32_t>(k.fd);
            const auto getInfo = [&] { (void)sceMcGetInfo(0u, 0u, info, info + 4u, info + 8u); };
            const auto getInfoCopy = [&] {
                put32(info + 0xcu, get32(info + 8u));
                getInfo();
            };
            const auto rpc = [](uint32_t name, uint32_t mode) { (void)Sce_StartNamedRpc_C05345(0u, 0u, name, mode); };
            const auto close = [&] {
                (void)sceMcClose(fd);
                put32(fdWord, 0xffffffffu);
            };
            switch (action)
            {
            case 'A':
                if (k.fd == -1)
                    getInfoCopy();
                else
                    close();
                break;
            case 'B': rpc(path, 0x602u); break;
            case 'C': rpc(path, 1u); break;
            case 'D': (void)sceMcRead(fd, gptr<void>(kBlockData + 0x400u), 0x80); break;
            case 'E':
            {
                if (!(static_cast<int32_t>(k.index) < static_cast<int32_t>(k.count)))
                {
                    put32(kData_Word_McState_t207, 0x11u);
                    break;
                }
                const uint32_t record = kRecords + 48u * k.index;
                if (k.found != 0u && k.index == 1u)
                {
                    rpc(record, 1u);
                    break;
                }
                put32(record + 0x2cu, 4u);
                put32(record + 0x28u, (0x40u + k.index) | 2u);
                if (k.callback != 0u)
                {
                    put32(kCalls, get32(kCalls) + 1u);
                    put32(kCalls + 4u, 0u);
                    put32(kCalls + 8u, k.index);
                    put32(kCalls + 0xcu, 0xc0ffeeu);
                }
                put32(kData_Word_McIndex_t207, k.index + 1u);
                break;
            }
            case 'F': (void)sceMcRead(fd, gptr<void>(kBlockData + 0x100u * k.index), 0x40); break;
            case 'G': rpc(kRecords + 48u, 0x200u); break;
            case 'H': (void)sceMcWrite(fd, gptr<const void>(kBlockData + 0x800u), 0x40); break;
            case 'I': rpc(path, 0x200u); break;
            case 'J':
            {
                const uint32_t crc = Common_Crc32(gptr<const void>(kBlockData), 0x7c);
                put32(kBlockData + 0x7cu, crc);
                (void)FlushCache(0u);
                (void)sceMcWrite(fd, gptr<const void>(kBlockData), 0x80);
                break;
            }
            case 'K':
                if (k.fd != -1)
                    close();
                break;
            case 'L': (void)sceMcFormat(0u, 0u); break;
            case 'M':
                put32(info + 0xcu, get32(info + 8u));
                for (uint32_t i = 4u; i < 8u; ++i)
                    put32(info + 4u * i, 0u);
                getInfo();
                break;
            case 'N': (void)sceMcGetDir(0u, 0u, kNames + 72u, 0u, 1, kData_Buf_McDirSingle_t207); break;
            case 'O': (void)sceMcGetEntSpace(0u, 0u, kData_Str_McRoot_t207); break;
            case 'P': (void)sceMcGetDir(0u, 0u, kData_Str_McRootDir_t207, 0u, 0x14, kData_Buf_McDirTable_t207); break;
            case 'Q': (void)sceMcGetEntSpace(0u, 0u, block); break;
            case 'R': (void)sceMcMkdir(0u, 0u, block); break;
            case 'S': rpc(kData_Obj_McWriteInfo_t207 + 0xcu, 0x200u); break;
            case 'T': (void)sceMcWrite(fd, gptr<const void>(kBlockData + 0x200u), 0x60); break;
            case 'U': close(); break;
            case 'V': (void)sceMcChdir(0u, 0u, block, 0u); break;
            case 'W': (void)sceMcDelete(0u, 0u, kData_Str_McDeleteName_t207); break;
            case 'X': getInfoCopy(); break;
            case 'Y': getInfo(); break;
            case 'Z': (void)sceMcGetDir(0u, 0u, kNames + 0x100u, 0u, 1, kData_Buf_McDirSingle_t207); break;
            default: break;
            }
        }

        void cardCase207(const Card &k, char action, int line)
        {
            same207(
                [&](World &w) { seedCard207(w, k); },
                [&](R5900Context &, PS2Runtime &) -> uint64_t {
                    Game_StepMemoryCard_C00953();
                    return 0u;
                },
                [&](R5900Context &, PS2Runtime &) -> uint64_t {
                    cardModel207(k, action);
                    return 0u;
                },
                line);
        }

        void cardCases207()
        {
            const uint32_t states = static_cast<uint32_t>(std::strlen(kActions207));
            for (uint32_t state = 1u; state <= states; ++state)
                cardCase207({state, 3, 1u, 3u, 0u, kCardCallback}, kActions207[state - 1u], __LINE__);
            // outside the table
            for (const uint32_t state : {0u, states + 1u, 0x80000000u})
                cardCase207({state, 3, 1u, 3u, 0u, kCardCallback}, '.', __LINE__);
            for (uint32_t state = 1u; state <= states; ++state)
            {
                const char action = kActions207[state - 1u];
                if (action == 'A' || action == 'K')
                    cardCase207({state, -1, 1u, 3u, 0u, kCardCallback}, action, __LINE__);
            }
            const uint32_t next = static_cast<uint32_t>(std::strchr(kActions207, 'E') - kActions207) + 1u;
            cardCase207({next, 3, 1u, 3u, 7u, kCardCallback}, 'E', __LINE__);          // the file is there
            cardCase207({next, 3, 2u, 3u, 7u, 0u}, 'E', __LINE__);                     // missing, nobody told
            cardCase207({next, 3, 3u, 3u, 0u, kCardCallback}, 'E', __LINE__);          // past the last record
            cardCase207({next, 3, 1u, 0xffffffffu, 0u, kCardCallback}, 'E', __LINE__); // a negative count
        }
    }

    int runW207Io()
    {
        const int before = counters().failures;
        screamCases207();
        statCases207();
        startCases207();
        groupCases207();
        sequenceCases207();
        refusedPauseCases207();
        pauseCases207();
        waitCases207();
        playCases207();
        assertCases207();
        cardCases207();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW207Io);
}
GA2_END_DISC_NS
