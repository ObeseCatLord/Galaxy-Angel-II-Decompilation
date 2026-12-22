// t169: the IPU stream object: set up (C05080), save (C05085), restore (C05086), tear down (C05087). These take semaphores, so
// they run on a guest thread; see w_t169_support.h for what the fixture observes.
#include "w_t169_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;

    namespace
    {
        constexpr uint32_t kObj = 0x00600000u, kRing = 0x00300000u, kTags = 0x00380000u;

        std::vector<Effect> accessesOnly(const std::vector<Effect> &effects)
        {
            std::vector<Effect> out;
            for (const Effect &e : effects)
                if (e.kind == Effect::Load || e.kind == Effect::Store)
                    out.push_back(e);
            return out;
        }
        // C05077 / C05078 with D_ENABLER reading `enabler`
        void appendChcr(std::vector<Effect> &s, uint32_t chcr, uint32_t value, uint32_t enabler = 0u)
        {
            append(s, {L(0x1000f520u, enabler), S(0x1000f590u, enabler | 0x10000u), S(chcr, value),
                       L(0x1000f520u, enabler | 0x10000u), S(0x1000f590u, enabler & 0xfffeffffu)});
        }
    }

    // ---------------------------------------------------------------- C05080
    int runW169StreamInit()
    {
        const int before = counters().failures;
        for (const uint32_t blocks : {0u, 1u, 5u})
            for (const uint32_t tags : {kTags, 0xf0380000u, 0x20380000u})
            {
                World world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return counters().failures - before;
                std::memset(mem(kObj), 0xee, 0x60u);
                const int probe = world.semaphore(0);
                int32_t result = 0;
                std::vector<Effect> effects;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        effects = world.record([&] {
                            result = static_cast<int32_t>(enter<&Game_InitIpuStream_C05080>(
                                kAddr_Game_InitIpuStream_C05080, c, rt, {kObj, kRing, tags, blocks}));
                        });
                        GA2T_CHECK(c.pc == kReturnTo && get(c, 29u) == kSp);
                    },
                    [](R5900Context &, PS2Runtime &) {});
                GA2T_CHECK(result == 1);
                const uint32_t chain = (tags & 0x0fffffffu) | 0x20000000u;
                GA2T_CHECK(get32(kObj) == kRing && get32(kObj + 4u) == chain && get32(kObj + 8u) == blocks);
                GA2T_CHECK(get32(kObj + 0x18u) == blocks * 0x400u && get64Frame(kObj + 0x48u) == 0u);
                const int id = static_cast<int>(get32(kObj + 0x40u));
                GA2T_CHECK(id == probe + 1 && world.count(id) == 1);
                GA2T_CHECK(world.runtime.eeScheduler().semaphore(id)->maxCount == 1);
                GA2T_CHECK(get32(kSp - 0x30u + 4u) == 1u && get32(kSp - 0x30u + 8u) == 1u);
                // the chain C05081 built (a tag per block and the one that loops) and started
                GA2T_CHECK(get32(chain & 0x0fffffffu) != 0u);
                std::vector<Effect> want{S(0x1000b420u, 0u), S(0x1000b410u, kRing & 0x0fffffffu), S(0x1000b430u, chain & 0x0fffffffu)};
                appendChcr(want, 0x1000b400u, 5u);
                GA2T_CHECK(sameAccesses(effects, want));
                GA2T_CHECK(world.reg(0x1000b400u) == 5u && world.reg(0x1000b430u) == (chain & 0x0fffffffu));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169StreamInit);

    // ---------------------------------------------------------------- C05085
    int runW169StreamSave()
    {
        const int before = counters().failures;
        // idle device, the semaphore free or taken (the writer gives it back)
        for (const bool parks : {false, true})
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            const int semaphore = world.semaphore(parks ? 0 : 1);
            put32(kObj + 0x40u, static_cast<uint32_t>(semaphore));
            put32(kObj + 0x44u, 1u);
            const uint32_t values[7] = {0x00301230u, 0x00380440u, 0x12u, 0x00400550u, 0x34u, 0x00000004u, 0x77u};
            const uint32_t registers[7] = {0x1000b410u, 0x1000b430u, 0x1000b420u, 0x1000b010u, 0x1000b020u, 0x1000b400u, 0x1000b000u};
            for (int i = 0; i < 7; ++i)
                world.setReg(registers[i], values[i]);
            bool done = false, wrote = false;
            int32_t result = 0;
            std::vector<Effect> effects;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    const auto call = [&] {
                        result = static_cast<int32_t>(
                            enter<&Game_SaveIpuState_C05085>(kAddr_Game_SaveIpuState_C05085, c, rt, {kObj}));
                    };
                    if (parks)
                        call();
                    else
                        effects = world.record(call);
                    done = true;
                    GA2T_CHECK(c.pc == kReturnTo && get(c, 29u) == kSp);
                },
                [&](R5900Context &, PS2Runtime &rt) {
                    wrote = true;
                    GA2T_CHECK(!done && world.waiters(semaphore) == 1u && get32(kObj + 0x44u) == 1u);
                    rt.eeScheduler().signalSemaphore(semaphore, false);
                });
            GA2T_CHECK(done && result == 1 && wrote == parks && world.count(semaphore) == 1 && get32(kObj + 0x44u) == 0u);
            // D4 was not running, so the 5 is stored; D3 the 0
            const uint32_t saved[9] = {values[0], values[1], values[2], 5u, values[3], values[4], 0u, 0u, 0u};
            for (uint32_t i = 0; i < 7u; ++i)
                GA2T_CHECK(get32(kObj + 0x1cu + 4u * i) == saved[i]);
            if (!parks)
            {
                std::vector<Effect> want;
                appendChcr(want, 0x1000b400u, 5u);
                append(want, {L(0x1000b410u, values[0]), L(0x1000b430u, values[1]), L(0x1000b420u, values[2]), L(0x1000b400u, 5u),
                              L(0x10002010u, 0u)});
                appendChcr(want, 0x1000b000u, 0u);
                append(want, {L(0x1000b010u, values[3]), L(0x1000b020u, values[4]), L(0x1000b000u, 0u), L(0x10002020u, 0u),
                              L(0x10002010u, 0u)});
                GA2T_CHECK(sameAccesses(effects, want));
                // the syscalls bracket everything: WaitSema (0x44) before the first access, SignalSema (0x42) last
                GA2T_CHECK(!effects.empty() && effects.front().kind == Effect::Syscall && effects.front().addr == 0x44u);
                GA2T_CHECK(!effects.empty() && effects.back().kind == Effect::Syscall && effects.back().addr == 0x42u);
            }
        }
        // the output FIFO holds data: the wait goes on until the writer has read it all out
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            world.runtime.registerFunction(kAddr_Game_SaveIpuState_C05085,
                                           &::ga2::abi::callin<&Game_SaveIpuState_C05085, 0u>);
            put32(kObj + 0x40u, static_cast<uint32_t>(world.semaphore(1)));
            world.setReg(0x10002000u, 0x70000001u); // CSC of one macroblock: 24 quadwords in, 64 out
            for (int i = 0; i < 24; ++i)
                world.fifoWrite(0x8080808080808080ull, 0x8080808080808080ull);
            GA2T_CHECK((world.reg(0x10002010u) & 0xf0u) != 0u);
            bool done = false;
            unsigned drained = 0;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    (void)enter<&Game_SaveIpuState_C05085>(kAddr_Game_SaveIpuState_C05085, c, rt, {kObj});
                    done = true;
                },
                [&](R5900Context &, PS2Runtime &rt) {
                    GA2T_CHECK(!done);
                    while ((world.reg(0x10002010u) & 0xf0u) != 0u && drained < 200u)
                    {
                        (void)rt.memory().read128(0x10007000u);
                        ++drained;
                    }
                });
            GA2T_CHECK(done && drained == 64u && (get32(kObj + 0x3cu) & 0xf0u) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169StreamSave);

    // ---------------------------------------------------------------- C05087
    int runW169StreamShutdown()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        const int semaphore = world.semaphore(1);
        put32(kObj + 0x40u, static_cast<uint32_t>(semaphore));
        world.setReg(0x1000b420u, 9u);
        world.setReg(0x1000b410u, 0x00301000u);
        world.setReg(0x1000b430u, 0x00381000u);
        world.setReg(0x1000b400u, 0x101u); // a running transfer is stopped first
        int32_t result = 0;
        std::vector<Effect> effects;
        world.run(
            [&](R5900Context &c, PS2Runtime &rt) {
                effects = world.record([&] {
                    result = static_cast<int32_t>(
                        enter<&Game_ShutdownIpuStream_C05087>(kAddr_Game_ShutdownIpuStream_C05087, c, rt, {kObj}));
                });
                GA2T_CHECK(c.pc == kReturnTo && get(c, 29u) == kSp);
            },
            [](R5900Context &, PS2Runtime &) {});
        GA2T_CHECK(result == 1 && world.runtime.eeScheduler().semaphore(semaphore) == nullptr);
        std::vector<Effect> want;
        appendChcr(want, 0x1000b400u, 5u);
        append(want, {S(0x1000b420u, 0u), S(0x1000b410u, 0u), S(0x1000b430u, 0u)});
        GA2T_CHECK(sameAccesses(effects, want));
        GA2T_CHECK(world.reg(0x1000b400u) == 0x001u && world.reg(0x1000b420u) == 0u && world.reg(0x1000b410u) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169StreamShutdown);

    // ---------------------------------------------------------------- C05086
    namespace
    {
        struct Saved
        {
            uint32_t blocks, first, used;       // +8, +0xc, +0x10
            uint32_t madr, tadr, qwc, chcr;     // +0x1c .. +0x28
            uint32_t fromMadr, fromQwc, fromChcr, bp, ctrl;
        };
        struct Want
        {
            uint32_t madr, tadr, qwc, chcr, first, used;
            uint32_t breakAt; // what EPC holds afterwards: the branch whose delay slot holds the last break reached; 0 for none
        };
        uint32_t kib(const Saved &s, uint32_t address)
        {
            const uint32_t end = (s.blocks * 16u + kTags + 0x10u) & 0x0fffffffu;
            return address == end ? 0u : (address - kRing) >> 10;
        }
        int32_t rem(uint32_t a, uint32_t b)
        {
            const int32_t x = static_cast<int32_t>(a), y = static_cast<int32_t>(b);
            if (y == 0)
                return x;
            if (y == -1)
                return 0;
            return x % y;
        }
        // the listing, step by step
        Want model(const Saved &s)
        {
            const uint32_t held = ((s.bp >> 8) & 0xfu) + ((s.bp >> 16) & 3u);
            Want w{s.madr - 16u * held, s.tadr, s.qwc + held, s.chcr | 0x100u, s.first, s.used, 0u};
            if (w.madr < kRing)
            {
                w.qwc = (kRing - w.madr) >> 4;
                w.tadr = kTags & 0x0fffffffu;
                w.madr += s.blocks << 10;
                const bool atEnds = s.madr == kRing || s.madr == kRing + (s.blocks << 10);
                w.chcr = (s.chcr & 0x0fffffffu) | ((atEnds ? 0u : 3u) << 28) | 0x100u;
                if (s.blocks == 0u)
                    w.breakAt = 0xdcu;
                const int32_t distance = rem(s.blocks - s.first, s.blocks);
                if (distance >= 0 && s.blocks == 0u)
                    w.breakAt = 0xf0u;
                if (distance < 0 || distance >= static_cast<int32_t>(s.used))
                {
                    w.first = s.blocks - 1u;
                    w.used = s.used + 1u;
                }
                return w;
            }
            const uint32_t was = kib(s, s.madr), now = kib(s, w.madr);
            if (was == now)
                return w;
            const uint32_t bytes = s.blocks << 10;
            if (bytes == 0u)
                w.breakAt = 0x160u;
            const uint32_t resume = kRing + (bytes == 0u ? s.madr - kRing : (s.madr - kRing) % bytes);
            const uint32_t after = kRing + (static_cast<uint32_t>(rem(s.first + s.used, s.blocks)) << 10);
            w.qwc = (kRing + (was << 10) - w.madr) >> 4;
            w.tadr = (kTags + 16u * was) & 0x0fffffffu;
            w.chcr = (s.chcr & 0x0fffffffu) | ((resume == after ? 0u : 3u) << 28) | 0x100u;
            const int32_t distance = rem(now + s.blocks - s.first, s.blocks);
            if (distance >= 0 && s.blocks == 0u)
                w.breakAt = 0x1ecu;
            if (distance < 0 || distance >= static_cast<int32_t>(s.used))
            {
                w.first = now;
                w.used = s.used + 1u;
            }
            return w;
        }
        void writeSaved(const Saved &s)
        {
            const uint32_t words[12] = {s.blocks, s.first, s.used, 0u, 0u, s.madr, s.tadr, s.qwc, s.chcr, s.fromMadr, s.fromQwc,
                                        s.fromChcr};
            put32(kObj, kRing);
            put32(kObj + 4u, kTags);
            put32(kObj + 8u, words[0]);
            put32(kObj + 0xcu, words[1]);
            put32(kObj + 0x10u, words[2]);
            for (uint32_t i = 5u; i < 12u; ++i)
                put32(kObj + 0x1cu + 4u * (i - 5u), words[i]);
            put32(kObj + 0x38u, s.bp);
            put32(kObj + 0x3cu, s.ctrl);
            put32(kObj + 0x44u, 0u);
        }
    }

    int runW169StreamRestore()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        const int semaphore = world.semaphore(1);

        std::vector<Saved> cases;
        const auto make = [](uint32_t blocks, uint32_t first, uint32_t used, uint32_t madr, uint32_t bp) {
            return Saved{blocks, first, used, madr, 0x00381230u, 0x20u, 0x00000005u,
                         0x00400000u, 8u, 0x00000001u, bp, 0x00010000u};
        };
        for (const uint32_t bp : {0u, 0x00020845u, 0x00030f7fu, 0x0001007fu})
            for (const uint32_t madr : {kRing, kRing + 0x10u, kRing + 0x400u, kRing + 0x410u, kRing + 0x1fffu * 0x10u,
                                        kRing + 8u * 0x400u})
                for (const uint32_t used : {0u, 1u, 3u, 8u})
                    for (const uint32_t first : {0u, 2u, 9u})
                        cases.push_back(make(8u, first, used, madr, bp));
        // the listing's remaining branches: no blocks (the divisions break), negative differences, nothing to give back
        for (const uint32_t first : {0u, 5u, 0xfffffffbu})
        {
            cases.push_back(make(0u, first, 1u, kRing, 0x00000800u));          // before the ring
            cases.push_back(make(0u, first, 1u, kRing + 0x810u, 0x00000300u)); // inside, another block
        }
        cases.push_back(make(0xffffffffu, 0u, 1u, kRing, 0x00000800u)); // block count -1
        cases.push_back(make(8u, 20u, 1u, kRing + 0x410u, 0x00000300u)); // block - first far below zero
        cases.push_back(make(8u, 0u, 0xffffffffu, kRing, 0x00000800u));  // used -1: signed compare
        {
            Saved s = make(8u, 0u, 0u, kRing + 0x800u, 0u); // nothing in use afterwards: no command, no D4_CHCR
            s.fromMadr = 0u;
            cases.push_back(s);
            s.fromMadr = 0x00400000u;
            s.fromQwc = 0u;
            cases.push_back(s);
            s.chcr = 0xffff0001u; // (bit 6 is TTE, which the runtime refuses)
            s.fromQwc = 8u;
            s.fromChcr = 0x00000101u;
            s.used = 2u;
            cases.push_back(s);
        }

        world.run(
            [&](R5900Context &c, PS2Runtime &rt) {
                for (size_t n = 0; n < cases.size(); ++n)
                {
                    const Saved &s = cases[n];
                    const Want w = model(s);
                    writeSaved(s);
                    put32(kObj + 0x40u, static_cast<uint32_t>(semaphore));
                    // a stopped IPU and stopped channels
                    world.setReg(0x10002010u, 0x40000000u);
                    for (const uint32_t r : {0x1000b000u, 0x1000b400u})
                        world.setReg(r, 0u);
                    for (const uint32_t r : {0x1000b010u, 0x1000b020u, 0x1000b410u, 0x1000b420u, 0x1000b430u})
                        world.setReg(r, 0x5a0u);
                    c.cop0_epc = 0u;
                    c.cop0_status = 0x00010001u; // a break leaves EXL set: clear it for the next case
                    uint64_t result = 0u;
                    const std::vector<Effect> effects = world.record([&] {
                        result = enter<&Game_RestoreIpuState_C05086>(kAddr_Game_RestoreIpuState_C05086, c, rt, {kObj});
                    });
                    std::vector<Effect> want;
                    if (s.fromMadr != 0u && s.fromQwc != 0u)
                    {
                        append(want, {S(0x1000b010u, s.fromMadr), S(0x1000b020u, s.fromQwc)});
                        appendChcr(want, 0x1000b000u, s.fromChcr | 0x100u);
                    }
                    if (w.used != 0u)
                        append(want, {L(0x10002010u, 0u), S(0x10002000u, s.bp & 0x7fu), L(0x10002010u, 0u)});
                    append(want, {S(0x1000b410u, w.madr), S(0x1000b430u, w.tadr), S(0x1000b420u, w.qwc)});
                    if (w.used != 0u)
                        appendChcr(want, 0x1000b400u, w.chcr);
                    want.push_back(S(0x10002010u, s.ctrl));
                    // the IPU's CTRL reads carry its static bits from the previous case: compare them as "not busy"
                    std::vector<Effect> got = accessesOnly(effects);
                    for (Effect &e : got)
                        if (e.kind == Effect::Load && e.addr == 0x10002010u)
                        {
                            GA2T_CHECK((e.lo & 0x80000000u) == 0u);
                            e.lo = 0u;
                        }
                    const int failures = counters().failures;
                    GA2T_CHECK(sameAccesses(got, want));
                    GA2T_CHECK(result == 1u && c.pc == kReturnTo && get(c, 29u) == kSp);
                    GA2T_CHECK(get32(kObj + 0xcu) == w.first && get32(kObj + 0x10u) == w.used && get32(kObj + 0x44u) == 1u);
                    GA2T_CHECK(c.cop0_epc == (w.breakAt == 0u ? 0u : kAddr_Game_RestoreIpuState_C05086 + w.breakAt));
                    GA2T_CHECK(world.count(semaphore) == 1);
                    if (counters().failures != failures)
                    {
                        std::fprintf(stderr, "t169 restore case %zu: blocks %x first %x used %x madr %x bp %x\n", n, s.blocks,
                                     s.first, s.used, s.madr, s.bp);
                        break;
                    }
                }
            },
            [](R5900Context &, PS2Runtime &) {});

        // a busy IPU: both waits are real (the writer feeds the pending command), after the semaphore wait
        {
            World busy;
            GA2T_CHECK(busy.ram != nullptr);
            if (!busy.ram)
                return counters().failures - before;
            busy.runtime.registerFunction(kAddr_Game_RestoreIpuState_C05086,
                                          &::ga2::abi::callin<&Game_RestoreIpuState_C05086, 0u>);
            const int sema = busy.semaphore(0);
            Saved s = make(8u, 0u, 3u, kRing + 0x800u, 0x00000007u);
            s.fromMadr = 0u;
            writeSaved(s);
            put32(kObj + 0x40u, static_cast<uint32_t>(sema));
            busy.setReg(0x10002000u, 0x50000000u); // SETIQ without data
            bool done = false;
            unsigned step = 0;
            busy.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    (void)enter<&Game_RestoreIpuState_C05086>(kAddr_Game_RestoreIpuState_C05086, c, rt, {kObj});
                    done = true;
                },
                [&](R5900Context &, PS2Runtime &rt) {
                    // parked on the semaphore: nothing written yet
                    GA2T_CHECK(!done && busy.waiters(sema) == 1u && busy.reg(0x1000b410u) == 0u);
                    step = 1;
                    rt.eeScheduler().signalSemaphore(sema, false);
                    // runs again when the waiter's time slice ends inside the busy wait
                    rt.eeScheduler().rotateReadyQueue(1, false);
                    GA2T_CHECK(!done && busy.reg(0x1000b410u) == 0u && (busy.reg(0x10002010u) >> 31) == 1u);
                    step = 2;
                    for (int i = 0; i < 4; ++i)
                        busy.fifoWrite(1u, 2u);
                });
            // D4 has moved on by the eight quadwords the IPU's input FIFO holds
            GA2T_CHECK(done && step == 2u && busy.reg(0x1000b410u) == kRing + 0x880u && busy.count(sema) == 1);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169StreamRestore);
}
GA2_END_DISC_NS
