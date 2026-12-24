// C06050: exercise the range check and the real event flag syscall, including a parked native frame.
#include "ga2gen.h"
#include "test_support.h"
#include "runtime/ee_scheduler.h"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kStack = 0x01e00000u, kReturn = 0x00401230u, kResult = 0x00800000u;
        constexpr uint64_t kHigh = 0x9abc123400000000ull;
        uint64_t reg272(const R5900Context &c, unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[n])); }
        void put272(R5900Context &c, unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(c.r[n], v); }
        uint32_t word272(uint8_t *ram, uint32_t address)
        {
            uint32_t v;
            std::memcpy(&v, ram + address, sizeof(v));
            return v;
        }
        struct EnvGuard272
        {
            ::ga2::Env env = ::ga2::g_env;
            uint8_t *arena = ::ga2::g_arena;
            ~EnvGuard272() { ::ga2::g_env = env; ::ga2::g_arena = arena; }
        };

        int runW272Range()
        {
            const int before = ::ga2test::counters().failures;
            EnvGuard272 guard;
            PS2Runtime rt;
            const bool ok = rt.memory().initialize();
            GA2T_CHECK(ok);
            if (!ok) return ::ga2test::counters().failures - before;
            uint8_t *ram = rt.memory().getRDRAM();
            R5900Context initial{};
            auto &sched = rt.eeScheduler();
            sched.reset(ram, initial);
            sched.bindMainContextForSyscall(initial, ram);
            R5900Context &ctx = *sched.currentContext();
            for (int i = 1; i <= 47; ++i) GA2T_CHECK(sched.createEventFlag(6u, 0u, 0u) == i);
            ::ga2::g_arena = ram;
            const struct { uint64_t index, bits, mode; int64_t expected; bool called; } cases[]{
                {12u, 6u, 0x11u, -1, false}, {48u, 6u, 0x11u, -1, false},
                {0xffffffffu, 6u, 0x11u, -1, false}, {13u, 6u, 0x11u, 0, true},
                {47u, 2u, 1u, 0, true}, {13u, 6u, 0x80u, -405, true},
                {13u, 0u, 0u, -423, true}
            };
            for (const auto &c : cases)
            {
                ctx.pc = kAddr_SetTLBEntry;
                put272(ctx, 29u, kStack);
                put272(ctx, 31u, kReturn);
                put272(ctx, 3u, 0x12345678u);
                put272(ctx, 4u, kHigh | c.index);
                put272(ctx, 5u, kHigh | c.bits);
                put272(ctx, 6u, kHigh | c.mode);
                put272(ctx, 7u, kHigh | kResult);
                const uint32_t poison = 0xdeadbeefu;
                std::memcpy(ram + kResult, &poison, 4u);
                ::ga2::abi::callin<&SetTLBEntry, 0u>(ram, &ctx, &rt);
                GA2T_CHECK(reg272(ctx, 2u) == static_cast<uint64_t>(c.expected));
                GA2T_CHECK(reg272(ctx, 3u) == (c.called ? 0x56u : 0x12345678u));
                GA2T_CHECK(reg272(ctx, 4u) == (kHigh | c.index) && reg272(ctx, 5u) == (kHigh | c.bits));
                GA2T_CHECK(reg272(ctx, 6u) == (kHigh | c.mode) && reg272(ctx, 7u) == (kHigh | kResult));
                GA2T_CHECK(ctx.pc == kReturn && reg272(ctx, 29u) == kStack && reg272(ctx, 31u) == kReturn);
                const uint32_t expectedWord = c.expected == 0 ? 6u : poison;
                GA2T_CHECK(word272(ram, kResult) == expectedWord);
            }
            GA2T_CHECK(sched.eventFlag(13)->bits == 0u && sched.eventFlag(47)->bits == 6u);
            return ::ga2test::counters().failures - before;
        }

        // A real scheduler park in the nested syscall, followed by a signal from another EE thread.
        constexpr uint32_t kSetup = 0x00183000u, kWaiter = 0x00183100u, kSetter = 0x00183200u,
                           kFinish = 0x00183300u, kWaitStack = 0x01c04000u;
        struct ParkWorld
        {
            int waiter = 0, flag = 0;
            bool parked = false, resumed = false, signaled = false;
            int64_t result = -9999;
            uint32_t observed = 0u, parkedPc = 0u;
        };
        ParkWorld *world272 = nullptr;

        void setup272(uint8_t *ram, R5900Context *ctx, PS2Runtime *rt)
        {
            auto &s = rt->eeScheduler();
            world272->flag = s.createEventFlag(0u, 0u, 0u);
            for (unsigned i = 0; i < 12u; ++i) world272->flag = s.createEventFlag(0u, 0u, 0u);
            const auto start = [&](uint32_t entry, uint32_t stack, int priority) {
                EeThreadCreateParams p{};
                p.entry = entry; p.stack = stack; p.stackSize = 0x4000u; p.priority = priority;
                const int id = s.createThread(p);
                s.startThread(id, 0u, *ctx, false);
                return id;
            };
            world272->waiter = start(kWaiter, kWaitStack, 5);
            start(kSetter, 0x01c10000u, 10);
            start(kFinish, 0x01c18000u, 127);
            ctx->pc = 0u;
        }
        void waiter272(uint8_t *ram, R5900Context *ctx, PS2Runtime *rt)
        {
            put272(*ctx, 4u, static_cast<uint32_t>(world272->flag));
            put272(*ctx, 5u, 2u);
            put272(*ctx, 6u, 0x10u);
            put272(*ctx, 7u, kResult);
            put272(*ctx, 31u, kWaiter + 8u);
            ctx->pc = kAddr_SetTLBEntry;
            ::ga2::abi::callin<&SetTLBEntry, 0u>(ram, ctx, rt);
            world272->result = static_cast<int64_t>(reg272(*ctx, 2u));
            world272->observed = word272(ram, kResult);
            world272->resumed = true;
            ctx->pc = 0u;
        }
        void setter272(uint8_t *ram, R5900Context *ctx, PS2Runtime *rt)
        {
            if (ctx->pc == kSetter)
            {
                const GuestThread *t = rt->eeScheduler().thread(world272->waiter);
                world272->parked = t && t->status == EeThreadStatus::Waiting &&
                    t->wait.reason == EeWaitReason::EventFlag;
                if (t) world272->parkedPc = t->context.pc;
                put272(*ctx, 4u, static_cast<uint32_t>(world272->flag));
                put272(*ctx, 5u, 2u);
                put272(*ctx, 3u, 0x52u);
                ctx->pc = kSetter + 8u;
                rt->handleSyscall(ram, ctx);
            }
            world272->signaled = true;
            ctx->pc = 0u;
        }
        void finish272(uint8_t *, R5900Context *ctx, PS2Runtime *rt) { rt->requestStop(); ctx->pc = 0u; }

        struct FiberSetting272
        {
            bool had = false, hadLevel = false;
            std::string old, level;
            FiberSetting272()
            {
                if (const char *s = std::getenv("GA2_EE_FIBERS")) { had = true; old = s; }
                if (const char *s = std::getenv("GA2_EE_FIBERS_LEVEL")) { hadLevel = true; level = s; }
                setenv("GA2_EE_FIBERS", "1", 1);
                setenv("GA2_EE_FIBERS_LEVEL", "3", 1);
            }
            ~FiberSetting272()
            {
                if (had) setenv("GA2_EE_FIBERS", old.c_str(), 1); else unsetenv("GA2_EE_FIBERS");
                if (hadLevel) setenv("GA2_EE_FIBERS_LEVEL", level.c_str(), 1); else unsetenv("GA2_EE_FIBERS_LEVEL");
            }
        };

        int runW272Park()
        {
            const int before = ::ga2test::counters().failures;
            EnvGuard272 guard;
            FiberSetting272 fibers;
            PS2Runtime rt;
            const bool ok = rt.memory().initialize();
            GA2T_CHECK(ok);
            if (!ok) return ::ga2test::counters().failures - before;
            uint8_t *ram = rt.memory().getRDRAM();
            const std::array<std::pair<uint32_t, PS2Runtime::RecompiledFunction>, 5> bindings{{
                {kSetup, setup272}, {kWaiter, waiter272}, {kSetter, setter272},
                {kSetter + 8u, setter272}, {kFinish, finish272}}};
            std::array<PS2Runtime::RecompiledFunction, 5> saved{};
            for (size_t i = 0; i < bindings.size(); ++i)
            {
                const uint32_t a = bindings[i].first;
                saved[i] = rt.hasFunction(a) ? rt.lookupFunction(a) : nullptr;
                GA2T_CHECK(rt.registerFunction(a, bindings[i].second));
            }
            ParkWorld world;
            world272 = &world;
            R5900Context main{};
            main.pc = kSetup;
            put272(main, 29u, kStack);
            rt.eeScheduler().reset(ram, main);
            rt.eeScheduler().run();
            world272 = nullptr;
            for (size_t i = 0; i < bindings.size(); ++i) rt.replaceFunction(bindings[i].first, saved[i]);
            GA2T_CHECK(world.flag == 13 && world.parked && world.signaled && world.resumed);
            GA2T_CHECK(world.parkedPc == kAddr_RFU086_WaitEvnetFlag + 8u);
            GA2T_CHECK(world.result == 0 && world.observed == 2u);
            return ::ga2test::counters().failures - before;
        }
    }
    GA2T_REGISTER(runW272Range);
    GA2T_REGISTER(runW272Park);
}
GA2_END_DISC_NS
