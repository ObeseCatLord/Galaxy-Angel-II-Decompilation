// t170: art-free tests of the VIF1 DMA tag interrupt (C04573, common/w_t170_vifdma.cpp).
// Register model (the runtime's): D1_CHCR 0x10009000 written without STR is stored and read back; a write with STR while
// D_CTRL.DMAE is set starts a transfer (counted by PS2Memory::dmaStartCount). D1_MADR/QWC/TADR/ASR0/ASR1 0x10009010..50
// and D_STAT 0x1000E010 are read back as stored. D_STAT bit 15 (bus error) cannot be set through the runtime, so the
// early return for it is not exercised here. The printer's formatter and the tag callback are stubs in the test function
// table. The timer object at state +0x98 is a free-running one (+0x18 negative) reading T2_COUNT of a stopped timer.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t170.h"
#include "ga2/ee.h"
#include "w_t113_support.h"

#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t113test;

    namespace
    {
        struct Print170
        {
            uint32_t format;
            uint64_t args[6];
        };
    }

    int runW170VifDma()
    {
        const int before = counters().failures;
        installArena();
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        auto &memory = scope.runtime.memory();
        constexpr uint32_t kStack = 0x01fc0000u, kCallback = 0x002bff00u, kReturn = 0x00401230u;
        constexpr uint32_t kChcr = 0x10009000u, kMadr = 0x10009010u, kQwc = 0x10009020u, kTadr = 0x10009030u,
                           kAsr0 = 0x10009040u, kAsr1 = 0x10009050u, kDStat = 0x1000E010u, kDCtrl = 0x1000E000u;
        constexpr uint32_t state = kData_Obj_Dma_C04573, kTag = 0x00900100u, kNext = 0x00900110u;
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;

        struct Case
        {
            uint64_t channel;
            uint32_t held, id, irq, asp, low; // low: the CHCR mode bits
            int match;                        // 0: tag at TADR; 1: MADR = TADR + 0x10 and TADR high = CHCR high
            uint32_t flags;
            int32_t timed;
            int entry; // which of the two entries holds 3 (2: none)
            int callback; // 0: none, 1: answers 1, 2: answers 0, 3: answers 0x100000001
            uint32_t offset;
        };
        std::vector<Case> cases;
        const auto add = [&](Case c) { cases.push_back(c); };
        add({1u, 1u, 1u, 1u, 0u, 5u, 0, 0u, 0, 0, 1, 0x20u});          // held
        add({0u, 0u, 1u, 1u, 0u, 5u, 0, 0u, 0, 0, 1, 0x20u});          // other channel
        add({0x100000001ull, 0u, 1u, 1u, 0u, 5u, 0, 0u, 0, 0, 1, 0x20u}); // whole register
        add({1u, 0u, 1u, 1u, 0u, 1u, 0, 0u, 0, 0, 1, 0x20u});          // not chain mode
        for (const uint32_t id : {0u, 7u})
            for (const uint32_t irq : {0u, 1u})
                for (const int entry : {0, 1, 2})
                    for (const int timing : {0, 1, 2})
                        add({1u, 0u, id, irq, 0u, 5u, 0, timing == 0 ? 0u : 4u, timing == 2 ? -1 : 5, entry, 1, 0x20u});
        for (const uint32_t id : {5u, 6u})
            for (const uint32_t irq : {0u, 1u})
            {
                const uint32_t asp = id == 5u ? 2u : 0u;
                for (const int entry : {0, 1, 2})
                    add({1u, 0u, id, irq, asp, 5u, 1, 4u, 5, entry, 1, 0x20u}); // stack fault
                if (irq == 0u) // a matching tag with a callback would be read through TADR
                    add({1u, 0u, id, irq, 1u, 5u, 1, 4u, 5, 0, 1, 0x20u}); // other depth
                add({1u, 0u, id, irq, asp, 5u, 0, 4u, 5, 0, 1, 0x20u});                // no address match
            }
        for (const uint32_t id : {1u, 2u, 3u, 4u})
        {
            add({1u, 0u, id, 0u, 0u, 5u, 0, 4u, 5, 0, 1, 0x20u});
            for (const int callback : {0, 1, 2, 3})
                for (const uint32_t offset : {0u, 0x20u})
                    add({1u, 0u, id, 1u, 0u, 5u, 0, 4u, 5, 0, callback, offset});
        }

        for (const bool guest : {true, false})
        {
            for (const Case &c : cases)
            {
                StubTable table(scope.runtime);
                GA2T_CHECK(table.add<0>(kFormatter));
                GA2T_CHECK(table.add<1>(kCallback));
                const uint32_t tagHigh = (c.irq << 15) | (c.id << 12) | 0x0090u;
                const uint32_t chcr = (tagHigh << 16) | (c.asp << 4) | c.low;
                // the fault cases compare TADR's upper half with the tag half of CHCR
                const uint32_t tadr = c.match ? (tagHigh << 16) | 0x0200u : kNext;
                const uint32_t madr = c.match ? tadr + 0x10u : 0x00900800u;
                memory.writeIORegister(kDCtrl, 1u);
                memory.writeIORegister(kChcr, chcr);
                memory.writeIORegister(kMadr, madr);
                memory.writeIORegister(kQwc, 0u);
                memory.writeIORegister(kTadr, tadr);
                memory.writeIORegister(kAsr0, 0x00912340u);
                memory.writeIORegister(kAsr1, 0x80923450u);
                GA2T_CHECK(memory.readIORegister(kChcr) == chcr);
                memory.writeIORegister(0x10001010u, 0xc00u);
                memory.writeIORegister(0x10001000u, 0x4321u);

                std::memset(mem(state), 0, 0x100);
                put32(state + 0u, c.flags);
                put32(state + 0xcu, c.entry == 0 ? 3u : 2u);
                put32(state + 0x1cu, c.entry == 1 ? 3u : (c.entry == 0 ? 3u : 1u));
                put32(state + 0x48u, c.held);
                put32(state + 0x88u, 10u);
                put32(state + 0x8cu, 20u);
                put32(state + 0x90u, 30u);
                put32(state + 0x94u, static_cast<uint32_t>(c.timed));
                put32(state + 0x9cu, 0x10001000u); // timer object +4: its count register
                put32(state + 0xb0u, static_cast<uint32_t>(-1)); // timer object +0x18
                put32(state + 0xb8u, 0x21u);
                std::memset(mem(kTag), 0, 0x40);
                put32(kTag + 0u, c.offset);
                put32(kTag + 4u, c.callback ? kCallback : 0u);
                put32(kTag + 8u, 0x80000077u);
                put32(kNext, 0x70000000u); // an end tag for the restarted chain

                std::vector<Print170> prints;
                std::vector<uint64_t> callArgs;
                stubs().result[1] = c.callback == 1 ? 1u : c.callback == 3 ? 0x100000001ull : 0u;
                stubs().result[0] = 0u;
                stubs().hook = [&](unsigned slot, const Seen &s) {
                    if (slot == 0u)
                    {
                        Print170 p{static_cast<uint32_t>(s.a[3]), {}};
                        const uint32_t va = static_cast<uint32_t>(get(*::ga2::g_env.ctx, 8u));
                        for (unsigned i = 0; i < 6u; ++i)
                            p.args[i] = ::ga2::load<uint64_t>(va + 8u * i);
                        prints.push_back(p);
                    }
                    else
                    {
                        callArgs.push_back(s.a[0]);
                        callArgs.push_back(s.a[1]);
                    }
                };
                const uint64_t stat = sx(memory.readIORegister(kDStat));
                const uint64_t starts = memory.dmaStartCount();
                fillRegisters(ctx);
                set(ctx, 29u, kStack);
                set(ctx, 31u, kReturn);
                ctx.pc = guest ? kAddr_Common_Vif1TagInterrupt_C04573 : 0x00400100u;
                ::ga2::cop0::di();
                GA2T_CHECK(Common_Vif1TagInterrupt_C04573(c.channel) == 0);
                GA2T_CHECK((::ga2::cop0::status() & ::ga2::cop0::kStatusEie) != 0u);
                GA2T_CHECK(static_cast<uint32_t>(get(ctx, 29u)) == kStack);
                if (guest)
                    GA2T_CHECK(ctx.pc == kReturn && get(ctx, 2u) == 0u);

                const bool active = c.held == 0u && c.channel == 1u && (c.low & 0xcu) == 4u;
                const bool end = active && (c.id == 0u || c.id == 7u);
                const bool fault = active && c.match && ((c.id == 5u && c.asp == 2u) || (c.id == 6u && c.asp == 0u));
                const bool called = active && c.irq && !end && !fault;
                GA2T_CHECK(get32(state + 0x88u) == 11u);
                GA2T_CHECK(get32(state + 0x90u) == 30u + (active && (!c.irq || fault) ? 1u : 0u));
                GA2T_CHECK(get32(state + 0x8cu) == 20u + (active && c.irq && !fault ? 1u : 0u));
                const bool timed = end && (c.flags & 4u) != 0u && c.timed >= 0;
                GA2T_CHECK(::ga2::load<uint64_t>(state + 0xc0u) == (timed ? 0x4321u - 0x21u : 0u));
                const bool cleared = end || fault;
                GA2T_CHECK(get32(state + 0xcu) == (c.entry == 0 ? (cleared ? 0u : 3u) : 2u));
                GA2T_CHECK(get32(state + 0x1cu) == (c.entry == 1 ? (cleared ? 0u : 3u) : (c.entry == 0 ? 3u : 1u)));

                GA2T_CHECK(prints.size() == (fault ? 3u : 0u));
                if (fault && prints.size() == 3u)
                {
                    GA2T_CHECK(prints[0].format == (c.id == 5u ? kData_Str_Overflow_C04573 : kData_Str_Underflow_C04573));
                    GA2T_CHECK(prints[0].args[0] == 1u);
                    GA2T_CHECK(prints[1].format == kData_Str_Status_C04573);
                    const uint64_t want[6] = {stat, sx(chcr), c.id == 5u ? 2u : 0u, sx(tadr), sx(madr), 0u};
                    for (unsigned i = 0; i < 6u; ++i)
                        GA2T_CHECK(prints[1].args[i] == want[i]);
                    GA2T_CHECK(prints[2].format == kData_Str_Asr_C04573);
                    GA2T_CHECK(prints[2].args[0] == sx(0x00912340u) && prints[2].args[1] == sx(0x80923450u));
                }

                GA2T_CHECK(callArgs.size() == (called && c.callback ? 2u : 0u));
                if (callArgs.size() == 2u)
                {
                    GA2T_CHECK(callArgs[0] == (c.offset == 0u ? 0u : sx(kTag - c.offset)));
                    GA2T_CHECK(callArgs[1] == sx(0x80000077u));
                }
                const bool restart = called && c.callback <= 1;
                const bool stopped = called && c.callback >= 2;
                GA2T_CHECK(memory.dmaStartCount() == starts + (restart ? 1u : 0u));
                GA2T_CHECK(get32(state + 0x48u) == (stopped ? 1u : c.held));
                GA2T_CHECK(get32(state + 0x4cu) == (stopped ? chcr : 0u));
                GA2T_CHECK(get32(state + 0x50u) == (stopped ? madr : 0u));
                GA2T_CHECK(get32(state + 0x54u) == (stopped ? tadr : 0u));
                GA2T_CHECK(get32(state + 0x58u) == (stopped ? 0x00912340u : 0u));
                GA2T_CHECK(get32(state + 0x5cu) == (stopped ? 0x80923450u : 0u));
                if (!restart)
                    GA2T_CHECK(memory.readIORegister(kChcr) == (fault && c.id == 5u ? chcr & 0xffffffcfu : chcr));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW170VifDma);
}
GA2_END_DISC_NS
