// t170: art-free tests of cbTimerHandler (C06000, sdk/w_t170_timer.cpp).
// Register model (the runtime's EE Timer 2): T2_COUNT 0x10001000, T2_MODE 0x10001010 (CLKS bits 0-1, CUE bit 7, CMPE bit 8,
// OVFE bit 9, EQUF bit 10 and OVFF bit 11 write-one-to-clear), T2_COMP 0x10001020. The count only moves while CUE is set and
// advanceEeTimers is called; a test raises the flags by running the timer across the compare value or 0xffff and stops it
// (a mode write with zeros in the flag bits keeps the flags).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t27.h"
#include "ga2/ee.h"
#include "w_t113_support.h"

#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t113test;

    int runW170TimerHandler()
    {
        const int before = counters().failures;
        installArena();
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        auto &memory = scope.runtime.memory();
        constexpr uint32_t kStack = 0x01fc0000u, kHandler = 0x002bff00u, kReturn = 0x00401230u;
        constexpr uint32_t kCount = 0x10001000u, kMode = 0x10001010u, kCompare = 0x10001020u;
        constexpr uint32_t state = kData_Data_D01288_t27;
        constexpr uint32_t kA = 0x00c50000u, kB = 0x00c50100u, kC = 0x00c50200u, kD = 0x00c50300u, kE = 0x00c50400u;
        constexpr uint32_t kOldFree = 0x00c60000u;
        constexpr uint64_t kPassed = 0x1234567887654321ull, kHigh = 5u;

        const auto put64 = [](uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); };
        const auto get64 = [](uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; };
        // count and flags: start below `compare` / 0xffff, run `ticks` ticks, stop
        const auto runTimer = [&](uint32_t clks, uint32_t start, uint32_t compare, uint32_t ticks) {
            const uint32_t perTick = clks == 0u ? 2u : clks == 1u ? 32u : 512u;
            memory.writeIORegister(kCompare, compare);
            memory.writeIORegister(kCount, start);
            memory.writeIORegister(kMode, 0x380u | clks);
            memory.advanceEeTimers(static_cast<uint64_t>(ticks) * perTick);
            memory.writeIORegister(kMode, 0x300u | clks);
        };
        const auto node = [&](uint32_t at, uint32_t next, uint32_t prev, uint64_t deadline, uint32_t index) {
            put32(at + 0u, next);
            put32(at + 4u, prev);
            put32(at + 8u, 0x15u + index);
            put32(at + 0xcu, 3u);
            put64(at + 0x10u, 0x100u);
            put64(at + 0x18u, 0x40u);
            put64(at + 0x20u, deadline - 0xc0u);
            put32(at + 0x28u, kHandler);
            put32(at + 0x2cu, 0x80001000u + index * 16u);
            put32(at + 0x30u, 0x80000123u + index);
        };

        for (const bool guest : {true, false})
        {
            for (uint32_t clks = 0; clks < 3u; ++clks)
            {
                // flags: bit 0 compare, bit 1 overflow
                for (uint32_t flags = 0; flags < 4u; ++flags)
                {
                    StubTable table(scope.runtime);
                    GA2T_CHECK(table.add<0>(kHandler));
                    memory.writeIORegister(kMode, 0xc00u);
                    switch (flags)
                    {
                    case 0: memory.writeIORegister(kCount, 0x100u); memory.writeIORegister(kMode, 0x300u | clks); break;
                    case 1: runTimer(clks, 0x0ff0u, 0x1000u, 0x20u); break;
                    case 2: runTimer(clks, 0xfff0u, 0x8000u, 0x20u); break;
                    default: runTimer(clks, 0xfff0u, 0xfff8u, 0x20u); break;
                    }
                    const uint32_t mode = memory.readIORegister(kMode);
                    const uint32_t count = memory.readIORegister(kCount);
                    GA2T_CHECK((mode & 0xc00u) == ((flags & 1u) ? 0x400u : 0u) + ((flags & 2u) ? 0x800u : 0u));
                    const uint32_t shift = clks * 4u;
                    const uint64_t high = kHigh + ((flags & 2u) ? 1u : 0u);
                    const uint64_t now = ((high << 16) | count) << shift;

                    std::memset(mem(kA), 0, 0x500);
                    node(kA, kB, 0u, now - 30u, 0u);
                    node(kB, kC, kA, now - 20u, 1u);
                    node(kC, kD, kB, now - 10u, 2u);
                    node(kD, kE, kC, now, 3u);
                    node(kE, 0u, kD, now + 0x100000u, 4u);
                    put64(state, kHigh);
                    put32(state + 0x10u, 9u);
                    put32(state + 0x14u, kOldFree);
                    put32(state + 0x18u, kA);
                    put32(state + 0x1cu, 0xffffffffu);

                    const uint64_t results[4] = {0u, ~0ull, 0x3998u, 0x5000u};
                    const uint32_t nodes[4] = {kA, kB, kC, kD};
                    std::vector<uint64_t> t0, gp, current;
                    stubs().hook = [&](unsigned, const Seen &) {
                        auto *c = ::ga2::g_env.ctx;
                        const size_t k = stubs().seen.size() - 1u;
                        t0.push_back(get(*c, 8u));
                        gp.push_back(get(*c, 28u));
                        current.push_back(get32(state + 0x1cu));
                        stubs().result[0] = results[k < 4u ? k : 0u];
                    };
                    fillRegisters(ctx);
                    set(ctx, 29u, kStack);
                    set(ctx, 31u, kReturn);
                    ctx.pc = guest ? kAddr_cbTimerHandler : 0x00400100u;
                    ::ga2::cop0::di();
                    GA2T_CHECK(cbTimerHandler(1u, 2u, kPassed) == 0);
                    GA2T_CHECK((::ga2::cop0::status() & ::ga2::cop0::kStatusEie) != 0u);
                    GA2T_CHECK(static_cast<uint32_t>(get(ctx, 29u)) == kStack);
                    if (guest)
                        GA2T_CHECK(ctx.pc == kReturn && get(ctx, 2u) == 0u);

                    const bool walked = (flags & 1u) != 0u;
                    GA2T_CHECK(stubs().seen.size() == (walked ? 4u : 0u));
                    for (uint32_t k = 0; walked && k < 4u && stubs().seen.size() == 4u; ++k)
                    {
                        const Seen &s = stubs().seen[k];
                        const uint32_t n = nodes[k];
                        const uint64_t id = sx(n << 4) | (0x15u + k);
                        const uint64_t deadline = now - (30u - 10u * k);
                        GA2T_CHECK(s.a[0] == id);
                        GA2T_CHECK(s.a[1] == deadline - 0xc0u);
                        GA2T_CHECK(s.a[2] == now + 0x40u - 0x100u);
                        GA2T_CHECK(s.a[3] == sx(0x80000123u + k));
                        GA2T_CHECK(t0[k] == kPassed);
                        GA2T_CHECK(gp[k] == sx(0x80001000u + k * 16u));
                        GA2T_CHECK(current[k] == static_cast<uint32_t>(id));
                        // below the original's frame (the call-out of a recompiled target adds its own argument area)
                        GA2T_CHECK(static_cast<uint32_t>(s.sp) <= kStack - 0x90u && static_cast<uint32_t>(s.sp) >= kStack - 0xc0u);
                    }
                    GA2T_CHECK(get64(state) == high);
                    GA2T_CHECK(get32(state + 0x1cu) == 0xffffffffu);
                    if (walked)
                    {
                        GA2T_CHECK(get32(kA + 0xcu) == 1u);
                        GA2T_CHECK(get32(kB + 0u) == kOldFree && get32(kB + 8u) == 0u && get32(kB + 0xcu) == 0u);
                        GA2T_CHECK(get32(state + 0x14u) == kB && get32(state + 0x10u) == 8u);
                        GA2T_CHECK(get64(kC + 0x20u) == now - 10u - 0xc0u + 0x3999u);
                        GA2T_CHECK(get64(kD + 0x20u) == now - 0xc0u + 0x5000u);
                        GA2T_CHECK(get32(state + 0x18u) == kC && get32(kC) == kD && get32(kD) == kE && get32(kE) == 0u);
                        GA2T_CHECK(static_cast<uint64_t>(get(ctx, 28u)) == sx(0x80001030u));
                    }
                    else
                    {
                        GA2T_CHECK(get32(state + 0x18u) == kA && get32(state + 0x10u) == 9u && get32(kA + 0xcu) == 3u);
                    }
                    GA2T_CHECK((memory.readIORegister(kMode) & 0xc00u) == 0u);
                    GA2T_CHECK(memory.readIORegister(kCompare) == ((count + (0x7333u >> shift)) & 0xffffu));
                }

                // an overflow that happens inside a handler is counted: at the next entry, and after the last entry
                for (const bool last : {false, true})
                {
                    StubTable table(scope.runtime);
                    GA2T_CHECK(table.add<0>(kHandler));
                    memory.writeIORegister(kMode, 0xc00u);
                    runTimer(clks, 0x0ff0u, 0x1000u, 0x20u);
                    const uint64_t now = ((kHigh << 16) | memory.readIORegister(kCount)) << (clks * 4u);
                    std::memset(mem(kA), 0, 0x500);
                    node(kA, last ? 0u : kB, 0u, now - 30u, 0u);
                    if (!last)
                        node(kB, 0u, kA, ~0ull >> 1, 1u);
                    put64(state, kHigh);
                    put32(state + 0x18u, kA);
                    put32(state + 0x1cu, 0xffffffffu);
                    stubs().result[0] = 0u;
                    stubs().hook = [&](unsigned, const Seen &) { runTimer(clks, 0xfff0u, 0x8000u, 0x20u); };
                    set(ctx, 29u, kStack);
                    set(ctx, 31u, kReturn);
                    ctx.pc = guest ? kAddr_cbTimerHandler : 0x00400100u;
                    GA2T_CHECK(cbTimerHandler(0u, 0u, 0u) == 0);
                    GA2T_CHECK(stubs().seen.size() == 1u);
                    GA2T_CHECK(get64(state) == kHigh + 1u);
                    GA2T_CHECK((memory.readIORegister(kMode) & 0x800u) == 0u);
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW170TimerHandler);
}
GA2_END_DISC_NS
