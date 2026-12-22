// t161: the functions that wait: C05036, C05082, C05029, C05826 on a semaphore and C04591 on a RAM word. Every wait is a real
// park and resume in the EE scheduler (fibers): a waiter thread calls the native through its call-in thunk, a writer thread
// runs while the waiter is parked (or preempted), looks that nothing behind the wait has happened, changes what the native
// must read afterwards, and ends the wait.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t161.h"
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
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        using Body = std::function<void(R5900Context &, PS2Runtime &)>;
        constexpr uint32_t kMainPc = 0x002bfa00u, kWaiterPc = 0x002bfa40u, kWriterPc = 0x002bfa80u;
        constexpr uint32_t kSp161 = 0x01f00000u;
        constexpr uint32_t kReturnTo = 0x00401230u;
        Body g_waiter, g_writer;
        int g_writerPriority = 2;

        void mainThread(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
        {
            auto &scheduler = runtime->eeScheduler();
            const uint32_t entries[2] = {kWaiterPc, kWriterPc};
            for (int i = 0; i < 2; ++i)
            {
                EeThreadCreateParams params{};
                params.entry = entries[i];
                params.stack = 0x01e00000u + 0x10000u * i;
                params.stackSize = 0x4000u;
                params.priority = i == 0 ? 1 : g_writerPriority;
                scheduler.startThread(scheduler.createThread(params), 0u, *ctx, false);
            }
            ctx->pc = 0u;
        }
        void waiterThread(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
        {
            g_waiter(*ctx, *runtime);
            runtime->eeScheduler().requestStop();
            ctx->pc = 0u;
        }
        void writerThread(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
        {
            g_writer(*ctx, *runtime);
            ctx->pc = 0u;
        }

        // A runtime whose memory the natives use, fibers on; everything global is put back.
        struct World161
        {
            PS2Runtime runtime;
            R5900Context initial{};
            const ::ga2::Env env = ::ga2::g_env;
            uint8_t *const arena = ::ga2::g_arena;
            const decltype(::ga2::abi::g_checkpointService) service = ::ga2::abi::g_checkpointService;
            bool hadFibers = false;
            std::string fibers;
            uint8_t *ram = nullptr;
            World161()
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
                initial.r[29] = _mm_cvtsi64_si128(kSp161);
                runtime.eeScheduler().reset(ram, initial);
                ::ga2::g_arena = ram;
                ::ga2::g_env.rdram = ram;
                ::ga2::g_env.runtime = &runtime;
                ::ga2::g_env.ctx = nullptr;
            }
            ~World161()
            {
                if (hadFibers)
                    setEnv(fibers.c_str());
                else
                    setEnv(nullptr);
                ::ga2::abi::g_checkpointService = service;
                ::ga2::g_env = env;
                ::ga2::g_arena = arena;
                g_waiter = nullptr;
                g_writer = nullptr;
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
                g_waiter = std::move(waiter);
                g_writer = std::move(writer);
                g_writerPriority = writerPriority;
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
            set(ctx, 29u, kSp161);
            set(ctx, 31u, kReturnTo);
            ctx.pc = entry;
            ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &ctx, &runtime);
            return get(ctx, 2u);
        }

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kShift = 4u;
#else
        constexpr uint32_t kShift = 0u;
#endif
        constexpr uint32_t kFeed = kData_Obj_IpuFeed_t161 + kShift;
    }

    // ---------------------------------------------------------------- C05036
    int runW161SetFeedEnd()
    {
        const int before = counters().failures;
        for (const bool parks : {false, true})
        {
            World161 world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            const int first = world.semaphore(parks ? 0 : 1), second = world.semaphore(0);
            put32(kData_Word_IpuFeedSema_t161, static_cast<uint32_t>(first));
            put32(kFeed + 0x70u, 0x11111111u);
            bool done = false, wrote = false;
            uint64_t result = 0u;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    result = enter<&Game_SetIpuFeedEnd_C05036>(kAddr_Game_SetIpuFeedEnd_C05036, ctx, rt, {0x89abcdefu});
                    done = true;
                    GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp161);
                },
                [&](R5900Context &, PS2Runtime &rt) {
                    wrote = true;
                    GA2T_CHECK(!done && get32(kFeed + 0x70u) == 0x11111111u);
                    GA2T_CHECK(world.waiters(first) == 1u && world.count(second) == 0);
                    // the semaphore word is read again behind the wait
                    put32(kData_Word_IpuFeedSema_t161, static_cast<uint32_t>(second));
                    rt.eeScheduler().signalSemaphore(first, false);
                });
            GA2T_CHECK(done && get32(kFeed + 0x70u) == 0x89abcdefu);
            GA2T_CHECK(wrote == parks); // without a park the waiter ends the run first
            if (parks)
                GA2T_CHECK(world.count(second) == 1 && static_cast<int32_t>(result) == second);
            else
                GA2T_CHECK(world.count(first) == 1 && static_cast<int32_t>(result) == first);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161SetFeedEnd);

    // ---------------------------------------------------------------- C05082
    namespace
    {
        constexpr uint32_t kRing = 0x00a00000u, kOuts = 0x00a01000u;
        struct RingCase
        {
            uint32_t base, blocks, block, tail, offset, size;
        };
        struct Spans
        {
            uint32_t first, firstSize, second, secondSize;
        };
        Spans spans(const RingCase &c)
        {
            const int32_t position = static_cast<int32_t>(((c.block + c.tail) << 10) + c.offset);
            int32_t rem;
            if (c.size == 0u)
                rem = position;
            else if (static_cast<int32_t>(c.size) == -1)
                rem = 0;
            else
                rem = position % static_cast<int32_t>(c.size);
            const uint32_t room = ((c.blocks - c.tail) << 10) - 0x800u - c.offset;
            const uint32_t toEnd = c.size - static_cast<uint32_t>(rem);
            const uint32_t write = c.base + static_cast<uint32_t>(rem);
            if (static_cast<int32_t>(toEnd) < static_cast<int32_t>(room))
                return {write, toEnd, c.base, room - toEnd};
            return {write, room, 0u, 0u};
        }
        void writeRing(const RingCase &c, int semaphore)
        {
            put32(kRing, c.base);
            put32(kRing + 8u, c.blocks);
            put32(kRing + 0xcu, c.block);
            put32(kRing + 0x10u, c.tail);
            put32(kRing + 0x14u, c.offset);
            put32(kRing + 0x18u, c.size);
            put32(kRing + 0x40u, static_cast<uint32_t>(semaphore));
        }
        void checkOuts(const Spans &e)
        {
            GA2T_CHECK(get32(kOuts) == e.first && get32(kOuts + 0x10u) == e.firstSize);
            GA2T_CHECK(get32(kOuts + 0x20u) == e.second && get32(kOuts + 0x30u) == e.secondSize);
        }
    }

    int runW161RingSpans()
    {
        const int before = counters().failures;
        const RingCase cases[] = {
            {0x00200000u, 16u, 0u, 0u, 0u, 0x4000u},       // one span
            {0x00200000u, 16u, 12u, 2u, 0x123u, 0x4000u},  // wraps: two spans
            {0x00200000u, 8u, 1u, 1u, 0x40u, 0x2000u},     // room below the end
            {0x00200000u, 6u, 2u, 0u, 0u, 0x1800u},        // room equal to the distance to the end
            {0x00200000u, 2u, 3u, 5u, 0x10u, 0x2000u},     // negative room
            {0x00300000u, 4u, 0xfffffff0u, 0u, 5u, 0x1000u}, // negative position
            {0x00200000u, 8u, 3u, 1u, 7u, 0u},             // size 0: break, then HI = the dividend
            {0x00200000u, 8u, 0x00200000u, 0u, 0u, 0xffffffffu}, // INT_MIN / -1
        };
        for (const RingCase &c : cases)
            for (const bool parks : {false, true})
            {
                World161 world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return counters().failures - before;
                const int semaphore = world.semaphore(parks ? 0 : 1);
                // before the wait ends the ring holds something else
                RingCase other = c;
                other.tail = c.tail + 1u;
                other.offset = c.offset + 0x20u;
                writeRing(parks ? other : c, semaphore);
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(kOuts + 0x10u * i, 0x5555aaaau);
                bool done = false;
                uint64_t result = 0u;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        ctx.cop0_epc = 0u;
                        ctx.cop0_cause = 0u;
                        result = enter<&Game_GetRingSpans_C05082>(kAddr_Game_GetRingSpans_C05082, ctx, rt,
                                                                  {kRing, kOuts, kOuts + 0x10u, kOuts + 0x20u, kOuts + 0x30u});
                        done = true;
                        GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp161);
                        if (c.size == 0u)
                        {
                            GA2T_CHECK(ctx.cop0_epc == kAddr_Game_GetRingSpans_C05082 + 0x58u);
                            GA2T_CHECK(((ctx.cop0_cause >> 2) & 0x1Fu) == 9u);
                        }
                        else
                            GA2T_CHECK(ctx.cop0_epc == 0u);
                    },
                    [&](R5900Context &, PS2Runtime &rt) {
                        GA2T_CHECK(!done && world.waiters(semaphore) == 1u);
                        GA2T_CHECK(get32(kOuts) == 0x5555aaaau && get32(kOuts + 0x10u) == 0x5555aaaau);
                        writeRing(c, semaphore);
                        rt.eeScheduler().signalSemaphore(semaphore, false);
                    });
                GA2T_CHECK(done && world.count(semaphore) == 1 && static_cast<int32_t>(result) == semaphore);
                checkOuts(spans(c));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161RingSpans);

    // ---------------------------------------------------------------- C05029
    namespace
    {
        struct FeedCase
        {
            uint32_t data, limit, end, cursor;
        };
        struct FeedModel
        {
            bool started = false;
            uint32_t cursor = 0;
            std::vector<uint64_t> tags;
        };
        FeedModel feed(const FeedCase &c)
        {
            FeedModel m;
            m.cursor = c.cursor;
            const int32_t bytes = static_cast<int32_t>(c.end - c.cursor);
            int32_t q = bytes / 16; // the listing's biased arithmetic shift rounds towards zero
            if (c.end == c.limit && bytes - q * 16 > 0)
                ++q;
            if (q <= 0)
                return m;
            m.started = true;
            const int32_t advanced = static_cast<int32_t>(c.cursor + static_cast<uint32_t>(q) * 16u);
            m.cursor = static_cast<uint32_t>(static_cast<int32_t>(c.limit) < advanced ? static_cast<int32_t>(c.limit) : advanced);
            uint32_t source = c.data + c.cursor;
            while (q > 0 && m.tags.size() < 33u)
            {
                const bool more = q > 0xfff4;
                const uint32_t n = more ? 0xfff4u : static_cast<uint32_t>(q);
                m.tags.push_back((static_cast<uint64_t>(source & 0x0fffffffu) << 32) | (more ? 0x30000000u : 0u) | n);
                q -= static_cast<int32_t>(n);
                source += n * 16u;
            }
            return m;
        }
        void writeFeed(const FeedCase &c)
        {
            put32(kFeed + 0x68u, c.data);
            put32(kFeed + 0x6cu, c.limit);
            put32(kFeed + 0x70u, c.end);
            put32(kFeed + 0x74u, c.cursor);
        }
    }

    int runW161IpuFeedDma()
    {
        const int before = counters().failures;
        const FeedCase cases[] = {
            {0x00200000u, 0x8000u, 0x400u, 0u},
            {0x00200000u, 0x8000u, 0x40fu, 0x100u},      // not at the limit: the rest is dropped
            {0x00200000u, 0x40fu, 0x40fu, 0x100u},       // at the limit: rounded up, cursor clamped to the limit
            {0x00200000u, 0x8000u, 0x100u, 0x100u},      // nothing
            {0x00200000u, 0x8000u, 0x100u, 0x200u},      // the end behind the cursor
            {0x00200000u, 0x100u, 0x100u, 0x101u},       // one byte behind, at the limit: still nothing
            {0x30200000u, 0x00fffff0u, 0x00fff400u, 0u}, // 0xfff4 quadwords and more: two tags
            {0x00200000u, 0x00fff400u, 0x000fff40u, 0u}, // exactly 0xfff4: one tag with id 0
            {0x00200000u, 0x7ffffff0u, 0x30000000u, 0u}, // more than 33 tags hold
        };
        constexpr uint32_t kTags = kData_Buf_IpuTags_t161;
        for (const FeedCase &c : cases)
            for (const bool parks : {false, true})
                for (const bool busy : {false, true})
                {
                    if (busy && parks)
                        continue;
                    World161 world;
                    GA2T_CHECK(world.ram != nullptr);
                    if (!world.ram)
                        return counters().failures - before;
                    auto &memory = world.runtime.memory();
                    const int semaphore = world.semaphore(parks ? 0 : 1);
                    put32(kData_Word_IpuFeedSema_t161, static_cast<uint32_t>(semaphore));
                    const FeedCase other{c.data + 0x1000u, c.limit, c.end + 0x100u, c.cursor + 0x40u};
                    writeFeed(parks ? other : c);
                    std::memset(mem(kTags), 0xee, 40u * 16u);
                    memory.writeIORegister(0x1000b400u, busy ? 0x100u : 0u);
                    memory.writeIORegister(0x1000b410u, 0x1110u);
                    memory.writeIORegister(0x1000b420u, 0x22u);
                    memory.writeIORegister(0x1000b430u, 0x3330u);
                    const uint64_t starts = memory.dmaStartCount();
                    bool done = false;
                    world.run(
                        [&](R5900Context &ctx, PS2Runtime &rt) {
                            (void)enter<&Game_StartIpuFeedDma_C05029>(kAddr_Game_StartIpuFeedDma_C05029, ctx, rt, {});
                            done = true;
                            GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp161);
                        },
                        [&](R5900Context &, PS2Runtime &rt) {
                            GA2T_CHECK(!done && world.waiters(semaphore) == 1u);
                            GA2T_CHECK(get32(kFeed + 0x74u) == other.cursor && get32(kTags) == 0xeeeeeeeeu);
                            GA2T_CHECK(memory.readIORegister(0x1000b430u) == 0x3330u && memory.dmaStartCount() == starts);
                            writeFeed(c);
                            rt.eeScheduler().signalSemaphore(semaphore, false);
                        });
                    GA2T_CHECK(done && world.count(semaphore) == 1);
                    const FeedModel m = busy ? FeedModel{false, c.cursor, {}} : feed(c);
                    GA2T_CHECK(get32(kFeed + 0x74u) == m.cursor);
                    for (uint32_t i = 0; i < m.tags.size(); ++i)
                        GA2T_CHECK(get64(kTags + 0x10u * i) == m.tags[i]);
                    GA2T_CHECK(get64(kTags + 0x10u * static_cast<uint32_t>(m.tags.size())) == 0xeeeeeeeeeeeeeeeeull);
                    if (m.started)
                    {
                        GA2T_CHECK(memory.readIORegister(0x1000b400u) == 0x30000105u);
                        GA2T_CHECK(memory.readIORegister(0x1000b410u) == 0u && memory.readIORegister(0x1000b420u) == 0u);
                        GA2T_CHECK(memory.readIORegister(0x1000b430u) == (kTags & 0x0fffffffu));
                        GA2T_CHECK(memory.dmaStartCount() == starts + 1u);
                    }
                    else
                    {
                        GA2T_CHECK(memory.readIORegister(0x1000b430u) == 0x3330u && memory.readIORegister(0x1000b420u) == 0x22u);
                        GA2T_CHECK(memory.dmaStartCount() == starts);
                    }
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161IpuFeedDma);

    // ---------------------------------------------------------------- C05826
    int runW161DelayThread()
    {
        const int before = counters().failures;
        constexpr uint32_t kState = kData_Data_D01288_t27; // alarm counter state, as in the t131 tests
        constexpr uint32_t kObj = 0x00c50000u, kObjNext = 0x00c51000u, kRec = 0x00c60000u;
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kName = 0x005033c0u, kHandler = 0x0028c5d8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kName = 0x004e7490u, kHandler = 0x00272498u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kName = 0x00511c30u, kHandler = 0x00299358u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kName = 0x00504850u, kHandler = 0x0028d658u;
#else
        constexpr uint32_t kName = 0x004e57f0u, kHandler = 0x002709d8u;
#endif
        enum Mode { kWaits, kNoInterrupts, kNoRecord, kNoSemaphore };
        for (const Mode mode : {kWaits, kNoInterrupts, kNoRecord, kNoSemaphore})
            for (const uint64_t microseconds : {0ull, 123456ull, 1000000ull})
            {
                World161 world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return counters().failures - before;
                strtodenv::seedDivisionTables();
                put32(kData_Word_836500_t131, mode == kNoRecord ? 0u : kRec);
                put32(kRec, 0u);
                put32(kState + 0xcu, 0x1feu);
                put32(kState + 0x10u, 0x7fffffffu);
                put32(kState + 0x14u, kObj);
                put32(kObj, kObjNext);
                put32(kData_Word_2d358c_t106, 5u);
                put32(kData_Word_2d3588_t106, 0u);
                world.runtime.memory().writeIORegister(0x10001010u, 0xc00u);
                const int probe = world.semaphore(0);
                const int expected = probe + 1;
                bool done = false;
                uint64_t result = 0u;
                const uint32_t sp = mode == kNoSemaphore ? 0x50u : kSp161;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        set(ctx, 4u, microseconds);
                        set(ctx, 16u, 0x1616u);
                        set(ctx, 17u, 0x1717u);
                        set(ctx, 29u, sp);
                        set(ctx, 31u, kReturnTo);
                        ctx.cop0_status = mode == kNoInterrupts ? (ctx.cop0_status & ~0x10000u) : (ctx.cop0_status | 0x10001u);
                        ctx.pc = kAddr_DelayThread;
                        ::ga2::abi::callin<&DelayThread, 0u>(::ga2::g_arena, &ctx, &rt);
                        result = get(ctx, 2u);
                        done = true;
                        GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == sp);
                    },
                    [&](R5900Context &, PS2Runtime &rt) {
                        GA2T_CHECK(mode == kWaits && !done);
                        const auto *sema = rt.eeScheduler().semaphore(expected);
                        GA2T_CHECK(sema != nullptr);
                        if (!sema)
                            return;
                        GA2T_CHECK(sema->count == 0 && sema->maxCount == 1 && sema->option == kName && sema->waiters.size() == 1u);
                        GA2T_CHECK(get32(kRec + 8u) == kHandler && get32(kRec + 0xcu) == static_cast<uint32_t>(expected));
                        const uint64_t ticks = microseconds * 0x8ca0000ull / 1000000ull;
                        GA2T_CHECK(get64(kObj + 0x20u) == ticks);
                        rt.eeScheduler().signalSemaphore(expected, false);
                    });
                GA2T_CHECK(done);
                // the semaphore is deleted again on every path
                GA2T_CHECK(world.runtime.eeScheduler().semaphore(expected) == nullptr);
                const uint64_t want = mode == kWaits ? 0ull
                                      : mode == kNoInterrupts ? 0xffffffff80008008ull
                                      : mode == kNoRecord ? 0xffffffff80008005ull
                                                          : 0xffffffff80008003ull;
                GA2T_CHECK(result == want);
                if (mode != kNoSemaphore)
                {
                    GA2T_CHECK(get64(kSp161 - 0x50u + 0x20u) == 0x1616u && get64(kSp161 - 0x50u + 0x30u) == 0x1717u);
                    GA2T_CHECK(get64(kSp161 - 0x50u + 0x40u) == kReturnTo);
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161DelayThread);

    // ---------------------------------------------------------------- C04591: the wait on the slot word
    int runW161SlotWait()
    {
        const int before = counters().failures;
        constexpr uint32_t kState = kData_Obj_PktState_t161;
        for (const uint32_t index : {0u, 2u})
        {
            World161 world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            // a time slice can end inside spin(): the dispatcher then re-enters by ctx->pc, the native's entry, which
            // on the real runtime is in the function table (the installed native)
            world.runtime.registerFunction(kAddr_Axl_WaitPacketSlot_C04591,
                                           &::ga2::abi::callin<&Axl_WaitPacketSlot_C04591, 0u>);
            const uint32_t slot = kState + 0xcu + index * 0x10u;
            put32(kState + 0x34u, index);
            put32(slot, 1u);
            bool done = false, wrote = false;
            uint64_t result = 99u;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    result = enter<&Axl_WaitPacketSlot_C04591>(kAddr_Axl_WaitPacketSlot_C04591, ctx, rt, {0u});
                    done = true;
                    GA2T_CHECK(ctx.pc == kReturnTo && get32(slot) == 0u);
                },
                [&](R5900Context &, PS2Runtime &) {
                    // same priority: runs when the waiter's time slice ends
                    wrote = true;
                    GA2T_CHECK(!done);
                    put32(slot, 0u);
                },
                1);
            GA2T_CHECK(wrote && done && result == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161SlotWait);
}
GA2_END_DISC_NS
