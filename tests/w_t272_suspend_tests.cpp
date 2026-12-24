// C05825: query the real scheduler, enqueue and signal, or suspend and resume a thread.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t94.h"
#include "test_support.h"
#include "runtime/ee_scheduler.h"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kStack = 0x01e00000u, kReturn = 0x00401230u;
        constexpr uint64_t kSaved = 0x7654321087654321ull, kHigh = 0xabcdef1200000000ull;
        uint64_t reg272s(const R5900Context &c, unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[n])); }
        void put272s(R5900Context &c, unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(c.r[n], v); }
        uint32_t read272s(uint8_t *ram, uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, ram + a, 4u);
            return v;
        }
        void write272s(uint8_t *ram, uint32_t a, uint32_t v) { std::memcpy(ram + a, &v, 4u); }
        struct Guard272s
        {
            ::ga2::Env env = ::ga2::g_env;
            uint8_t *arena = ::ga2::g_arena;
            ~Guard272s() { ::ga2::g_env = env; ::ga2::g_arena = arena; }
        };

        int runW272SuspendQueue()
        {
            const int before = ::ga2test::counters().failures;
            Guard272s guard;
            PS2Runtime rt;
            const bool ok = rt.memory().initialize();
            GA2T_CHECK(ok);
            if (!ok) return ::ga2test::counters().failures - before;
            uint8_t *ram = rt.memory().getRDRAM();
            R5900Context initial{};
            auto &s = rt.eeScheduler();
            s.reset(ram, initial);
            s.bindMainContextForSyscall(initial, ram);
            R5900Context &ctx = *s.currentContext();
            ::ga2::g_arena = ram;
            const int sema = s.createSemaphore(0, 3, 0u, 0u);
            GA2T_CHECK(sema > 0 && s.currentThreadId() == 1);
            write272s(ram, kData_Word_2d2524_t94, 1u);
            write272s(ram, kData_Word_8300a0_t94, static_cast<uint32_t>(sema));
            write272s(ram, kData_Word_8300ac_t94, 0x7ffu);
            std::memset(ram + kData_Buf_8300b0_t94, 0xa5, 0x402u);
            const auto call = [&](uint64_t id) {
                ctx.pc = kAddr_iSuspendThread;
                put272s(ctx, 4u, id);
                put272s(ctx, 16u, kSaved);
                put272s(ctx, 29u, kStack);
                put272s(ctx, 31u, kReturn);
                ::ga2::abi::callin<&iSuspendThread, 0u>(ram, &ctx, &rt);
                GA2T_CHECK(ctx.pc == kReturn && reg272s(ctx, 29u) == kStack);
                GA2T_CHECK(reg272s(ctx, 16u) == kSaved && reg272s(ctx, 31u) == kReturn);
                return static_cast<int64_t>(reg272s(ctx, 2u));
            };
            GA2T_CHECK(call(1u) == 1);
            GA2T_CHECK(reg272s(ctx, 3u) == static_cast<uint64_t>(int64_t{-0x43}));
            GA2T_CHECK(reg272s(ctx, 4u) == static_cast<uint32_t>(sema));
            GA2T_CHECK(reg272s(ctx, 5u) == kData_Buf_8300b0_t94 - 8u + 0x3feu);
            GA2T_CHECK(reg272s(ctx, 6u) == 0x3feu && reg272s(ctx, 7u) == 2u);
            GA2T_CHECK(read272s(ram, kData_Word_8300ac_t94) == 512u);
            GA2T_CHECK(ram[kData_Buf_8300b0_t94 + 1022u] == 2u && ram[kData_Buf_8300b0_t94 + 1023u] == 1u);
            GA2T_CHECK(ram[kData_Buf_8300b0_t94 + 1024u] == 0xa5u && s.semaphore(sema)->count == 1);
            GA2T_CHECK(call(1u) == 1);
            GA2T_CHECK(read272s(ram, kData_Word_8300ac_t94) == 1u);
            GA2T_CHECK(ram[kData_Buf_8300b0_t94] == 2u && ram[kData_Buf_8300b0_t94 + 1u] == 1u);
            GA2T_CHECK(s.semaphore(sema)->count == 2);
            write272s(ram, kData_Word_2d2524_t94, 0u);
            GA2T_CHECK(call(1u) == -1);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(reg272s(ctx, 3u) == 0x830000u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(reg272s(ctx, 3u) == 0x560000u);
#else
            GA2T_CHECK(reg272s(ctx, 3u) == 0x550000u);
#endif
            GA2T_CHECK(s.semaphore(sema)->count == 2);
            GA2T_CHECK(call(kHigh | 0xdeadu) == -407);
            GA2T_CHECK(reg272s(ctx, 3u) == static_cast<uint64_t>(int64_t{-0x38}));
            GA2T_CHECK(reg272s(ctx, 4u) == (kHigh | 0xdeadu));
            GA2T_CHECK(read272s(ram, kData_Word_8300ac_t94) == 1u && s.semaphore(sema)->count == 2);
            return ::ga2test::counters().failures - before;
        }

        constexpr uint32_t kSetupS = 0x00183400u, kWaitS = 0x00183500u, kResumeS = 0x00183600u,
                           kFinishS = 0x00183700u, kWaitStackS = 0x01c20000u;
        struct SuspendWorld
        {
            int target = 0;
            bool suspended = false, resumed = false, woke = false;
            uint32_t pc = 0u;
            uint64_t s0 = 0u, ra = 0u, restored = 0u;
            int64_t result = -9999;
        };
        SuspendWorld *worldS = nullptr;
        void setupS(uint8_t *, R5900Context *ctx, PS2Runtime *rt)
        {
            auto &s = rt->eeScheduler();
            const auto start = [&](uint32_t entry, uint32_t stack, int priority) {
                EeThreadCreateParams p{};
                p.entry = entry; p.stack = stack; p.stackSize = 0x4000u; p.priority = priority;
                const int id = s.createThread(p);
                s.startThread(id, 0u, *ctx, false);
                return id;
            };
            worldS->target = start(kWaitS, kWaitStackS, 5);
            start(kResumeS, 0x01c30000u, 10);
            start(kFinishS, 0x01c40000u, 127);
            ctx->pc = 0u;
        }
        void waitS(uint8_t *ram, R5900Context *ctx, PS2Runtime *rt)
        {
            put272s(*ctx, 4u, kHigh | static_cast<uint32_t>(worldS->target));
            put272s(*ctx, 16u, kSaved);
            put272s(*ctx, 31u, kWaitS + 8u);
            ctx->pc = kAddr_iSuspendThread;
            ::ga2::abi::callin<&iSuspendThread, 0u>(ram, ctx, rt);
            worldS->result = static_cast<int64_t>(reg272s(*ctx, 2u));
            worldS->restored = reg272s(*ctx, 16u);
            worldS->resumed = true;
            ctx->pc = 0u;
        }
        void resumeS(uint8_t *ram, R5900Context *ctx, PS2Runtime *rt)
        {
            if (ctx->pc == kResumeS)
            {
                const GuestThread *t = rt->eeScheduler().thread(worldS->target);
                worldS->suspended = t && t->status == EeThreadStatus::Suspended;
                if (t)
                {
                    worldS->pc = t->context.pc;
                    worldS->s0 = reg272s(t->context, 16u);
                    worldS->ra = reg272s(t->context, 31u);
                }
                put272s(*ctx, 4u, static_cast<uint32_t>(worldS->target));
                put272s(*ctx, 3u, 0x39u);
                ctx->pc = kResumeS + 8u;
                rt->handleSyscall(ram, ctx);
            }
            worldS->woke = true;
            ctx->pc = 0u;
        }
        void finishS(uint8_t *, R5900Context *ctx, PS2Runtime *rt) { rt->requestStop(); ctx->pc = 0u; }
        struct FibersS
        {
            bool had = false, hadLevel = false;
            std::string old, level;
            FibersS()
            {
                if (const char *s = std::getenv("GA2_EE_FIBERS")) { had = true; old = s; }
                if (const char *s = std::getenv("GA2_EE_FIBERS_LEVEL")) { hadLevel = true; level = s; }
                setenv("GA2_EE_FIBERS", "1", 1); setenv("GA2_EE_FIBERS_LEVEL", "3", 1);
            }
            ~FibersS()
            {
                if (had) setenv("GA2_EE_FIBERS", old.c_str(), 1); else unsetenv("GA2_EE_FIBERS");
                if (hadLevel) setenv("GA2_EE_FIBERS_LEVEL", level.c_str(), 1); else unsetenv("GA2_EE_FIBERS_LEVEL");
            }
        };

        int runW272SuspendPark()
        {
            const int before = ::ga2test::counters().failures;
            Guard272s guard;
            FibersS fibers;
            PS2Runtime rt;
            const bool ok = rt.memory().initialize();
            GA2T_CHECK(ok);
            if (!ok) return ::ga2test::counters().failures - before;
            uint8_t *ram = rt.memory().getRDRAM();
            const std::array<std::pair<uint32_t, PS2Runtime::RecompiledFunction>, 5> bindings{{
                {kSetupS, setupS}, {kWaitS, waitS}, {kResumeS, resumeS},
                {kResumeS + 8u, resumeS}, {kFinishS, finishS}}};
            std::array<PS2Runtime::RecompiledFunction, 5> saved{};
            for (size_t i = 0; i < bindings.size(); ++i)
            {
                const uint32_t a = bindings[i].first;
                saved[i] = rt.hasFunction(a) ? rt.lookupFunction(a) : nullptr;
                GA2T_CHECK(rt.registerFunction(a, bindings[i].second));
            }
            SuspendWorld world;
            worldS = &world;
            R5900Context main{};
            main.pc = kSetupS;
            put272s(main, 29u, kStack);
            rt.eeScheduler().reset(ram, main);
            rt.eeScheduler().run();
            worldS = nullptr;
            for (size_t i = 0; i < bindings.size(); ++i) rt.replaceFunction(bindings[i].first, saved[i]);
            GA2T_CHECK(world.suspended && world.resumed && world.woke);
            GA2T_CHECK(world.pc == kAddr__iSuspendThread + 8u && world.s0 == static_cast<uint32_t>(world.target));
            GA2T_CHECK(world.ra == kAddr_iSuspendThread + 0x28u);
            GA2T_CHECK(world.result == 0 && world.restored == kSaved);
            return ::ga2test::counters().failures - before;
        }
    }
    GA2T_REGISTER(runW272SuspendQueue);
    GA2T_REGISTER(runW272SuspendPark);
}
GA2_END_DISC_NS
