// t229: the sound slot allocator and commands, the SCREAM service sweep, the two memory card calls, the sceSd remote
// callback thread and the SCREAM request. Expected values are written out from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t229.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <array>
#include <functional>
#include <initializer_list>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2test::counters;

    namespace w229s
    {
        using ::ga2::gptr;
        using namespace t194test;

        // ------------------------------------------------------------------------------------------ sound commands
        void seedSound(World &world)
        {
            seedPrinter(world.runtime);
            const std::pair<uint32_t, const char *> strings[]{
                {kData_Str_SndStartError_t185, "E0\n"},     {kData_Str_SndStartPrevious_t185, "E1 %d\n"},
                {kData_Str_SndStartMustEnd_t185, "E2\n"},   {kData_Str_SndEndError_t185, "E3\n"},
                {kData_Str_SndEndBeforeStart_t185, "E4\n"}, {kData_Str_SndEndExiting_t185, "E5\n"},
                {kData_Str_SndAddError_t185, "A0\n"},       {kData_Str_SndAddFull_t185, "A1\n"},
                {kData_Str_SndAdd32Error_t194, "B0\n"}};
            for (const auto &s : strings)
                putText(s.first, s.second);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdOffset_t185, 4u);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 9u);
            putHalf(kData_Half_SndCmdFull_t185, 0u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0xee, 0x100u);
        }

        template <auto Fn>
        int32_t guestCall(World &world, uint32_t entry, std::initializer_list<uint64_t> args)
        {
            uint64_t result = 0x5555u;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) { result = enter<Fn>(entry, c, rt, args); });
            return static_cast<int32_t>(result);
        }

        void expectRecord(uint32_t command, const std::vector<uint32_t> &data)
        {
            const uint32_t record = kData_Buf_SndCmd_t185 + 8u;
            GA2T_CHECK(half(record + 4u) == command);
            GA2T_CHECK(half(record + 6u) == data.size());
            for (size_t i = 0; i < data.size(); ++i)
                GA2T_CHECK(half(record + 8u + 2u * static_cast<uint32_t>(i)) == (data[i] & 0xffffu));
            GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
        }

        template <auto Fn>
        void commandCase(uint32_t entry, uint32_t command, uint32_t value, const std::vector<uint32_t> &data,
                         const std::string &fullText, int32_t expected)
        {
            for (const bool full : {false, true})
            {
                World world;
                seedSound(world);
                if (full)
                    putHalf(kData_Half_SndCmdFull_t185, 1u);
                const int32_t got = guestCall<Fn>(world, entry, {sx(value)});
                GA2T_CHECK(got == expected);
                GA2T_CHECK(printed() == (full ? fullText : std::string()));
                expectRecord(command, full ? std::vector<uint32_t>{} : data);
            }
        }

        void commands()
        {
            // C04409's own result, the tail result of commands 0x28 and 0x55
            int32_t released = 0;
            {
                World world;
                seedSound(world);
                onThread(world, [&](R5900Context &c, PS2Runtime &) {
                    set(c, 29u, kSp);
                    ::ga2::g_env.ctx = &c;
                    (void)C04410();
                    released = C04409();
                });
            }
            commandCase<&Game_SoundCommand28_C04364>(kAddr_Game_SoundCommand28_C04364, 0x28u, 0x89abcdefu,
                                                     {0x89abu, 0xcdefu}, "B0\nA1\n", released);
            commandCase<&Game_SoundCommand55_C04377>(kAddr_Game_SoundCommand55_C04377, 0x55u, 0x89abcdefu, {0xcdefu},
                                                     "A0\nA1\n", released);
            for (const uint32_t voice : {0u, 0x2fu})
                commandCase<&Game_SoundCommand3F_C04340>(kAddr_Game_SoundCommand3F_C04340, 0x3fu, voice, {voice},
                                                         "A0\nA1\n", 0);
            for (const uint64_t voice : {uint64_t{0x30u}, ~uint64_t{0}, uint64_t{0x100000001u}})
            {
                World world;
                seedSound(world);
                GA2T_CHECK(guestCall<&Game_SoundCommand3F_C04340>(world, kAddr_Game_SoundCommand3F_C04340, {voice}) == -1);
                GA2T_CHECK(half(kData_Buf_SndCmd_t185 + 12u) == 0xeeeeu && get32(kData_Word_SndCmdOffset_t185) == 4u);
            }
        }

        void allocSlot()
        {
            struct Case
            {
                int64_t first, last;
                uint32_t low, high; // the two mask words
                int32_t expected;
                int busy; // a slot whose state byte is already set
            };
            const Case cases[]{{-1, 5, 0xffffffu, 0xffffffu, -2, -1},
                               {0x30, 0x40, 0xffffffu, 0xffffffu, -2, -1},
                               {0x100000000ll, 5, 0xffffffu, 0xffffffu, -2, -1},
                               {5, 4, 0xffffffu, 0xffffffu, -3, -1},
                               {0, -1, 0xffffffu, 0xffffffu, -3, -1},
                               {0, 0x30, 0xffffffu, 0xffffffu, -3, -1},
                               {0, 0x100000000ll, 0xffffffu, 0xffffffu, -3, -1},
                               {2, 8, 0x20u, 0u, 5, -1},
                               {2, 8, 0x60u, 0u, 6, 5},
                               {2, 4, 0x20u, 0xffffffu, -1, -1},
                               {0x16, 0x2f, 0x800000u, 0x1u, 0x17, -1},
                               {0x17, 0x2f, 0u, 0x1u, 0x18, -1},
                               {0x18, 0x2f, 0xffffffu, 0x800000u, 0x2f, -1},
                               {0, 0x2f, 0u, 0u, -1, -1},
                               {7, 7, 0x80u, 0u, 7, -1}};
            for (const Case &k : cases)
            {
                World world;
                seedSound(world);
                std::memset(mem(kData_Tab_SndSlotState_t229), 0, 0x40u);
                if (k.busy >= 0)
                    *mem(kData_Tab_SndSlotState_t229 + static_cast<uint32_t>(k.busy)) = 1u;
                put32(kData_Word_SndSlotMask_t229, k.low);
                put32(kData_Word_SndSlotMask_t229 + 4u, k.high);
                const std::vector<uint8_t> before(mem(kData_Tab_SndSlotState_t229),
                                                  mem(kData_Tab_SndSlotState_t229) + 0x40u);
                const int32_t got = guestCall<&Game_SoundAllocSlot_C04308>(
                    world, kAddr_Game_SoundAllocSlot_C04308,
                    {static_cast<uint64_t>(k.first), static_cast<uint64_t>(k.last)});
                GA2T_CHECK(got == k.expected);
                std::vector<uint8_t> want = before;
                if (k.expected >= 0)
                    want[static_cast<size_t>(k.expected)] = 3u;
                GA2T_CHECK(std::memcmp(mem(kData_Tab_SndSlotState_t229), want.data(), want.size()) == 0);
                GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
            }
        }

        // ------------------------------------------------------------------------------------------ the SCREAM sweep
        constexpr uint32_t kSend0 = 0x00622000u, kSend1 = 0x00624000u, kRecords0 = 0x00626000u,
                           kRecords1 = 0x00627000u, kServe = 0x00628000u, kBytes = 0x00629000u,
                           kItems = 0x00640000u, kNodes = 0x00641000u, kEnd = 0x00642000u;

        // an RPC still runs, so a command is only queued (as the C05420 tests of t205 set it up)
        void seedQueue()
        {
            t185test::seedStdout();
            seedPackets(4u);
            seedClient(kData_Sif_ClientScream_t200);
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, kSend0);
            put32(kData_Ptr_ScreamSend_t200 + 4u, kSend1);
            std::memset(mem(kSend0), 0xcc, 0x1200u);
            std::memset(mem(kRecords0), 0xcc, 0x1100u);
            put32(kSend0, 2u);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0x800u);
            put32(kData_Ptr_ScreamRecords_t200, kRecords0);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecords1);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
            put32(kData_Word_ScreamPending_t200, kBytes);
            put32(kData_Sif_ClientData_t159, kServe);
            put32(kData_Sif_ClientData_t159 + 4u, 0x55u);
            put32(kServe + 0x18u, 0x55u);
            put32(kServe + 0x10u, 1u);
        }

        void sweep()
        {
            struct Item
            {
                uint32_t flags, state, after;
                bool sent, counted;
            };
            const std::vector<std::vector<Item>> lists{
                {},
                {{0u, 1u, 2u, true, true}},
                {{2u, 1u, 2u, true, false},
                 {4u, 0u, 4u, false, false},
                 {0u, 0u, 4u, false, true},
                 {0u, 5u, 4u, false, false},
                 {0x100u, 5u, 0x102u, true, false},
                 {0x101u, 7u, 0x103u, true, true}}};
            for (const auto &items : lists)
            {
                World world;
                seedQueue();
                const uint32_t n = static_cast<uint32_t>(items.size());
                for (uint32_t i = 0; i < n; ++i)
                {
                    const uint32_t node = kNodes + 0x10u * i, item = kItems + 0x10u * i;
                    put32(node, kNodes + 0x10u * (i + 1u));
                    put32(node + 8u, item);
                    put32(item, items[i].flags);
                    put32(item + 4u, 0x70000000u + i);
                    put32(item + 8u, items[i].state);
                }
                put32(kData_Obj_C00810_List_t229, kNodes);
                put32(kData_Obj_C00810_List_t229 + 4u, kEnd);
                put32(kEnd, kNodes + 0x10u * n);
                const int32_t got = guestCall<&CScreamSoundServiceMngImp_vfn_5>(
                    world, kAddr_CScreamSoundServiceMngImp_vfn_5, {0x00600000u});
                int32_t counted = 0;
                uint32_t at = kSend0 + 0x1000u - 0x800u;
                for (uint32_t i = 0; i < n; ++i)
                {
                    counted += items[i].counted ? 1 : 0;
                    GA2T_CHECK(get32(kItems + 0x10u * i) == items[i].after);
                    if (items[i].sent)
                    {
                        GA2T_CHECK(get32(at) == (0xfu | (4u << 16)) && get32(at + 4u) == 0x70000000u + i);
                        at += 8u;
                    }
                }
                GA2T_CHECK(get32(at) == 0xccccccccu);
                GA2T_CHECK(got == counted);
            }
        }

        // ------------------------------------------------------------------------------------------ memory card
        constexpr uint32_t kData = 0x00612000u, kBadIop = 0x7f000000u;
        constexpr uint32_t kEndPlain = std::array<uint32_t, 5>{0x258eb0u, 0x272ab0u, 0x25a960u, 0x27f830u, 0x273b20u}[GA2_DISC];

        struct McRun
        {
            int32_t result = 1234;
            int count = -1;
            std::vector<uint8_t> before;
        };
        template <auto Fn>
        McRun runMc(World &world, uint32_t entry, std::initializer_list<uint64_t> args, uint32_t bound, int semaCount,
                    uint32_t cmdBuffer)
        {
            const uint32_t client = kData_McClient_t188;
            std::memset(mem(client), 0xee, 0x3704u);
            std::memset(mem(client), 0, 0x28u);
            seedPackets(1u);
            put32(kData_Word_SifCmdData_t157, cmdBuffer);
            put32(client + 0x14u, kServer);
            put32(client + 0x24u, bound);
            const int sema = world.semaphore(semaCount);
            put32(kData_Word_McSema_t188, static_cast<uint32_t>(sema));
            put32(kData_Word_McPending_t188, 0xababababu);
            McRun run;
            run.before.assign(mem(client + 0x28u), mem(client + 0x3704u));
            run.result = guestCall<Fn>(world, entry, args);
            run.count = world.count(sema);
            return run;
        }
        bool clientIs(const McRun &run, const std::vector<std::pair<uint32_t, uint32_t>> &stores)
        {
            std::vector<uint8_t> want = run.before;
            for (const auto &s : stores)
                std::memcpy(&want[s.first - 0x28u], &s.second, 4);
            return std::memcmp(mem(kData_McClient_t188 + 0x28u), want.data(), want.size()) == 0;
        }
        void checkSent(const McRun &run, uint32_t function)
        {
            const uint32_t client = kData_McClient_t188;
            GA2T_CHECK(run.result == 0 && run.count == 0);
            GA2T_CHECK(get32(kData_Word_McPending_t188) == function);
            GA2T_CHECK(get32(kPackets + 0x20u) == function && get32(kPackets + 0x24u) == 0x30u);
            GA2T_CHECK(get32(kPackets + 0x28u) == client + 0x15c0u && get32(kPackets + 0x2cu) == 4u);
            GA2T_CHECK(get32(kPackets + 0x1cu) == client);
            GA2T_CHECK(get32(client + 0x1cu) == kEndPlain && get32(client + 0x20u) == 0u);
        }

        template <auto Fn>
        void refused(uint32_t entry, const std::function<std::vector<std::pair<uint32_t, uint32_t>>()> &stores,
                     std::initializer_list<uint64_t> args)
        {
            {
                World world;
                const McRun run = runMc<Fn>(world, entry, args, 0u, 1, kCmdBuffer);
                GA2T_CHECK(run.result == -100 && run.count == 1 && clientIs(run, {}));
                GA2T_CHECK(get32(kData_Word_McPending_t188) == 0xababababu);
            }
            {
                World world;
                const McRun run = runMc<Fn>(world, entry, args, 1u, 0, kCmdBuffer);
                GA2T_CHECK(run.result == -200 && run.count == 0 && clientIs(run, {}));
                GA2T_CHECK(get32(kData_Word_McPending_t188) == 0xababababu);
            }
            { // the send fails: its result is returned and the semaphore signalled
                World world;
                const McRun run = runMc<Fn>(world, entry, args, 1u, 1, kBadIop);
                GA2T_CHECK(run.result != 0 && run.result != -100 && run.result != -200 && run.count == 1);
                GA2T_CHECK(clientIs(run, stores()) && get32(kData_Word_McPending_t188) == 0xababababu);
            }
        }

        void memoryCard()
        {
            const auto read = [] {
                const uint32_t c = kData_McClient_t188;
                return std::vector<std::pair<uint32_t, uint32_t>>{{0x80u, 0x80000005u}, {0x8cu, 0x1234u},
                                                                   {0x9cu, c + 0x500u}, {0x98u, c + 0x1700u},
                                                                   {0x3700u, kData}};
            };
            const std::initializer_list<uint64_t> readArgs{sx(0x80000005u), kData, 0x1234u};
            refused<&sceMcReadFast>(kAddr_sceMcReadFast, read, {sx(0x80000005u), kData, 0x1234u});
            {
                World world;
                const McRun run = runMc<&sceMcReadFast>(world, kAddr_sceMcReadFast, readArgs, 1u, 1, kCmdBuffer);
                GA2T_CHECK(clientIs(run, read()));
                checkSent(run, 0x16u);
            }
            for (const uint64_t size : {uint64_t{0x40u}, uint64_t{0x100000011ull}, uint64_t{0u}})
            {
                const uint32_t low = static_cast<uint32_t>(size);
                const auto write = [low] {
                    return std::vector<std::pair<uint32_t, uint32_t>>{{0x80u, 7u}, {0x9cu, kData_McClient_t188 + 0x500u},
                                                                       {0x98u, kData + 3u}, {0x8cu, low}};
                };
                refused<&sceMcWriteFast>(kAddr_sceMcWriteFast, write, {7u, kData + 3u, size});
                World world;
                const McRun run = runMc<&sceMcWriteFast>(world, kAddr_sceMcWriteFast, {7u, kData + 3u, size}, 1u, 1,
                                                         kCmdBuffer);
                GA2T_CHECK(clientIs(run, write()));
                checkSent(run, 0x1bu);
            }
        }

        // ------------------------------------------------------------------------------------------ sceSd callback
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kEntry = 0x0024dea8u, kThreadGp = 0x004ee3f0u, kUpper = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kEntry = 0x00267aa8u, kThreadGp = 0x0050bf70u, kUpper = 0x002f0000u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kEntry = 0x0024f958u, kThreadGp = 0x004f0070u, kUpper = 0x002d0000u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEntry = 0x00274820u, kThreadGp = 0x0051a7f0u, kUpper = 0x00300000u;
#else
        constexpr uint32_t kEntry = 0x00268b18u, kThreadGp = 0x0050d3f0u, kUpper = 0x002f0000u;
#endif
        void idleThread(uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = 0u; }

        void remoteCallback()
        {
            struct Case
            {
                int32_t before;
                uint32_t interrupts; // cop0 status (0: StartThread refuses)
            };
            const Case cases[]{{-1, 0x00010001u}, {0, 0x00010001u}, {5, 0x00010001u}, {-7, 0x00010001u}, {-1, 0u}};
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                putText(kData_Str_SdRemoteThreadFail_t229, "T\n");
                seedPackets(16u);
                seedClient(kData_Obj_SdRemoteClient_t185);
                world.runtime.registerFunction(kEntry, &idleThread);
                for (uint32_t i = 0; i < 0x30u; i += 4u)
                    put32(kData_Tab_SdRemoteWords_t229 + i, 0x11111111u);
                put32(kData_Word_SdRemoteThread_t229, static_cast<uint32_t>(k.before));
                int32_t result = 1234;
                served(
                    world, kData_Obj_SdRemoteClient_t185,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        c.cop0_status = k.interrupts;
                        result = static_cast<int32_t>(enter<&sceSdRemoteCallbackInit>(kAddr_sceSdRemoteCallbackInit, c,
                                                                                      rt, {0x18u}));
                    },
                    [](int) { freePackets(); });
                const int32_t id = static_cast<int32_t>(get32(kData_Word_SdRemoteThread_t229));
                if (k.before >= 0)
                {
                    GA2T_CHECK(result == -1 && id == k.before && get32(kData_Tab_SdRemoteWords_t229) == 0x11111111u);
                    continue;
                }
                GA2T_CHECK(id > 0);
                for (uint32_t i = 0; i < 0x30u; i += 4u) // +0 .. +0x20 cleared, the rest kept
                    if (kData_Tab_SdRemoteWords_t229 + i != kData_Word_SdRemoteThread_t229) // the thread id lies behind them
                        GA2T_CHECK(get32(kData_Tab_SdRemoteWords_t229 + i) == (i <= 0x20u ? 0u : 0x11111111u));
                for (uint32_t i = 1; i <= 6u; ++i) // the six words sceSdRemote copies behind its buffer's first
                    GA2T_CHECK(get32(kData_Buf_SdRemote_t185 + 4u * i) == kUpper);
                const auto *thread = world.runtime.eeScheduler().thread(id);
                GA2T_CHECK(thread != nullptr);
                if (thread)
                {
                    GA2T_CHECK(thread->entry == kEntry && thread->gp == kThreadGp);
                    GA2T_CHECK(thread->stack == kData_Buf_SdRemoteStack_t229 && thread->stackSize == 0x1000u);
                    GA2T_CHECK(thread->initialPriority == 0x18 && thread->option == kData_Str_SdRemoteOption_t229);
                }
                GA2T_CHECK(result == (k.interrupts != 0u ? id : -1));
                GA2T_CHECK(printed() == (k.interrupts != 0u ? "" : "T\n"));
            }
        }

        // ------------------------------------------------------------------------------------------ SCREAM request
        constexpr uint32_t kCallback = 0x002bfc00u, kBusyServe = 0x0062a000u, kRecord = 0x0062b000u;
        int g_polls = 0, g_left = 0;

        // Run by the poll as the callback of the queue's one record: frees the client after g_left polls, else arms the next.
        void batchDone(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++g_polls;
            if (--g_left <= 0)
                put32(kBusyServe + 0x10u, 0u);
            else
                put32(kData_Word_RpcPending_t159, kRecord);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void seedRequest(World &world, uint32_t busy, uint32_t quiet)
        {
            t185test::seedStdout();
            seedPackets(4u);
            const uint32_t client = kData_Obj_ScreamBankClient_t229;
            seedClient(client);
            put32(client, kBusyServe);
            put32(client + 4u, 0x55u);
            put32(kBusyServe + 0x18u, 0x55u);
            put32(kBusyServe + 0x10u, busy != 0u ? 1u : 0u);
            world.runtime.registerFunction(kCallback, &batchDone);
            g_polls = 0;
            g_left = static_cast<int>(busy);
            put32(kData_Word_RpcPending_t159, kRecord);
            put32(kData_Word_RpcIndex_t159, 0u);
            put32(kData_Sif_ClientData_t159, 0u);
            put32(kRecord, 0xffffffffu);
            put32(kRecord + 4u, 0xffffffffu);
            put32(kData_Word_ScreamBatchDone_t190, 0u);
            put32(kData_Word_QueueIndex_t186, 0u);
            put32(kData_Ptr_QueueSend_t186 + 4u, kRecord + 0x100u);
            put32(kRecord + 0x100u, 1u);
            put32(kData_Ptr_ScreamRecords_t190 + 4u, kRecord + 0x200u);
            put32(kRecord + 0x200u, kCallback);
            put32(kData_Ptr_QueueReceive_t186 + 4u, kRecord + 0x300u);
            put32(kData_Word_QueueQuiet_t186, quiet);
            put32(kData_Word_ScreamBankStarted_t229, 0u);
            put32(kData_Word_ScreamBankClear_t229, 0x99u);
            putText(kData_Str_ScreamBankBusy_t229, "busy|");
            putText(kData_Str_ScreamBankAlready_t229, "already|");
        }

        void request()
        {
            constexpr uint64_t kKept = 0x0123456789abcdefull;
            for (const uint32_t busy : {0u, 1u, 3u})
                for (const uint32_t quiet : {0u, 1u})
                {
                    World world;
                    seedRequest(world, busy, quiet);
                    const int32_t got = guestCall<&Sce_ScreamRequestOnce_C05388>(
                        world, kAddr_Sce_ScreamRequestOnce_C05388, {sx(0x80001234u), 0x5678u, kKept});
                    GA2T_CHECK(got == 0);
                    GA2T_CHECK(g_polls == static_cast<int>(busy));
                    std::string text;
                    for (uint32_t i = 0; i < busy && quiet == 0u; ++i)
                        text += "busy|";
                    GA2T_CHECK(t185test::printed() == text);
                    GA2T_CHECK(get32(kData_Word_ScreamBankClear_t229) == 0u);
                    GA2T_CHECK(get32(kData_Word_ScreamBankStarted_t229) == 1u);
                    GA2T_CHECK(get32(kData_Obj_ScreamBankArgs_t229) == 0x5678u);
                    GA2T_CHECK(get64(kData_Obj_ScreamBankArgs_t229 + 8u) == kKept);
                    GA2T_CHECK(get32(kData_Buf_ScreamBankSend_t229) == 0x80001234u);
                    GA2T_CHECK(get32(kData_Buf_ScreamBankReceive_t229) == 0xffffffffu);
                    GA2T_CHECK(get32(kPackets + 0x20u) == 0x3cu && get32(kPackets + 0x24u) == 4u);
                    GA2T_CHECK(get32(kPackets + 0x28u) == kData_Buf_ScreamBankReceive_t229 && get32(kPackets + 0x2cu) == 4u);
                    GA2T_CHECK(get32(kPackets + 0x1cu) == kData_Obj_ScreamBankClient_t229);
                }
            for (const uint32_t quiet : {0u, 0x2au})
            {
                World world;
                seedRequest(world, 0u, quiet);
                put32(kData_Word_ScreamBankStarted_t229, 1u);
                put32(kData_Buf_ScreamBankSend_t229, 0x11u);
                const int32_t got = guestCall<&Sce_ScreamRequestOnce_C05388>(
                    world, kAddr_Sce_ScreamRequestOnce_C05388, {1u, 2u, kKept});
                GA2T_CHECK(t185test::printed() == (quiet != 0u ? "" : "already|"));
                GA2T_CHECK(got == (quiet != 0u ? static_cast<int32_t>(quiet) : 8));
                GA2T_CHECK(get32(kData_Word_ScreamBankClear_t229) == 0u && get32(kData_Buf_ScreamBankSend_t229) == 0x11u);
            }
        }
    }

    int runW229Sound()
    {
        const int before = counters().failures;
        w229s::commands();
        w229s::allocSlot();
        w229s::sweep();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW229Sound);

    int runW229Sdk()
    {
        const int before = counters().failures;
        w229s::memoryCard();
        w229s::remoteCallback();
        w229s::request();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW229Sdk);
}
GA2_END_DISC_NS
