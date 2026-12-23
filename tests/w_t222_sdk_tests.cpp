// t222: sceLseek64, sceRename, sceSifStopModule, sceCdDiskReady, the libcdvd callback thread and
// _pictureCodingExtension. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t21.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t222.h"
#include "w_t169_support.h"
#include "w_t191_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        uint64_t sx222t(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        struct Step222
        {
            std::function<int()> semaphore;
            std::function<void()> act;
        };
        // `body` on the waiter; the other side acts each time the waiter sleeps on the step's semaphore.
        int run222(World &world, Body body, const std::vector<Step222> &steps, bool bodyNeverReturns = false)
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
                    // a body that ends its own thread leaves nobody to stop the scheduler
                    if (bodyNeverReturns)
                        rt.eeScheduler().requestStop();
                },
                2);
            return done;
        }

        struct Fs222
        {
            int iob, fio, noWait;
        };
        Fs222 seedFs222(World &world, uint32_t slots, uint32_t initDone)
        {
            seedPrinter(world.runtime);
            seedPackets(slots);
            seedClient(kData_FsClient_t202);
            std::memset(mem(kData_FsSend_t202), 0x5a, 0x900u);
            const Fs222 s{world.semaphore(1), world.semaphore(1), world.semaphore(1)};
            put32(kData_Word_2d25c8_t106, static_cast<uint32_t>(s.iob));
            put32(kData_Word_FsSema_t107, static_cast<uint32_t>(s.fio));
            put32(kData_FsNowaitSema_t202, static_cast<uint32_t>(s.noWait));
            put32(kData_FsInitDone_t202, initDone);
            return s;
        }
        int sentSema222()
        {
            const uint32_t sent = get32(kData_FsSend_t202);
            return static_cast<int>((sent & 0x80000000u) != 0u ? 0u - sent : sent);
        }

        // ------------------------------------------------------------------------------------------------- C05923
        void lseekCases()
        {
            struct Case
            {
                uint64_t fd;
                uint32_t initDone, flags, slots, reply;
                int freeSlot;
                int64_t want;
            };
            constexpr int64_t kPosition = 0x123456789all;
            const Case cases[] = {
                {32u, 1u, 3u, 4u, 1u, -1, -9},
                {5u, 0u, 3u, 4u, 1u, -1, -9},
                {5u, 1u, 0u, 4u, 1u, -1, -9},
                {5u, 1u, 3u, 4u, 1u, -1, kPosition},
                {0u, 1u, 3u, 4u, 0u, -1, -11},
                {5u, 1u, 0x8001u, 4u, 1u, 3, 0},
                {5u, 1u, 0x8001u, 4u, 1u, -1, 0},
                {5u, 1u, 0x8001u, 4u, 0u, 31, -11},
                {5u, 1u, 0x8001u, 0u, 0u, 0, -11},
            };
            for (const Case &k : cases)
            {
                World world;
                const Fs222 s = seedFs222(world, k.slots, k.initDone);
                const uint32_t client = kData_FsClient_t202, send = kData_FsSend_t202, receive = kData_FsReceive_t202,
                               table = kData_FsNowaitTable_t202;
                for (uint32_t i = 0; i < 32u; ++i)
                    put32(table + 4u * i, static_cast<int>(i) == k.freeSlot ? 0xffffffffu : 0x1000u + i);
                const uint32_t fd = static_cast<uint32_t>(k.fd) & 0x1fu;
                const uint32_t entry = kData_FsIobTable_t202 + 16u * fd;
                put32(entry, 0x77u);
                put32(entry + 4u, k.flags);
                put32(receive, k.slots == 0u ? k.reply : 0x55u);
                const bool opens = k.want != -9;
                const bool noWait = (k.flags & 0x8000u) != 0u;
                const uint32_t frame = kSp - 0xc0u;
                int request = 0;
                std::vector<Step222> steps;
                if (opens && k.slots != 0u)
                    steps.push_back({[&] { return static_cast<int>(get32(client + 8u)); }, [&] {
                                         request = sentSema222();
                                         const uint32_t id = static_cast<uint32_t>(request);
                                         GA2T_CHECK(get32(kPackets + 0x20u) == 0x16u);
                                         GA2T_CHECK(get32(kPackets + 0x24u) == 0x20u);
                                         GA2T_CHECK(get32(kPackets + 0x28u) == receive && get32(kPackets + 0x2cu) == 4u);
                                         const uint32_t sent = noWait && k.freeSlot >= 0 ? 0u - id : id;
                                         GA2T_CHECK(get32(send) == sent && get32(send + 4u) == frame + 0x30u);
                                         GA2T_CHECK(get32(send + 8u) == 8u && get32(send + 0xcu) == 0x77u);
                                         GA2T_CHECK(get64(send + 0x10u) == 0xfffffffffffffff0ull);
                                         GA2T_CHECK(get32(send + 0x18u) == 2u && get32(send + 0x1cu) == fd);
                                         const auto *sema = world.runtime.eeScheduler().semaphore(request);
                                         GA2T_CHECK(sema && sema->maxCount == 1 && sema->count == 0 &&
                                                    sema->option == kData_Str_Lseek64Sema_t222);
                                         put32(receive, k.reply);
                                         freePackets();
                                     }});
                if (opens && !noWait && k.reply != 0u)
                    steps.push_back({[&] { return request; },
                                     [&] { put64(frame + 0x30u, static_cast<uint64_t>(kPosition)); }});
                int64_t result = 1234;
                const int acted = run222(
                    world,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int64_t>(::t169test::enter<&sceLseek64>(
                            kAddr_sceLseek64, c, rt, {k.fd, 0xfffffffffffffff0ull, 2u}));
                    },
                    steps);
                GA2T_CHECK(acted == static_cast<int>(steps.size()));
                GA2T_CHECK(result == k.want);
                GA2T_CHECK(world.count(s.iob) == 1 && world.count(s.fio) == 1 && world.count(s.noWait) == 1);
                if (!opens)
                    GA2T_CHECK(get32(send) == 0x5a5a5a5au);
                for (uint32_t i = 0; i < 32u; ++i)
                {
                    const bool kept = opens && noWait && static_cast<int>(i) == k.freeSlot;
                    if (!kept)
                        GA2T_CHECK(get32(table + 4u * i) ==
                                   (static_cast<int>(i) == k.freeSlot ? 0xffffffffu : 0x1000u + i));
                }
            }
        }

        // ------------------------------------------------------------------------------------------------- C05918
        void renameCases()
        {
            constexpr uint32_t kFrom = 0x00640000u, kTo = 0x00641000u;
            const struct
            {
                uint32_t fromLength, toLength, slots, reply;
                int32_t want;
            } cases[]{{3u, 5u, 4u, 1u, 0x77},   {0u, 0u, 4u, 1u, 0x77},  {0x3ffu, 0x400u, 4u, 1u, 0x77},
                      {0x500u, 2u, 4u, 1u, 0x77}, {3u, 5u, 4u, 0u, -11}};
            for (const auto &k : cases)
            {
                World world;
                const Fs222 s = seedFs222(world, k.slots, 1u);
                const uint32_t client = kData_FsClient_t202, send = kData_FsSend_t202, receive = kData_FsReceive_t202;
                std::memset(mem(kFrom), 0, 0x2000u);
                std::memset(mem(kFrom), 'f', k.fromLength);
                std::memset(mem(kTo), 't', k.toLength);
                put32(receive, k.slots == 0u ? k.reply : 0x55u);
                const uint32_t frame = kSp - 0xc0u;
                int request = 0;
                std::vector<Step222> steps;
                if (k.slots != 0u)
                    steps.push_back({[&] { return static_cast<int>(get32(client + 8u)); }, [&] {
                                         request = sentSema222();
                                         GA2T_CHECK(get32(kPackets + 0x20u) == 0x11u);
                                         GA2T_CHECK(get32(kPackets + 0x24u) == 0x80cu);
                                         GA2T_CHECK(get32(kPackets + 0x28u) == receive && get32(kPackets + 0x2cu) == 4u);
                                         GA2T_CHECK(get32(send + 4u) == frame + 0x30u && get32(send + 8u) == 4u);
                                         const auto *sema = world.runtime.eeScheduler().semaphore(request);
                                         GA2T_CHECK(sema && sema->option == kData_Str_RenameSema_t222);
                                         const auto copied = [&](uint32_t at, char fill, uint32_t length) {
                                             const uint32_t kept = length < 0x400u ? length : 0x3ffu;
                                             for (uint32_t i = 0; i < kept; ++i)
                                                 GA2T_CHECK(*mem(at + i) == static_cast<uint8_t>(fill));
                                             GA2T_CHECK(*mem(at + kept) == 0u);
                                             if (kept + 1u < 0x400u)
                                                 GA2T_CHECK(*mem(at + kept + 1u) == 0x5au);
                                         };
                                         copied(send + 0xcu, 'f', k.fromLength);
                                         copied(send + 0x40cu, 't', k.toLength);
                                         put32(receive, k.reply);
                                         freePackets();
                                     }});
                if (k.slots != 0u && k.reply != 0u)
                    steps.push_back({[&] { return request; }, [&] { put32(frame + 0x30u, 0x77u); }});
                int32_t result = 1234;
                const int acted = run222(
                    world,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(
                            ::t169test::enter<&sceRename>(kAddr_sceRename, c, rt, {kFrom, kTo}));
                    },
                    steps);
                GA2T_CHECK(acted == static_cast<int>(steps.size()));
                GA2T_CHECK(result == k.want);
                GA2T_CHECK(world.count(s.fio) == 1);
            }
        }

        // ------------------------------------------------------------------------------------------------- C05942
        void stopModuleCases()
        {
            constexpr uint32_t kArgs = 0x00630000u, kResult = 0x00632000u;
            constexpr uint32_t kNone = 0xffffffffu;
            const struct
            {
                int64_t length;
                uint32_t args, slots;
                bool mixed;
            } cases[]{{5, 0u, 4u, false},     {0xfc, 0u, 4u, false},  {0xfd, 0u, 4u, false}, {0x200, 1u, 4u, false},
                      {0x100000000ll, 2u, 4u, false}, {7, kNone, 4u, false}, {5, 0u, 0u, false}, {5, 0u, 4u, true}};
            for (const auto &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                seedPackets(k.slots);
                const uint32_t client = kData_Sif_ClientLf_t190, block = kData_Buf_LfReceive_t190;
                seedClient(client);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_Word_LfBound_t190, 0u);
                put32(kData_Word_834068, k.mixed ? 1u : 0u);
                put32(kData_Word_2d2518, k.mixed ? 2u : 0u);
                put32(kData_Word_2d25dc, 0x00612000u);
                put32(0x00612000u, k.mixed ? 3u : 0u);
                std::memset(mem(block), 0xaa, 0x200u);
                for (uint32_t i = 0; i < 0x200u; ++i)
                    *mem(kArgs + i) = static_cast<uint8_t>(1u + i % 250u);
                put32(kResult, 0x5555u);
                const uint32_t args = k.args == kNone ? 0u : kArgs + k.args;
                const bool sent = !k.mixed && k.slots != 0u;
                std::vector<Step222> steps;
                if (sent)
                    steps.push_back({[&] { return static_cast<int>(get32(client + 8u)); }, [&] {
                                         GA2T_CHECK(get32(kPackets + 0x20u) == 7u);
                                         GA2T_CHECK(get32(kPackets + 0x24u) == 0x200u &&
                                                    get32(kPackets + 0x28u) == block && get32(kPackets + 0x2cu) == 8u);
                                         const bool cut = args != 0u && k.length >= 0xfd;
                                         const uint32_t length =
                                             args == 0u ? 0u : cut ? 0xfcu : static_cast<uint32_t>(k.length);
                                         GA2T_CHECK(get32(block) == 0x123u && get32(block + 4u) == length);
                                         GA2T_CHECK(length == 0u || std::memcmp(mem(block + 0x104u), mem(args), length) == 0);
                                         if (length < 0xfcu) // past 0xfc the client record starts
                                             GA2T_CHECK(*mem(block + 0x104u + length) == 0xaau);
                                         put32(block, 0x31u);
                                         put32(block + 4u, 0x62u);
                                         freePackets();
                                     }});
                int32_t result = 1234;
                const int acted = run222(
                    world,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(::t169test::enter<&sceSifStopModule>(
                            kAddr_sceSifStopModule, c, rt, {0x123u, static_cast<uint64_t>(k.length), args, kResult}));
                    },
                    steps);
                GA2T_CHECK(acted == static_cast<int>(steps.size()));
                GA2T_CHECK(result == (k.mixed ? -65540 : sent ? 0x31 : -65537));
                GA2T_CHECK(get32(kResult) == (sent ? 0x62u : 0x5555u));
            }
        }

        // ------------------------------------------------------------------------------------------------- C05214
        void diskReadyCases()
        {
            struct Case
            {
                uint64_t mode;
                int count;       // of the command semaphore
                uint32_t slots;
                bool bind;       // not bound yet: the first bind finds the server
                int32_t want;
            };
            const Case cases[] = {{0u, 0, 4u, false, 6},  {8u, 0, 4u, false, -1}, {0u, 1, 0u, false, 6},
                                  {8u, 1, 0u, false, -1}, {0u, 1, 4u, false, 2},  {8u, 1, 4u, true, 2}};
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                seedPackets(k.slots);
                const uint32_t client = kData_Sif_ClientCdReady_t192, send = kData_Buf_CdReadySend_t192,
                               answer = kData_Buf_CdDiskReceive_t222;
                seedClient(client);
                const int ncmd = world.semaphore(1), scmd = world.semaphore(1), command = world.semaphore(k.count);
                put32(kData_Word_CdNcmdSema_t107, static_cast<uint32_t>(ncmd));
                put32(kData_Word_CdScmdSema_t107, static_cast<uint32_t>(scmd));
                put32(kData_Word_CdRcmdSema_t107, static_cast<uint32_t>(command));
                put32(kData_Word_CdDebug_t192, 0u);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_Word_CdReadyBound_t192, k.bind ? 0xffffffffu : 0u);
                put32(kData_Word_CdReadyFlag_t192, 7u);
                if (k.bind)
                    put32(client + 0x24u, 0u);
                const bool calls = k.count != 0 && k.slots != 0u;
                std::vector<Step222> steps;
                if (calls && k.bind)
                    steps.push_back({[&] { return static_cast<int>(get32(client + 8u)); }, [&] {
                                         put32(client + 0x24u, 0x1234u);
                                         freePackets();
                                     }});
                if (calls)
                    steps.push_back({[&] { return static_cast<int>(get32(client + 8u)); }, [&] {
                                         GA2T_CHECK(get32(kPackets + 0x20u) == 0u && get32(kPackets + 0x24u) == 4u);
                                         GA2T_CHECK(get32(kPackets + 0x28u) == answer && get32(kPackets + 0x2cu) == 4u);
                                         GA2T_CHECK(get32(send) == k.mode);
                                         put32(answer, 2u);
                                         freePackets();
                                     }});
                int32_t result = 1234;
                const int acted = run222(
                    world,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(
                            ::t169test::enter<&sceCdDiskReady>(kAddr_sceCdDiskReady, c, rt, {k.mode}));
                    },
                    steps);
                GA2T_CHECK(acted == static_cast<int>(steps.size()));
                GA2T_CHECK(result == k.want);
                GA2T_CHECK(world.count(command) == (k.count != 0 ? 1 : 0));
                GA2T_CHECK(get32(kData_Word_CdReadyFlag_t192) == (k.count != 0 ? 0u : 7u));
                if (calls)
                    GA2T_CHECK(get32(kData_Word_CdReadyBound_t192) == 0u);
            }
        }

        // ------------------------------------------------------------------------------------------------- C05199
        std::vector<uint64_t> &called222()
        {
            static std::vector<uint64_t> seen;
            return seen;
        }
        void callback222(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            called222().push_back(get(*ctx, 4u));
            called222().push_back(get(*ctx, 28u));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void callbackThreadCases()
        {
            constexpr uint32_t kCallback = 0x002bfd80u, kGp = 0x00501230u;
            World world;
            seedPrinter(world.runtime);
            world.runtime.registerFunction(kCallback, &callback222);
            called222().clear();
            const int sema = world.semaphore(0);
            put32(kData_Word_CdCallbackSema_t222, static_cast<uint32_t>(sema));
            put32(kData_Word_CdCallbackThread_t222, 5u);
            put32(kData_Word_CdDebug_t192, 0u);
            put32(kData_Ptr_CdCallback_t222, kCallback);
            put32(kData_Word_CdCallbackArg_t222, 0x80001234u);
            put32(kData_Word_CdCallbackGp_t222, kGp);
            put32(kData_Word_CdCallbackStarted_t222, 9u);
            put32(kData_Word_CdCallbackExit_t222, 9u);
            put32(kData_Word_CdCallbackBusy_t222, 1u);
            putText(kData_Str_CdCallback_t222, "%d,%d|");
            const auto id = [&] { return sema; };
            const std::vector<Step222> steps{
                {id, [&] {}}, // the function runs
                {id,
                 [&] {
                     GA2T_CHECK(get32(kData_Word_CdCallbackBusy_t222) == 0u);
                     put32(kData_Word_CdCallbackArg_t222, 0u); // no argument: not called
                     put32(kData_Word_CdCallbackBusy_t222, 1u);
                 }},
                {id,
                 [&] {
                     GA2T_CHECK(get32(kData_Word_CdCallbackBusy_t222) == 0u);
                     put32(kData_Ptr_CdCallback_t222, 0u); // no function
                     put32(kData_Word_CdCallbackArg_t222, 7u);
                     put32(kData_Word_CdDebug_t192, 1u);
                 }},
                {id, [&] { put32(kData_Word_CdCallbackThread_t222, 0xffffffffu); }}};
            const int acted = run222(
                world,
                [&](R5900Context &c, PS2Runtime &rt) {
                    (void)::t169test::enter<&Sce_CdCallbackThread_C05199>(kAddr_Sce_CdCallbackThread_C05199, c, rt, {});
                },
                steps, true);
            GA2T_CHECK(acted == 4);
            GA2T_CHECK(called222() == (std::vector<uint64_t>{sx222t(0x80001234u), kGp}));
            GA2T_CHECK(printed() == "0,7|");
            GA2T_CHECK(get32(kData_Word_CdCallbackThread_t222) == 0u && get32(kData_Word_CdCallbackStarted_t222) == 0u &&
                       get32(kData_Word_CdCallbackExit_t222) == 0u);
        }

        // ------------------------------------------------------------------------------------------------- C05325
        void pictureCases()
        {
            constexpr uint32_t kDec = 0x00641000u, kCtrl = 0x10002010u, kCmd = 0x10002000u;
            for (const bool composite : {false, true})
                for (const uint32_t structure : {0u, 3u})
                {
                    std::vector<uint32_t> bits{4u, 4u, 4u, 4u, 2u, 2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u};
                    std::vector<uint32_t> values{3u, 5u, 9u, 12u, 2u, 1u, 1u, 0u, 1u, 1u, 0u, 1u, 1u, 1u, 0u,
                                                 composite ? 1u : 0u};
                    values[15] = composite ? 1u : 0u;
                    if (composite)
                    {
                        const uint32_t more[]{1u, 3u, 1u, 7u, 8u};
                        const uint32_t given[]{1u, 5u, 0u, 0x55u, 0xa5u};
                        bits.insert(bits.end(), more, more + 5);
                        values.insert(values.end(), given, given + 5);
                    }
                    std::vector<Effect> script;
                    uint32_t control = 0x00530000u;
                    const auto rmw = [&](uint32_t mask, uint32_t set) {
                        const uint32_t next = (control & mask) | set;
                        append(script, {L(kCtrl, control), S(kCtrl, next)});
                        control = next;
                    };
                    for (uint32_t i = 0; i < bits.size(); ++i)
                    {
                        const uint32_t after = i + 1u < bits.size() ? values[i + 1u] << (32u - bits[i + 1u]) : 0u;
                        Effect wide = L(kCmd, after);
                        wide.bytes = 8u;
                        append(script, {L(kCtrl, 0u), S(kCmd, 0x40000000u | bits[i]), wide});
                        if (i == 4u)
                            rmw(0xfffcffffu, values[4] << 16u);
                        if (i == 9u)
                            rmw(0xffbfffffu, values[9] << 22u);
                        if (i == 10u)
                            rmw(0xffdfffffu, values[10] << 21u);
                        if (i == 11u)
                            rmw(0xffefffffu, values[11] << 20u);
                    }
                World world;
                    std::memset(mem(kDec), 0, 0x1000u);
                    put32(kDec + 0x848u, values[0] << 28u);
                    put32(kDec + 0x84cu, 0x20u);
                    put32(kDec + 0xe8u, structure);
                    int32_t result = -5;
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        GA2T_CHECK(world.replay(script, [&] {
                            result = static_cast<int32_t>(::t169test::enter<&_pictureCodingExtension>(
                                kAddr__pictureCodingExtension, c, rt, {kDec}));
                        }));
                    });
                    GA2T_CHECK(result == (composite ? static_cast<int32_t>(values.back()) : 0));
                    for (uint32_t i = 0; i < 4u; ++i)
                        GA2T_CHECK(get32(kDec + 0x174u + 4u * i) == values[i]);
                    GA2T_CHECK(get32(kDec + 0x184u) == values[5]);
                    GA2T_CHECK(get32(kDec + 0xe8u) == (structure == 0u ? values[5] : structure));
                    for (uint32_t i = 0; i < 3u; ++i)
                        GA2T_CHECK(get32(kDec + 0x188u + 4u * i) == values[6u + i]);
                    GA2T_CHECK(get32(kDec + 0x194u) == values[12]);
                    GA2T_CHECK(get32(kDec + 0x198u) == values[14]);
                }
        }
    }

    int runW222Sdk()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        lseekCases();
        renameCases();
        stopModuleCases();
        diskReadyCases();
        callbackThreadCases();
        pictureCases();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW222Sdk);
}
GA2_END_DISC_NS
