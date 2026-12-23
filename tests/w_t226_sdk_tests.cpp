// t226: sceDread (C05915), sceFsSetIopBuf (C05897), the two SCREAM bank loads (C05385, C05387) and the display restart
// (C04831). The IOP is played by a second thread; busy loops are ended from their checkpoint.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_c.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t167.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t208.h"
#include "ga2/data_addr_wave_t226.h"
#include "ga2/data_addr_wave_t83.h"
#include "w_t176_support.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w226k
    {
        using ::ga2::gptr;
        using namespace t194test;

        void readOnly()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        struct Step
        {
            std::function<int()> semaphore;
            std::function<void()> act;
        };
        int served226(World &world, Body body, const std::vector<Step> &steps)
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

        // ---------------------------------------------------------------- C05915
        void dreadCases()
        {
            struct Case
            {
                uint64_t fd;
                uint32_t initDone, flags, slots, reply;
                int32_t want;
            };
            constexpr int32_t kEntries = 0x1234;
            const Case cases[] = {{32u, 1u, 3u, 4u, 1u, -9},       {0x100000005ull, 1u, 3u, 4u, 1u, -9},
                                  {5u, 0u, 3u, 4u, 1u, -9},        {5u, 1u, 0u, 4u, 1u, -9},
                                  {5u, 1u, 3u, 4u, 1u, kEntries},  {31u, 1u, 0x20000001u, 4u, 0x80000000u, kEntries},
                                  {0u, 1u, 3u, 4u, 0u, -11},       {5u, 1u, 3u, 0u, 1u, kEntries}}; // C05887 gives 1, not negative: it goes on
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                seedPackets(k.slots);
                const uint32_t client = kData_FsClient_t202, send = kData_FsSend_t202, receive = kData_FsReceive_t202;
                seedClient(client);
                std::memset(mem(send), 0x5a, 0x40u);
                const int iob = world.semaphore(1), fio = world.semaphore(1);
                put32(kData_Word_2d25c8_t106, static_cast<uint32_t>(iob));
                put32(kData_Word_FsSema_t107, static_cast<uint32_t>(fio));
                put32(kData_FsInitDone_t202, k.initDone);
                const uint32_t entry = kData_FsIobTable_t202 + 16u * (static_cast<uint32_t>(k.fd) & 0x1fu);
                put32(entry, 0x77u);
                put32(entry + 4u, k.flags);
                put32(receive, 0x55u);
                readOnly();

                const bool opens = k.want != -9;
                const uint32_t frame = kSp - 0x90u;
                int request = 0;
                std::vector<Step> steps;
                const auto ownSema = [&] { return static_cast<int>(get32(send)); };
                if (opens && k.slots != 0u)
                {
                    steps.push_back({[&] { return static_cast<int>(get32(client + 8u)); },
                                     [&] {
                                         request = ownSema();
                                         GA2T_CHECK(get32(kPackets + 0x20u) == 0xbu && get32(kPackets + 0x24u) == 0x20u);
                                         GA2T_CHECK(get32(kPackets + 0x28u) == receive && get32(kPackets + 0x2cu) == 4u);
                                         GA2T_CHECK(get32(send + 4u) == frame + 0x30u && get32(send + 8u) == 4u);
                                         GA2T_CHECK(get32(send + 0xcu) == 0x77u && get32(send + 0x10u) == 0x00400040u);
                                         GA2T_CHECK(get32(send + 0x14u) == 0x5a5a5a5au);
                                         const auto *s = world.runtime.eeScheduler().semaphore(request);
                                         GA2T_CHECK(s && s->maxCount == 1 && s->count == 0 &&
                                                    s->option == kData_StrDreadSema_t226);
                                         put32(receive, k.reply);
                                         freePackets();
                                     }});
                    if (k.reply != 0u)
                        steps.push_back({[&] { return request; }, [&] { put32(frame + 0x30u, static_cast<uint32_t>(kEntries)); }});
                }
                else if (opens) // no packet: C05887 gives up with 1 and the stale reply word (0x55) is taken
                    steps.push_back({ownSema,
                                     [&] {
                                         request = ownSema();
                                         put32(frame + 0x30u, static_cast<uint32_t>(kEntries));
                                     }});
                int32_t result = 1234;
                const int acted = served226(
                    world,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&sceDread>(kAddr_sceDread, c, rt, {k.fd, 0x00400040u}));
                    },
                    steps);
                GA2T_CHECK(acted == static_cast<int>(steps.size()));
                if (result != k.want)
                    std::fprintf(stderr, "t226 dread slots %u flags %x: result %d want %d\n", k.slots, k.flags, result, k.want);
                GA2T_CHECK(result == k.want);
                GA2T_CHECK(world.count(iob) == 1 && world.count(fio) == 1);
                if (!opens)
                    GA2T_CHECK(get32(send) == 0x5a5a5a5au);
                else
                    GA2T_CHECK(world.runtime.eeScheduler().semaphore(request) == nullptr);
            }
        }

        // ---------------------------------------------------------------- C05897
        void setIopBufCases()
        {
            struct Case
            {
                uint64_t address, size;
                bool different, open;
                uint32_t slots, reply;
                int32_t want;
            };
            const Case cases[] = {{0x4000u, 8u, true, false, 4u, 0u, static_cast<int32_t>(0xfffefffcu)},
                                  {0x4000u, 8u, false, true, 4u, 0u, -0x10},
                                  {0u, 8u, false, false, 4u, 0u, -0x16},
                                  {0x1000u, 8u, false, false, 4u, 0u, -0x16},
                                  {0x100000u, 8u, false, false, 4u, 0u, -0x16},
                                  {0x100004000ull, 8u, false, false, 4u, 0u, -0x16},
                                  {0x4000u, 0u, false, false, 4u, 0u, -0x16},
                                  {0x4000u, 0x21u, false, false, 4u, 0u, -0x16},
                                  {0x4000u, 0x100000001ull, false, false, 4u, 0u, -0x16},
                                  {0xfc000u, 0x20u, false, false, 4u, 0x1234u, 0x1234},
                                  {0x4000u, 1u, false, false, 4u, 0xffffffffu, -1},
                                  {0x4000u, 1u, false, false, 0u, 0u, 0x77}}; // no packet: the stale reply word
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                seedPackets(k.slots);
                const uint32_t client = kData_FsClient_t202, send = kData_FsSend_t202, receive = kData_FsReceive_t202;
                seedClient(client);
                std::memset(mem(send), 0x5a, 0x40u);
                const int iob = world.semaphore(1), fio = world.semaphore(1);
                put32(kData_Word_2d25c8_t106, static_cast<uint32_t>(iob));
                put32(kData_Word_FsSema_t107, static_cast<uint32_t>(fio));
                put32(kData_FsInitDone_t202, 1u);
                put32(kData_Word_833ba8_t83, 1u);
                put32(kData_Word_2d2518_t83, k.different ? 2u : 1u);
                put32(kData_Ptr_2d25d0_t83, 0x00a03000u);
                put32(0x00a03000u, k.different ? 3u : 1u);
                std::memset(mem(kData_Table_833980_t119), 0, 0x200u);
                if (k.open)
                    put32(kData_Table_833980_t119 + 0x1f4u, 1u);
                readOnly();
                put32(receive, 0x77u);
                const bool sends = k.want == 0x1234 || k.want == -1;
                std::vector<Step> steps;
                if (sends)
                    steps.push_back({[&] { return static_cast<int>(get32(client + 8u)); },
                                     [&] {
                                         GA2T_CHECK(get32(kPackets + 0x20u) == 0xfeu && get32(kPackets + 0x24u) == 8u);
                                         GA2T_CHECK(get32(kPackets + 0x28u) == receive && get32(kPackets + 0x2cu) == 4u);
                                         put32(receive, k.reply);
                                         freePackets();
                                     }});
                int32_t result = 1234;
                const int acted = served226(
                    world,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&sceFsSetIopBuf>(kAddr_sceFsSetIopBuf, c, rt, {k.address, k.size}));
                    },
                    steps);
                GA2T_CHECK(acted == static_cast<int>(steps.size()));
                if (result != k.want)
                    std::fprintf(stderr, "t226 iopbuf slots %u address %x: result %d want %d\n", k.slots,
                                 static_cast<uint32_t>(k.address), result, k.want);
                GA2T_CHECK(result == k.want);
                GA2T_CHECK(world.count(fio) == 1);
                if (sends || k.slots == 0u)
                {
                    GA2T_CHECK(get32(send) == static_cast<uint32_t>(k.address) && get32(send + 4u) == static_cast<uint32_t>(k.size));
                }
                else
                    GA2T_CHECK(get32(send) == 0x5a5a5a5au && get32(send + 4u) == 0x5a5a5a5au);
            }
        }

        // ---------------------------------------------------------------- C05385, C05387
        std::function<void()> g_busy226;
        decltype(::ga2::abi::g_checkpointService) g_real226 = nullptr;
        bool service226(PS2Runtime &runtime, R5900Context *ctx)
        {
            if (g_busy226)
                g_busy226();
#ifdef runNative
            if (std::getenv("ORIGCHECK_NATIVE") == nullptr && ctx && runtime.hasFunction(ctx->pc))
                return g_real226(runtime, ctx);
#else
            (void)runtime;
            (void)ctx;
#endif
            return true;
        }
        void onBusy226(PS2Runtime &runtime, std::function<void()> action)
        {
            g_busy226 = std::move(action);
            if (::ga2::abi::g_checkpointService != &service226)
            {
                g_real226 = ::ga2::abi::g_checkpointService;
                ::ga2::abi::g_checkpointService = &service226;
            }
            runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u);
        }

        template <auto Fn>
        void bankLoadCases(uint32_t entry, uint32_t function, uint32_t busyText, uint32_t failedText)
        {
            const uint32_t client = kData_Sif_ClientScreamLoad_t196, serve = 0x00622000u;
            constexpr uint32_t kBank = 0x00345670u;
            enum class Path
            {
                PendingQuiet,
                PendingPrints,
                Loads,
                LoadsNegative,
                NoPacketQuiet,
                NoPacketPrints,
                BusyQuiet,
                BusyPrints
            };
            for (const Path path : {Path::PendingQuiet, Path::PendingPrints, Path::Loads, Path::LoadsNegative,
                                    Path::NoPacketQuiet, Path::NoPacketPrints, Path::BusyQuiet, Path::BusyPrints})
            {
                const bool pending = path == Path::PendingQuiet || path == Path::PendingPrints;
                const bool busy = path == Path::BusyQuiet || path == Path::BusyPrints;
                const bool quiet = path == Path::PendingQuiet || path == Path::BusyQuiet || path == Path::NoPacketQuiet;
                const bool noPacket = path == Path::NoPacketQuiet || path == Path::NoPacketPrints;
                const uint32_t answer = path == Path::LoadsNegative ? 0xfffffffeu : 0x00123400u;
                World world;
                t185test::seedStdout();
                seedPackets(noPacket ? 0u : 4u);
                seedClient(client);
                putText(busyText, "PENDING\n");
                putText(failedText, "FAILED\n");
                putText(kData_Str_QueueBusy_t186, "BUSY\n");
                put32(kData_Word_QueueQuiet_t186, quiet ? 0x80000001u : 0u);
                put32(kData_Word_ScreamLoadPending_t190, pending ? 7u : 0u);
                put32(kData_Word_ScreamUnk7fe8_t196, 0x55u);
                put32(kData_Word_ScreamLoadResult_t190, 0x3333u);
                put32(kData_Word_ScreamLoadSend_t196, 0x4444u);
                put32(kData_Word_RpcPending_t159, 0u);
                if (busy)
                { // the client's last call still runs
                    put32(client, serve);
                    put32(client + 4u, 0x55u);
                    put32(serve + 0x18u, 0x55u);
                    put32(serve + 0x10u, 1u);
                }
                readOnly();
                int32_t result = 1234;
                int waits = 0;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    if (!pending && !noPacket)
                        onBusy226(rt, [&] {
                            if (busy && get32(serve + 0x10u) != 0u)
                            {
                                ++waits;
                                put32(serve + 0x10u, 0u);
                                return;
                            }
                            if (get32(kPackets + 0x20u) == function)
                                put32(kData_Word_ScreamLoadResult_t190, answer);
                        });
                    result = static_cast<int32_t>(enter<Fn>(entry, c, rt, {0x9abcdef000000000ull | kBank}));
                });
                const std::string text = t185test::printed();
                GA2T_CHECK(get32(kData_Word_ScreamUnk7fe8_t196) == (noPacket ? 0x106u : 0u));
                if (pending)
                {
                    GA2T_CHECK(result == 0 && text == (quiet ? "" : "PENDING\n"));
                    GA2T_CHECK(get32(kData_Word_ScreamLoadResult_t190) == 0x3333u &&
                               get32(kData_Word_ScreamLoadSend_t196) == 0x4444u);
                    continue;
                }
                GA2T_CHECK(result == (noPacket ? 0 : static_cast<int32_t>(answer)));
                GA2T_CHECK(get32(kData_Word_ScreamLoadSend_t196) == kBank);
                GA2T_CHECK(waits == (busy ? 1 : 0));
                bool textRight = text == (path == Path::NoPacketPrints ? "FAILED\n" : path == Path::BusyPrints ? "BUSY\n" : "");
#ifdef runNative
                // the recompiled loop reaches a served checkpoint only after several rounds, each of which prints
                if (path == Path::BusyPrints && std::getenv("ORIGCHECK_NATIVE") == nullptr)
                {
                    textRight = text.size() >= 5u;
                    for (size_t i = 0; textRight && i < text.size(); ++i)
                        textRight = text[i] == "BUSY\n"[i % 5u];
                }
#endif
                GA2T_CHECK(textRight);
                if (!noPacket)
                {
                    GA2T_CHECK(get32(kPackets + 0x20u) == function && get32(kPackets + 0x24u) == 4u);
                    GA2T_CHECK(get32(kPackets + 0x28u) == kData_Word_ScreamLoadResult_t190 && get32(kPackets + 0x2cu) == 4u);
                }
            }
        }

        // ---------------------------------------------------------------- C04831
        constexpr uint32_t kSource = 0x00620000u, kList = 0x00622000u, kChannel = 0x00624000u, kPlugin = 0x002bfe10u;

        decltype(::ga2::abi::g_checkpointService) g_replaced = nullptr;
        bool completeTransfer(PS2Runtime &runtime, R5900Context *ctx)
        {
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t slot = kData_Obj_GsKick_t192 + 0xcu + 16u * i;
                if (get32(slot) == 3u)
                {
                    put32(slot, 0u);
                    break;
                }
            }
            return g_replaced ? g_replaced(runtime, ctx) : true;
        }
        void completeOnCheckpoint()
        {
            g_replaced = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &completeTransfer;
        }
        void pluginStart(uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = static_cast<uint32_t>(get(*ctx, 31u)); }

        struct Start
        {
            std::vector<uint8_t> image;
            std::string printed;
            int32_t value = 99;
        };

        Start restart(int32_t busy, bool model)
        {
            Start out;
            World world;
            t185test::seedStdout();
            t185test::putText(kData_Str_DisplayBusyFormat_t226, "%s: ");
            t185test::putText(kData_Str_DisplayBusyName_t226, "restart");
            t185test::putText(kData_Str_DisplayBusy_t226, "busy\n");
            t115test::put16(kData_BlockTable_7f96e8 + 0x2004u, 0u);
            t115test::put16(kData_BlockTable_7f96e8 + 0x2008u, static_cast<uint16_t>(busy));
            const uint32_t source[13] = {0u, 0u, 0x280u, 0x1c0u, 0x30u, 0u, 0x280u, 0x1c0u, 1u, 2u, 3u, 4u, 5u};
            for (uint32_t i = 0; i < 13u; ++i)
                put32(kSource + 4u * i, source[i]);
            std::memset(mem(kChannel), 0, 0x40u);
            put32(kData_SceTable10 + 8u, kChannel);
            world.runtime.memory().writeIORegister(0x1000e000u, 0u);
            for (uint32_t i = 0; i < 10u; ++i)
            {
                put64(kData_Regs_DisplayRestart_t226 + 16u * i, 0x1111u * (i + 1u));
                put64(kData_Regs_DisplayRestart_t226 + 16u * i + 8u, 0x7fu);
            }
            GA2T_CHECK(world.runtime.registerFunction(kPlugin, &pluginStart));
            put32(kData_ClumpDesc_t167 + 0x14u, kPlugin);
            put32(kData_ClumpDesc_t167 + 0x18u, kPlugin);

            // the current slot is 1; the packet Axl_FinishPacketBuffer queues goes into slot 0 and is kicked in the loop
            put32(kData_Obj_PktState_t161 + 0x34u, 1u);

            std::function<void()> watch;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    watch = [&] {
                        if ((get32(kChannel) & 0x100u) != 0u)
                            put32(kChannel, get32(kChannel) & ~0x100u);
                        // not at once: the recompiled original would never get past a checkpoint that is always due
                        rt.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 2000u);
                    };
                    t176test::onWait(rt, watch);
                    completeOnCheckpoint();
                    std::memset(mem(kSp - 0x800u), 0, 0x800u);
                    readOnly();
                    ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    set(ctx, 29u, kSp);
                    ::ga2::g_env.ctx = &ctx;
                    if (!model)
                    {
                        out.value = static_cast<int32_t>(
                            enter<&Axl_RestartDisplay_C04831>(kAddr_Axl_RestartDisplay_C04831, ctx, rt, {kSource}));
                        return;
                    }
                    set(ctx, 29u, kSp - 0xc0u);
                    if (busy > 0)
                    {
                        (void)Libc_printf(gptr<const char>(kData_Str_DisplayBusyFormat_t226), kData_Str_DisplayBusyName_t226, 0u,
                                          0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                        (void)Libc_printf(gptr<const char>(kData_Str_DisplayBusy_t226), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f,
                                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                        out.value = 0;
                        return;
                    }
                    const int32_t disabled = DisableIntc(2u);
                    ::ga2::store<uint64_t>(0x12000000u, 4u);
                    Axl_FinishPacketBuffer();
                    while (Unknown_GlobalWordPositive_C04590() != 0u)
                    {
                        (void)Axl_WaitPacketSlot_C04591(0u);
                        (void)Gs_KickPendingList_C04576(0u);
                        ::ga2::abi::spin();
                    }
                    (void)Axl_WaitPacketSlot_C04591(0u);
                    (void)Axl_StartDisplay_C04648(gptr<const void>(kSource), 1u);
                    if (disabled != 0)
                        (void)EnableIntc(2u);
                    (void)C04724();
                    const uint32_t state = Axl_GetStateMember().addr;
                    Axl_SetScreenSizeWords_2cf360(get32(state + 8u), get32(state + 0xcu));
                    std::memcpy(mem(kList), mem(kData_Regs_DisplayRestart_t226), 0xa0u);
                    Gs_WriteRegisterList(gptr<void>(kList), 10);
                    out.value = 1;
                },
                [](R5900Context &, PS2Runtime &) {}, 2);
            out.printed = t185test::printed();
            std::memset(mem(kList), 0, 0xa0u);
            out.image.assign(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.image.data() + kSp - 0x1000u, 0, 0x1100u); // the dead stack
            return out;
        }

        void restartCases()
        {
            for (const int32_t busy : {1, 0, -1})
            {
                const Start got = restart(busy, false);
                const Start want = restart(busy, true);
                GA2T_CHECK(got.value == (busy > 0 ? 0 : 1) && want.value == got.value);
                GA2T_CHECK(got.printed == want.printed);
                GA2T_CHECK(got.printed == (busy > 0 ? "restart: busy\n" : want.printed));
                if (got.image != want.image)
                {
                    size_t i = 0;
                    while (got.image[i] == want.image[i])
                        ++i;
                    std::fprintf(stderr, "t226 restart %d: first difference at %zx\n", busy, i);
                }
                GA2T_CHECK(got.image == want.image);
            }
        }
    }

    int runW226Sdk()
    {
        const int before = ga2test::counters().failures;
        w226k::dreadCases();
        w226k::setIopBufCases();
        w226k::bankLoadCases<&Sce_ScreamBankLoadFromEe_C05385>(kAddr_Sce_ScreamBankLoadFromEe_C05385, 0x3bu,
                                                               kData_Str_BankLoadEeBusy_t226, kData_Str_BankLoadEeFailed_t226);
        w226k::bankLoadCases<&Sce_ScreamBankLoadFromIop_C05387>(kAddr_Sce_ScreamBankLoadFromIop_C05387, 0x3cu,
                                                                kData_Str_BankLoadIopBusy_t226,
                                                                kData_Str_BankLoadIopFailed_t226);
        w226k::restartCases();
        return ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW226Sdk);
}
GA2_END_DISC_NS
