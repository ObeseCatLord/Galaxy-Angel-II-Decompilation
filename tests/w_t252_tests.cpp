// t252: synthetic kernel, file service, MPEG and module wrapper cases.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t21.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t83.h"
#include "w_t185_support.h"
#include "w_t194_support.h"
#include "w_t115_support.h"
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <functional>
#include <mutex>
#include <thread>
#include <type_traits>
GA2_BEGIN_DISC_NS
namespace tests {
namespace io252 {
using ::ga2::gptr;
using namespace t194test;
constexpr uint32_t kName = 0x00a00000u, kWords = 0x00a03000u, kResult = 0x77u;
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


template <auto Fn>
void fileCase(uint32_t entry, uint32_t command, unsigned length, uint32_t reply)
{
    const auto seed = [=] {
        for (unsigned i = 0; i < length; ++i) *mem(kName + i) = static_cast<uint8_t>('a' + i % 26);
        *mem(kName + length) = 0;
    };
    const auto call = [=]() -> int32_t {
        return static_cast<int32_t>(::t169test::enter<Fn>(entry, *::ga2::g_env.ctx, *::ga2::g_env.runtime, {kName}));
    };
    const auto words = [=](uint32_t send) {
        const uint32_t kept = length < 0x3ffu ? length : 0x3ffu;
        GA2T_CHECK(std::memcmp(mem(send + 0xcu), mem(kName), kept) == 0);
        GA2T_CHECK(*mem(send + 0xcu + kept) == 0u);
    };
    (void)request(reply, 0xe0u, command, (length < 0x3ffu ? length : 0x3ffu) + 0xdu,
                  kData_Str_CodeSema_t200, seed, call, words);
}
int runW252Files()
{
    const int before = ::ga2test::counters().failures;
    for (uint32_t reply : {0u, 1u})
        for (unsigned len : {0u, 5u, 0x400u}) {
            fileCase<&sceRemove>(kAddr_sceRemove, 6u, len, reply);
            fileCase<&sceRmdir>(kAddr_sceRmdir, 8u, len, reply);
            fileCase<&sceDelDrv>(kAddr_sceDelDrv, 16u, len, reply);
            fileCase<&sceUmount>(kAddr_sceUmount, 18u, len, reply);
            fileCase<&Sce_FileCode15_C05922>(kAddr_Sce_FileCode15_C05922, 21u, len, reply);
        }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW252Files);
}
namespace {
using namespace ::t115test;
int runW252Kernel()
{
    const int before = counters().failures;
    PS2Runtime runtime;
    const bool ok = runtime.memory().initialize();
    GA2T_CHECK(ok);
    if (!ok) return counters().failures - before;
    auto *ram = runtime.memory().getRDRAM();
    R5900Context initial{};
    auto &scheduler = runtime.eeScheduler();
    scheduler.reset(ram, initial);
    scheduler.bindMainContextForSyscall(initial, ram);
    auto *ctx = scheduler.currentContext();
    GA2T_CHECK(ctx != nullptr);
    if (!ctx) return counters().failures - before;
    const auto old = ::ga2::g_env;
    auto *oldArena = ::ga2::g_arena;
    ::ga2::g_arena = ram;
    ::ga2::g_env.ctx = ctx;
    ::ga2::g_env.rdram = ram;
    ::ga2::g_env.runtime = &runtime;
    // An unregistered override returns -1 and identifies the syscall without changing interrupt state.
    const auto check = [&](auto target, uint32_t entry, int number) {
        runtime.setEeSyscallOverride(ram, number, 0x00180000u);
        for (uint64_t cause : {0ull, 7ull, 0x8123456789abcdefull}) {
            const int32_t result = static_cast<int32_t>(
                ::t169test::enter<decltype(target)::value>(entry, *ctx, runtime, {cause}));
            GA2T_CHECK(get(*ctx, 3u) == static_cast<uint64_t>(static_cast<int64_t>(number)));
            GA2T_CHECK(get(*ctx, 4u) == cause);
            GA2T_CHECK(get64(::t169test::kSp - 0x10u) == ::t169test::kReturnTo);
            GA2T_CHECK(result == -1);
        }
        runtime.setEeSyscallOverride(ram, number, 0u);
    };
    using Handler = int32_t (*)(uint64_t);
    check(std::integral_constant<Handler, &iEnableIntc>{}, kAddr_iEnableIntc, -26);
    check(std::integral_constant<Handler, &iDisableIntc>{}, kAddr_iDisableIntc, -27);
    check(std::integral_constant<Handler, &iEnableDmac>{}, kAddr_iEnableDmac, -28);
    check(std::integral_constant<Handler, &iDisableDmac>{}, kAddr_iDisableDmac, -29);
    ::ga2::g_arena = oldArena;
    ::ga2::g_env = old;
    return counters().failures - before;
}
int runW252Mpeg()
{
    const int before = counters().failures;
    constexpr uint32_t obj=0x00900000u, owner=0x00910000u, table=0x00911000u;
    constexpr uint32_t messages[] = {0x2ee960u,0x30c100u,0x2f0600u,0x31a970u,0x30d590u};
    for (bool guest : {false, true}) {
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) break;
        env.prepare();
        put32(obj + 0x868u, owner);
        put32(obj + 0xcu, 1u);
        put32(owner + 0x40u, table);
        put32(table + 0xcu, stubAddress(0));
        put32(table + 0x10u, 0x1234u);
        put32(table + 0x14u, 0x123450u);
        stubs().results[0] = {0x12345678u};
        const auto result = invoke<&Sce_MpegUnknownExtension_C05324>(env, guest,
            kAddr_Sce_MpegUnknownExtension_C05324, uint64_t(obj), 0ull, 2ull, 3ull, 4ull, 5ull, 6ull, 7ull);
        GA2T_CHECK(result == 0x12345678u);
        GA2T_CHECK(stubs().seen.size() == 1u);
        GA2T_CHECK(get32(kStack - 0x20u) == 0u);
        GA2T_CHECK(get32(kStack - 0x20u + 4u) == messages[GA2_DISC]);
    }
    return counters().failures - before;
}
// A bound loader RPC with one synthetic reply. The first reply word is the return value; the second
// is written through the wrapper's result pointer (a stack word for the three-argument form).
void moduleReply(bool withResult)
{
    using namespace t194test;
    constexpr uint32_t entries = 0x00610000u, command = 0x00030000u, server = 0x00020000u;
    constexpr uint32_t resultWord = 0x00930000u;
    World world;
    seedPrinter(world.runtime);
    put32(kData_Word_SifRpcInitialized_t187, 1u);
    put32(kData_Word_LfBound_t190, 0u);
    put32(kData_Word_834068, 0u);
    put32(kData_Word_2d2518, 0u);
    put32(kData_Word_2d25dc, 0x00920000u);
    put32(0x00920000u, 0u);
    put32(resultWord, 0x5555u);
    const uint32_t client = kData_Sif_ClientLf_t190, block = kData_Buf_LfReceive_t190;
    const uint32_t table = kData_Obj_SifRpcPackets_t175;
    std::memset(mem(entries), 0, 0x400u);
    put32(table, 7u); put32(table + 4u, entries); put32(table + 8u, 4u);
    put32(kData_Word_SifCmdData_t157, command);
    std::memset(mem(client), 0, 0x40u);
    put32(client + 0x14u, server); put32(client + 0x24u, 0x11223344u);
    bool served = false;
    int32_t result = 1234;
    world.run([&](R5900Context &c, PS2Runtime &rt) {
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        if (withResult)
            result = static_cast<int32_t>(::t169test::enter<&Sce_LoadModuleBufferResult_C05947>(
                kAddr_Sce_LoadModuleBufferResult_C05947, c, rt, {0x123400u, 0u, 0u, resultWord}));
        else
            result = static_cast<int32_t>(::t169test::enter<&sceSifLoadModuleBuffer>(
                kAddr_sceSifLoadModuleBuffer, c, rt, {0x123400u, 0u, 0u}));
    }, [&](R5900Context &c, PS2Runtime &rt) {
        const int id = static_cast<int>(get32(client + 8u));
        if (served || !rt.eeScheduler().semaphore(id) || world.waiters(id) != 1u)
            return;
        GA2T_CHECK(get32(entries + 0x20u) == 6u);
        GA2T_CHECK(get32(entries + 0x24u) == 0x200u && get32(entries + 0x28u) == block);
        GA2T_CHECK(get32(block) == 0x123400u && get32(block + 4u) == 0u);
        put32(block, 0x31u); put32(block + 4u, 0x62u);
        served = true;
        ::ga2::g_env.ctx = &c;
        (void)SignalSema(static_cast<uint64_t>(id));
    }, 2);
    GA2T_CHECK(served && result == 0x31);
    GA2T_CHECK(get32(withResult ? resultWord : ::t169test::kSp - 0x20u) == 0x62u);
    if (!withResult) GA2T_CHECK(get32(resultWord) == 0x5555u);
}
int runW252Modules()
{
    const int before = counters().failures;
    moduleReply(false);
    moduleReply(true);
    for (bool guest : {false, true}) for (bool withResult : {false, true}) {
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) break;
        env.prepare();
        // Bound client and three unequal state words force the early -65540 path.
        put32(kData_Word_LfBound_t190, 0u);
        put32(kData_Word_834068, 1u);
        put32(kData_Word_2d2518, 2u);
        put32(kData_Word_2d25dc, 0x00920000u);
        put32(0x00920000u, 3u);
        put32(0x00930000u, 0x5555u);
        uint64_t result;
        if (withResult)
            result = invoke<&Sce_LoadModuleBufferResult_C05947>(env, guest, kAddr_Sce_LoadModuleBufferResult_C05947,
                       0x123400ull, 5ull, ::ga2::gptr<const void>(0x00940000u), ::ga2::gptr<int32_t>(0x00930000u));
        else
            result = invoke<&sceSifLoadModuleBuffer>(env, guest, kAddr_sceSifLoadModuleBuffer,
                       0x123400ull, 5ull, ::ga2::gptr<const void>(0x00940000u));
        GA2T_CHECK(static_cast<int32_t>(result) == -65540);
        GA2T_CHECK(get32(0x00930000u) == 0x5555u);
        GA2T_CHECK(get64(kStack - (withResult ? 0x10u : 0x20u) + (withResult ? 0u : 0x10u)) == kReturn);
    }
    return counters().failures - before;
}
}
GA2T_REGISTER(runW252Kernel);
GA2T_REGISTER(runW252Mpeg);
GA2T_REGISTER(runW252Modules);
}
GA2_END_DISC_NS
