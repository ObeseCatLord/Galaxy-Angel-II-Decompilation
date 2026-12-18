#pragma once
// Shared body of the variadic diagnostic printers (C05848, C05849): the same 0xc0-byte frame, the same spill of a1..t3 at
// sp+0x88, DIntr / formatter / EIntr, differing only in the output callback and the addresses. Requires "ga2gen.h",
// "ga2/ee.h" and "ps2_runtime.h" before this header.
//
// The arguments come from the C++ parameters (the call-in thunk unpacked them from a0..t3 on a guest entry, a C++ caller
// has none in the registers). The formatter (C05841) takes its inputs from the guest registers and the guest pc, so they
// are written to the context before it runs, as the original's delay slots do.
//
// A guest entry (ctx->pc == entry) lowers sp by hand and leaves the continuation state of the original in the context
// (an unwind through the dispatcher resumes in the stock code). A C++ call uses a GuestFrame and gives the context back
// as it found it: sp, s0, s1, ra, pc, branch_pc and in_delay_slot (a0..t3, v0 and v1 are the call's own clobbers).
#include "ga2/guest.h"

#include <cstdint>
#include <optional>

namespace ga2::t80
{
    struct DiagnosticSites
    {
        uint32_t entry;     // the printer's own address on this disc
        uint32_t emit;      // output callback handed to the formatter in a0
        uint32_t dintr;     // jal at entry + 0x30
        uint32_t formatter; // jal at entry + 0x54
        uint32_t eintr;     // jal at entry + 0x64
        int32_t (*dintrFn)();
        int32_t (*eintrFn)();
    };

    inline int64_t printDiagnostic(const DiagnosticSites &site, uint32_t format, const uint64_t (&args)[7])
    {
        constexpr unsigned v0 = 2u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, t3 = 11u;
        constexpr unsigned s0 = 16u, s1 = 17u, sp = 29u, ra = 31u;
        auto &env = ::ga2::g_env;
        if (!env.ctx || !env.runtime)
            ::ga2::fatal("diagnostic printer outside a native call");
        auto &scheduler = env.runtime->eeScheduler();
        const auto reg = [&](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx->r[index])); };
        const auto set = [&](unsigned index, uint64_t value) { ::ga2::abi::setScalarReg(env.ctx->r[index], value); };
        const auto setWord = [&](unsigned index, uint32_t value) { set(index, static_cast<int32_t>(value)); };
        const auto interruptCall = [&](uint32_t callSite, uint32_t target, int32_t (*function)()) {
            const uint64_t epoch = scheduler.fiberEpoch();
            setWord(ra, callSite + 8u);
            env.ctx->pc = target;
            env.ctx->in_delay_slot = false;
            ::ga2::abi::spin(8u);
            function();
            if (scheduler.fiberBoundaries(env.ctx) && scheduler.fiberEpoch() != epoch &&
                !scheduler.fiberVirtualPass(env.ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        };

        const bool guest = env.ctx->pc == site.entry;
        const uint32_t savedPc = env.ctx->pc, savedBranch = env.ctx->branch_pc;
        const bool savedDelay = env.ctx->in_delay_slot;
        std::optional<::ga2::GuestFrame> temporary;
        uint32_t frame;
        if (guest)
        {
            frame = static_cast<uint32_t>(reg(sp)) - 0xc0u; // addiu sp, sp, -0xc0
            setWord(sp, frame);
        }
        else
        {
            frame = temporary.emplace(0xc0u).addr(); // sp lowered by the frame; a0..t3 are not the caller's arguments
            set(a0, static_cast<int32_t>(format));
            for (unsigned arg = a1; arg <= t3; ++arg)
                set(arg, args[arg - a1]);
        }

        ::ga2::store<uint64_t>(frame + 0x10u, reg(s0));
        ::ga2::store<uint64_t>(frame + 0x20u, reg(s1));
        set(s0, static_cast<int32_t>(format));
        ::ga2::store<uint64_t>(frame + 0x30u, reg(ra));
        for (unsigned arg = 0; arg < 7u; ++arg)
            ::ga2::store<uint64_t>(frame + 0x88u + arg * 8u, args[arg]);
        env.ctx->branch_pc = site.entry + 0x30u;
        ::ga2::store<uint32_t>(frame, 0u); // delay slot of the jal to DIntr
        interruptCall(site.entry + 0x30u, site.dintr, site.dintrFn);

        setWord(a0, site.emit);
        set(s1, reg(v0));
        set(a3, reg(s0));
        set(a1, reg(sp));
        setWord(a2, 0xffffffffu);
        setWord(t0, frame + 0x88u);
        env.ctx->branch_pc = site.entry + 0x54u;
        ::ga2::abi::calloutGuestFrame(site.formatter, site.entry + 0x54u);

        if (reg(s1) != 0u)
            interruptCall(site.entry + 0x64u, site.eintr, site.eintrFn);
        set(ra, ::ga2::load<uint64_t>(frame + 0x30u));
        set(s1, ::ga2::load<uint64_t>(frame + 0x20u));
        set(s0, ::ga2::load<uint64_t>(frame + 0x10u));
        if (guest)
        {
            setWord(sp, frame + 0xc0u);
            env.ctx->pc = static_cast<uint32_t>(reg(ra));
            env.ctx->branch_pc = site.entry + 0x78u;
            env.ctx->in_delay_slot = false;
        }
        else
        {
            env.ctx->pc = savedPc;
            env.ctx->branch_pc = savedBranch;
            env.ctx->in_delay_slot = savedDelay;
        }
        return static_cast<int64_t>(reg(v0));
    }
}
