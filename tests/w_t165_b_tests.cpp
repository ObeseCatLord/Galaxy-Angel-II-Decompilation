// t165: art-free tests of the sound list lock C04410 and the removal of a list entry C04290. The lock's wait runs in the real
// EE scheduler on fibers: the holder of the other thread id wakes the sleeper. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t165.h"
#include "test_support.h"
#include "w_t36_support.h"

#include "runtime/ee_scheduler.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t165b
    {
        using ::ga2::gptr;
        using namespace ::t36test;

        constexpr uint32_t kSp = 0x01fc0000u, kEie = 0x10000u;
        constexpr uint32_t kFormatTables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kArray = 0x00a00000u;

        std::string g_printed;

        void captureEmit(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_printed.push_back(static_cast<char>(get(*ctx, 6u)));
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void seedFormatTable()
        {
            const uint32_t base = kFormatTables[GA2_DISC];
            for (unsigned index = 0u; index < 89u; ++index)
                put32(base + index * 4u, kFormatter + 0x7ccu);
            const auto bind = [&](const char *chars, uint32_t offset) {
                for (; *chars; ++chars)
                    put32(base + 4u * static_cast<uint32_t>(*chars - ' '), kFormatter + offset);
            };
            bind("-", 0xbc); bind("+", 0xc4); bind("0", 0xcc); bind("123456789", 0xd4);
            bind(".", 0x11c); bind(" ", 0x1a4); bind("#", 0x1ac); bind("l", 0x1b4); bind("h", 0x1bc);
            bind("o", 0x1c4); bind("x", 0x278); bind("X", 0x2a4); bind("di", 0x364); bind("u", 0x47c);
            bind("ef", 0x540); bind("s", 0x5a4); bind("c", 0x6e8); bind("p", 0x720);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            std::memcpy(mem(base - 0x18u), "0123456789ABCDEF", 16u);
        }

        void putText(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

        void seedLock(uint32_t owner, uint32_t index, uint32_t count)
        {
            put32(kData_Word_SoundLockOwner_t165, owner);
            *mem(kData_Byte_SoundLockCount_t165) = static_cast<uint8_t>(index);
            *mem(kData_Byte_SoundLockCount_t165 + 1u) = static_cast<uint8_t>(count);
        }

        // ---- the scheduler world of the lock test
        constexpr uint32_t kSetup = 0x00183f00u, kSleeper = 0x00184000u, kWaker = 0x00184200u, kFinisher = 0x00184400u;
        struct World
        {
            bool cxx = false;
            int sleeper = 0, waker = 0;
            uint32_t start = 0; // queue write index at the start
            int32_t result = 0x55;
            uint32_t ownerSeen = 0, countSeen = 0, queued = 0, status = 0;
            bool resumed = false, wakerDone = false;
        };
        World *g_world = nullptr;

        int32_t cxxCaller()
        {
            return C04410();
        }

        void sleeperFn(uint8_t *ram, R5900Context *ctx, PS2Runtime *rt)
        {
            if (ctx->pc == kSleeper)
            {
                ctx->pc = kSleeper + 8u;
                set(*ctx, 31u, kSleeper + 8u);
                if (!rt->dispatchGuestBranch(ram, ctx, g_world->cxx ? kSleeper + 0x100u : kAddr_C04410, kSleeper, kSleeper + 8u,
                                             PS2Runtime::GuestBranchKind::DirectCall, "jal"))
                    return;
            }
            g_world->result = static_cast<int32_t>(get(*ctx, 2u));
            g_world->resumed = true;
            g_world->status = ctx->cop0_status;
            ctx->pc = 0u;
        }

        void wakerFn(uint8_t *ram, R5900Context *ctx, PS2Runtime *rt)
        {
            if (ctx->pc == kWaker)
            {
                g_world->ownerSeen = get32(kData_Word_SoundLockOwner_t165);
                g_world->countSeen = *mem(kData_Byte_SoundLockCount_t165);
                g_world->queued = get32(kData_Obj_SoundLockQueue_t165 + g_world->start * 4u);
                put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
                ctx->pc = kWaker + 8u;
                set(*ctx, 3u, 0x33u);
                set(*ctx, 4u, g_world->queued);
                rt->handleSyscall(ram, ctx);
                return;
            }
            g_world->wakerDone = true;
            ctx->pc = 0u;
        }

        void finisherFn(uint8_t *, R5900Context *ctx, PS2Runtime *rt)
        {
            rt->requestStop();
            ctx->pc = 0u;
        }

        void setupFn(uint8_t *, R5900Context *ctx, PS2Runtime *rt)
        {
            auto &scheduler = rt->eeScheduler();
            const uint32_t entries[]{kSleeper, kWaker, kFinisher};
            const int priorities[]{5, 10, 127};
            int ids[3]{};
            for (int i = 0; i < 3; ++i)
            {
                EeThreadCreateParams params{};
                params.entry = entries[i];
                params.stack = 0x01c00000u + i * 0x8000u;
                params.stackSize = 0x4000u;
                params.priority = priorities[i];
                ids[i] = scheduler.createThread(params);
                scheduler.startThread(ids[i], 0u, *ctx, false);
            }
            g_world->sleeper = ids[0];
            g_world->waker = ids[1];
            ctx->pc = 0u;
        }

        void runWorld(World &world)
        {
            std::string fibers, level;
            const char *oldFibers = std::getenv("GA2_EE_FIBERS"), *oldLevel = std::getenv("GA2_EE_FIBERS_LEVEL");
            const bool hadFibers = oldFibers != nullptr, hadLevel = oldLevel != nullptr;
            if (hadFibers) fibers = oldFibers;
            if (hadLevel) level = oldLevel;
            const ::ga2::Env before = ::ga2::g_env;
            uint8_t *const arenaBefore = ::ga2::g_arena;
            setenv("GA2_EE_FIBERS", "1", 1);
            setenv("GA2_EE_FIBERS_LEVEL", "3", 1);
            {
                PS2Runtime runtime;
                const bool ready = runtime.memory().initialize();
                GA2T_CHECK(ready);
                if (ready)
                {
                    uint8_t *const ram = runtime.memory().getRDRAM();
                    const std::pair<uint32_t, PS2Runtime::RecompiledFunction> entries[]{
                        {kSetup, &setupFn},
                        {kSleeper, &sleeperFn},
                        {kSleeper + 8u, &sleeperFn},
                        {kSleeper + 0x100u, &::ga2::abi::callin<&cxxCaller, 0u>},
                        {kWaker, &wakerFn},
                        {kWaker + 8u, &wakerFn},
                        {kFinisher, &finisherFn},
                        {kAddr_C04410, &::ga2::abi::callin<&C04410, 0u>}};
                    std::vector<std::pair<uint32_t, PS2Runtime::RecompiledFunction>> saved;
                    for (const auto &e : entries)
                    {
                        saved.emplace_back(e.first, runtime.hasFunction(e.first) ? runtime.lookupFunction(e.first)
                                                                                : PS2Runtime::RecompiledFunction{});
                        GA2T_CHECK(runtime.registerFunction(e.first, e.second));
                    }
                    // the guest words live in this runtime's memory
                    uint8_t *const arena = ::ga2::g_arena;
                    std::memcpy(ram + kData_Word_SoundLockOwner_t165, arena + kData_Word_SoundLockOwner_t165, 8u);
                    g_world = &world;
                    R5900Context main{};
                    main.pc = kSetup;
                    set(main, 28u, 0x00400000u);
                    set(main, 29u, 0x01f00000u);
                    runtime.eeScheduler().reset(ram, main);
                    runtime.eeScheduler().run();
                    g_world = nullptr;
                    std::memcpy(arena + kData_Word_SoundLockOwner_t165, ram + kData_Word_SoundLockOwner_t165, 8u);
                    for (auto it = saved.rbegin(); it != saved.rend(); ++it)
                        runtime.registerFunction(it->first, it->second);
                }
            }
            // the runtime above is gone: the natives' arena and context must not point into it any more
            ::ga2::g_env = before;
            ::ga2::g_arena = arenaBefore;
            if (hadFibers) setenv("GA2_EE_FIBERS", fibers.c_str(), 1); else unsetenv("GA2_EE_FIBERS");
            if (hadLevel) setenv("GA2_EE_FIBERS_LEVEL", level.c_str(), 1); else unsetenv("GA2_EE_FIBERS_LEVEL");
        }

        // ---- the list
        struct List
        {
            uint32_t next, key;
        };
        void seedList(uint32_t head, uint32_t count, uint32_t first, const std::vector<std::pair<uint32_t, List>> &entries)
        {
            std::memset(mem(kArray), 0xcd, 20u * 16u);
            put32(kData_Ptr_SoundList_t165, head);
            put32(kData_Half_SoundListCount_t165, 0x12340000u | count);
            put32(kData_Word_SoundListFree_t165, 9u);
            put32(kArray + 8u, first);
            for (const auto &e : entries)
            {
                put32(kArray + e.first * 20u, e.second.key);
                put32(kArray + e.first * 20u + 8u, e.second.next);
            }
        }
    }

    int runW165SoundLock()
    {
        using namespace t165b;
        const int before = ::ga2test::counters().failures;
        // free lock and recursive lock: the owner word gets the running thread's id, nothing is queued
        for (const bool guest : {false, true})
            for (const bool own : {false, true})
            {
                installArena();
                R5900Context *const old = ::ga2::g_env.ctx;
                auto &ctx = installContext();
                {
                    RuntimeScope scope(ctx);
                    GA2T_CHECK(scope.ready);
                    ctx.pc = 0x00104000u;
                    const int32_t self = GetThreadId();
                    set(ctx, 16u, 0x1111222233334444ull);
                    set(ctx, 17u, 0x5555666677778888ull);
                    set(ctx, 29u, kSp);
                    set(ctx, 31u, 0x99900000108000ull);
                    seedLock(own ? static_cast<uint32_t>(self) : 0xffffffffu, 3u, 7u);
                    put32(kData_Obj_SoundLockQueue_t165 + 12u, 0xabababab);
                    int32_t got;
                    if (guest)
                    {
                        ctx.pc = kAddr_C04410;
                        ::ga2::abi::callin<&C04410, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                        got = static_cast<int32_t>(get(ctx, 2u));
                        GA2T_CHECK(ctx.pc == 0x00108000u);
                    }
                    else
                        got = C04410();
                    GA2T_CHECK(got == -1);
                    GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == static_cast<uint32_t>(self));
                    GA2T_CHECK(*mem(kData_Byte_SoundLockCount_t165) == 3u);
                    GA2T_CHECK(get32(kData_Obj_SoundLockQueue_t165 + 12u) == 0xabababab);
                    GA2T_CHECK(get(ctx, 29u) == kSp);
                    GA2T_CHECK(::ga2::load<uint64_t>(kSp - 0x20u) == 0x1111222233334444ull);
                    GA2T_CHECK(::ga2::load<uint64_t>(kSp - 0x18u) == 0x5555666677778888ull);
                    GA2T_CHECK(::ga2::load<uint64_t>(kSp - 0x10u) == 0x99900000108000ull);
                }
                ::ga2::g_env.ctx = old;
            }
        // another thread owns the lock: queued, asleep until woken, then the owner. Index 255 wraps the byte.
        for (const bool cxx : {false, true})
            for (const uint32_t start : {0u, 3u, 255u})
            {
                installArena();
                R5900Context *const old = ::ga2::g_env.ctx;
                seedLock(0x7777u, start, 7u);
                World world;
                world.cxx = cxx;
                world.start = start;
                runWorld(world);
                GA2T_CHECK(world.resumed && world.wakerDone);
                GA2T_CHECK(world.result == 0); // SleepThread's v0 is passed on; this runtime returns KE_OK
                GA2T_CHECK(world.ownerSeen == 0x7777u);    // the owner is not written before the sleep
                GA2T_CHECK(world.countSeen == ((start + 1u) & 0xffu));
                GA2T_CHECK(world.queued == static_cast<uint32_t>(world.sleeper));
                GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == static_cast<uint32_t>(world.sleeper));
                GA2T_CHECK(*mem(kData_Byte_SoundLockCount_t165 + 1u) == 7u);
                ::ga2::g_env.ctx = old;
            }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW165SoundLock);

    int runW165SoundRemove()
    {
        using namespace t165b;
        const int before = ::ga2test::counters().failures;
        struct Case
        {
            bool hasList;
            uint32_t count;
            uint64_t id;
            int found; // index of the entry that goes, or 0
            const char *printed;
        };
        // head (index 0) -> 2 (key 5) -> 4 (key 9) -> 1 (key 0x80000001)
        const std::vector<std::pair<uint32_t, List>> list{{2u, {4u, 5u}}, {4u, {1u, 9u}}, {1u, {6u, 0x80000001u}}};
        const Case cases[]{
            {false, 3u, 5u, 0, "A!|B!|"},
            {true, 0u, 5u, 0, "C!|D!|"},
            {true, 3u, 5u, 2, ""},
            {true, 3u, 9u, 4, ""},
            {true, 3u, 0xffffffff80000001ull, 1, ""},
            {true, 3u, 0x80000001u, 0, "C!|E=80000001!|"},  // zero-extended: below the sign-extended key
            {true, 3u, 4u, 0, "C!|E=4!|"},                  // below the first key
            {true, 3u, 6u, 0, "C!|E=6!|"},                  // between keys
            {true, 3u, 0x100000005ull, 0, "C!|E=5!|"},      // the whole register is compared
            {true, 2u, 0xffffffff80000001ull, 0, "C!|E=80000001!|"}, // the count ends the walk before the third entry
        };
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                installArena();
                R5900Context *const old = ::ga2::g_env.ctx;
                auto &ctx = installContext();
                {
                    RuntimeScope scope(ctx);
                    GA2T_CHECK(scope.ready);
                    auto &runtime = scope.runtime;
                    const uint32_t kEmit = kAddr_Libc_EmitBufferedDiagnosticChar_C05842;
                    const std::pair<uint32_t, PS2Runtime::RecompiledFunction> handlers[]{
                        {kFormatter + 0x59cu, &captureEmit},
                        {kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>},
                        {kEmit, &captureEmit}};
                    std::vector<std::pair<uint32_t, PS2Runtime::RecompiledFunction>> saved;
                    for (const auto &h : handlers)
                    {
                        saved.emplace_back(h.first, runtime.hasFunction(h.first) ? runtime.lookupFunction(h.first)
                                                                                : PS2Runtime::RecompiledFunction{});
                        GA2T_CHECK(runtime.registerFunction(h.first, h.second));
                    }
                    seedFormatTable();
                    putText(kData_Str_SoundNoListA_t165, "A!|");
                    putText(kData_Str_SoundNoListB_t165, "B!|");
                    putText(kData_Str_SoundError_t165, "C!|");
                    putText(kData_Str_SoundEmpty_t165, "D!|");
                    putText(kData_Str_SoundUnknown_t165, "E=%x!|");
                    seedList(c.hasList ? kArray : 0u, c.count, 2u, list);
                    seedLock(0xffffffffu, 0u, 0u); // the release finds an empty queue
                    std::vector<uint8_t> start(mem(kArray), mem(kArray) + 20u * 16u);
                    set(ctx, 16u, 0x1111222233334444ull);
                    set(ctx, 29u, kSp);
                    set(ctx, 31u, 0x0000000000108000ull);
                    ctx.cop0_status |= kEie;
                    g_printed.clear();
                    int32_t got;
                    if (guest)
                    {
                        set(ctx, 4u, c.id);
                        ctx.pc = kAddr_C04290;
                        ::ga2::abi::callin<&C04290, 0u>(::ga2::g_arena, &ctx, &runtime);
                        got = static_cast<int32_t>(get(ctx, 2u));
                        GA2T_CHECK(ctx.pc == 0x00108000u);
                    }
                    else
                    {
                        ctx.pc = 0x00104000u;
                        got = C04290(c.id);
                        GA2T_CHECK(ctx.pc == 0x00104000u);
                    }
                    std::string printed;
                    for (const char ch : g_printed)
                        if (ch != '\0')
                            printed.push_back(ch);
                    GA2T_CHECK(printed == c.printed);
                    GA2T_CHECK(got == (c.found ? 0 : -1));
                    GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu); // released
                    GA2T_CHECK(get(ctx, 16u) == 0x1111222233334444ull && get(ctx, 29u) == kSp);
                    std::vector<uint8_t> expected = start;
                    const auto word = [&](uint32_t index, uint32_t offset, uint32_t value) {
                        std::memcpy(expected.data() + index * 20u + offset, &value, 4u);
                    };
                    uint32_t used = c.count, free = 9u;
                    if (c.found)
                    {
                        // the predecessor in the chain 0 -> 2 -> 4 -> 1
                        const uint32_t previous = c.found == 2 ? 0u : c.found == 4 ? 2u : 4u;
                        const uint32_t next = c.found == 2 ? 4u : c.found == 4 ? 1u : 6u;
                        expected[c.found * 20u + 0x10u] = 0u;
                        word(c.found, 0xcu, 0u);
                        word(previous, 8u, next);
                        word(c.found, 8u, 9u);
                        used = c.count - 1u;
                        free = static_cast<uint32_t>(c.found);
                    }
                    GA2T_CHECK(std::vector<uint8_t>(mem(kArray), mem(kArray) + 20u * 16u) == expected);
                    GA2T_CHECK(get32(kData_Half_SoundListCount_t165) == (0x12340000u | used));
                    GA2T_CHECK(get32(kData_Word_SoundListFree_t165) == free);
                    for (const auto &h : saved)
                        runtime.registerFunction(h.first, h.second);
                }
                ::ga2::g_env.ctx = old;
            }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW165SoundRemove);
}
GA2_END_DISC_NS
