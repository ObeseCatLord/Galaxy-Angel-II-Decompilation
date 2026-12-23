// t224: sceMkdir, sceGetstat and sceSync: the request block, the semaphore, the packet and the two ways the call fails.
// The model is the request test of t219; frame sizes, offsets and function numbers follow the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t224.h"
#include "ga2/data_addr_wave_t83.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <chrono>
#include <condition_variable>
#include <cstring>
#include <functional>
#include <mutex>
#include <string>
#include <thread>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace io224
    {
        using namespace t194test;

        constexpr uint32_t kName = 0x00a00000u, kStatus = 0x00a01000u, kWords = 0x00a03000u, kResult = 0x77u;

        void seedFiles(World &world)
        {
            seedPrinter(world.runtime);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_FsSema_t107, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioIobSema_t201, static_cast<uint32_t>(world.semaphore(1)));
            std::memset(mem(kWords), 0, 0x40u);
            put32(kData_Word_833ba8_t83, 1u);
            put32(kData_Word_2d2518_t83, 2u);
            put32(kData_Ptr_2d25d0_t83, kWords);
            put32(kWords, 3u);
            put32(kData_Word_FioInit_t201, 1u);
        }

        void letters(uint32_t at, uint32_t count)
        {
            for (uint32_t i = 0; i < count; ++i)
                *mem(at + i) = static_cast<uint8_t>('a' + i % 26u);
            *mem(at + count) = 0u;
        }

        // reply 1: the IOP takes the request; 0: it refuses. 2 and 3: the RPC itself cannot be sent. sceFsSifCallRpc then
        // tries 101 times and returns 1, which these callers (bgez) take for success: they read the reply word as it
        // stands, 0 in case 2 (-11) and nonzero in case 3 (they wait for the result all the same).
        // False when a check failed: the caller then stops, so that a broken request does not wait out every case.
        bool request(uint32_t reply, uint32_t frameSize, uint32_t function, uint32_t sendSize, uint32_t semaName,
                     const std::function<void()> &seed, const std::function<int32_t()> &call,
                     const std::function<void(uint32_t)> &words)
        {
            const int failedBefore = ::ga2test::counters().failures;
            const bool unsendable = reply >= 2u, taken = reply == 1u || reply == 3u;
            World world;
            seedFiles(world);
            seedPackets(unsendable ? 0u : 4u);
            const uint32_t client = kData_FsClient_t202, send = kData_FsSend_t202, receive = kData_FsReceive_t202;
            seedClient(client);
            put32(kData_FsInitDone_t202, 1u);
            std::memset(mem(send), 0x5a, 0x500u);
            put32(receive, reply == 2u ? 0u : 0x55u);
            seed();
            const uint32_t frame = kSp - frameSize;
            int asked = 0, acted = 0;
            int32_t result = 1234;
            // shorter than World::run's own watchdog: a case takes milliseconds
            std::mutex mutex;
            std::condition_variable ended;
            bool over = false, late = false;
            std::thread limit([&] {
                std::unique_lock lock(mutex);
                if (!ended.wait_for(lock, std::chrono::seconds(5), [&] { return over; }))
                {
                    late = true;
                    world.runtime.eeScheduler().requestStop();
                }
            });
            world.run(
                [&](R5900Context &c, PS2Runtime &) {
#ifdef runNative
                    ::origcheck::readOnlyData();
#endif
                    ::ga2::g_env.ctx = &c;
                    set(c, 29u, kSp);
                    if (unsendable) // interrupts off: DelayThread returns at once between the tries
                        c.cop0_status &= ~0x10000u;
                    result = call();
                },
                [&](R5900Context &c, PS2Runtime &rt) {
                    if (reply == 3u)
                    {
                        const int id = static_cast<int>(get32(send));
                        if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                            return;
                        asked = id;
                        words(send);
                        put32(frame + 0x30u, kResult);
                        ::ga2::g_env.ctx = &c;
                        (void)SignalSema(static_cast<uint64_t>(id));
                        return;
                    }
                    while (!unsendable && acted < (reply == 1u ? 2 : 1))
                    {
                        const int id = acted == 0 ? static_cast<int>(get32(client + 8u)) : asked;
                        if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                            return;
                        if (acted == 0)
                        {
                            asked = static_cast<int>(get32(send));
                            GA2T_CHECK(get32(send + 4u) == frame + 0x30u && get32(send + 8u) == 4u);
                            GA2T_CHECK(get32(kPackets + 0x20u) == function && get32(kPackets + 0x24u) == sendSize);
                            GA2T_CHECK(get32(kPackets + 0x28u) == receive && get32(kPackets + 0x2cu) == 4u);
                            const auto *made = rt.eeScheduler().semaphore(asked);
                            GA2T_CHECK(made && made->maxCount == 1 && made->count == 0 && made->option == semaName);
                            words(send);
                            put32(receive, 1u);
                            if (reply == 0u)
                                put32(receive, 0u);
                            freePackets();
                        }
                        else
                            put32(frame + 0x30u, kResult);
                        ++acted;
                        ::ga2::g_env.ctx = &c;
                        (void)SignalSema(static_cast<uint64_t>(id));
                    }
                },
                2);
            {
                std::lock_guard lock(mutex);
                over = true;
            }
            ended.notify_all();
            limit.join();
            GA2T_CHECK(!late);
            GA2T_CHECK(result == (taken ? static_cast<int32_t>(kResult) : -11));
            if (reply == 2u)
            {
                asked = static_cast<int>(get32(send));
                words(send);
            }
            GA2T_CHECK(asked > 0 && world.runtime.eeScheduler().semaphore(asked) == nullptr);
            GA2T_CHECK(world.count(static_cast<int>(get32(kData_Word_FsSema_t107))) == 1);
            return ::ga2test::counters().failures == failedBefore;
        }

        void cases()
        {
            const gptr<const char> name(kName);
            // the name keeps at most 0x3ff characters; the request is the name's length + 0x11 bytes
            for (const uint32_t reply : {1u, 0u, 2u, 3u})
                for (const uint32_t length : {0u, 5u, 0x3ffu, 0x400u, 0x450u})
                {
                    const uint32_t kept = length < 0x3ffu ? length : 0x3ffu;
                    const auto seed = [length] { letters(kName, length); };
                    const auto named = [kept](uint32_t send, uint32_t argument) {
                        GA2T_CHECK(std::memcmp(mem(send + 0x10u), mem(kName), kept) == 0);
                        GA2T_CHECK(*mem(send + 0x10u + kept) == 0u && *mem(send + 0x11u + kept) == 0x5au);
                        GA2T_CHECK(get32(send + 0xcu) == argument);
                    };
                    if (!request(
                        reply, 0xd0u, 7u, kept + 0x11u, kData_Str_SceMkdirSema_t224, seed,
                        [&] { return sceMkdir(name, -5); },
                        [&](uint32_t send) { named(send, 0xfffffffbu); }))
                        return;
                    if (!request(
                        reply, 0xd0u, 0xcu, kept + 0x11u, kData_Str_SceGetstatSema_t224, seed,
                        [&] { return sceGetstat(name, gptr<void>(kStatus)); },
                        [&](uint32_t send) { named(send, kStatus); }))
                        return;
                    if (!request(
                        reply, 0xc0u, 0x13u, 0x414u, kData_Str_SceSyncSema_t224, seed,
                        [&] { return sceSync(name, -3); },
                        [&](uint32_t send) {
                            GA2T_CHECK(std::memcmp(mem(send + 0x14u), mem(kName), kept) == 0);
                            GA2T_CHECK(*mem(send + 0x14u + kept) == 0u);
                            GA2T_CHECK(get32(send + 0x10u) == 0xfffffffdu);
                        }))
                        return;
                }
        }
    }

    int runW224Io()
    {
        const int before = ::ga2test::counters().failures;
        io224::cases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW224Io);
} // namespace tests
GA2_END_DISC_NS
