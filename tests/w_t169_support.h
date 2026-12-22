#pragma once
// Fixture for natives that read, write or poll EE hardware registers (t169).
//
// A World is a real PS2Runtime (its memory holds the DMA controller, IPU and INTC models) with fibers on, a machine context
// and ga2::g_env pointing at it. It observes a native in two ways:
//
//   record()  the devices are live; every access to a special address (hardware or scratchpad) is logged with its kind,
//             width, address and value, in order, together with the kernel calls (the runtime's lockstep effect log).
//   replay()  the devices are not touched; each load returns the value the test scripts and each load and store must be
//             the next entry of the script (kind, width, address, stored value). This gives a register any history, for
//             states the runtime's models never produce (a busy bit that stays set for n reads). ga2::abi::spin() returns
//             at once in this mode, so it says nothing about the back edges.
//   run()     a waiter and a writer thread in the EE scheduler: a real wait, ended by the writer changing the device.
//
// Not observable by either: DIntr/EIntr ordering against the accesses (COP0 is not a memory effect; only Status afterwards),
// `sync`, RAM loads, and the order of RAM stores against register accesses.
//
// What the runtime models (ps2_memory.cpp, ps2_ipu.cpp), as used here:
//   D_ENABLEW (1000f590)  stored, and mirrored into D_ENABLER (1000f520); a set bit 16..23 suspends the IPU DMA channels.
//   D_STAT (1000e010)     low ten bits write-one-to-clear, mask bits 16..25 toggle on write-one, bit 31 derived.
//   D3_CHCR (1000b000)    a write with STR starts fromIPU (normal mode only; QWC 0 counts as 0x10000): STR stays set until the
//                         IPU's output has filled QWC. While STR is set only clearing STR is accepted. Reads have no effect.
//   D4_CHCR (1000b400)    toIPU, normal or source chain: feeds the IPU only while the IPU asks for data; STR stays set
//                         until QWC and the chain are done. Bit 6 (TTE) is unsupported. Reads have no effect.
//   D8/D9 (1000d000/400)  scratchpad DMA: a start copies at once, clears QWC and STR (so the busy loops are never taken).
//   other D_CHCR          a read clears STR (legacy completion model).
//   IPU_CMD/CTRL/BP       the IPU device. CTRL bit 31 is busy while a command waits for input (FIFO writes or D4) or output
//                         room; CTRL bit 30 resets and raises INTC_IPU. IN_FIFO (10007010) takes 128-bit stores.
//   completion            DMA and IPU interrupts are queued on register stores only and dispatched to installed handlers.
#include "ga2gen.h"

#include "../host/diff/diff_internal.h" // the runtime's effect log (ps2xRuntime/src/lib/host/diff)
#include "runtime/ga2_diff.h"
#include "w_t36_support.h"

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <initializer_list>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace t169test
{
    using namespace ::t36test;
    using ::ga2::diff::Effect;

    constexpr uint32_t kSp = 0x01f00000u;
    constexpr uint32_t kReturnTo = 0x00401230u;
    constexpr uint32_t kMainPc = 0x002bfa00u, kWaiterPc = 0x002bfa40u, kWriterPc = 0x002bfa80u;

    inline uint64_t get64Frame(uint32_t address) // a doubleword of guest memory
    {
        return static_cast<uint64_t>(get32(address)) | (static_cast<uint64_t>(get32(address + 4u)) << 32u);
    }

    // Script and expectation entries.
    inline Effect L(uint32_t address, uint32_t value)
    {
        Effect e;
        e.kind = Effect::Load;
        e.bytes = 4u;
        e.addr = address;
        e.lo = value;
        return e;
    }
    inline Effect S(uint32_t address, uint32_t value)
    {
        Effect e = L(address, value);
        e.kind = Effect::Store;
        return e;
    }
    inline Effect S128(uint32_t address, uint64_t lo, uint64_t hi)
    {
        Effect e;
        e.kind = Effect::Store;
        e.bytes = 16u;
        e.addr = address;
        e.lo = lo;
        e.hi = hi;
        return e;
    }
    inline void append(std::vector<Effect> &to, std::initializer_list<Effect> more) { to.insert(to.end(), more); }

    using Body = std::function<void(R5900Context &, PS2Runtime &)>;
    inline Body &waiterBody()
    {
        static Body body;
        return body;
    }
    inline Body &writerBody()
    {
        static Body body;
        return body;
    }
    inline int &writerPriority()
    {
        static int priority = 1;
        return priority;
    }

    inline void mainThread(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        auto &scheduler = runtime->eeScheduler();
        const uint32_t entries[2] = {kWaiterPc, kWriterPc};
        for (int i = 0; i < 2; ++i)
        {
            EeThreadCreateParams params{};
            params.entry = entries[i];
            params.stack = 0x01e00000u + 0x10000u * i;
            params.stackSize = 0x4000u;
            params.priority = i == 0 ? 1 : writerPriority();
            scheduler.startThread(scheduler.createThread(params), 0u, *ctx, false);
        }
        ctx->pc = 0u;
    }
    inline void waiterThread(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        waiterBody()(*ctx, *runtime);
        runtime->eeScheduler().requestStop();
        ctx->pc = 0u;
    }
    inline void writerThread(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        writerBody()(*ctx, *runtime);
        ctx->pc = 0u;
    }

    struct World
    {
        PS2Runtime runtime;
        R5900Context ctx{};
        const ::ga2::Env env = ::ga2::g_env;
        uint8_t *const arena = ::ga2::g_arena;
        const decltype(::ga2::abi::g_checkpointService) service = ::ga2::abi::g_checkpointService;
        bool hadFibers = false;
        std::string fibers;
        uint8_t *ram = nullptr;

        World()
        {
            if (const char *v = std::getenv("GA2_EE_FIBERS"))
                hadFibers = true, fibers = v;
            setEnv("1");
            if (!runtime.memory().initialize())
                return;
            // The effect log serves the thread the lockstep harness was last bound to: bind this one, keep it inactive.
            ::ga2::diff::Config config{};
            config.atExit = false;
            std::string error;
            if (!::ga2::diff::activate(runtime, config, &error))
            {
                std::fprintf(stderr, "t169: effect log unavailable: %s\n", error.c_str());
                return;
            }
            ::ga2::diff::deactivate();
            ram = runtime.memory().getRDRAM();
            runtime.registerFunction(kMainPc, &mainThread);
            runtime.registerFunction(kWaiterPc, &waiterThread);
            runtime.registerFunction(kWriterPc, &writerThread);
            ctx.pc = kMainPc;
            ctx.r[29] = _mm_cvtsi64_si128(kSp);
            ctx.cop0_status = 0x00010001u;
            ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            runtime.eeScheduler().reset(ram, ctx);
            ::ga2::g_arena = ram;
            ::ga2::g_env.rdram = ram;
            ::ga2::g_env.runtime = &runtime;
            ::ga2::g_env.ctx = &ctx;
        }
        ~World()
        {
            ::ga2::diff::detail::log().stop();
            setEnv(hadFibers ? fibers.c_str() : nullptr);
            ::ga2::abi::g_checkpointService = service;
            ::ga2::g_env = env;
            ::ga2::g_arena = arena;
            waiterBody() = nullptr;
            writerBody() = nullptr;
        }
        static void setEnv(const char *value)
        {
#if defined(_WIN32)
            _putenv_s("GA2_EE_FIBERS", value ? value : "");
#else
            if (value)
                ::setenv("GA2_EE_FIBERS", value, 1);
            else
                ::unsetenv("GA2_EE_FIBERS");
#endif
        }

        // Device registers as the test sets them up and looks at them (not logged).
        uint32_t reg(uint32_t address) { return runtime.memory().readIORegister(address); }
        void setReg(uint32_t address, uint32_t value) { runtime.memory().writeIORegister(address, value); }
        void fifoWrite(uint64_t lo, uint64_t hi)
        {
            runtime.memory().write128(0x10007010u, _mm_set_epi64x(static_cast<int64_t>(hi), static_cast<int64_t>(lo)));
        }

        template <class Fn>
        std::vector<Effect> record(Fn &&fn)
        {
            auto &log = ::ga2::diff::detail::log();
            log.startRecord();
            fn();
            std::vector<Effect> effects = log.effects();
            log.stop();
            return effects;
        }
        // Runs fn against the script; a missing, extra or different access is a failure.
        template <class Fn>
        bool replay(const std::vector<Effect> &script, Fn &&fn)
        {
            auto &log = ::ga2::diff::detail::log();
            log.startReplay(script);
            fn();
            const auto mismatch = log.finishReplay();
            log.stop();
            if (mismatch.set)
                std::fprintf(stderr, "t169 replay: %s\n", mismatch.text.c_str());
            return !mismatch.set;
        }

        // A wait that never ends is a failure, not a hung suite: a host watchdog stops the run.
        void run(Body waiter, Body writer, int priority = 1)
        {
            waiterBody() = std::move(waiter);
            writerBody() = std::move(writer);
            writerPriority() = priority;
            ::ga2::g_env.ctx = nullptr;
            std::mutex mutex;
            std::condition_variable ended;
            bool over = false, timedOut = false;
            std::thread watchdog([&] {
                std::unique_lock lock(mutex);
                if (!ended.wait_for(lock, std::chrono::seconds(20), [&] { return over; }))
                {
                    timedOut = true;
                    runtime.eeScheduler().requestStop();
                }
            });
            const auto finish = [&] {
                {
                    std::lock_guard lock(mutex);
                    over = true;
                }
                ended.notify_all();
                watchdog.join();
            };
            try
            {
                runtime.eeScheduler().run();
            }
            catch (...)
            {
                finish();
                throw;
            }
            finish();
            ::ga2::g_env.ctx = &ctx;
            GA2T_CHECK(!timedOut);
        }
        int semaphore(int count) { return runtime.eeScheduler().createSemaphore(count, 0x7fff, 0u, 0u); }
        int count(int id) { return runtime.eeScheduler().semaphore(id)->count; }
        size_t waiters(int id) { return runtime.eeScheduler().semaphore(id)->waiters.size(); }
    };

    // Accesses only (kernel calls left out), compared entry by entry.
    inline bool sameAccesses(const std::vector<Effect> &got, const std::vector<Effect> &want)
    {
        std::vector<Effect> accesses;
        for (const Effect &e : got)
            if (e.kind == Effect::Load || e.kind == Effect::Store)
                accesses.push_back(e);
        bool same = accesses.size() == want.size();
        for (size_t i = 0; same && i < want.size(); ++i)
            same = accesses[i].kind == want[i].kind && accesses[i].bytes == want[i].bytes && accesses[i].addr == want[i].addr &&
                   accesses[i].lo == want[i].lo && accesses[i].hi == want[i].hi;
        if (!same)
        {
            for (size_t i = 0; i < accesses.size() || i < want.size(); ++i)
                std::fprintf(stderr, "t169 access %zu: got %s, want %s\n", i,
                             i < accesses.size() ? ::ga2::diff::describeEffect(accesses[i]).c_str() : "-",
                             i < want.size() ? ::ga2::diff::describeEffect(want[i]).c_str() : "-");
        }
        return same;
    }

    // Calls a native through its call-in thunk from the context the caller prepared (args in a0..).
    template <auto Fn>
    uint64_t enter(uint32_t entry, R5900Context &c, PS2Runtime &runtime, std::initializer_list<uint64_t> args)
    {
        unsigned r = 4u;
        for (const uint64_t a : args)
            set(c, r++, a);
        set(c, 29u, kSp);
        set(c, 31u, kReturnTo);
        c.pc = entry;
        ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &c, &runtime);
        return get(c, 2u);
    }
}
