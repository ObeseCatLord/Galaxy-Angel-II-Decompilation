#pragma once
// t173 test support: a scheduler world with a waiter and a writer thread (after World161 of w_t161_wait_tests.cpp) and the
// state DelayThread needs.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t27.h"
#include "w_strtod_env.h"
#include "w_t115_support.h"

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <functional>
#include <mutex>
#include <string>
#include <thread>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w173
    {
        using namespace ::t115test;

    using Body = std::function<void(R5900Context &, PS2Runtime &)>;
    constexpr uint32_t kMainPc = 0x002bfa00u, kWaiterPc = 0x002bfa40u, kWriterPc = 0x002bfa80u;
    constexpr uint32_t kSp173 = 0x01f00000u;
    constexpr uint32_t kReturnTo = 0x00401230u;
        inline Body g_waiter173, g_writer173;
        inline int g_writer173Priority = 2;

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
            params.priority = i == 0 ? 1 : g_writer173Priority;
            scheduler.startThread(scheduler.createThread(params), 0u, *ctx, false);
        }
        ctx->pc = 0u;
    }
        inline void waiterThread(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        g_waiter173(*ctx, *runtime);
        runtime->eeScheduler().requestStop();
        ctx->pc = 0u;
    }
        inline void writerThread(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        g_writer173(*ctx, *runtime);
        ctx->pc = 0u;
    }

    // A runtime whose memory the natives use, fibers on; everything global is put back.
    struct World173
    {
        PS2Runtime runtime;
        R5900Context initial{};
        const ::ga2::Env env = ::ga2::g_env;
        uint8_t *const arena = ::ga2::g_arena;
        const decltype(::ga2::abi::g_checkpointService) service = ::ga2::abi::g_checkpointService;
        bool hadFibers = false;
        std::string fibers;
        uint8_t *ram = nullptr;
        World173()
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
            initial.r[29] = _mm_cvtsi64_si128(kSp173);
            runtime.eeScheduler().reset(ram, initial);
            ::ga2::g_arena = ram;
            ::ga2::g_env.rdram = ram;
            ::ga2::g_env.runtime = &runtime;
            ::ga2::g_env.ctx = nullptr;
        }
        ~World173()
        {
            if (hadFibers)
                setEnv(fibers.c_str());
            else
                setEnv(nullptr);
            ::ga2::abi::g_checkpointService = service;
            ::ga2::g_env = env;
            ::ga2::g_arena = arena;
            g_waiter173 = nullptr;
            g_writer173 = nullptr;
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
            g_waiter173 = std::move(waiter);
            g_writer173 = std::move(writer);
            g_writer173Priority = writerPriority;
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


        // Calls Fn as a guest entry on the waiter's stack and returns v0.
        template <auto Fn>
        uint64_t enter(uint32_t entry, R5900Context &ctx, PS2Runtime &runtime, std::initializer_list<uint64_t> args)
        {
            unsigned reg = 4u;
            for (const uint64_t a : args)
                set(ctx, reg++, a);
            set(ctx, 29u, kSp173);
            set(ctx, 31u, kReturnTo);
            ctx.pc = entry;
            ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &ctx, &runtime);
            return get(ctx, 2u);
        }

        // What DelayThread(4000) needs before it can park: the timer alarm records, the alarm state and the timer.
        inline void seedDelayThread(PS2Runtime &runtime)
        {
            constexpr uint32_t kObj = 0x00c50000u, kObjNext = 0x00c51000u, kRec = 0x00c60000u;
            constexpr uint32_t kState = kData_Data_D01288_t27;
            strtodenv::seedDivisionTables();
            put32(kData_Word_836500_t131, kRec);
            put32(kRec, 0u);
            put32(kState + 0xcu, 0x1feu);
            put32(kState + 0x10u, 0x7fffffffu);
            put32(kState + 0x14u, kObj);
            put32(kObj, kObjNext);
            put32(kData_Word_2d358c_t106, 5u);
            put32(kData_Word_2d3588_t106, 0u);
            runtime.memory().writeIORegister(0x10001010u, 0xc00u);
        }
    }
}
GA2_END_DISC_NS
