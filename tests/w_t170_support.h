#pragma once
// t170 test support: a fiber world for natives that wait. A waiter thread calls the native through its call-in thunk
// while a writer thread, run when the waiter is preempted, changes what the native reads (the pattern of the t161 wait
// tests). A host watchdog stops a wait that never ends.
#include "ga2gen.h"

#include "w_t115_support.h"

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <functional>
#include <initializer_list>
#include <mutex>
#include <string>
#include <thread>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;

    namespace t170
    {
        using Body = std::function<void(R5900Context &, PS2Runtime &)>;
        constexpr uint32_t kMainPc = 0x002bfa00u, kWaiterPc = 0x002bfa40u, kWriterPc = 0x002bfa80u;
        constexpr uint32_t kSp = 0x01f00000u;
        constexpr uint32_t kReturnTo = 0x00401230u;
        inline Body &waiterBody()
        {
            static Body b;
            return b;
        }
        inline Body &writerBody()
        {
            static Body b;
            return b;
        }
        inline int &writerPriorityRef()
        {
            static int p = 2;
            return p;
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
                params.priority = i == 0 ? 1 : writerPriorityRef();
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

        // A runtime whose memory the natives use, fibers on; everything global is put back.
        struct World
        {
            PS2Runtime runtime;
            R5900Context initial{};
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
                ram = runtime.memory().getRDRAM();
                runtime.registerFunction(kMainPc, &mainThread);
                runtime.registerFunction(kWaiterPc, &waiterThread);
                runtime.registerFunction(kWriterPc, &writerThread);
                initial.pc = kMainPc;
                initial.r[29] = _mm_cvtsi64_si128(kSp);
                runtime.eeScheduler().reset(ram, initial);
                ::ga2::g_arena = ram;
                ::ga2::g_env.rdram = ram;
                ::ga2::g_env.runtime = &runtime;
                ::ga2::g_env.ctx = nullptr;
            }
            ~World()
            {
                if (hadFibers)
                    setEnv(fibers.c_str());
                else
                    setEnv(nullptr);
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
            // A wait that never ends (a lost waiter leaves the scheduler idle, a word never cleared keeps it spinning) is
            // a failure, not a hung suite: a host watchdog stops the run.
            void run(Body waiter, Body writer, int writerPriority = 2)
            {
                waiterBody() = std::move(waiter);
                writerBody() = std::move(writer);
                writerPriorityRef() = writerPriority;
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
                GA2T_CHECK(!timedOut);
            }
            int semaphore(int count) { return runtime.eeScheduler().createSemaphore(count, 0x7fff, 0u, 0u); }
            int count(int id) { return runtime.eeScheduler().semaphore(id)->count; }
            size_t waiters(int id) { return runtime.eeScheduler().semaphore(id)->waiters.size(); }
        };

        template <auto Fn>
        uint64_t enter(uint32_t entry, R5900Context &ctx, PS2Runtime &runtime, std::initializer_list<uint64_t> args)
        {
            unsigned reg = 4u;
            for (const uint64_t a : args)
                set(ctx, reg++, a);
            set(ctx, 29u, kSp);
            set(ctx, 31u, kReturnTo);
            ctx.pc = entry;
            ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &ctx, &runtime);
            return get(ctx, 2u);
        }

    }
}
GA2_END_DISC_NS
