#include "ga2gen.h"

#include "test_support.h"

#include "runtime/ee_scheduler.h"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>

// The scheduler leaves run in the real EE scheduler on fibers. Each scenario runs twice: with a model of the recompiled
// leaf (`addiu v1; syscall; jr ra`, the three words of the listing) and with the native behind its call-in thunk. Both
// runs must give the expected event order and values, and must agree register for register.

GA2_BEGIN_DISC_NS

namespace tests
{
    namespace t156
    {
        constexpr uint32_t kSetup = 0x00183f00u;
        constexpr uint32_t kThreadBase = 0x00184000u, kThreadSpan = 0x200u;
        constexpr uint32_t kHandlerPc = 0x00186000u, kCxxCaller = 0x00186100u;
        constexpr uint32_t kResultWord = 0x00300000u;
        constexpr uint64_t kHiLane = 0x14567890abcdef01ull;
        constexpr uint64_t kJunk = 0x5a5a5a5a00000000ull;
        constexpr int kSlots = 5, kFinisher = 4;

        constexpr uint64_t s32(int64_t v) { return static_cast<uint64_t>(v); }

        struct Regs
        {
            std::array<uint64_t, 32> lo{}, hi{};
            uint32_t pc = 0;
            bool operator==(const Regs &o) const { return lo == o.lo && hi == o.hi && pc == o.pc; }
        };

        Regs snapshot(const R5900Context &c)
        {
            Regs r;
            for (int i = 0; i < 32; ++i)
            {
                r.lo[i] = static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[i]));
                r.hi[i] = static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(c.r[i], 8)));
            }
            r.pc = c.pc;
            return r;
        }

        struct Outcome
        {
            std::vector<int64_t> log;
            std::vector<Regs> regs;
            uint64_t cycles = 0;
        };

        struct Env
        {
            uint8_t *ram;
            R5900Context *ctx;
            PS2Runtime *rt;
            EeScheduler &sched() const { return rt->eeScheduler(); }
        };
        // false: leave the guest function (the call was not completed in place)
        using Step = std::function<bool(Env &)>;

        struct ThreadSpec
        {
            int priority = 0; // 0: the slot is unused
            bool start = true;
            std::vector<Step> steps;
        };

        struct World
        {
            std::array<ThreadSpec, kSlots> threads;
            std::array<int, kSlots> id{};
            std::function<void(Env &)> setup;
            Outcome out;
        };
        World *g_world = nullptr;
        int g_cxxDestroyed = 0, g_cxxAfter = 0;

        void note(int64_t v) { g_world->out.log.push_back(v); }

        template<int Slot>
        void threadFn(uint8_t *ram, R5900Context *ctx, PS2Runtime *rt)
        {
            const uint32_t base = kThreadBase + Slot * kThreadSpan;
            Env env{ram, ctx, rt};
            while (ctx->pc != 0u)
            {
                const uint32_t index = (ctx->pc - base) / 8u;
                if (index >= g_world->threads[Slot].steps.size())
                {
                    ctx->pc = 0u;
                    return;
                }
                ctx->pc = base + 8u * (index + 1u);
                if (!g_world->threads[Slot].steps[index](env))
                    return;
            }
        }

        constexpr PS2Runtime::RecompiledFunction kThreadFns[kSlots] = {
            &threadFn<0>, &threadFn<1>, &threadFn<2>, &threadFn<3>, &threadFn<4>};

        // The recompiled leaf.
        template<uint32_t Entry, int32_t Number>
        void originalLeaf(uint8_t *ram, R5900Context *ctx, PS2Runtime *rt)
        {
            if (ctx->pc == Entry)
            {
                ::ga2::abi::setScalarReg(ctx->r[3], static_cast<uint64_t>(static_cast<int64_t>(Number)));
                ctx->pc = Entry + 8u;
                rt->handleSyscall(ram, ctx);
            }
            ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        }

        void jrRa(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        }

        struct Leaf
        {
            uint32_t address;
            PS2Runtime::RecompiledFunction original, native;
        };

#define T156_LEAF(fn, number)                                                                                          \
    Leaf { kAddr_##fn, &originalLeaf<kAddr_##fn, number>, &::ga2::abi::callin<&fn, 0u> }

        const Leaf kSleep = T156_LEAF(SleepThread, 0x32);
        const Leaf kWaitFlag = T156_LEAF(RFU086_WaitEvnetFlag, 0x56);
        const Leaf kPriority = T156_LEAF(ChangeThreadPriority, 0x29);
        const Leaf kRotate = T156_LEAF(RotateThreadReadyQueue, 0x2b);
        const Leaf kSuspend = T156_LEAF(SuspendThread, 0x37);
        const Leaf kISuspend = T156_LEAF(_iSuspendThread, -0x38);
        const Leaf kStart = T156_LEAF(_StartThread, 0x22);
        const Leaf kExit = T156_LEAF(ExitThread, 0x23);
        const Leaf kExitDelete = T156_LEAF(ExitDeleteThread, 0x24);
        const Leaf kProgramExit = T156_LEAF(_Exit, 0x04);
        const std::array<Leaf, 10> kLeaves = {kSleep, kWaitFlag, kPriority, kRotate, kSuspend,
                                              kISuspend, kStart, kExit, kExitDelete, kProgramExit};

        // ---- step builders

        Step mark(int64_t v)
        {
            return [v](Env &) { note(v); return true; };
        }

        Step act(std::function<void(Env &)> f)
        {
            return [f](Env &e) { f(e); return true; };
        }

        // jal leaf: a0..a3 as given (distinct high lanes), recognisable v0/v1.
        Step call(const Leaf &leaf, std::function<std::array<uint64_t, 4>()> args)
        {
            const Leaf *l = &leaf;
            return [l, args](Env &e) {
                const uint32_t fallthrough = e.ctx->pc;
                const auto a = args();
                for (int i = 0; i < 4; ++i)
                    e.ctx->r[4 + i] = _mm_set_epi64x(static_cast<int64_t>(kHiLane + i), static_cast<int64_t>(a[i]));
                e.ctx->r[2] = _mm_set_epi64x(static_cast<int64_t>(kHiLane), -1);
                e.ctx->r[3] = _mm_set_epi64x(static_cast<int64_t>(kHiLane), -2);
                e.ctx->r[31] = _mm_set_epi64x(static_cast<int64_t>(kHiLane), fallthrough);
                return e.rt->dispatchGuestBranch(e.ram, e.ctx, l->address, fallthrough - 8u, fallthrough,
                                                 PS2Runtime::GuestBranchKind::DirectCall, "jal");
            };
        }

        // After a call: keep every register and log v0.
        Step returned()
        {
            return act([](Env &e) {
                g_world->out.regs.push_back(snapshot(*e.ctx));
                note(_mm_cvtsi128_si64(e.ctx->r[2]));
            });
        }

        // A kernel call made by the other (recompiled) threads.
        Step kernel(int32_t number, std::function<std::array<uint32_t, 3>()> args)
        {
            return [number, args](Env &e) {
                const auto a = args();
                ::ga2::abi::setScalarReg((e.ctx)->r[4], a[0]);
                ::ga2::abi::setScalarReg((e.ctx)->r[5], a[1]);
                ::ga2::abi::setScalarReg((e.ctx)->r[6], a[2]);
                ::ga2::abi::setScalarReg((e.ctx)->r[3], static_cast<uint64_t>(static_cast<int64_t>(number)));
                e.rt->handleSyscall(e.ram, e.ctx);
                return true;
            };
        }

        uint64_t idOf(int slot) { return kJunk | static_cast<uint32_t>(g_world->id[slot]); }
        uint32_t tid(int slot) { return static_cast<uint32_t>(g_world->id[slot]); }

        std::function<std::array<uint64_t, 4>()> noArgs()
        {
            return [] { return std::array<uint64_t, 4>{kJunk | 1u, kJunk | 2u, kJunk | 3u, kJunk | 4u}; };
        }
        std::function<std::array<uint64_t, 4>()> ofId(int slot, uint64_t a1 = kJunk | 2u)
        {
            return [slot, a1] { return std::array<uint64_t, 4>{idOf(slot), a1, kJunk | 3u, kJunk | 4u}; };
        }
        std::function<std::array<uint64_t, 4>()> literal(uint64_t a0, uint64_t a1 = kJunk | 2u, uint64_t a2 = kJunk | 3u,
                                                         uint64_t a3 = kJunk | 4u)
        {
            return [=] { return std::array<uint64_t, 4>{a0, a1, a2, a3}; };
        }

        // Status, wait reason and priority of a thread, or -1 when it has no record.
        int64_t stateOf(Env &e, int slot)
        {
            const GuestThread *t = e.sched().thread(g_world->id[slot]);
            if (!t)
                return -1;
            return static_cast<int64_t>(t->status) * 1000000 + static_cast<int64_t>(t->wait.reason) * 1000 +
                   t->currentPriority;
        }
        int64_t state(EeThreadStatus s, EeWaitReason r, int priority)
        {
            return static_cast<int64_t>(s) * 1000000 + static_cast<int64_t>(r) * 1000 + priority;
        }
        Step logState(int slot)
        {
            return act([slot](Env &e) { note(stateOf(e, slot)); });
        }

        // Where a thread that is inside a leaf stands: v1 (the call number) and pc relative to the leaf.
        Step logParked(int slot, const Leaf &leaf)
        {
            const uint32_t address = leaf.address;
            return act([slot, address](Env &e) {
                const GuestThread *t = e.sched().thread(g_world->id[slot]);
                if (!t)
                {
                    note(-1);
                    return;
                }
                note(_mm_cvtsi128_si64(t->context.r[3]));
                note(static_cast<int64_t>(t->context.pc) - static_cast<int64_t>(address));
            });
        }

        void setupFn(uint8_t *ram, R5900Context *ctx, PS2Runtime *rt)
        {
            Env env{ram, ctx, rt};
            auto &scheduler = rt->eeScheduler();
            for (int slot = 0; slot < kSlots; ++slot)
            {
                const ThreadSpec &spec = g_world->threads[slot];
                if (spec.priority == 0)
                    continue;
                EeThreadCreateParams params{};
                params.entry = kThreadBase + slot * kThreadSpan;
                params.stack = 0x01c00000u + slot * 0x8000u;
                params.stackSize = 0x4000u;
                params.priority = spec.priority;
                g_world->id[slot] = scheduler.createThread(params);
                if (spec.start)
                    scheduler.startThread(g_world->id[slot], 0u, *ctx, false);
            }
            if (g_world->setup)
                g_world->setup(env);
            ctx->pc = 0u;
        }

        struct FiberSetting
        {
            std::string fibers, level;
            bool hadFibers = false, hadLevel = false;
            FiberSetting()
            {
                if (const char *v = std::getenv("GA2_EE_FIBERS")) { hadFibers = true; fibers = v; }
                if (const char *v = std::getenv("GA2_EE_FIBERS_LEVEL")) { hadLevel = true; level = v; }
                setenv("GA2_EE_FIBERS", "1", 1);
                setenv("GA2_EE_FIBERS_LEVEL", "3", 1);
            }
            ~FiberSetting()
            {
                if (hadFibers) setenv("GA2_EE_FIBERS", fibers.c_str(), 1); else unsetenv("GA2_EE_FIBERS");
                if (hadLevel) setenv("GA2_EE_FIBERS_LEVEL", level.c_str(), 1); else unsetenv("GA2_EE_FIBERS_LEVEL");
            }
        };

        Outcome runOnce(World world, bool native)
        {
            using ::ga2test::counters;
            FiberSetting fibers;
            PS2Runtime runtime;
            const bool initialized = runtime.memory().initialize();
            GA2T_CHECK(initialized);
            if (!initialized)
                return {};
            uint8_t *const ram = runtime.memory().getRDRAM();

            std::vector<std::pair<uint32_t, PS2Runtime::RecompiledFunction>> saved;
            const auto put = [&](uint32_t address, PS2Runtime::RecompiledFunction fn) {
                saved.emplace_back(address, runtime.hasFunction(address) ? runtime.lookupFunction(address)
                                                                         : PS2Runtime::RecompiledFunction{});
                GA2T_CHECK(runtime.registerFunction(address, fn));
            };
            for (const Leaf &leaf : kLeaves)
            {
                put(leaf.address, native ? leaf.native : leaf.original);
                put(leaf.address + 8u, native ? &jrRa : leaf.original);
            }
            put(kSetup, &setupFn);

            world.threads[kFinisher].priority = 127;
            world.threads[kFinisher].start = true;
            world.threads[kFinisher].steps = {act([](Env &e) {
                for (int slot = 0; slot < kFinisher; ++slot)
                    if (g_world->threads[slot].priority != 0)
                    {
                        note(1000 + slot);
                        note(stateOf(e, slot));
                    }
                e.rt->requestStop();
                e.ctx->pc = 0u;
            })};
            for (int slot = 0; slot < kSlots; ++slot)
                for (uint32_t i = 0; i <= world.threads[slot].steps.size(); ++i)
                    put(kThreadBase + slot * kThreadSpan + 8u * i, kThreadFns[slot]);

            g_world = &world;
            R5900Context main{};
            main.pc = kSetup;
            ::ga2::abi::setScalarReg(main.r[28], 0x00400000u);
            ::ga2::abi::setScalarReg(main.r[29], 0x01f00000u);
            runtime.eeScheduler().reset(ram, main);
            runtime.eeScheduler().run();
            world.out.cycles = runtime.eeScheduler().eeCycleCount();
            g_world = nullptr;
            for (auto it = saved.rbegin(); it != saved.rend(); ++it)
                runtime.registerFunction(it->first, it->second);
            return world.out;
        }

        // The finisher's report of one slot, appended to the expected log.
        void ends(std::vector<int64_t> &log, std::initializer_list<int64_t> states)
        {
            int slot = 0;
            for (const int64_t s : states)
            {
                log.push_back(1000 + slot++);
                log.push_back(s);
            }
        }

        // Runs both variants and checks both against the expected log.
        Outcome compare(const char *name, const World &world, const std::vector<int64_t> &expected)
        {
            using ::ga2test::counters;
            const Outcome original = runOnce(world, false);
            const Outcome native = runOnce(world, true);
            const int before = counters().failures;
            GA2T_CHECK(original.log == expected);
            GA2T_CHECK(native.log == expected);
            GA2T_CHECK(native.regs == original.regs);
            GA2T_CHECK(native.cycles == original.cycles);
            if (counters().failures != before)
            {
                std::fprintf(stderr, "scenario %s (cycles %llu/%llu)\n", name,
                             static_cast<unsigned long long>(original.cycles),
                             static_cast<unsigned long long>(native.cycles));
                for (const Outcome *o : {&original, &native})
                {
                    std::fprintf(stderr, "  log:");
                    for (const int64_t v : o->log)
                        std::fprintf(stderr, " %lld", static_cast<long long>(v));
                    std::fprintf(stderr, "\n");
                }
            }
            return native;
        }

        // The registers after a returned call: v1 = the number, a0.. as passed, upper lanes and pc/ra kept.
        void checkRegs(const Outcome &o, size_t index, int64_t number, uint64_t a0, int slot, uint32_t returnStep)
        {
            using ::ga2test::counters;
            GA2T_CHECK(o.regs.size() > index);
            if (o.regs.size() <= index)
                return;
            const Regs &r = o.regs[index];
            const uint32_t ra = kThreadBase + slot * kThreadSpan + 8u * returnStep;
            GA2T_CHECK(r.lo[3] == static_cast<uint64_t>(number));
            GA2T_CHECK(r.hi[3] == kHiLane);
            GA2T_CHECK(r.lo[4] == a0);
            for (int i = 0; i < 4; ++i)
                GA2T_CHECK(r.hi[4 + i] == kHiLane + i);
            GA2T_CHECK(r.hi[2] == 0u);
            GA2T_CHECK(static_cast<uint32_t>(r.lo[31]) == ra);
            GA2T_CHECK(r.lo[29] == 0x01c04000u + slot * 0x8000u);
        }

        constexpr auto Run = EeThreadStatus::Running;
        constexpr auto Ready = EeThreadStatus::Ready;
        constexpr auto Waiting = EeThreadStatus::Waiting;
        constexpr auto Suspended = EeThreadStatus::Suspended;
        constexpr auto Dormant = EeThreadStatus::Dormant;
        constexpr auto None = EeWaitReason::None;

        // A: priority 5, one leaf call between two marks.
        World oneCall(const Leaf &leaf, std::function<std::array<uint64_t, 4>()> args, std::vector<Step> other,
                      int otherPriority = 10)
        {
            World w;
            w.threads[0] = {5, true, {mark(10), call(leaf, args), returned(), mark(11)}};
            w.threads[1] = {otherPriority, true, std::move(other)};
            return w;
        }

        void sleepScenarios()
        {
            using ::ga2test::counters;
            const int64_t dormantA = state(Dormant, None, 5), dormantB = state(Dormant, None, 10);
            {
                // park, then WakeupThread from a lower priority thread
                World w = oneCall(kSleep, noArgs(),
                                  {mark(20), logState(0), logParked(0, kSleep),
                                   kernel(0x33, [] { return std::array<uint32_t, 3>{tid(0), 0, 0}; }), mark(21)});
                std::vector<int64_t> log = {10, 20, state(Waiting, EeWaitReason::Sleep, 5), 0x32, 8, 0, 11, 21};
                ends(log, {dormantA, dormantB});
                const Outcome o = compare("sleep, wakeup", w, log);
                checkRegs(o, 0, 0x32, kJunk | 1u, 0, 2);
            }
            {
                // the wait is released: v0 is KE_RELEASE_WAIT
                World w = oneCall(kSleep, noArgs(),
                                  {mark(20), kernel(0x2d, [] { return std::array<uint32_t, 3>{tid(0), 0, 0}; }),
                                   mark(21)});
                std::vector<int64_t> log = {10, 20, -418, 11, 21};
                ends(log, {dormantA, dormantB});
                compare("sleep, released", w, log);
            }
            {
                // a wakeup already pending: no switch
                World w = oneCall(kSleep, noArgs(), {mark(20)});
                w.setup = [](Env &e) { e.sched().wakeupThread(g_world->id[0], false); };
                std::vector<int64_t> log = {10, 0, 11, 20};
                ends(log, {dormantA, dormantB});
                compare("sleep, pending wakeup", w, log);
            }
            {
                // nobody wakes it: the call does not return
                World w = oneCall(kSleep, noArgs(), {mark(20)});
                std::vector<int64_t> log = {10, 20};
                ends(log, {state(Waiting, EeWaitReason::Sleep, 5), dormantB});
                const Outcome o = compare("sleep, never woken", w, log);
                GA2T_CHECK(o.regs.empty());
            }
        }

        std::array<uint64_t, 4> flagArgs(int flag, uint64_t bits, uint64_t mode, uint64_t result)
        {
            return {kJunk | static_cast<uint32_t>(flag), kJunk | bits, kJunk | mode, kJunk | result};
        }

        void eventFlagScenarios()
        {
            const int64_t dormantA = state(Dormant, None, 5), dormantB = state(Dormant, None, 10);
            const auto word = [] {
                return act([](Env &e) {
                    uint32_t v;
                    std::memcpy(&v, e.ram + kResultWord, 4);
                    note(v);
                });
            };
            const auto bits = [] { return act([](Env &e) { note(e.sched().eventFlag(1)->bits); }); };
            const auto make = [](uint32_t initial) {
                return [initial](Env &e) {
                    note(e.sched().createEventFlag(initial, 0u, 0u));
                    const uint32_t poison = 0xdeadbeefu;
                    std::memcpy(e.ram + kResultWord, &poison, 4);
                };
            };
            {
                // blocks until SetEventFlag satisfies OR|CLEAR
                World w = oneCall(kWaitFlag, [] { return flagArgs(1, 0x6, 0x11, kResultWord); },
                                  {mark(20), logState(0), logParked(0, kWaitFlag), word(),
                                   kernel(0x52, [] { return std::array<uint32_t, 3>{1u, 0x8u, 0}; }), mark(21),
                                   kernel(0x52, [] { return std::array<uint32_t, 3>{1u, 0x2u, 0}; }), mark(22)});
                w.threads[0].steps.insert(w.threads[0].steps.begin() + 3, {word(), bits()});
                w.setup = make(0x1u);
                std::vector<int64_t> log = {1, 10, 20, state(Waiting, EeWaitReason::EventFlag, 5), 0x56, 8,
                                            0xdeadbeefll, 21, 0, 0xb, 0x9, 11, 22};
                ends(log, {dormantA, dormantB});
                const Outcome o = compare("event flag, set", w, log);
                checkRegs(o, 0, 0x56, kJunk | 1u, 0, 2);
            }
            {
                // the flag is deleted under the waiter: KE_WAIT_DELETE
                World w = oneCall(kWaitFlag, [] { return flagArgs(1, 0x6, 0x0, kResultWord); },
                                  {mark(20), kernel(0x51, [] { return std::array<uint32_t, 3>{1u, 0, 0}; }),
                                   mark(21)});
                w.setup = make(0u);
                std::vector<int64_t> log = {1, 10, 20, -425, 11, 21};
                ends(log, {dormantA, dormantB});
                compare("event flag, deleted", w, log);
            }
            {
                // satisfied at once (AND, CLEAR_ALL): no switch, the bits are written
                World w = oneCall(kWaitFlag, [] { return flagArgs(1, 0x3, 0x20, kResultWord); }, {mark(20)});
                w.threads[0].steps.insert(w.threads[0].steps.begin() + 3, {word(), bits()});
                w.setup = make(0xfu);
                std::vector<int64_t> log = {1, 10, 0, 0xf, 0, 11, 20};
                ends(log, {dormantA, dormantB});
                compare("event flag, immediate", w, log);
            }
            {
                // errors return at once: mode, empty pattern, unknown id, bad result address
                World w;
                w.threads[0] = {5, true,
                                {mark(10),
                                 call(kWaitFlag, [] { return flagArgs(1, 1, 0x2, kResultWord); }), returned(),
                                 call(kWaitFlag, [] { return flagArgs(1, 0, 0, kResultWord); }), returned(),
                                 call(kWaitFlag, [] { return flagArgs(99, 1, 0, kResultWord); }), returned(),
                                 call(kWaitFlag, [] { return flagArgs(1, 1, 0, kResultWord + 1u); }), returned(),
                                 mark(11)}};
                w.setup = make(0u);
                std::vector<int64_t> log = {1, 10, -405, -423, -409, -1, 11};
                ends(log, {dormantA});
                compare("event flag, errors", w, log);
            }
            {
                // a second waiter on a flag without EA_MULTI
                World w = oneCall(kWaitFlag, [] { return flagArgs(1, 1, 0, 0); }, {mark(20)});
                w.threads[2] = {3, true, {call(kWaitFlag, [] { return flagArgs(1, 1, 0, 0); }), mark(30)}};
                w.setup = make(0u);
                std::vector<int64_t> log = {1, 10, -422, 11, 20};
                ends(log, {dormantA, dormantB, state(Waiting, EeWaitReason::EventFlag, 3)});
                compare("event flag, multi", w, log);
            }
        }

        void priorityScenarios()
        {
            const int64_t dormantA = state(Dormant, None, 5);
            {
                // raising a ready thread above the caller switches at once
                World w = oneCall(kPriority, ofId(1, kJunk | 3u), {logState(0), logParked(0, kPriority), mark(20)});
                std::vector<int64_t> log = {10, state(Ready, None, 5), 0x29, 8, 20, 0, 11};
                ends(log, {dormantA, state(Dormant, None, 3)});
                const Outcome o = compare("priority, raise other", w, log);
                if (!o.regs.empty()) // a0 is the id the setup allocated
                    checkRegs(o, 0, 0x29, o.regs[0].lo[4], 0, 2);
                GA2T_CHECK(!o.regs.empty() && (o.regs[0].lo[4] >> 32) == (kJunk >> 32));
            }
            {
                // lowering the caller (id 0) below a ready thread
                World w = oneCall(kPriority, literal(kJunk, kJunk | 20u), {logState(0), mark(20)});
                std::vector<int64_t> log = {10, state(Ready, None, 20), 20, 0, 11};
                ends(log, {state(Dormant, None, 20), state(Dormant, None, 10)});
                const Outcome o = compare("priority, lower self", w, log);
                checkRegs(o, 0, 0x29, kJunk, 0, 2);
            }
            {
                // no switch, and the errors
                World w = oneCall(kPriority, ofId(1, 20u), {mark(20)});
                w.threads[0].steps.insert(w.threads[0].steps.begin() + 3,
                                          {call(kPriority, ofId(1, 0u)), returned(),
                                           call(kPriority, ofId(1, 128u)), returned(),
                                           call(kPriority, literal(99u, 4u)), returned()});
                std::vector<int64_t> log = {10, 0, -403, -403, -407, 11, 20};
                ends(log, {dormantA, state(Dormant, None, 20)});
                compare("priority, no switch", w, log);
            }
        }

        void rotateScenarios()
        {
            const int64_t dormantA = state(Dormant, None, 10), dormantB = state(Dormant, None, 10);
            for (const uint64_t priority : {kJunk | 10u, kJunk})
            {
                // the caller goes behind its equal
                World w = oneCall(kRotate, literal(priority), {logState(0), logParked(0, kRotate), mark(20)});
                w.threads[0].priority = 10;
                std::vector<int64_t> log = {10, state(Ready, None, 10), 0x2b, 8, 20, 0, 11};
                ends(log, {dormantA, dormantB});
                const Outcome o = compare("rotate, own priority", w, log);
                checkRegs(o, 0, 0x2b, priority, 0, 2);
            }
            {
                // another priority's queue is rotated: no switch now, the second thread runs first later
                World w = oneCall(kRotate, literal(20u), {mark(20)}, 20);
                w.threads[2] = {20, true, {mark(30)}};
                std::vector<int64_t> log = {10, 0, 11, 30, 20};
                ends(log, {state(Dormant, None, 5), state(Dormant, None, 20), state(Dormant, None, 20)});
                compare("rotate, other priority", w, log);
            }
            {
                World w = oneCall(kRotate, literal(128u), {mark(20)});
                std::vector<int64_t> log = {10, -403, 11, 20};
                ends(log, {state(Dormant, None, 5), state(Dormant, None, 10)});
                compare("rotate, illegal", w, log);
            }
        }

        void startScenarios()
        {
            const int64_t dormantA = state(Dormant, None, 5);
            const auto started = [](int slot, int priority, std::vector<Step> other) {
                World w = oneCall(kStart, ofId(slot, kJunk | 0x89abcdefu), std::move(other), priority);
                w.threads[1].start = false;
                return w;
            };
            const auto logArg = [] {
                return act([](Env &e) { note(static_cast<uint32_t>(_mm_cvtsi128_si64(e.ctx->r[4]))); });
            };
            {
                World w = started(1, 3, {logArg(), logState(0), logParked(0, kStart), mark(20)});
                std::vector<int64_t> log = {10, 0x89abcdefll, state(Ready, None, 5), 0x22, 8, 20, 0, 11};
                ends(log, {dormantA, state(Dormant, None, 3)});
                const Outcome o = compare("start, higher priority", w, log);
                checkRegs(o, 0, 0x22, o.regs.empty() ? 0 : o.regs[0].lo[4], 0, 2);
            }
            {
                World w = started(1, 20, {logArg(), mark(20)});
                std::vector<int64_t> log = {10, 0, 11, 0x89abcdefll, 20};
                ends(log, {dormantA, state(Dormant, None, 20)});
                compare("start, lower priority", w, log);
            }
            {
                // not dormant, unknown, no function at the entry
                World w = oneCall(kStart, ofId(1), {mark(20)});
                w.threads[0].steps.insert(w.threads[0].steps.begin() + 3,
                                          {call(kStart, literal(99u)), returned(), call(kStart, ofId(2)), returned()});
                w.setup = [](Env &e) {
                    EeThreadCreateParams params{};
                    params.entry = 0x00187000u;
                    params.stack = 0x01d00000u;
                    params.stackSize = 0x4000u;
                    params.priority = 3;
                    g_world->id[2] = e.sched().createThread(params);
                };
                std::vector<int64_t> log = {10, -414, -407, -1, 11, 20};
                ends(log, {dormantA, state(Dormant, None, 10)});
                compare("start, errors", w, log);
            }
        }

        void suspendScenarios(const Leaf &leaf, int64_t number)
        {
            using ::ga2test::counters;
            const int64_t dormantA = state(Dormant, None, 5), dormantB = state(Dormant, None, 10);
            for (const bool byZero : {false, true})
            {
                // suspending the caller switches away; ResumeThread brings it back
                World w = oneCall(leaf, byZero ? literal(kJunk) : ofId(0),
                                  {mark(20), logState(0), logParked(0, leaf),
                                   kernel(0x39, [] { return std::array<uint32_t, 3>{tid(0), 0, 0}; }), mark(21)});
                std::vector<int64_t> log = {10, 20, state(Suspended, None, 5), number,
                                            8,  0,  11,                         21};
                ends(log, {dormantA, dormantB});
                const Outcome o = compare("suspend self", w, log);
                checkRegs(o, 0, number, o.regs.empty() ? 0 : o.regs[0].lo[4], 0, 2);
                if (byZero)
                    checkRegs(o, 0, number, kJunk, 0, 2);
            }
            {
                // another (ready) thread stays off the processor; errors for unknown and dormant threads
                World w = oneCall(leaf, ofId(1), {mark(20)});
                w.threads[2] = {20, false, {}};
                w.threads[0].steps.insert(w.threads[0].steps.begin() + 3,
                                          {call(leaf, literal(99u)), returned(), call(leaf, ofId(2)), returned(),
                                           logState(1)});
                std::vector<int64_t> log = {10, 0, -407, -413, state(Suspended, None, 10), 11};
                ends(log, {dormantA, state(Suspended, None, 10), state(Dormant, None, 20)});
                compare("suspend other", w, log);
            }
        }

        void exitScenarios()
        {
            using ::ga2test::counters;
            const int64_t dormantB = state(Dormant, None, 10);
            struct Case
            {
                const Leaf *leaf;
                int64_t number;
                bool deletes;
            };
            const Case cases[] = {{&kExit, 0x23, false}, {&kExitDelete, 0x24, true}, {&kProgramExit, 0x04, false}};
            for (const Case &c : cases)
            {
                const int64_t ended = c.deletes ? -1 : state(Dormant, None, 5);
                {
                    // the thread ends; the next one runs; the code after the call never does
                    World w = oneCall(*c.leaf, literal(kJunk | 7u), {mark(20), logState(0)});
                    if (!c.deletes)
                        w.threads[1].steps.push_back(logParked(0, *c.leaf));
                    std::vector<int64_t> log = {10, 20, ended};
                    if (!c.deletes)
                        log.insert(log.end(), {c.number, 8});
                    ends(log, {ended, dormantB});
                    const Outcome o = compare("exit", w, log);
                    GA2T_CHECK(o.regs.empty());
                }
                {
                    // with an exit handler: it sees the registers of the call, then the thread ends
                    World w = oneCall(*c.leaf, literal(kJunk | 7u), {mark(20), logState(0)});
                    w.setup = [](Env &e) {
                        e.rt->addEeExitHandler(g_world->id[0], kHandlerPc, 0x1234u);
                        e.rt->registerFunction(kHandlerPc, [](uint8_t *, R5900Context *ctx, PS2Runtime *) {
                            note(_mm_cvtsi128_si64(ctx->r[3]));
                            note(_mm_cvtsi128_si64(ctx->r[4]));
                            ctx->pc = 0u;
                        });
                    };
                    std::vector<int64_t> log = {10, c.number, 0x1234, 20, ended};
                    ends(log, {ended, dormantB});
                    const Outcome o = compare("exit with handler", w, log);
                    GA2T_CHECK(o.regs.empty());
                }
            }
        }

        // A native C++ caller: its frame is kept across a switch and unwound, not continued, by an exit call.
        struct Sentinel
        {
            ~Sentinel() { ++g_cxxDestroyed; }
        };
        int32_t sleepingCaller()
        {
            Sentinel sentinel;
            const int32_t result = SleepThread();
            note(100 + g_cxxDestroyed);
            return result + 7;
        }
        int32_t exitingCaller()
        {
            Sentinel sentinel;
            ExitThread();
            ++g_cxxAfter;
            return 7;
        }

        void cxxCallerScenarios()
        {
            using ::ga2test::counters;
            static const Leaf sleeping{kCxxCaller, &::ga2::abi::callin<&sleepingCaller, 0u>,
                                       &::ga2::abi::callin<&sleepingCaller, 0u>};
            static const Leaf exiting{kCxxCaller, &::ga2::abi::callin<&exitingCaller, 0u>,
                                      &::ga2::abi::callin<&exitingCaller, 0u>};
            for (const Leaf *caller : {&sleeping, &exiting})
            {
                World w = oneCall(*caller, noArgs(),
                                  {mark(20), act([](Env &) { note(g_cxxDestroyed); }),
                                   kernel(0x33, [] { return std::array<uint32_t, 3>{tid(0), 0, 0}; }), mark(21)});
                w.setup = [caller](Env &e) { e.rt->registerFunction(kCxxCaller, caller->native); };
                g_cxxDestroyed = 0;
                g_cxxAfter = 0;
                const Outcome o = runOnce(w, true);
                std::vector<int64_t> log;
                if (caller == &sleeping)
                    log = {10, 20, 0, 100, 7, 11, 21};
                else
                    log = {10, 20, 1, 21};
                ends(log, {state(Dormant, None, 5), state(Dormant, None, 10)});
                GA2T_CHECK(o.log == log);
                GA2T_CHECK(g_cxxDestroyed == 1);
                GA2T_CHECK(g_cxxAfter == 0);
            }
        }
    }

    int runW156Sleep()
    {
        const int before = ::ga2test::counters().failures;
        t156::sleepScenarios();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW156Sleep);

    int runW156EventFlag()
    {
        const int before = ::ga2test::counters().failures;
        t156::eventFlagScenarios();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW156EventFlag);

    int runW156Priority()
    {
        const int before = ::ga2test::counters().failures;
        t156::priorityScenarios();
        t156::rotateScenarios();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW156Priority);

    int runW156Start()
    {
        const int before = ::ga2test::counters().failures;
        t156::startScenarios();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW156Start);

    int runW156Suspend()
    {
        const int before = ::ga2test::counters().failures;
        t156::suspendScenarios(t156::kSuspend, 0x37);
        t156::suspendScenarios(t156::kISuspend, -0x38);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW156Suspend);

    int runW156Exit()
    {
        const int before = ::ga2test::counters().failures;
        t156::exitScenarios();
        t156::cxxCallerScenarios();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW156Exit);
}

GA2_END_DISC_NS
