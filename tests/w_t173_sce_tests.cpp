// t173: C05209, C05210, C05011, C05827.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t173.h"
#include "w_t173_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace w173;

    namespace
    {
        constexpr uint32_t kServer173 = 0x00c30000u;
        std::vector<uint32_t> g_formats173;

        void formatter173(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_formats173.push_back(static_cast<uint32_t>(get(*ctx, 7u)));
            set(*ctx, 2u, 0u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        // the client is busy when its word +4 equals the server's +0x18 and the server's +0x10 has bit 0
        void seedClient173(uint32_t client, bool busy)
        {
            put32(client, busy ? kServer173 : 0u);
            put32(client + 4u, 0x55u);
            put32(kServer173 + 0x18u, 0x55u);
            put32(kServer173 + 0x10u, 1u);
        }
    }

    // ---------------------------------------------------------------- C05209 / C05210 without a wait
    int runW173CdSyncNoWait()
    {
        const int before = counters().failures;
        installArena();
        installContext();
        const uint32_t n = kData_Obj_CdNCmdClient_t173, s = kData_Obj_CdSCmdClient_t173;
        put32(kData_Word_CdVerbose_t173, 0u);
        for (const bool word : {false, true})
            for (const bool client : {false, true})
            {
                put32(kData_Word_CdBusy_t173, word ? 0x80000000u : 0u);
                seedClient173(n, client);
                for (const uint64_t mode : {1ull, 2ull, 0x100000000ull, 0xffffffffffffffffull})
                    GA2T_CHECK(sceCdSync(mode) == ((word || client) ? 1 : 0));
            }
        for (const bool client : {false, true})
        {
            put32(kData_Word_CdBusy_t173, 1u); // not looked at
            seedClient173(s, client);
            for (const uint64_t mode : {1ull, 0x100000000ull, 0x80000000ull})
                GA2T_CHECK(sceCdSyncS(mode) == (client ? 1 : 0));
        }
        put32(kData_Word_CdBusy_t173, 0u);
        seedClient173(n, false);
        seedClient173(s, false);
        GA2T_CHECK(sceCdSync(0u) == 0 && sceCdSyncS(0u) == 0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173CdSyncNoWait);

    // ---------------------------------------------------------------- C05209 / C05210 waiting, with the message
    int runW173CdSyncWait()
    {
        const int before = counters().failures;
        enum Kind { kSyncWord, kSyncClient, kSyncS };
        for (const Kind kind : {kSyncWord, kSyncClient, kSyncS})
            for (const uint32_t verbose : {0u, 1u, 0x80000000u})
            {
                World173 world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return counters().failures - before;
                seedDelayThread(world.runtime);
                GA2T_CHECK(world.runtime.registerFunction(kAddr_Libc_DiagnosticFormatter_C05841, &formatter173));
                g_formats173.clear();
                const uint32_t client = kind == kSyncS ? kData_Obj_CdSCmdClient_t173 : kData_Obj_CdNCmdClient_t173;
                put32(kData_Word_CdVerbose_t173, verbose);
                put32(kData_Word_CdBusy_t173, kind == kSyncWord ? 1u : 0u);
                seedClient173(client, kind != kSyncWord);
                const int probe = world.semaphore(0);
                const int delay = probe + 1;
                bool done = false, wrote = false;
                uint64_t result = 99u;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        ctx.cop0_status |= 0x10001u;
                        result = kind == kSyncS ? enter<&sceCdSyncS>(kAddr_sceCdSyncS, ctx, rt, {0u})
                                                : enter<&sceCdSync>(kAddr_sceCdSync, ctx, rt, {0u});
                        done = true;
                        GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp173);
                    },
                    [&](R5900Context &, PS2Runtime &rt) {
                        wrote = true;
                        GA2T_CHECK(!done);
                        const auto *sema = rt.eeScheduler().semaphore(delay);
                        GA2T_CHECK(sema != nullptr && sema->waiters.size() == 1u);
                        put32(kData_Word_CdBusy_t173, 0u);
                        put32(client, 0u);
                        rt.eeScheduler().signalSemaphore(delay, false);
                    });
                GA2T_CHECK(done && wrote && result == 0u);
                const uint32_t message = kind == kSyncS ? kData_Str_CdSCmdWait_t173 : kData_Str_CdNCmdWait_t173;
                if (verbose == 1u)
                    GA2T_CHECK(g_formats173.size() == 1u && g_formats173[0] == message);
                else
                    GA2T_CHECK(g_formats173.empty());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173CdSyncWait);

    // ---------------------------------------------------------------- C05011
    int runW173InitIpuFeed()
    {
        const int before = counters().failures;
        const uint32_t state = kData_Obj_IpuFeed_t161;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kShift = 4u;
#else
        constexpr uint32_t kShift = 0u;
#endif
        struct Store
        {
            uint32_t offset, value;
        };
        const std::vector<Store> common{{0x0, 0},       {0x50, 0},      {0x54, 0},       {0x58, 0},      {0x5c, 0},
                                        {0x198, 0},     {0x19c, 1},     {0x1a0, 0x3fff}, {0x1a4, 0x3fff}, {0x1a8, 0},
                                        {0x1b0, 0},     {0x1b4, 0x4000}, {0x1b8, 0x2000}, {0x1bc, 4},    {0x1c0, 0x80},
                                        {0x1c4, 0x280}, {0x1c8, 0x1e0}, {0x1cc, 0x280},  {0x1d0, 0},     {0x1d4, 0x1c0},
                                        {0x1d8, 0}};
#if GA2_DISC_IS(EIGOU_1)
        const std::vector<Store> own{{0x60, 0}, {0x64, 1}, {0x68, 1}, {0x6c, 0}, {0x70, 0},
                                     {0x78, 0}, {0x7c, 0}, {0x80, 0}, {0x84, 0}, {0x88, 0}};
#else
        const std::vector<Store> own{{0x60, 1}, {0x64, 1}, {0x68, 0}, {0x6c, 0}, {0x74, 0},
                                     {0x78, 0}, {0x7c, 0}, {0x80, 0}, {0x84, 0}};
#endif
        for (const uint32_t previous : {0xffffffffu, 0x80000000u, 1u})
        {
            World173 world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            const bool creates = static_cast<int32_t>(previous) < 0;
            const int existing = world.semaphore(1);
            std::memset(mem(state), 0xaa, 0x200u);
            put32(kData_Word_IpuFeedSema_t161, creates ? previous : static_cast<uint32_t>(existing));
            std::vector<uint8_t> want(0x200u, 0xaa);
            const auto word = [&](uint32_t offset, uint32_t value) { std::memcpy(&want[offset], &value, 4u); };
            for (const Store &store : common)
                word(store.offset, store.value);
            for (const Store &store : own)
                word(store.offset, store.value);
            want[0x11c] = 0u;
            want[0x11d] = 0u;
            word(0x70u + kShift, 0u); // the feed end C05036 stores
            bool done = false;
            uint64_t result = 0u;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    result = enter<&Game_InitIpuFeed_C05011>(kAddr_Game_InitIpuFeed_C05011, ctx, rt, {});
                    done = true;
                    GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp173);
                },
                [](R5900Context &, PS2Runtime &) {});
            // the semaphore word lies in front of the state block; compare the rest
            const uint32_t sema = get32(kData_Word_IpuFeedSema_t161);
            GA2T_CHECK(done && std::memcmp(mem(state), want.data(), want.size()) == 0);
            GA2T_CHECK(creates ? sema != static_cast<uint32_t>(existing) : sema == static_cast<uint32_t>(existing));
            GA2T_CHECK(static_cast<uint32_t>(result) == sema);
            const auto *made = world.runtime.eeScheduler().semaphore(static_cast<int>(sema));
            GA2T_CHECK(made != nullptr && made->count == 1);
            if (creates && made != nullptr)
                GA2T_CHECK(made->maxCount == 1);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173InitIpuFeed);

    // ---------------------------------------------------------------- C05827
    int runW173StartThread()
    {
        const int before = counters().failures;
        constexpr uint32_t kStackBase = 0x00d00000u, kStackSize = 0x1000u, kContext = kStackBase + kStackSize - 0x2a0u;
        constexpr uint32_t kEntry = 0x002bfac0u;
        enum Case { kStarts, kIeClear, kEieClear, kUnknown, kRunning };
        for (const Case which : {kStarts, kIeClear, kEieClear, kUnknown, kRunning})
        {
            World173 world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            world.runtime.registerFunction(kEntry, [](uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = 0u; });
            std::memset(mem(kStackBase), 0xaa, kStackSize);
            constexpr uint32_t kWords[4] = {0x80000001u, 0x12345678u, 0xffffffffu, 0x7fffffffu};
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kContext + 0x1c0u + 0x10u * i, kWords[i]);
            const uint64_t arg = 0x1234567889abcdefull;
            bool done = false;
            uint64_t result = 0u;
            int made = 0;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    EeThreadCreateParams params{};
                    params.entry = kEntry;
                    params.stack = kStackBase;
                    params.stackSize = kStackSize;
                    params.priority = 3;
                    made = rt.eeScheduler().createThread(params);
                    ctx.cop0_status |= 0x10001u;
                    if (which == kIeClear)
                        ctx.cop0_status &= ~1u;
                    if (which == kEieClear)
                        ctx.cop0_status &= ~0x10000u;
                    const uint64_t id = which == kUnknown ? 999u
                                        : which == kRunning ? static_cast<uint64_t>(rt.eeScheduler().currentThreadId())
                                                            : static_cast<uint64_t>(made);
                    result = enter<&StartThread>(kAddr_StartThread, ctx, rt, {id, arg});
                    done = true;
                    GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp173);
                    // interrupts are as they were
                    GA2T_CHECK(((ctx.cop0_status & 0x10000u) != 0u) == (which != kEieClear));
                    const auto *thread = rt.eeScheduler().thread(made);
                    GA2T_CHECK(thread != nullptr && (thread->status == EeThreadStatus::Dormant) == (which != kStarts));
                },
                [](R5900Context &, PS2Runtime &) {});
            GA2T_CHECK(done);
            const int32_t value = static_cast<int32_t>(result);
            if (which == kStarts)
                GA2T_CHECK(value == 0); // _StartThread's own result, as the runtime's kernel call returns it
            else if (which == kUnknown)
                GA2T_CHECK(value < 0 && value != -1);
            else
                GA2T_CHECK(value == -1);
            if (which != kStarts)
            {
                GA2T_CHECK(get32(kContext) == 0xaaaaaaaau && get32(kContext + 0x40u) == 0xaaaaaaaau &&
                           get32(kContext + 0x1c4u) == 0xaaaaaaaau);
                continue;
            }
            bool cleared = true;
            for (uint32_t offset = 0u; offset < 0x1c0u; offset += 8u)
                cleared = cleared && (offset == 0x40u || get64(kContext + offset) == 0u);
            for (uint32_t offset = 0x200u; offset < 0x280u; offset += 8u)
                cleared = cleared && get64(kContext + offset) == 0u;
            GA2T_CHECK(cleared);
            GA2T_CHECK(get64(kContext + 0x40u) == 0xffffffff89abcdefull);
            const uint64_t wide[4] = {0xffffffff80000001ull, 0x12345678ull, 0xffffffffffffffffull, 0x7fffffffull};
            for (uint32_t i = 0; i < 4u; ++i)
                GA2T_CHECK(get64(kContext + 0x1c0u + 0x10u * i) == wide[i] && get64(kContext + 0x1c8u + 0x10u * i) == 0u);
            GA2T_CHECK(get32(kContext - 4u) == 0xaaaaaaaau && get32(kContext + 0x280u) == 0xaaaaaaaau);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173StartThread);
}
GA2_END_DISC_NS
