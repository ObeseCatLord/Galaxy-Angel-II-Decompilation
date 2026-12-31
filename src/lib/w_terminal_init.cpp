#include "ga2gen.h"

#include "ga2/data_addr_wave_t21.h"
#include "ga2/data_addr_wave_t32.h"
#include "ga2/ee.h"
#include "ps2_runtime.h"
#include "w_terminal_addresses.h"

#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kDeciUserAreas[]{0x836708u, 0x554248u, 0x838388u, 0x562ac8u, 0x5556c8u};
    constexpr uint32_t kTerminalCallbacks[]{0x270aa8u, 0x28c6a8u, 0x272568u, 0x299428u, 0x28d728u};
    constexpr uint32_t kDeciCallEntries[]{0x26fb50u, 0x28b750u, 0x271610u, 0x2984d0u, 0x28c7d0u};
    constexpr uint32_t kFlushCacheEntries[]{0x26f9a0u, 0x28b5a0u, 0x271460u, 0x298320u, 0x28c620u};
    constexpr uint32_t kDeciUserArea = kDeciUserAreas[GA2_DISC];
    constexpr uint32_t kTerminalCallback = kTerminalCallbacks[GA2_DISC];
    constexpr uint32_t kFlushCache = kFlushCacheEntries[GA2_DISC];
    constexpr uint32_t kDeciCall = kDeciCallEntries[GA2_DISC];
    constexpr uint32_t kUncached = 0x20000000u;
    constexpr uint32_t kTerminalProtocol = 0x210u;

    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned t0 = 8u, s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, s5 = 21u, s6 = 22u;
    constexpr unsigned sp = 29u, ra = 31u;

    struct Registers
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        uint64_t get(unsigned reg) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); }
        uint32_t word(unsigned reg) const { return static_cast<uint32_t>(get(reg)); }
        void set(unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); }
        void setWord(unsigned reg, uint32_t value) { set(reg, static_cast<int64_t>(static_cast<int32_t>(value))); }
        void returnFrom(uint32_t pc)
        {
            ctx->pc = word(ra);
            ctx->branch_pc = pc;
            ctx->in_delay_slot = false;
        }
        void call(uint32_t site, uint32_t target, bool hasDelayOperation = true)
        {
            setWord(ra, site + 8u);
            ctx->pc = target;
            if (hasDelayOperation)
                ctx->branch_pc = site;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
        }
        void resumeCall(uint32_t resume, uint64_t epoch)
        {
            ctx = ::ga2::g_env.ctx;
            auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
            if (!scheduler.fiberBoundaries(ctx) || scheduler.fiberEpoch() == epoch)
                return;
            ctx->pc = resume;
            if (!scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
            ctx = ::ga2::g_env.ctx;
        }
        void syscall(uint32_t target, uint32_t number, bool ownsContinuation = false)
        {
            auto &env = ::ga2::g_env;
            set(v1, number);
            ctx->pc = target + 8u;
            if (ownsContinuation)
                env.runtime->handleNativeSchedulerSyscall(env.rdram, ctx, PS2Runtime::NativeSchedulerSyscall::Deci2Call);
            else
                env.runtime->handleSyscall(env.rdram, ctx, number);
            ctx = env.ctx;
            ctx->pc = word(ra);
            env.runtime->observeGuestReturn(ctx, ctx->pc);
        }
    };
}

// orig zettai 0x27af58, mugen-1 0x296b58, mugen-2 0x27ca18, eigou-1 0x2a38d8, eigou-2 0x297bd8; cluster C06032
// Build the guest Deci2Open request and call the registered Deci2 kernel intrinsic.
int32_t Libc_OpenDeciChannel_C06032(uint32_t, ::ga2::gptr<void>, uint32_t)
{
    constexpr uint32_t entry = kAddr_Libc_OpenDeciChannel_C06032;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x20u;
    regs.setWord(sp, frame);
    regs.setWord(v0, kDeciUserArea | kUncached);
    regs.set(v1, kUncached);
    ::ga2::store<uint32_t>(frame + 4u, regs.word(a1));
    ::ga2::store<uint32_t>(frame, regs.word(a0) & 0xffffu);
    regs.setWord(a1, frame);
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(ra));
    regs.set(a0, 1u);
    ::ga2::store<uint32_t>(frame + 8u, regs.word(a2));
    ::ga2::store<uint32_t>(frame + 0xcu, regs.word(v0));
    regs.call(entry + 0x30u, kDeciCall);
    regs.syscall(kDeciCall, 0x7cu);
    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x10u));
    regs.setWord(sp, frame + 0x20u);
    regs.returnFrom(entry + 0x3cu);
    return static_cast<int32_t>(regs.word(v0));
}

// orig zettai 0x27afc8, mugen-1 0x296bc8, mugen-2 0x27ca88, eigou-1 0x2a3948, eigou-2 0x297c48; cluster C06034
// Start a Deci2 send request for the sign-extended destination byte.
int32_t Libc_RequestDeciSend_C06034(int32_t, int32_t)
{
    constexpr uint32_t entry = kAddr_Libc_RequestDeciSend_C06034;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x20u;
    regs.setWord(sp, frame);
    regs.set(a1, static_cast<int64_t>(static_cast<int8_t>(regs.word(a1))));
    ::ga2::store<uint32_t>(frame, regs.word(a0));
    ::ga2::store<uint32_t>(frame + 4u, regs.word(a1));
    regs.set(a0, 3u);
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(ra));
    regs.set(a1, regs.get(sp));
    regs.call(entry + 0x1cu, kDeciCall);
    regs.syscall(kDeciCall, 0x7cu);
    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x10u));
    regs.setWord(sp, frame + 0x20u);
    regs.returnFrom(entry + 0x28u);
    return static_cast<int32_t>(regs.word(v0));
}

// orig zettai 0x27aff8, mugen-1 0x296bf8, mugen-2 0x27cab8, eigou-1 0x2a3978, eigou-2 0x297c78; cluster C06035
// Poll the Deci2 request, preserving the guest continuation across send callbacks.
int32_t Libc_PollDeciSend_C06035(int32_t)
{
    constexpr uint32_t entry = kAddr_Libc_PollDeciSend_C06035;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x20u;
    regs.setWord(sp, frame);
    ::ga2::store<uint32_t>(frame, regs.word(a0));
    regs.set(a1, regs.get(sp));
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(ra));
    regs.set(a0, 4u);
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const bool inFiber = scheduler.fiberBoundaries(regs.ctx);
    const uint64_t epoch = inFiber ? scheduler.fiberEpoch() : 0u;
    regs.call(entry + 0x10u, kDeciCall);
    regs.syscall(kDeciCall, 0x7cu, true);
    // A completed callback can resume the original at the JAL return site.
    if (inFiber && scheduler.fiberEpoch() != epoch)
    {
        if (!scheduler.fiberVirtualPass(regs.ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        regs.ctx = ::ga2::g_env.ctx;
    }
    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x10u));
    regs.setWord(sp, frame + 0x20u);
    regs.returnFrom(entry + 0x1cu);
    return static_cast<int32_t>(regs.word(v0));
}

namespace
{
    int32_t exchangeDeciBytes(uint32_t entry, uint32_t command)
    {
        Registers regs;
        const uint32_t frame = regs.word(sp) - 0x20u;
        regs.setWord(sp, frame);
        regs.set(v0, regs.get(a1));
        regs.set(a2, regs.word(a2) & 0xffffu);
        ::ga2::store<uint32_t>(frame, regs.word(a0));
        ::ga2::store<uint64_t>(frame + 0x10u, regs.get(ra));
        regs.set(a1, regs.get(sp));
        ::ga2::store<uint32_t>(frame + 4u, regs.word(v0));
        regs.setWord(a0, command);
        ::ga2::store<uint32_t>(frame + 8u, regs.word(a2));
        const uint64_t epoch = ::ga2::g_env.runtime->eeScheduler().fiberEpoch();
        regs.call(entry + 0x20u, kDeciCall);
        regs.syscall(kDeciCall, 0x7cu);
        regs.resumeCall(entry + 0x28u, epoch);
        regs.set(ra, ::ga2::load<uint64_t>(frame + 0x10u));
        regs.setWord(sp, frame + 0x20u);
        regs.returnFrom(entry + 0x2cu);
        return static_cast<int32_t>(regs.word(v0));
    }
}

// orig zettai 0x27b078, mugen-1 0x296c78, mugen-2 0x27cb38, eigou-1 0x2a39f8, eigou-2 0x297cf8; cluster C06038
// Receive bytes into the provided Deci2 packet buffer.
int32_t Libc_DeciExReceive_C06038(int32_t, ::ga2::gptr<void>, uint32_t)
{
    return exchangeDeciBytes(kAddr_Libc_DeciExReceive_C06038, 0xfffffffbu);
}

// orig zettai 0x27b0b0, mugen-1 0x296cb0, mugen-2 0x27cb70, eigou-1 0x2a3a30, eigou-2 0x297d30; cluster C06039
// Supply the packet bytes for the active Deci2 WRITE callback.
int32_t Libc_DeciExSend_C06039(int32_t, ::ga2::gptr<void>, uint32_t)
{
    return exchangeDeciBytes(kAddr_Libc_DeciExSend_C06039, 0xfffffffau);
}

// orig zettai 0x270aa8, mugen-1 0x28c6a8, mugen-2 0x272568, eigou-1 0x299428, eigou-2 0x28d728; cluster C05832
// Handle Deci2 terminal receive, write and write-done callbacks.
void Libc_TerminalDeciCallback_C05832(int64_t, int64_t, ::ga2::gptr<void>, uint64_t)
{
    constexpr uint32_t entry = kAddr_Libc_TerminalDeciCallback_C05832;
    constexpr uint32_t messages[]{0x4e5808u, 0x5033d8u, 0x4e74a8u, 0x511c48u, 0x504868u};
    constexpr uint32_t messageBase = messages[GA2_DISC];
    Registers regs;
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const auto call = [&](uint32_t offset, uint32_t target, auto operation) {
        const uint64_t epoch = scheduler.fiberEpoch();
        regs.call(entry + offset, target);
        operation();
        regs.resumeCall(entry + offset + 8u, epoch);
    };
    const auto report = [&](uint32_t site, uint32_t message) {
        regs.setWord(a0, message);
        call(site, kAddr_Libc_PrintDiagnostic_C05849, [&] {
            Libc_PrintDiagnostic_C05849(::ga2::gptr<const char>(regs.word(a0)),
                regs.get(a1), regs.get(a2), regs.get(a3), regs.get(t0), regs.get(t0 + 1u),
                regs.get(t0 + 2u), regs.get(t0 + 3u));
        });
    };

    const uint32_t frame = regs.word(sp) - 0x40u;
    regs.setWord(sp, frame);
    regs.set(v0, 3u);
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(s1));
    ::ga2::store<uint64_t>(frame, regs.get(s0));
    regs.set(s1, regs.get(a2));
    ::ga2::store<uint64_t>(frame + 0x30u, regs.get(ra));
    regs.set(s0, regs.get(a1));
    ::ga2::store<uint64_t>(frame + 0x20u, regs.get(s2));
    regs.ctx->branch_pc = entry + 0x1cu;
    const uint32_t control = regs.word(s1);
    const int64_t event = static_cast<int64_t>(regs.get(a0));

    if (event == 3)
    {
        regs.set(a2, ::ga2::load<uint32_t>(control + 4u) & 0xffffu);
        regs.setWord(a0, ::ga2::load<uint32_t>(control));
        regs.setWord(a1, ::ga2::load<uint32_t>(control + 0x10u));
        call(0x118u, kAddr_Libc_DeciExSend_C06039, [&] {
            Libc_DeciExSend_C06039(static_cast<int32_t>(regs.word(a0)), ::ga2::gptr<void>(regs.word(a1)), regs.word(a2));
        });
        regs.set(a1, regs.get(v0));
        if (static_cast<int64_t>(regs.get(a1)) < 0)
        {
            report(0x130u, messageBase + 0x40u);
            ::ga2::store<uint32_t>(control + 0xcu, 0u);
        }
        else
        {
            regs.setWord(v0, ::ga2::load<uint32_t>(control + 0x10u));
            regs.setWord(v1, ::ga2::load<uint32_t>(control + 4u));
            regs.setWord(v0, regs.word(v0) + regs.word(a1));
            regs.setWord(v1, regs.word(v1) - regs.word(a1));
            ::ga2::store<uint32_t>(control + 0x10u, regs.word(v0));
            ::ga2::store<uint32_t>(control + 4u, regs.word(v1));
        }
    }
    else if (event == 4)
    {
        regs.setWord(v0, ::ga2::load<uint32_t>(control + 4u));
        if (regs.get(v0) != 0u)
        {
            regs.setWord(a1, ::ga2::load<uint32_t>(control + 4u));
            report(0x170u, messageBase + 0x58u);
        }
        ::ga2::store<uint32_t>(control + 0xcu, 0u);
    }
    else
    {
        regs.set(v0, 4u);
        if (event > 0 && event < 3)
        {
            if (regs.get(s0) != 0u)
            {
                const uint32_t pending = ::ga2::load<uint32_t>(control + 8u);
                regs.setWord(v0, pending + regs.word(s0));
                const bool fits = regs.get(v0) < 0x141u;
                regs.set(v0, fits);
                regs.setWord(a0, (messageBase + 0x8000u) & 0xffff0000u);
                if (!fits)
                    report(0x64u, messageBase);
                regs.setWord(v0, ::ga2::load<uint32_t>(control + 8u));
                regs.set(a2, regs.word(s0) & 0xffffu);
                regs.setWord(a1, ::ga2::load<uint32_t>(control + 0x14u));
                regs.setWord(a0, ::ga2::load<uint32_t>(control));
                regs.setWord(a1, regs.word(a1) + regs.word(v0));
                call(0x7cu, kAddr_Libc_DeciExReceive_C06038, [&] {
                    Libc_DeciExReceive_C06038(static_cast<int32_t>(regs.word(a0)), ::ga2::gptr<void>(regs.word(a1)),
                                              regs.word(a2));
                });
                regs.set(s0, regs.get(v0));
                if (static_cast<int64_t>(regs.get(s0)) < 0)
                    report(0x94u, messageBase + 0x28u);
                regs.setWord(v0, ::ga2::load<uint32_t>(control + 8u));
                regs.setWord(v0, regs.word(v0) + regs.word(s0));
                ::ga2::store<uint32_t>(control + 8u, regs.word(v0));
            }
            else
            {
                regs.setWord(s2, ::ga2::load<uint32_t>(control + 0x14u));
                regs.set(s0, 12u);
                regs.set(v0, regs.word(s0) < ::ga2::load<uint16_t>(regs.word(s2)));
                regs.set(v1, regs.get(s2));
                while (regs.get(v0) != 0u)
                {
                    regs.setWord(a0, ::ga2::load<uint32_t>(control + 0x18u));
                    regs.setWord(v0, regs.word(v1) + regs.word(s0));
                    regs.set(v1, ::ga2::load<uint8_t>(regs.word(v0)));
                    regs.setWord(s0, regs.word(s0) + 1u);
                    regs.setWord(v0, ::ga2::load<uint32_t>(regs.word(a0) + 0xcu));
                    ::ga2::store<uint8_t>(regs.word(v0), regs.word(v1));
                    regs.setWord(a0, ::ga2::load<uint32_t>(control + 0x18u));
                    call(0xe8u, kAddr_Libc_AdvanceIoRingWrite_C05830, [&] {
                        Libc_AdvanceIoRingWrite_C05830(::ga2::gptr<void>(regs.word(a0)));
                    });
                    regs.set(v0, regs.word(s0) < ::ga2::load<uint16_t>(regs.word(s2)));
                    if (regs.get(v0) != 0u)
                    {
                        regs.setWord(v1, ::ga2::load<uint32_t>(control + 0x14u));
                        regs.ctx->branch_pc = entry + 0xf8u;
                        regs.ctx->pc = entry + 0xd0u;
                        ::ga2::abi::spin(32u);
                        regs.ctx = ::ga2::g_env.ctx;
                    }
                }
                ::ga2::store<uint32_t>(control + 8u, 0u);
            }
        }
    }

    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x30u));
    regs.set(s2, ::ga2::load<uint64_t>(frame + 0x20u));
    regs.set(s1, ::ga2::load<uint64_t>(frame + 0x10u));
    regs.set(s0, ::ga2::load<uint64_t>(frame));
    regs.setWord(sp, frame + 0x40u);
    regs.returnFrom(entry + 0x18cu);
}

// orig zettai 0x27b168, mugen-1 0x296d68, mugen-2 0x27cc28, eigou-1 0x2a3ae8, eigou-2 0x297de8; cluster C06042
// Send a terminated diagnostic string through Deci2 command 16.
int64_t Libc_DeciPrintString_C06042(::ga2::gptr<const char>)
{
    constexpr uint32_t entry = kAddr_Libc_DeciPrintString_C06042;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x20u;
    regs.setWord(sp, frame);
    ::ga2::store<uint32_t>(frame, regs.word(a0));
    regs.set(a1, regs.get(sp));
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(ra));
    const uint64_t epoch = ::ga2::g_env.runtime->eeScheduler().fiberEpoch();
    regs.set(a0, 16u);
    regs.call(entry + 0x10u, kDeciCall);
    regs.syscall(kDeciCall, 0x7cu);
    regs.resumeCall(entry + 0x18u, epoch);
    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x10u));
    regs.setWord(sp, frame + 0x20u);
    regs.returnFrom(entry + 0x1cu);
    return static_cast<int64_t>(regs.get(v0));
}

// orig zettai 0x270f80, mugen-1 0x28cb80, mugen-2 0x272a40, eigou-1 0x299900, eigou-2 0x28dc00; cluster C05837
// Buffer diagnostic characters and send a terminated string at capacity or on line feed.
int64_t Libc_BufferDiagnosticChar_C05837(int64_t)
{
    constexpr uint32_t entry = kAddr_Libc_BufferDiagnosticChar_C05837;
    constexpr uint32_t counts[]{0x2d2528u, 0x2eeb28u, 0x2d4028u, 0x2fcc28u, 0x2efbe8u};
    constexpr uint32_t buffers[]{0x830880u, 0x54e3c0u, 0x832500u, 0x55cc40u, 0x54f840u};
    constexpr uint32_t count = counts[GA2_DISC], buffer = buffers[GA2_DISC];
    constexpr uint32_t send = kAddr_Libc_DeciPrintString_C06042;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x40u;
    regs.setWord(sp, frame);
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(s1));
    regs.setWord(s1, (count + 0x8000u) & 0xffff0000u);
    ::ga2::store<uint64_t>(frame, regs.get(s0));
    regs.setWord(a1, ::ga2::load<uint32_t>(count));
    regs.set(s0, regs.get(a0));
    ::ga2::store<uint64_t>(frame + 0x30u, regs.get(ra));
    regs.set(v0, static_cast<int64_t>(regs.get(a1)) < 126);
    ::ga2::store<uint64_t>(frame + 0x20u, regs.get(s2));
    regs.setWord(s2, (buffer + 0x8000u) & 0xffff0000u);
    if (regs.get(v0) == 0u)
    {
        ::ga2::store<uint32_t>(count, 0u);
        regs.setWord(v0, buffer);
        regs.set(a0, regs.get(v0));
        ::ga2::store<uint8_t>(buffer + 127u, 0u);
        const uint64_t epoch = ::ga2::g_env.runtime->eeScheduler().fiberEpoch();
        regs.call(entry + 0x38u, send);
        Libc_DeciPrintString_C06042(::ga2::gptr<const char>(buffer));
        regs.resumeCall(entry + 0x40u, epoch);
        regs.setWord(a1, ::ga2::load<uint32_t>(count));
    }
    const bool flushLine = regs.get(s0) == '\n';
    if (flushLine)
    {
        regs.setWord(a0, buffer);
        ::ga2::store<uint32_t>(count, 0u);
    }
    else
    {
        regs.setWord(v1, regs.word(a1) + 1u);
        ::ga2::store<uint32_t>(count, regs.word(v1));
    }
    regs.setWord(v0, buffer + regs.word(a1));
    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x30u));
    ::ga2::store<uint8_t>(regs.word(v0), regs.word(s0));
    if (flushLine)
        regs.set(v1, regs.get(v0));
    regs.set(s2, ::ga2::load<uint64_t>(frame + 0x20u));
    regs.set(s1, ::ga2::load<uint64_t>(frame + 0x10u));
    regs.set(s0, ::ga2::load<uint64_t>(frame));
    regs.setWord(sp, frame + 0x40u);
    if (flushLine)
    {
        ::ga2::store<uint8_t>(regs.word(v1) + 1u, 0u);
        regs.ctx->pc = send;
        regs.ctx->branch_pc = entry + 0x80u;
        return Libc_DeciPrintString_C06042(::ga2::gptr<const char>(buffer));
    }
    regs.returnFrom(entry + 0xa8u);
    return static_cast<int64_t>(regs.get(v0));
}

namespace
{
    constexpr uint32_t diagnosticFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
    constexpr uint32_t diagnosticTables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
    constexpr unsigned s7 = 23u, fp = 30u;

    void directiveCheckpoint(Registers &regs, uint32_t destination)
    {
        regs.ctx->pc = diagnosticFormatter + destination;
        ::ga2::abi::spin(32u);
        regs.ctx = ::ga2::g_env.ctx;
    }

    bool decimalDigit(uint32_t value)
    {
        return value - static_cast<uint32_t>('0') < 10u;
    }

    bool parseDirectiveDigits(Registers &regs, uint32_t loop, uint32_t branch, bool fragment = false)
    {
        regs.set(a2, 10u);
        do
        {
            const auto product = static_cast<int64_t>(static_cast<int32_t>(regs.word(s0))) * 10;
            regs.ctx->lo = static_cast<int32_t>(product);
            regs.ctx->hi = static_cast<int32_t>(product >> 32u);
            regs.setWord(a0, static_cast<uint32_t>(product) - static_cast<uint32_t>('0'));
            regs.setWord(v1, static_cast<int8_t>(regs.word(a1)));
            regs.setWord(s6, regs.word(s6) + 1u);
            regs.set(a1, ::ga2::load<uint8_t>(regs.word(s6)));
            regs.set(v0, decimalDigit(regs.word(a1)));
            regs.setWord(s0, regs.word(a0) + regs.word(v1));
            regs.ctx->branch_pc = diagnosticFormatter + branch;
            if (regs.get(v0) != 0u)
            {
                if (fragment)
                {
                    regs.ctx->pc = diagnosticFormatter + loop;
                    if (::ga2::g_env.runtime->eeCheckpointDue(32u))
                        return true;
                }
                else
                    directiveCheckpoint(regs, loop);
            }
        } while (regs.get(v0) != 0u);
        return false;
    }

    void selectDirectivePrecision(Registers &regs)
    {
        regs.set(t0, static_cast<uint64_t>(-1));
        const bool valid = static_cast<int64_t>(regs.get(s0)) > -2;
        regs.set(v0, valid);
        if (valid)
            regs.set(t0, regs.get(s0));
    }

    bool lookupDiagnosticDirective(Registers &regs)
    {
        constexpr uint32_t table = diagnosticTables[GA2_DISC];
        regs.setWord(s6, regs.word(s6) + 1u);
        const uint32_t byte = ::ga2::load<uint8_t>(regs.word(s6));
        regs.set(a1, byte);
        const uint32_t index = byte - 32u;
        regs.setWord(v0, index << 24u);
        regs.setWord(a0, static_cast<int8_t>(index));
        const bool indexed = regs.get(a0) < 89u;
        regs.set(v1, indexed);
        regs.set(a2, byte);
        regs.ctx->branch_pc = diagnosticFormatter + 0x98u;
        if (!indexed)
        {
            regs.ctx->pc = diagnosticFormatter + 0x7ccu;
            return false;
        }
        regs.setWord(v0, table);
        regs.setWord(v1, table + index * 4u);
        regs.setWord(a0, ::ga2::load<uint32_t>(regs.word(v1)));
        return true;
    }

    uint32_t diagnosticDirectiveFlag(uint32_t target)
    {
        switch (target)
        {
        case 0xbcu: return 0x01u;
        case 0xc4u: return 0x02u;
        case 0xccu: return 0x04u;
        case 0x1a4u: return 0x08u;
        case 0x1acu: return 0x10u;
        case 0x1b4u: return 0x40u;
        case 0x1bcu: return 0x80u;
        default: return 0u;
        }
    }

    uint32_t readDiagnosticPrecision(Registers &regs)
    {
        regs.setWord(s6, regs.word(s6) + 1u);
        regs.set(s5, regs.get(s5) | 0x20u);
        const uint32_t precision = ::ga2::load<uint8_t>(regs.word(s6));
        regs.setWord(v1, static_cast<int8_t>(precision));
        regs.set(v0, '*');
        regs.set(a1, precision);
        regs.ctx->branch_pc = diagnosticFormatter + 0x12cu;
        return precision;
    }

    void readDiagnosticPrecisionArgument(Registers &regs)
    {
        regs.setWord(fp, regs.word(fp) + 8u);
        regs.setWord(s0, ::ga2::load<uint32_t>(regs.word(fp) - 8u));
        selectDirectivePrecision(regs);
        regs.ctx->branch_pc = diagnosticFormatter + 0x148u;
    }

    void advanceDiagnosticDirective(Registers &regs, uint32_t offset)
    {
        regs.ctx->pc = diagnosticFormatter + offset;
    }
}

// Parse a percent directive in the existing C05841 frame and leave its conversion entry in the guest PC.
void Libc_ParseDiagnosticDirective()
{
    Registers regs;
    for (;;)
    {
        if (!lookupDiagnosticDirective(regs))
            return;
        const uint32_t target = regs.word(a0) - diagnosticFormatter;
        const uint32_t flag = diagnosticDirectiveFlag(target);
        if (flag)
        {
            regs.set(s5, regs.get(s5) | flag);
            regs.ctx->branch_pc = diagnosticFormatter + target;
            directiveCheckpoint(regs, 0x80u);
            continue;
        }
        if (target != 0xd4u && target != 0x11cu)
        {
            regs.ctx->pc = regs.word(a0);
            return;
        }

        if (target == 0xd4u)
        {
            regs.set(s0, 0u);
            parseDirectiveDigits(regs, 0xe0u, 0x100u);
            ::ga2::store<uint32_t>(regs.word(sp) + 0x50u, regs.word(s0));
        }
        else
        {
            const uint32_t precision = readDiagnosticPrecision(regs);
            if (precision == '*')
            {
                readDiagnosticPrecisionArgument(regs);
                directiveCheckpoint(regs, 0x80u);
                continue;
            }
            regs.set(v0, decimalDigit(precision));
            regs.set(s0, 0u);
            regs.ctx->branch_pc = diagnosticFormatter + 0x158u;
            if (regs.get(v0) != 0u)
                parseDirectiveDigits(regs, 0x168u, 0x188u);
            selectDirectivePrecision(regs);
            regs.ctx->branch_pc = diagnosticFormatter + 0x19cu;
            directiveCheckpoint(regs, 0x10cu);
        }

        regs.setWord(s7, regs.word(s6) + 1u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x10cu;
        if (regs.get(a1) == 0u)
        {
            regs.ctx->pc = diagnosticFormatter + 0xcacu;
            return;
        }
        regs.setWord(s6, regs.word(s6) - 1u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x114u;
        directiveCheckpoint(regs, 0x80u);
    }
}

// Advance one dispatcher-owned directive fragment. The table jump is the only
// fragment here that performs an inter-function charge before returning.
void Libc_AdvanceDiagnosticDirectiveFragment()
{
    Registers regs;
    const uint32_t offset = regs.ctx->pc - diagnosticFormatter;
    const uint32_t flag = diagnosticDirectiveFlag(offset);
    if (flag)
    {
        regs.set(s5, regs.get(s5) | flag);
        regs.ctx->branch_pc = diagnosticFormatter + offset;
        advanceDiagnosticDirective(regs, 0x80u);
        return;
    }
    switch (offset)
    {
    case 0x80u:
        if (lookupDiagnosticDirective(regs))
        {
            auto &env = ::ga2::g_env;
            env.runtime->dispatchGuestBranch(env.rdram, regs.ctx, regs.word(a0), diagnosticFormatter + 0xb4u, 0u,
                                              PS2Runtime::GuestBranchKind::IndirectJump, "diagnostic directive");
        }
        return;
    case 0xd4u:
        regs.set(s0, 0u);
        regs.set(a2, 10u);
        advanceDiagnosticDirective(regs, 0xe0u);
        return;
    case 0xe0u:
        if (!parseDirectiveDigits(regs, 0xe0u, 0x100u, true))
        {
            ::ga2::store<uint32_t>(regs.word(sp) + 0x50u, regs.word(s0));
            advanceDiagnosticDirective(regs, 0x10cu);
        }
        return;
    case 0x10cu:
        regs.setWord(s7, regs.word(s6) + 1u);
        if (regs.get(a1))
        {
            regs.setWord(s6, regs.word(s6) - 1u);
            regs.ctx->branch_pc = diagnosticFormatter + 0x114u;
            advanceDiagnosticDirective(regs, 0x80u);
        }
        else
        {
            regs.ctx->branch_pc = diagnosticFormatter + 0x10cu;
            advanceDiagnosticDirective(regs, 0xcacu);
        }
        return;
    case 0x11cu:
        if (readDiagnosticPrecision(regs) == '*')
        {
            readDiagnosticPrecisionArgument(regs);
            advanceDiagnosticDirective(regs, 0x80u);
        }
        else
            advanceDiagnosticDirective(regs, 0x150u);
        return;
    case 0x150u:
        regs.set(v0, decimalDigit(regs.word(a1)));
        regs.set(s0, 0u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x158u;
        if (regs.get(v0))
        {
            regs.set(a2, 10u);
            advanceDiagnosticDirective(regs, 0x168u);
        }
        else
            advanceDiagnosticDirective(regs, 0x190u);
        return;
    case 0x168u:
        if (!parseDirectiveDigits(regs, 0x168u, 0x188u, true))
            advanceDiagnosticDirective(regs, 0x190u);
        return;
    case 0x190u:
        selectDirectivePrecision(regs);
        regs.ctx->branch_pc = diagnosticFormatter + 0x19cu;
        advanceDiagnosticDirective(regs, 0x10cu);
        return;
    default:
        ::ga2::fatal("unexpected diagnostic directive fragment at 0x%x", regs.ctx->pc);
    }
}

namespace
{
    uint64_t readDiagnosticUnsigned(Registers &regs, uint64_t flags)
    {
        const uint32_t argument = regs.word(fp);
        regs.setWord(fp, argument + 8u);
        if (flags & 0x40u)
            return ::ga2::load<uint64_t>(argument);
        if (flags & 0x80u)
            return ::ga2::load<uint16_t>(argument);
        return ::ga2::load<uint32_t>(argument);
    }

    void putDiagnosticDigit(Registers &regs, uint32_t digit)
    {
        ::ga2::store<uint8_t>(regs.word(s1), digit);
        regs.setWord(s1, regs.word(s1) - 1u);
    }

    bool writeDiagnosticHex(Registers &regs, uint32_t alphabet, uint32_t loop, bool fragment = false)
    {
        do
        {
            const uint64_t number = regs.get(s0);
            regs.set(s0, number >> 4u);
            regs.setWord(v0, alphabet + (number & 0xfu));
            regs.set(v1, ::ga2::load<uint8_t>(regs.word(v0)));
            putDiagnosticDigit(regs, regs.word(v1));
            regs.ctx->branch_pc = diagnosticFormatter + loop + 0x1cu;
            if (regs.get(s0) != 0u)
            {
                if (fragment)
                {
                    regs.ctx->pc = diagnosticFormatter + loop;
                    if (::ga2::g_env.runtime->eeCheckpointDue(32u))
                        return true;
                }
                else
                    directiveCheckpoint(regs, loop);
            }
        } while (regs.get(s0) != 0u);
        return false;
    }
}

void Libgcc_UdivWordGuestEffects_C06055();
void Libgcc_UmodGuestEffects_C06056();
void Libgcc_Extendsfdf2GuestEffects();
void Libgcc_Truncdfsf2GuestEffects();
void Libgcc_Subdf3GuestEffects();
void Libgcc_Muldf3GuestEffects();
void Libgcc_Divdf3GuestEffects();
void Libgcc_Cmpdf2GuestEffects();
void Libgcc_FixunsdfdiGuestEffects();
void Libgcc_DiagnosticSignedQuotient10(uint32_t);
void Libgcc_DiagnosticSignedRemainder10(uint32_t);
int64_t Libc_RoundDiagnosticFraction_C05839(uint64_t bits);

namespace
{
    constexpr uint32_t diagnosticFloat = diagnosticFormatter - 0x1d8u;
    constexpr uint32_t diagnosticFloatArgs = diagnosticFormatter + 0xdc0u;
    constexpr uint32_t diagnosticFloatConstants = diagnosticTables[GA2_DISC] - 0x60u;

    void diagnosticFloatCall(Registers &regs, uint32_t offset, uint32_t target, void (*effects)())
    {
        regs.call(diagnosticFloat + offset, target);
        effects();
        regs.ctx = ::ga2::g_env.ctx;
    }

    void diagnosticFloatConstant(Registers &regs, uint32_t offset)
    {
        const uint32_t address = diagnosticFloatConstants + offset;
        regs.setWord(1u, (address + 0x8000u) & 0xffff0000u);
        regs.set(a1, ::ga2::load<uint64_t>(address));
    }

    void scaleDiagnosticFloat(Registers &regs)
    {
        constexpr uint64_t ten = 0x4024000000000000ull;
        constexpr uint64_t one = 0x3ff0000000000000ull;
        diagnosticFloatConstant(regs, 0x18u);
        regs.set(a0, regs.get(s0));
        diagnosticFloatCall(regs, 0x98u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
        regs.ctx->branch_pc = diagnosticFloat + 0xa0u;
        regs.setWord(s3, (diagnosticFloatConstants + 0x8000u) & 0xffff0000u);
        if (static_cast<int64_t>(regs.get(v0)) < 0)
        {
            for (;;)
            {
                diagnosticFloatConstant(regs, 0x20u);
                regs.set(a0, regs.get(s0));
                diagnosticFloatCall(regs, 0xccu, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
                regs.ctx->branch_pc = diagnosticFloat + 0xd4u;
                regs.set(a0, regs.get(s0));
                if (static_cast<int64_t>(regs.get(v0)) >= 0)
                    break;
                regs.ctx->pc = diagnosticFloat + 0xb0u;
                ::ga2::abi::spin(32u);
                regs.ctx = ::ga2::g_env.ctx;
                regs.set(a1, ten);
                regs.setWord(s2, regs.word(s2) - 1u);
                diagnosticFloatCall(regs, 0xb8u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
                regs.set(s0, regs.get(v0));
            }
        }
        else
        {
            regs.set(a1, one);
            regs.set(a0, regs.get(s0));
            diagnosticFloatCall(regs, 0xecu, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            regs.ctx->branch_pc = diagnosticFloat + 0xf4u;
            regs.setWord(s3, (diagnosticFloatConstants + 0x8000u) & 0xffff0000u);
            if (static_cast<int64_t>(regs.get(v0)) >= 0)
            {
                for (;;)
                {
                    regs.set(a1, one);
                    regs.set(a0, regs.get(s0));
                    diagnosticFloatCall(regs, 0x124u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
                    regs.ctx->branch_pc = diagnosticFloat + 0x12cu;
                    regs.set(a0, regs.get(s0));
                    if (static_cast<int64_t>(regs.get(v0)) < 0)
                        break;
                    regs.ctx->pc = diagnosticFloat + 0x108u;
                    ::ga2::abi::spin(32u);
                    regs.ctx = ::ga2::g_env.ctx;
                    regs.set(a1, ten);
                    regs.setWord(s2, regs.word(s2) + 1u);
                    diagnosticFloatCall(regs, 0x110u, kAddr_Libgcc_divdf3, Libgcc_Divdf3GuestEffects);
                    regs.set(s0, regs.get(v0));
                }
            }
        }
        diagnosticFloatConstant(regs, 0x28u);
        regs.set(a0, regs.get(s0));
        diagnosticFloatCall(regs, 0x13cu, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
        regs.set(a0, regs.get(v0));
        diagnosticFloatCall(regs, 0x144u, kAddr_Libgcc_fixunsdfdi, Libgcc_FixunsdfdiGuestEffects);
        regs.set(a0, regs.get(v0));
        regs.call(diagnosticFloat + 0x14cu, kAddr_Libc_RoundDiagnosticFraction_C05839);
        Libc_RoundDiagnosticFraction_C05839(regs.get(a0));
        regs.ctx = ::ga2::g_env.ctx;
        regs.setWord(a3, diagnosticFloatConstants);
        regs.set(t0, regs.get(v0));
        regs.set(a0, regs.get(s5));
        regs.set(a1, regs.get(s6));
        regs.ctx->pc = diagnosticFloat + 0x164u;
    }

    void finishDiagnosticFloat(Registers &regs, uint32_t frame)
    {
        regs.set(ra, ::ga2::load<uint64_t>(frame + 0x70u));
        for (unsigned reg = s6; reg >= s0; --reg)
            regs.set(reg, ::ga2::load<uint64_t>(frame + (reg - s0) * 0x10u));
        regs.setWord(sp, frame + 0x80u);
        regs.returnFrom(diagnosticFloat + 0x1d0u);
    }
}

// Advance C05840 between its emitter and nested formatter calls.
void Libc_AdvanceDiagnosticFloatOutput()
{
    Registers regs;
    switch (regs.ctx->pc - diagnosticFloat)
    {
    case 0u:
    {
        const uint32_t frame = regs.word(sp) - 0x80u;
        regs.setWord(sp, frame);
        for (unsigned reg = s6; reg >= s0; --reg)
            ::ga2::store<uint64_t>(frame + (reg - s0) * 0x10u, regs.get(reg));
        ::ga2::store<uint64_t>(frame + 0x70u, regs.get(ra));
        regs.set(s6, regs.get(a1));
        regs.set(s5, regs.get(a0));
        regs.set(s4, 0u);
        regs.set(s2, 0u);
        regs.set(s1, regs.get(a2));
        regs.setWord(v0, ::ga2::load<uint32_t>(regs.word(s1)));
        regs.set(s0, regs.get(a3));
        if (!regs.get(v0))
        {
            finishDiagnosticFloat(regs, frame);
            return;
        }
        regs.set(s3, 0u);
        regs.set(a0, regs.get(s0));
        regs.set(a1, 0u);
        diagnosticFloatCall(regs, 0x54u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
        regs.ctx->branch_pc = diagnosticFloat + 0x5cu;
        regs.set(a1, regs.get(s0));
        if (static_cast<int64_t>(regs.get(v0)) < 0)
        {
            regs.set(a0, 0u);
            diagnosticFloatCall(regs, 0x64u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
            regs.set(s4, 1u);
            regs.set(s0, regs.get(v0));
            regs.set(a0, regs.get(s6));
            regs.set(a1, regs.get(s1));
            regs.ctx->pc = diagnosticFloat + 0x7cu;
            return;
        }
        scaleDiagnosticFloat(regs);
        return;
    }
    case 0x84u:
        regs.setWord(v1, ::ga2::load<uint32_t>(regs.word(s1)) - 1u);
        ::ga2::store<uint32_t>(regs.word(s1), regs.word(v1));
        scaleDiagnosticFloat(regs);
        return;
    case 0x16cu:
        regs.setWord(s4, regs.word(s4) + regs.word(v0));
        regs.ctx->branch_pc = diagnosticFloat + (static_cast<int64_t>(regs.get(s2)) < 0 ? 0x16cu : 0x184u);
        regs.setWord(a3, diagnosticFloatConstants + (static_cast<int64_t>(regs.get(s2)) < 0 ? 0x10u : 8u));
        regs.set(a0, regs.get(s5));
        regs.set(a1, regs.get(s6));
        regs.set(a2, regs.get(s1));
        regs.ctx->pc = diagnosticFloat + 0x1a0u;
        return;
    case 0x1a8u:
        regs.setWord(s4, regs.word(s4) + regs.word(v0));
        regs.set(v0, regs.get(s4));
        finishDiagnosticFloat(regs, regs.word(sp));
        return;
    default:
        ::ga2::fatal("unexpected diagnostic float output continuation at 0x%x", regs.ctx->pc);
    }
}

// Prepare the original JAL/JALR link and delay-slot arguments for these formatter calls.
void Libc_PrepareDiagnosticFloatOutputCall()
{
    Registers regs;
    const uint32_t site = regs.ctx->pc;
    uint32_t target = diagnosticFloatArgs;
    switch (site)
    {
    case diagnosticFormatter + 0x544u:
        target = kAddr_Libgcc_truncdfsf2;
        regs.set(a0, ::ga2::load<uint64_t>(regs.word(fp) - 8u));
        break;
    case diagnosticFormatter + 0x574u:
        target = kAddr_Libgcc_extendsfdf2;
        regs.setWord(s7, regs.word(s6) + 1u);
        break;
    case diagnosticFormatter + 0x588u:
        target = diagnosticFloat;
        regs.setWord(a2, ::ga2::load<uint32_t>(regs.word(sp) + 0x5cu));
        break;
    case diagnosticFloat + 0x7cu:
        target = regs.word(s5);
        regs.set(a2, '-');
        break;
    case diagnosticFloat + 0x164u:
        regs.set(a2, regs.get(s1));
        break;
    case diagnosticFloat + 0x1a0u:
        regs.set(t0, regs.get(s2));
        break;
    case diagnosticFloatArgs + 0x24u:
        target = diagnosticFormatter;
        ::ga2::store<uint64_t>(regs.word(sp) + 0x78u, regs.get(11u));
        break;
    default:
        ::ga2::fatal("unexpected diagnostic float call at 0x%x", site);
    }
    regs.setWord(ra, site + 8u);
    regs.ctx->pc = target;
    regs.ctx->branch_pc = site;
    regs.ctx->in_delay_slot = false;
}

void Libc_AdvanceDiagnosticFloatArgs()
{
    Registers regs;
    uint32_t frame = regs.word(sp);
    if (regs.ctx->pc == diagnosticFloatArgs)
    {
        frame -= 0x80u;
        regs.setWord(sp, frame);
        ::ga2::store<uint64_t>(frame, regs.get(s0));
        ::ga2::store<uint64_t>(frame + 0x60u, regs.get(t0));
        regs.set(s0, regs.get(a2));
        ::ga2::store<uint64_t>(frame + 0x10u, regs.get(ra));
        regs.setWord(t0, frame + 0x60u);
        regs.setWord(a2, ::ga2::load<uint32_t>(regs.word(s0)));
        ::ga2::store<uint64_t>(frame + 0x68u, regs.get(9u));
        ::ga2::store<uint64_t>(frame + 0x70u, regs.get(10u));
        regs.ctx->pc = diagnosticFloatArgs + 0x24u;
        return;
    }
    regs.set(a0, regs.get(v0));
    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x10u));
    regs.setWord(v1, ::ga2::load<uint32_t>(regs.word(s0)) - regs.word(a0));
    ::ga2::store<uint32_t>(regs.word(s0), regs.word(v1));
    regs.set(s0, ::ga2::load<uint64_t>(frame));
    regs.setWord(sp, frame + 0x80u);
    regs.returnFrom(diagnosticFloatArgs + 0x44u);
}

namespace
{
    bool classifyDiagnosticFloat(Registers &regs)
    {
        regs.ctx->f[12] = regs.ctx->f[0];
        regs.ctx->f[0] = 0.0f;
        const bool zero = regs.ctx->f[12] == regs.ctx->f[0];
        constexpr uint32_t condition = 0x800000u;
        regs.ctx->fcr31 = (regs.ctx->fcr31 & ~condition) | (zero ? condition : 0u);
        regs.setWord(a0, ::ga2::load<uint32_t>(regs.word(sp) + 0x48u));
        return zero;
    }
}

// Set up the floating diagnostic's zero emitter or the C05840 call boundary.
void Libc_AdvanceDiagnosticFloat()
{
    Registers regs;
    const uint32_t frame = regs.word(sp);
    const uint32_t entry = regs.ctx->pc - diagnosticFormatter;
    if (entry == 0x590u)
    {
        regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x58u) + regs.word(v0));
        ::ga2::store<uint32_t>(frame + 0x58u, regs.word(a1));
        regs.ctx->pc = diagnosticFormatter + 0x59cu;
        return;
    }
    if (entry == 0x540u)
    {
        const uint32_t argument = regs.word(fp);
        regs.setWord(fp, argument + 8u);
        regs.set(a0, ::ga2::load<uint64_t>(argument));
        regs.call(diagnosticFormatter + 0x544u, kAddr_Libgcc_truncdfsf2);
        Libgcc_Truncdfsf2GuestEffects();
        regs.ctx = ::ga2::g_env.ctx;
    }
    if (entry != 0x57cu)
    {
        const bool zero = classifyDiagnosticFloat(regs);
        regs.setWord(s7, regs.word(s6) + 1u);
        if (zero)
        {
            regs.set(a2, '0');
            regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x5cu));
            regs.ctx->branch_pc = diagnosticFormatter + 0x56cu;
            regs.setWord(v1, ::ga2::load<uint32_t>(frame + 0x44u));
            regs.ctx->pc = diagnosticFormatter + 0xc90u;
            return;
        }
        regs.call(diagnosticFormatter + 0x574u, kAddr_Libgcc_extendsfdf2);
        Libgcc_Extendsfdf2GuestEffects();
        regs.ctx = ::ga2::g_env.ctx;
    }
    regs.setWord(a0, ::ga2::load<uint32_t>(frame + 0x44u));
    regs.set(a3, regs.get(v0));
    regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x48u));
    regs.ctx->pc = diagnosticFormatter + 0x588u;
}

void Libc_AdvanceDiagnosticFloatFragment()
{
    Registers regs;
    const uint32_t frame = regs.word(sp);
    switch (regs.ctx->pc - diagnosticFormatter)
    {
    case 0x540u:
        regs.setWord(fp, regs.word(fp) + 8u);
        regs.ctx->pc = diagnosticFormatter + 0x544u;
        return;
    case 0x54cu:
        if (classifyDiagnosticFloat(regs))
        {
            regs.set(a2, '0');
            regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x5cu));
            regs.setWord(s7, regs.word(s6) + 1u);
            regs.ctx->branch_pc = diagnosticFormatter + 0x56cu;
            regs.ctx->pc = diagnosticFormatter + 0xc8cu;
        }
        else
        {
            regs.ctx->branch_pc = diagnosticFormatter + 0x55cu;
            regs.ctx->pc = diagnosticFormatter + 0x574u;
        }
        return;
    case 0x574u:
        // The caller dispatches the widening call at this entry.
        return;
    case 0x57cu:
        regs.setWord(a0, ::ga2::load<uint32_t>(frame + 0x44u));
        regs.set(a3, regs.get(v0));
        regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x48u));
        regs.ctx->pc = diagnosticFormatter + 0x588u;
        return;
    case 0x590u:
        Libc_AdvanceDiagnosticFloat();
        return;
    default:
        ::ga2::fatal("unexpected diagnostic float fragment at 0x%x", regs.ctx->pc);
    }
}

namespace
{
    void finishDiagnosticSignedDecimal(Registers &regs, uint32_t frame)
    {
        const auto end = ::ga2::load<uint32_t>(frame + 0x4cu);
        const auto flags = regs.get(s5);
        regs.set(s4, flags & 0x100u);
        regs.set(s3, flags & 1u);
        regs.setWord(a1, end);
        regs.setWord(s2, regs.word(s1) + 1u);
        regs.setWord(a0, end - regs.word(s1));
        regs.ctx->branch_pc = diagnosticFormatter + 0x474u;
        regs.ctx->pc = diagnosticFormatter + 0x800u;
    }

    void beginDiagnosticSignedDecimal(Registers &regs, uint32_t frame)
    {
        const auto flags = regs.get(s5);
        const auto argument = regs.word(fp);
        regs.setWord(fp, argument + 8u);
        const int64_t number = (flags & 0x40u) ? ::ga2::load<int64_t>(argument)
                              : (flags & 0x80u) ? ::ga2::load<int16_t>(argument)
                                                : ::ga2::load<int32_t>(argument);
        regs.set(s0, static_cast<uint64_t>(number));
        const uint32_t end = ::ga2::load<uint32_t>(frame + 0x4cu);
        regs.setWord(s1, end);

        if (number < 0)
        {
            regs.set(v0, '-');
            regs.set(a1, 1u);
            ::ga2::store<uint32_t>(frame + 0x54u, 1u);
            ::ga2::store<uint8_t>(frame + 0x20u, '-');
        }
        else if (flags & 2u)
        {
            regs.set(v0, '+');
            regs.set(v1, 1u);
            ::ga2::store<uint32_t>(frame + 0x54u, 1u);
            ::ga2::store<uint8_t>(frame + 0x20u, '+');
        }
        else if (flags & 8u)
        {
            regs.set(v0, ' ');
            regs.set(a0, 1u);
            ::ga2::store<uint32_t>(frame + 0x54u, 1u);
            ::ga2::store<uint8_t>(frame + 0x20u, ' ');
        }

        regs.setWord(s7, regs.word(s6) + 1u);
        if (!number)
        {
            regs.set(v0, flags & 0x20u);
            regs.setWord(v1, end);
            if (!(flags & 0x20u) || regs.get(t0))
            {
                regs.set(v0, '0');
                putDiagnosticDigit(regs, '0');
            }
            finishDiagnosticSignedDecimal(regs, frame);
            return;
        }

        const uint64_t negated = 0u - static_cast<uint64_t>(number);
        regs.set(v1, negated);
        regs.set(v0, number >= 0);
        if (number < 0)
            regs.set(s0, negated);
        regs.set(s4, flags & 0x100u);
        regs.set(s3, flags & 1u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x418u;
        regs.ctx->pc = diagnosticFormatter + 0x428u;
    }
}

// Advance the signed conversion to its next guest call or to field padding.
void Libc_AdvanceDiagnosticSignedDecimal()
{
    Registers regs;
    const uint32_t frame = regs.word(sp);
    switch (regs.ctx->pc - diagnosticFormatter)
    {
    case 0x364u:
        beginDiagnosticSignedDecimal(regs, frame);
        return;
    case 0x450u:
        regs.setWord(s1, regs.word(s1) - 1u);
        regs.set(s0, regs.get(v0));
        regs.ctx->r[t0] = ::ga2::load128(frame + 0x70u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x458u;
        if (!regs.get(s0))
        {
            finishDiagnosticSignedDecimal(regs, frame);
            return;
        }
        directiveCheckpoint(regs, 0x428u);
        [[fallthrough]];
    case 0x428u:
        regs.set(a0, regs.get(s0));
        regs.set(a1, 10u);
        regs.ctx->pc = diagnosticFormatter + 0x430u;
        return;
    case 0x438u:
        regs.set(a0, regs.get(s0));
        regs.set(v0, (regs.get(v0) + '0') & 0xffu);
        regs.set(a1, 10u);
        regs.ctx->pc = diagnosticFormatter + 0x448u;
        return;
    default:
        ::ga2::fatal("unexpected signed diagnostic continuation at 0x%x", regs.ctx->pc);
    }
}

void Libc_PrepareDiagnosticDecimalCall(uint32_t target)
{
    Registers regs;
    const uint32_t site = regs.ctx->pc;
    if (site == diagnosticFormatter + 0x430u || site == diagnosticFormatter + 0x4f0u)
        ::ga2::store128(regs.word(sp) + 0x70u, regs.ctx->r[t0]);
    else if (site == diagnosticFormatter + 0x448u || site == diagnosticFormatter + 0x508u)
        ::ga2::store<uint8_t>(regs.word(s1), regs.word(v0));
    else
        ::ga2::fatal("unexpected diagnostic decimal call at 0x%x", site);
    regs.setWord(ra, site + 8u);
    regs.ctx->branch_pc = site;
    regs.ctx->in_delay_slot = false;
    regs.ctx->pc = target;
}

// Build unsigned decimal digits through the guest quotient and remainder paths.
void Libc_ConvertDiagnosticUnsignedDecimal()
{
    Registers regs;
    const uint32_t frame = regs.word(sp);
    const uint32_t end = ::ga2::load<uint32_t>(frame + 0x4cu);
    uint32_t next = regs.ctx->pc - diagnosticFormatter;
    if (next == 0x47cu)
    {
        const uint64_t flags = regs.get(s5);
        regs.set(s0, readDiagnosticUnsigned(regs, flags));
        regs.setWord(s1, end);
        regs.setWord(s7, regs.word(s6) + 1u);
        regs.set(s4, flags & 0x100u);
        regs.set(s3, flags & 1u);
        next = 0x4e8u;
        if (!regs.get(s0))
        {
            if (!(flags & 0x20u) || regs.get(t0))
                putDiagnosticDigit(regs, '0');
            next = 0x534u;
        }
    }
    while (next != 0x534u)
    {
        if (next == 0x4e8u)
        {
            regs.set(a0, regs.get(s0));
            regs.set(a1, 10u);
            ::ga2::store128(frame + 0x70u, regs.ctx->r[t0]);
            regs.call(diagnosticFormatter + 0x4f0u, kAddr_Libgcc_umoddi3);
            Libgcc_UmodGuestEffects_C06056();
            regs.ctx = ::ga2::g_env.ctx;
            next = 0x4f8u;
        }
        if (next == 0x4f8u)
        {
            regs.set(a0, regs.get(s0));
            regs.set(v0, (regs.get(v0) + '0') & 0xffu);
            regs.set(a1, 10u);
            ::ga2::store<uint8_t>(regs.word(s1), regs.word(v0));
            regs.call(diagnosticFormatter + 0x508u, kAddr_Libgcc_udivdi3);
            Libgcc_UdivWordGuestEffects_C06055();
            regs.ctx = ::ga2::g_env.ctx;
        }
        regs.setWord(s1, regs.word(s1) - 1u);
        regs.set(s0, regs.get(v0));
        regs.ctx->r[t0] = ::ga2::load128(frame + 0x70u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x518u;
        if (!regs.get(s0))
            break;
        directiveCheckpoint(regs, 0x4e8u);
        next = 0x4e8u;
    }
    regs.setWord(v0, end);
    regs.setWord(s2, regs.word(s1) + 1u);
    regs.setWord(a0, end - regs.word(s1));
    regs.ctx->branch_pc = diagnosticFormatter + 0x538u;
    regs.ctx->pc = diagnosticFormatter + 0x800u;
}

// Preserve the split decimal owners and yield only at the original loop checkpoints.
void Libc_AdvanceDiagnosticDecimalFragment()
{
    Registers regs;
    const uint32_t frame = regs.word(sp);
    const uint32_t entry = regs.ctx->pc - diagnosticFormatter;
    const uint64_t flags = regs.get(s5);
    const auto advance = [&](uint32_t target) { regs.ctx->pc = diagnosticFormatter + target; };
    const auto branch = [&](uint32_t target) { regs.ctx->branch_pc = diagnosticFormatter + target; };
    const auto prepareDivision = [&] {
        regs.set(a0, regs.get(s0));
        regs.set(a1, 10u);
    };
    const auto prepareDigit = [&] {
        prepareDivision();
        regs.set(v0, (regs.get(v0) + '0') & 0xffu);
    };
    switch (entry)
    {
    case 0x364u: case 0x47cu:
        regs.set(v0, flags & 0x80u);
        branch(entry + 4u);
        if (flags & 0x40u)
        {
            regs.set(s0, readDiagnosticUnsigned(regs, flags));
            branch(entry + 0x10u);
            advance(entry + 0x2cu);
        }
        else
            advance(entry + 0x18u);
        return;
    case 0x37cu: case 0x494u:
        regs.setWord(fp, regs.word(fp) + 8u);
        branch(entry);
        if (!regs.get(v0))
            advance(entry + 0x10u);
        else
        {
            if (entry == 0x37cu)
                regs.setWord(s0, ::ga2::load<int16_t>(regs.word(fp) - 8u));
            else
                regs.set(s0, ::ga2::load<uint16_t>(regs.word(fp) - 8u));
            branch(entry + 8u);
            advance(entry + 0x14u);
        }
        return;
    case 0x38cu:
        regs.setWord(s0, ::ga2::load<int32_t>(regs.word(fp) - 8u));
        advance(0x390u);
        return;
    case 0x4a4u:
        regs.set(s0, ::ga2::load<uint32_t>(regs.word(fp) - 8u));
        advance(0x4a8u);
        return;
    case 0x390u:
        regs.setWord(s1, ::ga2::load<uint32_t>(frame + 0x4cu));
        branch(0x390u);
        if (static_cast<int64_t>(regs.get(s0)) < 0)
            advance(0x3c8u);
        else
        {
            regs.set(v0, '+');
            branch(0x39cu);
            if (!(flags & 2u))
                advance(0x3b0u);
            else
            {
                regs.set(v1, 1u);
                ::ga2::store<uint32_t>(frame + 0x54u, 1u);
                branch(0x3a8u);
                advance(0x3d4u);
            }
        }
        return;
    case 0x3b0u:
        regs.set(v0, ' ');
        branch(0x3b4u);
        if (!(flags & 8u))
            advance(0x3d8u);
        else
        {
            regs.set(a0, 1u);
            ::ga2::store<uint32_t>(frame + 0x54u, 1u);
            branch(0x3c0u);
            advance(0x3d4u);
        }
        return;
    case 0x3c8u:
        regs.set(v0, '-');
        regs.set(a1, 1u);
        ::ga2::store<uint32_t>(frame + 0x54u, 1u);
        advance(0x3d4u);
        return;
    case 0x3d4u:
        ::ga2::store<uint8_t>(frame + 0x20u, regs.word(v0));
        advance(0x3d8u);
        return;
    case 0x3d8u:
        regs.setWord(v0, -1);
        branch(0x3d8u);
        if (regs.get(s0))
            advance(0x40cu);
        else
        {
            regs.set(v0, flags & 0x20u);
            regs.setWord(v1, ::ga2::load<uint32_t>(frame + 0x4cu));
            branch(0x3e4u);
            if (regs.get(v0))
            {
                regs.setWord(s7, regs.word(s6) + 1u);
                branch(0x3ecu);
            }
            advance(regs.get(v0) && !regs.get(t0) ? 0x468u : 0x3f4u);
        }
        return;
    case 0x3f4u:
        regs.set(v0, '0');
        regs.setWord(s7, regs.word(s6) + 1u);
        regs.set(s4, flags & 0x100u);
        regs.setWord(s1, regs.word(v1) - 1u);
        ::ga2::store<uint8_t>(regs.word(v1), '0');
        branch(0x404u);
        advance(0x46cu);
        return;
    case 0x40cu:
        regs.set(v1, 0u - regs.get(s0));
        regs.set(v0, static_cast<int64_t>(regs.get(v0)) < static_cast<int64_t>(regs.get(s0)));
        if (!regs.get(v0))
            regs.set(s0, regs.get(v1));
        regs.setWord(s7, regs.word(s6) + 1u);
        branch(0x418u);
        if (!regs.get(s0))
            advance(0x468u);
        else
        {
            regs.set(s4, flags & 0x100u);
            regs.set(s3, flags & 1u);
            advance(0x428u);
        }
        return;
    case 0x4a8u:
        regs.setWord(s1, ::ga2::load<uint32_t>(frame + 0x4cu));
        branch(0x4a8u);
        if (regs.get(s0))
            advance(0x4d8u);
        else
        {
            regs.set(v0, '0');
            branch(0x4b4u);
            if (flags & 0x20u)
            {
                regs.setWord(s7, regs.word(s6) + 1u);
                branch(0x4bcu);
            }
            advance((flags & 0x20u) && !regs.get(t0) ? 0x528u : 0x4c4u);
        }
        return;
    case 0x4c4u:
        regs.setWord(s7, regs.word(s6) + 1u);
        putDiagnosticDigit(regs, regs.word(v0));
        regs.set(s4, flags & 0x100u);
        branch(0x4d0u);
        advance(0x52cu);
        return;
    case 0x4d8u:
        regs.setWord(s7, regs.word(s6) + 1u);
        regs.set(s4, flags & 0x100u);
        regs.set(s3, flags & 1u);
        advance(0x4e8u);
        return;
    case 0x428u: case 0x4e8u:
        prepareDivision();
        advance(entry + 8u);
        return;
    case 0x438u: case 0x4f8u:
        prepareDigit();
        advance(entry + 0x10u);
        return;
    case 0x450u: case 0x510u:
    {
        const bool signedInput = entry == 0x450u;
        regs.setWord(s1, regs.word(s1) - 1u);
        regs.set(s0, regs.get(v0));
        regs.ctx->r[t0] = ::ga2::load128(frame + 0x70u);
        branch(entry + 8u);
        if (regs.get(s0))
        {
            advance(signedInput ? 0x428u : 0x4e8u);
            if (!::ga2::g_env.runtime->eeCheckpointDue(32u))
            {
                prepareDivision();
                advance(signedInput ? 0x430u : 0x4f0u);
            }
        }
        else
        {
            regs.setWord(signedInput ? a1 : v0, ::ga2::load<uint32_t>(frame + 0x4cu));
            branch(entry + 0x10u);
            advance(signedInput ? 0x474u : 0x534u);
        }
        return;
    }
    case 0x468u:
        regs.set(s4, flags & 0x100u);
        advance(0x46cu);
        return;
    case 0x46cu:
        regs.set(s3, flags & 1u);
        regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x4cu));
        advance(0x474u);
        return;
    case 0x474u:
        regs.setWord(s2, regs.word(s1) + 1u);
        branch(0x474u);
        advance(0x7fcu);
        return;
    default:
        ::ga2::fatal("unexpected diagnostic decimal fragment at 0x%x", regs.ctx->pc);
    }
}

// Build the reverse octal, hexadecimal or pointer digits in C05841's existing frame.
void Libc_ConvertDiagnosticRadix()
{
    constexpr uint32_t table = diagnosticTables[GA2_DISC];
    Registers regs;
    const uint32_t frame = regs.word(sp);
    const uint32_t target = regs.ctx->pc - diagnosticFormatter;
    const uint64_t flags = regs.get(s5);
    const bool octal = target == 0x1c4u;
    const bool pointer = target == 0x720u;
    const bool uppercase = target == 0x2a4u;
    const uint32_t alphabet = table - (uppercase ? 0x18u : 0x30u);

    if (!octal)
    {
        regs.setWord(a0, alphabet);
        if (!pointer)
        {
            const bool prefix = (flags & 0x10u) != 0u;
            regs.set(v1, prefix ? (uppercase ? 'X' : 'x') : 0u);
            if (prefix)
            {
                ::ga2::store<uint8_t>(frame + 0x20u, '0');
                if (uppercase)
                {
                    regs.set(a1, 2u);
                    ::ga2::store<uint32_t>(frame + 0x54u, 2u);
                }
                ::ga2::store<uint8_t>(frame + 0x21u, regs.word(v1));
                if (!uppercase)
                    ::ga2::store<uint32_t>(frame + 0x54u, 2u);
            }
        }
    }

    if (pointer)
    {
        const uint32_t argument = regs.word(fp);
        regs.setWord(fp, argument + 8u);
        regs.set(s0, ::ga2::load<uint32_t>(argument));
    }
    else
        regs.set(s0, readDiagnosticUnsigned(regs, flags));
    regs.setWord(s1, ::ga2::load<uint32_t>(frame + 0x4cu));
    const uint32_t branch = octal ? 0x1f0u : (pointer ? 0x730u : 0x2f8u);
    regs.ctx->branch_pc = diagnosticFormatter + branch;
    regs.setWord(s7, regs.word(s6) + 1u);
    regs.set(s4, flags & 0x100u);
    regs.set(s3, flags & 1u);

    if (regs.get(s0) == 0u)
    {
        if (!octal && !pointer)
            ::ga2::store<uint32_t>(frame + 0x54u, 0u);
        if ((flags & 0x20u) == 0u || regs.get(t0) != 0u)
            putDiagnosticDigit(regs, '0');
    }
    else if (octal)
    {
        regs.set(v1, flags & 0x10u);
        do
        {
            const uint64_t number = regs.get(s0);
            regs.set(s0, number >> 3u);
            regs.set(v0, (number & 7u) + '0');
            putDiagnosticDigit(regs, regs.word(v0));
            if (regs.get(s0) != 0u)
                directiveCheckpoint(regs, 0x230u);
        } while (regs.get(s0) != 0u);
        if (regs.get(v1) != 0u)
            putDiagnosticDigit(regs, '0');
    }
    else
        writeDiagnosticHex(regs, alphabet, pointer ? 0x770u : 0x338u);

    const uint32_t end = ::ga2::load<uint32_t>(frame + 0x4cu);
    regs.setWord(s2, regs.word(s1) + 1u);
    regs.setWord(a0, end - regs.word(s1));
    if (octal)
    {
        regs.set(v0, '0');
        regs.setWord(a1, end);
        regs.ctx->branch_pc = diagnosticFormatter + 0x270u;
    }
    else
    {
        regs.setWord(v0, end);
        if (pointer)
        {
            ::ga2::store<uint8_t>(frame + 0x20u, '0');
            ::ga2::store<uint8_t>(frame + 0x21u, 'x');
            regs.set(v1, 2u);
            ::ga2::store<uint32_t>(frame + 0x54u, 2u);
        }
        regs.ctx->branch_pc = diagnosticFormatter + (pointer ? 0x7c4u : 0x538u);
    }
    regs.ctx->pc = diagnosticFormatter + 0x800u;
}

// Keep the retail radix dispatch boundaries, including the resumable digit loops.
void Libc_AdvanceDiagnosticRadixFragment()
{
    constexpr uint32_t table = diagnosticTables[GA2_DISC];
    Registers regs;
    const uint32_t frame = regs.word(sp);
    const uint32_t entry = regs.ctx->pc - diagnosticFormatter;
    const uint64_t flags = regs.get(s5);
    const auto advance = [&](uint32_t target) { regs.ctx->pc = diagnosticFormatter + target; };
    const auto branch = [&](uint32_t target) { regs.ctx->branch_pc = diagnosticFormatter + target; };
    const auto formatFlags = [&] {
        regs.setWord(s7, regs.word(s6) + 1u);
        regs.set(s4, flags & 0x100u);
        regs.set(s3, flags & 1u);
    };
    switch (entry)
    {
    case 0x278u: case 0x2a4u:
    {
        const bool uppercase = entry == 0x2a4u;
        const uint32_t alphabet = table - (uppercase ? 0x18u : 0x30u);
        regs.setWord(v0, (alphabet + 0x8000u) & 0xffff0000u);
        regs.setWord(a0, alphabet);
        regs.set(v1, flags & 0x10u);
        branch(uppercase ? 0x2acu : 0x280u);
        if (regs.get(v1))
        {
            regs.set(v0, uppercase ? '0' : 2u);
            regs.set(v1, uppercase ? 'X' : 'x');
            if (uppercase)
                regs.set(a1, 2u);
            else
                branch(0x29cu);
            ::ga2::store<uint8_t>(frame + 0x20u, '0');
            ::ga2::store<uint8_t>(frame + 0x21u, regs.word(v1));
            ::ga2::store<uint32_t>(frame + 0x54u, 2u);
        }
        advance(0x2ccu);
        return;
    }
    case 0x1c4u: case 0x2ccu:
        regs.set(v0, flags & 0x80u);
        branch(entry + 4u);
        if (!(flags & 0x40u))
            advance(entry + 0x18u);
        else
        {
            regs.set(s0, readDiagnosticUnsigned(regs, flags));
            branch(entry + 0x10u);
            advance(entry + 0x2cu);
        }
        return;
    case 0x1dcu: case 0x2e4u:
        regs.setWord(fp, regs.word(fp) + 8u);
        branch(entry);
        if (!regs.get(v0))
            advance(entry + 0x10u);
        else
        {
            regs.set(s0, ::ga2::load<uint16_t>(regs.word(fp) - 8u));
            branch(entry + 8u);
            advance(entry + 0x14u);
        }
        return;
    case 0x1ecu: case 0x2f4u:
        regs.set(s0, ::ga2::load<uint32_t>(regs.word(fp) - 8u));
        advance(entry + 4u);
        return;
    case 0x720u:
        regs.setWord(fp, regs.word(fp) + 8u);
        regs.setWord(v0, ((table - 0x30u + 0x8000u) & 0xffff0000u));
        regs.set(s0, ::ga2::load<uint32_t>(regs.word(fp) - 8u));
        regs.setWord(a0, table - 0x30u);
        [[fallthrough]];
    case 0x1f0u: case 0x2f8u:
    {
        const bool hex = entry == 0x2f8u;
        const uint32_t test = entry == 0x720u ? 0x730u : entry;
        regs.setWord(s1, ::ga2::load<uint32_t>(frame + 0x4cu));
        branch(test);
        if (regs.get(s0))
        {
            advance(test + (hex ? 0x34u : 0x30u));
            return;
        }
        const bool precision = (flags & 0x20u) != 0u;
        regs.set(v0, hex ? flags & 0x20u : '0');
        if (hex)
            ::ga2::store<uint32_t>(frame + 0x54u, 0u);
        branch(test + 0xcu);
        if (precision)
        {
            regs.setWord(s7, regs.word(s6) + 1u);
            branch(test + 0x14u);
            if (!regs.get(t0))
            {
                advance(test == 0x1f0u ? 0x264u : (hex ? 0x528u : 0x79cu));
                return;
            }
        }
        advance(test + 0x1cu);
        return;
    }
    case 0x20cu: case 0x314u: case 0x74cu:
        regs.set(v0, '0');
        regs.setWord(s7, regs.word(s6) + 1u);
        putDiagnosticDigit(regs, '0');
        regs.set(s4, flags & 0x100u);
        branch(entry + (entry == 0x314u ? 0x10u : 0xcu));
        advance(entry == 0x20cu ? 0x268u : (entry == 0x314u ? 0x52cu : 0x7a0u));
        return;
    case 0x220u:
        regs.set(v1, flags & 0x10u);
        formatFlags();
        advance(0x230u);
        return;
    case 0x230u:
        do
        {
            const uint64_t number = regs.get(s0);
            regs.set(s0, number >> 3u);
            regs.set(v0, (number & 7u) + '0');
            putDiagnosticDigit(regs, regs.word(v0));
            if (regs.get(s0))
            {
                advance(0x230u);
                if (::ga2::g_env.runtime->eeCheckpointDue(32u))
                    return;
            }
        } while (regs.get(s0));
        regs.set(v0, '0');
        branch(0x250u);
        if (regs.get(v1))
        {
            putDiagnosticDigit(regs, '0');
            branch(0x25cu);
        }
        advance(0x26cu);
        return;
    case 0x264u:
        regs.set(s4, flags & 0x100u);
        advance(0x268u);
        return;
    case 0x268u:
        regs.set(s3, flags & 1u);
        advance(0x26cu);
        return;
    case 0x26cu:
        regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x4cu));
        regs.setWord(s2, regs.word(s1) + 1u);
        branch(0x270u);
        advance(0x7fcu);
        return;
    case 0x32cu: case 0x760u:
        formatFlags();
        advance(entry == 0x32cu ? 0x338u : 0x770u);
        return;
    case 0x338u: case 0x770u:
        if (!writeDiagnosticHex(regs, regs.word(a0), entry, true))
        {
            branch(entry + 0x24u);
            if (entry == 0x338u)
                regs.setWord(v0, ::ga2::load<uint32_t>(frame + 0x4cu));
            else
                regs.set(v0, '0');
            advance(entry == 0x338u ? 0x534u : 0x7a8u);
        }
        return;
    case 0x528u:
        regs.set(s4, flags & 0x100u);
        advance(0x52cu);
        return;
    case 0x52cu:
        regs.set(s3, flags & 1u);
        regs.setWord(v0, ::ga2::load<uint32_t>(frame + 0x4cu));
        advance(0x534u);
        return;
    case 0x534u:
        regs.setWord(s2, regs.word(s1) + 1u);
        regs.setWord(a0, regs.word(v0) - regs.word(s1));
        branch(0x538u);
        advance(0x800u);
        return;
    case 0x79cu:
        regs.set(s4, flags & 0x100u);
        advance(0x7a0u);
        return;
    case 0x7a0u:
        regs.set(s3, flags & 1u);
        regs.set(v0, '0');
        advance(0x7a8u);
        return;
    case 0x7a8u:
        ::ga2::store<uint8_t>(frame + 0x20u, regs.word(v0));
        ::ga2::store<uint8_t>(frame + 0x21u, 'x');
        regs.setWord(s2, regs.word(s1) + 1u);
        regs.setWord(v0, ::ga2::load<uint32_t>(frame + 0x4cu));
        regs.set(v1, 2u);
        regs.setWord(a0, regs.word(v0) - regs.word(s1));
        ::ga2::store<uint32_t>(frame + 0x54u, 2u);
        branch(0x7c4u);
        advance(0x800u);
        return;
    default:
        ::ga2::fatal("unexpected diagnostic radix fragment at 0x%x", regs.ctx->pc);
    }
}

namespace
{
    void setDiagnosticTextFlags(Registers &regs)
    {
        regs.setWord(s7, regs.word(s6) + 1u);
        regs.set(s4, regs.get(s5) & 0x100u);
        regs.set(s3, regs.get(s5) & 1u);
    }

    void finishDiagnosticString(Registers &regs, uint32_t branch)
    {
        regs.set(s2, regs.get(v1));
        regs.ctx->branch_pc = diagnosticFormatter + branch;
        regs.ctx->pc = diagnosticFormatter + 0x800u;
    }

    bool beginDiagnosticString(Registers &regs)
    {
        const uint32_t argument = regs.word(fp);
        regs.setWord(fp, argument + 8u);
        regs.setWord(v1, ::ga2::load<uint32_t>(argument));
        const bool limited = (regs.get(s5) & 0x20u) != 0u;
        regs.set(v0, limited ? 0x20u : 0u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x5acu;
        if (regs.get(v1) == 0u)
        {
            // The null pointer path emits its own text before rejoining the outer formatter.
            regs.ctx->pc = diagnosticFormatter + 0x5b4u;
            return false;
        }
        return true;
    }

    void convertDiagnosticString(Registers &regs)
    {
        if (!beginDiagnosticString(regs))
            return;
        const bool limited = regs.get(v0) != 0u;
        regs.set(s1, regs.get(v1));
        if (!limited)
        {
            regs.setWord(v0, ::ga2::load<int8_t>(regs.word(s1)));
            regs.set(a0, 0u);
            regs.ctx->branch_pc = diagnosticFormatter + 0x69cu;
            setDiagnosticTextFlags(regs);
            if (regs.get(v0) == 0u)
            {
                finishDiagnosticString(regs, 0x6e0u);
                return;
            }
            do
            {
                regs.setWord(s1, regs.word(s1) + 1u);
                regs.setWord(a0, regs.word(a0) + 1u);
                regs.setWord(v0, ::ga2::load<int8_t>(regs.word(s1)));
                if (regs.get(v0) != 0u)
                    directiveCheckpoint(regs, 0x6b0u);
            } while (regs.get(v0) != 0u);
            finishDiagnosticString(regs, 0x6ccu);
            return;
        }

        regs.set(s0, 0u);
        if (static_cast<int64_t>(regs.get(t0)) > 0)
        {
            regs.setWord(v0, ::ga2::load<int8_t>(regs.word(s1)));
            regs.setWord(s1, regs.word(s1) + 1u);
            setDiagnosticTextFlags(regs);
            if (regs.get(v0) != 0u)
            {
                for (;;)
                {
                    regs.setWord(s0, regs.word(s0) + 1u);
                    regs.set(v0, static_cast<int64_t>(regs.get(s0)) < static_cast<int64_t>(regs.get(t0)));
                    regs.set(a0, regs.get(s0));
                    if (regs.get(v0) == 0u)
                        break;
                    regs.setWord(v0, ::ga2::load<int8_t>(regs.word(s1)));
                    regs.setWord(s1, regs.word(s1) + 1u);
                    if (regs.get(v0) == 0u)
                    {
                        finishDiagnosticString(regs, 0x67cu);
                        return;
                    }
                    regs.ctx->branch_pc = diagnosticFormatter + 0x674u;
                    directiveCheckpoint(regs, 0x660u);
                }
                finishDiagnosticString(regs, 0x6e0u);
                return;
            }
        }
        setDiagnosticTextFlags(regs);
        regs.set(a0, regs.get(s0));
        finishDiagnosticString(regs, 0x6e0u);
    }
}

static void convertDiagnosticText(bool fragment)
{
    Registers regs;
    const uint32_t target = regs.ctx->pc - diagnosticFormatter;
    if (target == 0x5a4u)
    {
        convertDiagnosticString(regs);
        return;
    }

    const uint32_t frame = regs.word(sp);
    if (target == 0x6e8u)
    {
        const uint32_t argument = regs.word(fp);
        regs.setWord(fp, argument + 8u);
        regs.setWord(s1, ::ga2::load<uint32_t>(frame + 0x4cu));
        regs.setWord(s0, ::ga2::load<int8_t>(argument));
        regs.set(v0, regs.get(s0) & 0xffu);
    }
    else
    {
        regs.setWord(v0, regs.word(a2) << 24u);
        regs.setWord(s1, ::ga2::load<uint32_t>(frame + 0x4cu));
        regs.ctx->branch_pc = diagnosticFormatter + 0x7d0u;
        if (regs.get(v0) == 0u)
        {
            regs.ctx->pc = diagnosticFormatter + 0xca8u;
            return;
        }
    }
    regs.set(s5, regs.get(s5) | 0x100u);
    regs.set(t0, 1u);
    setDiagnosticTextFlags(regs);
    putDiagnosticDigit(regs, regs.word(target == 0x6e8u ? v0 : a1));
    regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x4cu));
    regs.setWord(s2, regs.word(s1) + 1u);
    regs.ctx->branch_pc = diagnosticFormatter + (target == 0x6e8u ? 0x718u : 0x7d0u);
    if (!fragment)
        regs.setWord(a0, regs.word(a1) - regs.word(s1));
    regs.ctx->pc = diagnosticFormatter + (fragment ? 0x7fcu : 0x800u);
}

// Prepare the byte span for the string, character or default diagnostic conversion.
void Libc_ConvertDiagnosticText()
{
    convertDiagnosticText(false);
}

void Libc_AdvanceDiagnosticCharacterFragment()
{
    Registers regs;
    if (regs.ctx->pc == diagnosticFormatter + 0x7fcu)
    {
        regs.setWord(a0, regs.word(a1) - regs.word(s1));
        regs.ctx->pc = diagnosticFormatter + 0x800u;
    }
    else
        convertDiagnosticText(true);
}

namespace
{
    void calculateDiagnosticPadding(Registers &regs)
    {
        const uint32_t frame = regs.word(sp);
        const uint32_t length = regs.word(a0);
        const uint32_t field = ::ga2::load<uint32_t>(frame + 0x50u);
        const uint32_t prefix = ::ga2::load<uint32_t>(frame + 0x54u);
        const auto precision = static_cast<int64_t>(regs.get(t0));
        const uint32_t zeroes = static_cast<int64_t>(regs.get(a0)) < precision ? regs.word(t0) - length : 0u;
        const uint32_t width = field - length - prefix - zeroes;
        regs.setWord(t0, zeroes);
        regs.setWord(a1, field);
        regs.setWord(s1, regs.word(s2) + length);
        regs.setWord(v0, prefix);
        regs.setWord(v1, width);
        ::ga2::store<uint32_t>(frame + 0x50u, width);
    }
}

// Compute the field padding and prepare the first output callback in the existing C05841 frame.
void Libc_PrepareDiagnosticPadding()
{
    Registers regs;
    const uint32_t frame = regs.word(sp);
    const uint64_t flags = regs.get(s5);
    calculateDiagnosticPadding(regs);
    const uint32_t zeroes = regs.word(t0);
    const uint32_t prefix = regs.word(v0);
    const uint32_t width = regs.word(v1);
    const bool positiveWidth = static_cast<int32_t>(width) > 0;
    const bool positiveZeroes = static_cast<int32_t>(zeroes) > 0;
    const bool left = regs.get(s3) != 0u;
    const bool textFormat = regs.get(s4) != 0u;
    const bool zeroFlag = (flags & 4u) != 0u;

    const bool hasText = regs.get(s2) < regs.get(s1);
    regs.set(a3, ' ');
    if (textFormat && zeroFlag)
    {
        regs.setWord(a0, width);
        regs.set(v1, '0');
        if (positiveWidth)
            regs.set(a3, '0');
    }
    else if (!textFormat)
    {
        regs.set(v1, flags & 0x24u);
        if (regs.get(v1) == 4u)
        {
            regs.setWord(a1, width);
            regs.set(v1, '0');
            if (positiveWidth)
                regs.set(a3, '0');
        }
    }

    const auto beginCallback = [&](uint32_t site, bool contextBeforeDelay, bool spillPadByte) {
        regs.setWord(a0, ::ga2::load<uint32_t>(frame + 0x48u));
        if (contextBeforeDelay)
            regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x5cu));
        regs.setWord(v1, ::ga2::load<uint32_t>(frame + 0x44u));
        if (spillPadByte)
            ::ga2::store128(frame + 0x60u, regs.ctx->r[a3]);
        regs.ctx->pc = diagnosticFormatter + site;
    };
    const auto firstPrefix = [&](uint32_t site, bool spillPadByte) {
        regs.setWord(s3, frame + 0x20u);
        regs.set(s4, hasText);
        regs.setWord(v0, frame + 0x20u);
        regs.setWord(a2, ::ga2::load<int8_t>(frame + 0x20u));
        regs.set(s0, 1u);
        beginCallback(site, true, spillPadByte);
    };
    const auto firstFill = [&](uint32_t site, uint64_t byte, uint32_t count, bool spillPadByte) {
        regs.setWord(s0, count);
        regs.set(a2, byte);
        beginCallback(site, true, spillPadByte);
    };
    const auto firstPayload = [&](uint32_t site) {
        regs.setWord(a2, ::ga2::load<int8_t>(regs.word(s2)));
        regs.setWord(s2, regs.word(s2) + 1u);
        beginCallback(site, false, false);
    };

    regs.ctx->branch_pc = diagnosticFormatter + 0x86cu;
    regs.setWord(v0, prefix);
    if (left)
    {
        regs.set(s0, 0u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x874u;
        if (prefix)
        {
            firstPrefix(0x8a0u, false);
            return;
        }
        regs.set(s4, hasText);
        if (positiveZeroes)
        {
            firstFill(0x8f0u, '0', zeroes, false);
            return;
        }
        regs.setWord(a1, width);
        regs.ctx->branch_pc = diagnosticFormatter + 0x908u;
        if (hasText)
        {
            firstPayload(0x920u);
            return;
        }
        regs.setWord(s0, width);
        regs.ctx->branch_pc = diagnosticFormatter + 0x940u;
        if (positiveWidth)
            firstFill(0x958u, ' ', width, false);
        else
            directiveCheckpoint(regs, 0x59cu);
        return;
    }

    regs.set(v0, '0');
    regs.ctx->branch_pc = diagnosticFormatter + 0x97cu;
    if (zeroFlag)
    {
        regs.setWord(a1, width);
        regs.ctx->branch_pc = diagnosticFormatter + 0x984u;
        regs.set(s0, 0u);
        if (regs.get(a3) == '0')
        {
            regs.setWord(a1, prefix);
            regs.ctx->branch_pc = diagnosticFormatter + 0x990u;
            if (prefix)
            {
                firstPrefix(0x9bcu, true);
                return;
            }
            regs.set(s4, hasText);
            regs.setWord(v0, width);
            if (positiveWidth)
            {
                firstFill(0xa18u, regs.get(a3), width - 1u, true);
                return;
            }
        }
        else
        {
            regs.ctx->branch_pc = diagnosticFormatter + 0xa40u;
            regs.set(s4, hasText);
            if (positiveWidth)
            {
                firstFill(0xa68u, regs.get(a3), 1u, true);
                return;
            }
            regs.setWord(v0, prefix);
            regs.ctx->branch_pc = diagnosticFormatter + 0xaa0u;
            if (prefix)
            {
                firstPrefix(0xac8u, false);
                return;
            }
        }
    }
    else
    {
        regs.setWord(a1, width);
        regs.set(s0, 0u);
        regs.set(s4, hasText);
        regs.ctx->branch_pc = diagnosticFormatter + 0xb60u;
        if (positiveWidth)
        {
            firstFill(0xb88u, regs.get(a3), 1u, true);
            return;
        }
        regs.setWord(v0, prefix);
        regs.ctx->branch_pc = diagnosticFormatter + 0xbc0u;
        if (prefix)
        {
            firstPrefix(0xbe8u, false);
            return;
        }
    }

    if (positiveZeroes)
        firstFill(zeroFlag ? 0xb08u : 0xc28u, '0', zeroes, false);
    else if (hasText)
        firstPayload(zeroFlag ? 0xb38u : 0xc58u);
    else
    {
        regs.set(a1, ::ga2::load<uint8_t>(regs.word(s6)));
        regs.ctx->branch_pc = diagnosticFormatter + (zeroFlag ? 0xb20u : 0xc40u);
        regs.ctx->pc = diagnosticFormatter + 0xcacu;
    }
}

// Keep padding selection separate from the prefix, fill, and payload emitters.
void Libc_AdvanceDiagnosticPaddingFragment()
{
    Registers regs;
    const uint32_t frame = regs.word(sp);
    const auto advance = [&](uint32_t target) { regs.ctx->pc = diagnosticFormatter + target; };
    switch (regs.ctx->pc - diagnosticFormatter)
    {
    case 0x800u:
        calculateDiagnosticPadding(regs);
        regs.ctx->branch_pc = diagnosticFormatter + 0x828u;
        if (!regs.get(s4))
        {
            advance(0x84cu);
            return;
        }
        regs.set(v0, regs.get(s5) & 4u);
        regs.set(a3, ' ');
        regs.ctx->branch_pc = diagnosticFormatter + 0x834u;
        if (!regs.get(v0))
        {
            advance(0x86cu);
            return;
        }
        regs.setWord(a0, ::ga2::load<uint32_t>(frame + 0x50u));
        regs.set(v1, '0');
        regs.set(v0, static_cast<int64_t>(regs.get(a0)) < 1);
        regs.ctx->branch_pc = diagnosticFormatter + 0x844u;
        advance(0x868u);
        return;
    case 0x84cu:
        regs.set(v1, regs.get(s5) & 0x24u);
        regs.set(v0, 4u);
        regs.set(a3, ' ');
        regs.ctx->branch_pc = diagnosticFormatter + 0x854u;
        if (regs.get(v1) != 4u)
        {
            advance(0x86cu);
            return;
        }
        regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x50u));
        regs.set(v1, '0');
        regs.set(v0, static_cast<int64_t>(regs.get(a1)) < 1);
        advance(0x868u);
        return;
    case 0x868u:
        if (!regs.get(v0))
            regs.set(a3, regs.get(v1));
        advance(0x86cu);
        return;
    case 0x86cu:
        regs.setWord(v0, ::ga2::load<uint32_t>(frame + 0x54u));
        regs.ctx->branch_pc = diagnosticFormatter + 0x86cu;
        if (!regs.get(s3))
        {
            advance(0x978u);
            return;
        }
        regs.set(s0, 0u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x874u;
        if (!regs.get(v0))
        {
            advance(0x8ccu);
            return;
        }
        regs.setWord(s3, frame + 0x20u);
        regs.set(s4, regs.get(s2) < regs.get(s1));
        advance(0x888u);
        return;
    case 0x978u:
        regs.set(v0, '0');
        regs.ctx->branch_pc = diagnosticFormatter + 0x97cu;
        if (!(regs.get(s5) & 4u))
        {
            advance(0xb5cu);
            return;
        }
        regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x50u));
        regs.ctx->branch_pc = diagnosticFormatter + 0x984u;
        if (regs.get(a3) != '0')
        {
            advance(0xa40u);
            return;
        }
        regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x54u));
        regs.set(s0, 0u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x990u;
        if (!regs.get(a1))
        {
            advance(0x9ecu);
            return;
        }
        regs.setWord(s3, frame + 0x20u);
        regs.set(s4, regs.get(s2) < regs.get(s1));
        advance(0x9a0u);
        return;
    default:
        ::ga2::fatal("unexpected diagnostic padding continuation at 0x%x", regs.ctx->pc);
    }
}

// Apply the JALR delay-slot state before the formatter dispatches its installed emitter.
void Libc_PrepareDiagnosticEmitCall()
{
    Registers regs;
    const uint32_t site = regs.ctx->pc;
    const uint32_t frame = regs.word(sp);
    regs.setWord(ra, site + 8u);
    if (site - diagnosticFormatter != 0xc90u)
        regs.ctx->branch_pc = site;
    switch (site - diagnosticFormatter)
    {
    case 0x8a0u: case 0x9bcu: case 0xa18u: case 0xa68u: case 0xac8u: case 0xb88u: case 0xbe8u:
        ::ga2::store128(frame + 0x70u, regs.ctx->r[t0]);
        break;
    case 0x8f0u: case 0x958u: case 0xb08u: case 0xc28u:
        regs.setWord(s0, regs.word(s0) - 1u);
        break;
    case 0x920u: case 0xb38u: case 0xc58u:
    case 0x5d8u: case 0x5ecu: case 0x600u: case 0x614u: case 0x628u: case 0xcd8u:
        regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x5cu));
        break;
    case 0x5c4u:
        regs.setWord(s7, regs.word(s6) + 1u);
        break;
    case 0xc90u:
        break;
    default:
        ::ga2::fatal("unexpected diagnostic emit call at 0x%x", site);
    }
    regs.ctx->pc = regs.word(v1);
    regs.ctx->in_delay_slot = false;
}

namespace
{
    struct DiagnosticEmission
    {
        Registers regs;
        const uint32_t frame = regs.word(sp);

        uint32_t word(uint32_t offset) const { return ::ga2::load<uint32_t>(frame + offset); }
        void branch(uint32_t offset) { regs.ctx->branch_pc = diagnosticFormatter + offset; }
        void checkpoint(uint32_t offset) { directiveCheckpoint(regs, offset); }
        void moreText() { regs.set(s4, regs.get(s2) < regs.get(s1)); }

        void begin(uint32_t site, bool loadCount, bool spillPadByte)
        {
            regs.setWord(a0, word(0x48u));
            if (loadCount)
                regs.setWord(a1, word(0x5cu));
            regs.setWord(v1, word(0x44u));
            if (spillPadByte)
                ::ga2::store128(frame + 0x60u, regs.ctx->r[a3]);
            regs.ctx->pc = diagnosticFormatter + site;
        }

        void prefix(uint32_t site, bool spillPadByte)
        {
            regs.setWord(v0, regs.word(s3) + regs.word(s0));
            regs.setWord(a2, ::ga2::load<int8_t>(regs.word(v0)));
            regs.setWord(s0, regs.word(s0) + 1u);
            begin(site, true, spillPadByte);
        }

        void fill(uint32_t site, uint64_t byte, bool spillPadByte = false)
        {
            regs.set(a2, byte);
            begin(site, true, spillPadByte);
        }

        void payload(uint32_t site)
        {
            regs.setWord(a2, ::ga2::load<int8_t>(regs.word(s2)));
            regs.setWord(s2, regs.word(s2) + 1u);
            begin(site, false, false);
        }

        void endField(uint32_t site)
        {
            regs.set(a1, ::ga2::load<uint8_t>(regs.word(s6)));
            branch(site);
            regs.ctx->pc = diagnosticFormatter + 0xcacu;
        }

        void trailingSpace()
        {
            regs.setWord(a1, word(0x50u));
            regs.set(s0, regs.get(a1));
            branch(0x940u);
            if (static_cast<int64_t>(regs.get(s0)) > 0)
                fill(0x958u, ' ');
            else
            {
                checkpoint(0x59cu);
                endField(0x59cu);
            }
        }

        void finalPayload(bool left, bool zeroFlag)
        {
            if (left)
            {
                regs.setWord(a1, word(0x50u));
                branch(0x908u);
                if (regs.get(s4))
                    payload(0x920u);
                else
                    trailingSpace();
            }
            else if (regs.get(s4))
                payload(zeroFlag ? 0xb38u : 0xc58u);
            else
                endField(zeroFlag ? 0xb20u : 0xc40u);
        }

        void precisionFill(bool left, bool zeroFlag)
        {
            if (static_cast<int64_t>(regs.get(t0)) > 0)
            {
                regs.set(s0, regs.get(t0));
                fill(left ? 0x8f0u : (zeroFlag ? 0xb08u : 0xc28u), '0');
            }
            else
                finalPayload(left, zeroFlag);
        }

        void prefixAfterFill(bool zeroFlag)
        {
            const uint32_t length = word(0x54u);
            regs.setWord(v0, length);
            regs.set(s0, 0u);
            branch(zeroFlag ? 0xaa0u : 0xbc0u);
            if (length)
            {
                regs.setWord(s3, frame + 0x20u);
                prefix(zeroFlag ? 0xac8u : 0xbe8u, false);
            }
            else
                precisionFill(false, zeroFlag);
        }

        void restoreT0() { regs.ctx->r[t0] = ::ga2::load128(frame + 0x70u); }
        void restoreA3() { regs.ctx->r[a3] = ::ga2::load128(frame + 0x60u); }

        void accumulate()
        {
            regs.setWord(a0, word(0x58u) + regs.word(v0));
            ::ga2::store<uint32_t>(frame + 0x58u, regs.word(a0));
        }

        void finishPrefix(uint32_t site, uint32_t repeat, uint32_t nextBranch)
        {
            regs.setWord(a1, word(0x54u));
            if (site == 0x9bcu)
                restoreA3();
            const bool more = static_cast<int64_t>(regs.get(s0)) < static_cast<int64_t>(regs.get(a1));
            regs.set(v0, more);
            restoreT0();
            branch(nextBranch);
            if (more)
            {
                checkpoint(repeat);
                prefix(site, site == 0x9bcu);
            }
            else if (site == 0x9bcu)
            {
                const uint32_t width = word(0x50u);
                regs.setWord(v0, width);
                branch(0x9e4u);
                if (static_cast<int32_t>(width) > 0)
                {
                    regs.setWord(s0, width - 1u);
                    fill(0xa18u, regs.get(a3), true);
                }
                else
                    precisionFill(false, true);
            }
            else
                precisionFill(site == 0x8a0u, site == 0xac8u);
        }

        void finishLeadingSpace(bool zeroFlag)
        {
            regs.setWord(a1, word(0x50u));
            restoreA3();
            const bool more = static_cast<int64_t>(regs.get(s0)) < static_cast<int64_t>(regs.get(a1));
            regs.set(v0, more);
            restoreT0();
            branch(zeroFlag ? 0xa88u : 0xba8u);
            if (more)
            {
                checkpoint(zeroFlag ? 0xa50u : 0xb70u);
                regs.setWord(s0, regs.word(s0) + 1u);
                fill(zeroFlag ? 0xa68u : 0xb88u, regs.get(a3), true);
            }
            else
                prefixAfterFill(zeroFlag);
        }

        bool repeatFill(uint32_t site, uint32_t repeat, uint32_t nextBranch)
        {
            const bool leadingZero = site == 0xa18u;
            if (leadingZero)
            {
                restoreA3();
                restoreT0();
            }
            branch(nextBranch);
            if (regs.get(s0) == 0u)
                return false;
            checkpoint(repeat);
            if (leadingZero)
                regs.setWord(s0, regs.word(s0) - 1u);
            fill(site, leadingZero ? regs.get(a3) : (site == 0x958u ? ' ' : '0'), leadingZero);
            return true;
        }

        void finishPayload(uint32_t site, uint32_t repeat, uint32_t nextBranch)
        {
            const bool more = regs.get(s2) < regs.get(s1);
            regs.set(v0, more);
            branch(nextBranch);
            if (more)
            {
                checkpoint(repeat);
                payload(site);
            }
            else if (site == 0x920u)
                trailingSpace();
            else
                endField(site == 0xb38u ? 0xb54u : 0xc74u);
        }
    };
}

// Follow the original post-call branches to the next callback or the next format character.
void Libc_ResumeDiagnosticEmission()
{
    DiagnosticEmission output;
    auto &regs = output.regs;
    const uint32_t resume = regs.ctx->pc - diagnosticFormatter;
    if (resume == 0x59cu)
    {
        output.endField(0x59cu);
        return;
    }
    output.accumulate();
    switch (resume)
    {
    case 0x8a8u: output.finishPrefix(0x8a0u, 0x888u, 0x8bcu); break;
    case 0x9c4u: output.finishPrefix(0x9bcu, 0x9a0u, 0x9dcu); break;
    case 0xad0u: output.finishPrefix(0xac8u, 0xab0u, 0xae4u); break;
    case 0xbf0u: output.finishPrefix(0xbe8u, 0xbd0u, 0xc04u); break;
    case 0xa70u: output.finishLeadingSpace(true); break;
    case 0xb90u: output.finishLeadingSpace(false); break;
    case 0x8f8u:
        if (!output.repeatFill(0x8f0u, 0x8e0u, 0x900u))
            output.finalPayload(true, false);
        break;
    case 0x960u:
        if (!output.repeatFill(0x958u, 0x948u, 0x968u))
            output.endField(0x970u);
        break;
    case 0xa20u:
        if (!output.repeatFill(0xa18u, 0xa00u, 0xa30u))
            output.precisionFill(false, true);
        break;
    case 0xb10u:
        if (!output.repeatFill(0xb08u, 0xaf8u, 0xb18u))
            output.finalPayload(false, true);
        break;
    case 0xc30u:
        if (!output.repeatFill(0xc28u, 0xc18u, 0xc38u))
            output.finalPayload(false, false);
        break;
    case 0x928u: output.finishPayload(0x920u, 0x910u, 0x934u); break;
    case 0xb40u: output.finishPayload(0xb38u, 0xb28u, 0xb4cu); break;
    case 0xc60u: output.finishPayload(0xc58u, 0xc48u, 0xc6cu); break;
    default: ::ga2::fatal("unexpected diagnostic emit continuation at 0x%x", regs.ctx->pc);
    }
}

// Return to the dispatcher only at a split owner boundary or a due checkpoint.
void Libc_AdvanceDiagnosticEmissionFragment()
{
    DiagnosticEmission output;
    auto &regs = output.regs;
    const auto advance = [&](uint32_t target) { regs.ctx->pc = diagnosticFormatter + target; };
    const auto checkpoint = [&](uint32_t repeat) {
        advance(repeat);
        return ::ga2::g_env.runtime->eeCheckpointDue(32u);
    };
    const uint32_t entry = regs.ctx->pc - diagnosticFormatter;
    switch (entry)
    {
    case 0x888u:
        output.prefix(0x8a0u, false);
        return;
    case 0x8a8u:
        output.accumulate();
        regs.setWord(a1, output.word(0x54u));
        output.restoreT0();
        regs.set(v0, static_cast<int64_t>(regs.get(s0)) < static_cast<int64_t>(regs.get(a1)));
        output.branch(0x8bcu);
        if (!regs.get(v0))
            advance(0x8d0u);
        else if (!checkpoint(0x888u))
            output.prefix(0x8a0u, false);
        return;
    case 0x8ccu:
        regs.set(s4, regs.get(s2) < regs.get(s1));
        advance(0x8d0u);
        return;
    case 0x8d0u:
        if (static_cast<int64_t>(regs.get(t0)) > 0)
        {
            regs.set(s0, regs.get(t0));
            advance(0x8e0u);
        }
        else
            advance(0x908u);
        return;
    case 0x8e0u:
        output.fill(0x8f0u, '0');
        return;
    case 0x8f8u:
        output.accumulate();
        output.branch(0x900u);
        if (!regs.get(s0))
            advance(0x908u);
        else if (!checkpoint(0x8e0u))
            output.fill(0x8f0u, '0');
        return;
    case 0x908u:
        regs.setWord(a1, output.word(0x50u));
        output.branch(0x908u);
        advance(regs.get(s4) ? 0x910u : 0x940u);
        return;
    case 0x910u:
        output.payload(0x920u);
        return;
    case 0x928u:
        output.accumulate();
        regs.set(v0, regs.get(s2) < regs.get(s1));
        output.branch(0x934u);
        if (!regs.get(v0))
        {
            regs.setWord(a1, output.word(0x50u));
            advance(0x940u);
        }
        else if (!checkpoint(0x910u))
            output.payload(0x920u);
        return;
    case 0x940u:
        regs.set(s0, regs.get(a1));
        output.branch(0x940u);
        advance(static_cast<int64_t>(regs.get(a1)) > 0 ? 0x948u : 0x59cu);
        return;
    case 0x948u:
        output.fill(0x958u, ' ');
        return;
    case 0x960u:
        output.accumulate();
        output.branch(0x968u);
        if (!regs.get(s0))
            output.endField(0x970u);
        else if (!checkpoint(0x948u))
            output.fill(0x958u, ' ');
        return;
    case 0x9a0u:
        output.prefix(0x9bcu, true);
        return;
    case 0xab0u:
        output.prefix(0xac8u, false);
        return;
    case 0xbd0u:
        output.prefix(0xbe8u, false);
        return;
    case 0x9c4u: case 0xad0u: case 0xbf0u:
    {
        const bool prefixBeforeFill = entry == 0x9c4u;
        const bool zeroFlag = entry != 0xbf0u;
        output.accumulate();
        regs.setWord(a1, output.word(0x54u));
        if (prefixBeforeFill)
            output.restoreA3();
        output.restoreT0();
        regs.set(v0, static_cast<int64_t>(regs.get(s0)) < static_cast<int64_t>(regs.get(a1)));
        output.branch(prefixBeforeFill ? 0x9dcu : (zeroFlag ? 0xae4u : 0xc04u));
        if (regs.get(v0))
        {
            const uint32_t owner = prefixBeforeFill ? 0x9a0u : (zeroFlag ? 0xab0u : 0xbd0u);
            if (!checkpoint(owner))
                output.prefix(entry - 8u, prefixBeforeFill);
        }
        else if (prefixBeforeFill)
        {
            regs.setWord(v0, output.word(0x50u));
            output.branch(0x9e4u);
            advance(0x9f4u);
        }
        else
            advance(zeroFlag ? 0xaecu : 0xc0cu);
        return;
    }
    case 0x9ecu:
        regs.set(s4, regs.get(s2) < regs.get(s1));
        regs.setWord(v0, output.word(0x50u));
        advance(0x9f4u);
        return;
    case 0x9f4u:
        if (static_cast<int64_t>(regs.get(v0)) > 0)
        {
            regs.set(s0, regs.get(v0));
            advance(0xa00u);
        }
        else
            advance(0xaecu);
        return;
    case 0xa00u:
        regs.setWord(s0, regs.word(s0) - 1u);
        output.fill(0xa18u, regs.get(a3), true);
        return;
    case 0xa20u:
        output.accumulate();
        output.restoreA3();
        output.restoreT0();
        output.branch(0xa30u);
        if (!regs.get(s0))
            advance(0xaecu);
        else if (!checkpoint(0xa00u))
        {
            regs.setWord(s0, regs.word(s0) - 1u);
            output.fill(0xa18u, regs.get(a3), true);
        }
        return;
    case 0xa40u: case 0xb5cu:
    {
        const bool zeroFlag = entry == 0xa40u;
        if (!zeroFlag)
            regs.setWord(a1, output.word(0x50u));
        regs.set(s0, 0u);
        output.branch(zeroFlag ? 0xa40u : 0xb60u);
        if (static_cast<int64_t>(regs.get(a1)) <= 0)
            advance(zeroFlag ? 0xa98u : 0xbb8u);
        else
        {
            regs.set(s4, regs.get(s2) < regs.get(s1));
            advance(zeroFlag ? 0xa50u : 0xb70u);
        }
        return;
    }
    case 0xa50u: case 0xb70u:
        regs.setWord(s0, regs.word(s0) + 1u);
        output.fill(entry == 0xa50u ? 0xa68u : 0xb88u, regs.get(a3), true);
        return;
    case 0xa70u: case 0xb90u:
    {
        const bool zeroFlag = entry == 0xa70u;
        output.accumulate();
        regs.setWord(a1, output.word(0x50u));
        output.restoreA3();
        output.restoreT0();
        regs.set(v0, static_cast<int64_t>(regs.get(s0)) < static_cast<int64_t>(regs.get(a1)));
        output.branch(zeroFlag ? 0xa88u : 0xba8u);
        if (!regs.get(v0))
        {
            regs.setWord(v0, output.word(0x54u));
            output.branch(zeroFlag ? 0xa90u : 0xbb0u);
            advance(zeroFlag ? 0xaa0u : 0xbc0u);
        }
        else if (!checkpoint(zeroFlag ? 0xa50u : 0xb70u))
        {
            regs.setWord(s0, regs.word(s0) + 1u);
            output.fill(entry - 8u, regs.get(a3), true);
        }
        return;
    }
    case 0xa98u: case 0xbb8u:
        regs.set(s4, regs.get(s2) < regs.get(s1));
        regs.setWord(v0, output.word(0x54u));
        advance(entry == 0xa98u ? 0xaa0u : 0xbc0u);
        return;
    case 0xaa0u: case 0xbc0u:
    {
        const bool zeroFlag = entry == 0xaa0u;
        regs.set(s0, 0u);
        output.branch(entry);
        if (!regs.get(v0))
            advance(zeroFlag ? 0xaecu : 0xc0cu);
        else
        {
            regs.setWord(s3, output.frame + 0x20u);
            advance(zeroFlag ? 0xab0u : 0xbd0u);
        }
        return;
    }
    case 0xaecu: case 0xc0cu:
    {
        const bool zeroFlag = entry == 0xaecu;
        if (static_cast<int64_t>(regs.get(t0)) > 0)
        {
            regs.set(s0, regs.get(t0));
            advance(zeroFlag ? 0xaf8u : 0xc18u);
        }
        else
            advance(zeroFlag ? 0xb20u : 0xc40u);
        return;
    }
    case 0xaf8u: case 0xc18u:
        output.fill(entry == 0xaf8u ? 0xb08u : 0xc28u, '0');
        return;
    case 0xb10u: case 0xc30u:
    {
        const bool zeroFlag = entry == 0xb10u;
        output.accumulate();
        output.branch(zeroFlag ? 0xb18u : 0xc38u);
        if (!regs.get(s0))
            advance(zeroFlag ? 0xb20u : 0xc40u);
        else if (!checkpoint(zeroFlag ? 0xaf8u : 0xc18u))
            output.fill(entry - 8u, '0');
        return;
    }
    case 0xb20u: case 0xc40u:
        if (!regs.get(s4))
            output.endField(entry);
        else
            advance(entry == 0xb20u ? 0xb28u : 0xc48u);
        return;
    case 0xb28u: case 0xc48u:
        output.payload(entry == 0xb28u ? 0xb38u : 0xc58u);
        return;
    case 0xb40u: case 0xc60u:
    {
        const bool zeroFlag = entry == 0xb40u;
        output.accumulate();
        regs.set(v0, regs.get(s2) < regs.get(s1));
        output.branch(zeroFlag ? 0xb4cu : 0xc6cu);
        if (!regs.get(v0))
            output.endField(zeroFlag ? 0xb54u : 0xc74u);
        else if (!checkpoint(zeroFlag ? 0xb28u : 0xc48u))
            output.payload(entry - 8u);
        return;
    }
    default:
        ::ga2::fatal("unexpected diagnostic emission fragment at 0x%x", regs.ctx->pc);
    }
}

namespace
{
    void initializeDiagnosticFormat(Registers &regs)
    {
        const uint32_t frame = regs.word(sp) - 0x120u;
        regs.setWord(sp, frame);
        ::ga2::store<uint64_t>(frame + 0x100u, regs.get(fp));
        ::ga2::store<uint64_t>(frame + 0xe0u, regs.get(s6));
        regs.set(fp, regs.get(t0));
        ::ga2::store<uint64_t>(frame + 0x110u, regs.get(ra));
        regs.set(s6, regs.get(a3));
        ::ga2::store<uint64_t>(frame + 0xf0u, regs.get(s7));
        for (unsigned reg = s5; reg >= s0; --reg)
            ::ga2::store<uint64_t>(frame + 0x80u + (reg - s0) * 0x10u, regs.get(reg));
        ::ga2::store<uint32_t>(frame + 0x40u, regs.word(a2));
        ::ga2::store<uint32_t>(frame + 0x44u, regs.word(a0));
        ::ga2::store<uint32_t>(frame + 0x48u, regs.word(a1));
        regs.set(a1, ::ga2::load<uint8_t>(regs.word(s6)));
        ::ga2::store<uint32_t>(frame + 0x4cu, frame + 0x1fu);
        regs.set(v0, regs.get(a1));
        regs.ctx->branch_pc = diagnosticFormatter + 0x50u;
        ::ga2::store<uint32_t>(frame + 0x58u, 0u);
        if (regs.get(v0) == 0u)
        {
            regs.ctx->pc = diagnosticFormatter + 0xcc4u;
            return;
        }
        regs.setWord(v1, frame + 0x40u);
        ::ga2::store<uint32_t>(frame + 0x5cu, regs.word(v1));
        regs.ctx->pc = diagnosticFormatter + 0x60u;
    }

    void nextDiagnosticCharacter(Registers &regs, bool fragment = false)
    {
        if (regs.get(a1))
            regs.set(s6, regs.get(s7));
        regs.set(v0, ::ga2::load<uint8_t>(regs.word(s6)));
        regs.set(a1, regs.get(v0));
        regs.ctx->branch_pc = diagnosticFormatter + 0xcb4u;
        if (regs.get(v0))
        {
            if (fragment)
                regs.ctx->pc = diagnosticFormatter + 0x60u;
            else
                directiveCheckpoint(regs, 0x60u);
        }
        else
        {
            regs.setWord(a0, ::ga2::load<uint32_t>(regs.word(sp) + 0x48u));
            regs.ctx->branch_pc = diagnosticFormatter + 0xcbcu;
            regs.ctx->pc = diagnosticFormatter + 0xcd0u;
        }
    }

    void finishDiagnosticLiteralCallback(Registers &regs)
    {
        const uint32_t count = regs.word(sp) + 0x58u;
        regs.setWord(a0, ::ga2::load<uint32_t>(count) + regs.word(v0));
        ::ga2::store<uint32_t>(count, regs.word(a0));
        regs.ctx->branch_pc = diagnosticFormatter + 0xca0u;
        regs.ctx->pc = diagnosticFormatter + 0x59cu;
    }
}

// The stock aggregate returns to the dispatcher when this taken back edge is
// due. Until the continuation is installed, the directed proof owns this cut.
bool Libc_YieldDiagnosticLiteralContinuation()
{
    Registers regs;
    finishDiagnosticLiteralCallback(regs);
    if (::ga2::g_env.runtime->eeCheckpointDue(32u))
        return true;
    regs.set(a1, ::ga2::load<uint8_t>(regs.word(s6)));
    regs.ctx->branch_pc = diagnosticFormatter + 0x59cu;
    nextDiagnosticCharacter(regs);
    return false;
}

// Advance the outer C05841 loop between directive parsing, emission and return boundaries.
void Libc_AdvanceDiagnosticFormat()
{
    Registers regs;
    const uint32_t current = regs.ctx->pc - diagnosticFormatter;
    const uint32_t frame = regs.word(sp);
    switch (current)
    {
    case 0u:
        initializeDiagnosticFormat(regs);
        return;
    case 0x60u:
    {
        const int32_t byte = static_cast<int8_t>(regs.word(v0));
        regs.set(s5, 0u);
        regs.setWord(a2, byte);
        ::ga2::store<uint32_t>(frame + 0x50u, 0u);
        regs.set(t0, 0u);
        regs.set(v0, '%');
        regs.ctx->branch_pc = diagnosticFormatter + 0x78u;
        ::ga2::store<uint32_t>(frame + 0x54u, 0u);
        regs.ctx->pc = diagnosticFormatter + (byte == '%' ? 0x80u : 0xc7cu);
        return;
    }
    case 0xc7cu:
        regs.setWord(a0, ::ga2::load<uint32_t>(frame + 0x48u));
        regs.ctx->branch_pc = diagnosticFormatter + 0xc7cu;
        regs.setWord(s7, regs.word(s6) + 1u);
        if (regs.get(a2) == 0u)
            nextDiagnosticCharacter(regs);
        else
        {
            regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x5cu));
            regs.setWord(v1, ::ga2::load<uint32_t>(frame + 0x44u));
            regs.ctx->pc = diagnosticFormatter + 0xc90u;
        }
        return;
    case 0xc98u:
        finishDiagnosticLiteralCallback(regs);
        directiveCheckpoint(regs, 0x59cu);
        regs.set(a1, ::ga2::load<uint8_t>(regs.word(s6)));
        regs.ctx->branch_pc = diagnosticFormatter + 0x59cu;
        nextDiagnosticCharacter(regs);
        return;
    case 0xca8u:
        regs.setWord(s7, regs.word(s6) + 1u);
        nextDiagnosticCharacter(regs);
        return;
    case 0xcacu:
        nextDiagnosticCharacter(regs);
        return;
    case 0x5b4u: case 0x5ccu: case 0x5e0u: case 0x5f4u: case 0x608u: case 0x61cu:
    {
        constexpr char nullText[] = "(null)";
        const unsigned index = current == 0x5b4u ? 0u : (current - 0x5ccu) / 0x14u + 1u;
        regs.setWord(a0, ::ga2::load<uint32_t>(frame + 0x48u));
        regs.set(a2, nullText[index]);
        if (!index)
            regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x5cu));
        regs.setWord(v1, ::ga2::load<uint32_t>(frame + 0x44u));
        regs.ctx->pc = diagnosticFormatter + current + (index ? 0xcu : 0x10u);
        return;
    }
    case 0x630u:
        // The six null-string callbacks do not contribute to the formatter's count.
        regs.set(a1, ::ga2::load<uint8_t>(regs.word(s6)));
        regs.ctx->branch_pc = diagnosticFormatter + 0x630u;
        nextDiagnosticCharacter(regs);
        return;
    case 0xcc4u:
        regs.setWord(a1, frame + 0x40u);
        ::ga2::store<uint32_t>(frame + 0x5cu, regs.word(a1));
        regs.setWord(a0, ::ga2::load<uint32_t>(frame + 0x48u));
        [[fallthrough]];
    case 0xcd0u:
        regs.set(a2, 0u);
        regs.setWord(v1, ::ga2::load<uint32_t>(frame + 0x44u));
        regs.ctx->pc = diagnosticFormatter + 0xcd8u;
        return;
    case 0xce0u:
        regs.setWord(v0, ::ga2::load<uint32_t>(frame + 0x58u));
        regs.set(ra, ::ga2::load<uint64_t>(frame + 0x110u));
        regs.set(fp, ::ga2::load<uint64_t>(frame + 0x100u));
        for (unsigned reg = s7; reg >= s0; --reg)
            regs.set(reg, ::ga2::load<uint64_t>(frame + 0x80u + (reg - s0) * 0x10u));
        regs.setWord(sp, frame + 0x120u);
        regs.returnFrom(diagnosticFormatter + 0xd0cu);
        return;
    default: ::ga2::fatal("unexpected diagnostic formatter continuation at 0x%x", regs.ctx->pc);
    }
}

// Split literal continuations return at the registered guest fragment boundaries.
// The dispatcher accounts for each transition, including the backward ones here.
void Libc_AdvanceDiagnosticLiteralFragment()
{
    Registers regs;
    const uint32_t frame = regs.word(sp);
    switch (regs.ctx->pc - diagnosticFormatter)
    {
    case 0x59cu:
        regs.set(a1, ::ga2::load<uint8_t>(regs.word(s6)));
        regs.ctx->branch_pc = diagnosticFormatter + 0x59cu;
        regs.ctx->pc = diagnosticFormatter + 0xcacu;
        return;
    case 0xcacu:
        nextDiagnosticCharacter(regs, true);
        return;
    case 0xc7cu:
        regs.setWord(a0, ::ga2::load<uint32_t>(frame + 0x48u));
        regs.ctx->branch_pc = diagnosticFormatter + 0xc7cu;
        if (!regs.get(a2))
            regs.ctx->pc = diagnosticFormatter + 0xca8u;
        else
        {
            regs.setWord(s7, regs.word(s6) + 1u);
            regs.setWord(a1, ::ga2::load<uint32_t>(frame + 0x5cu));
            regs.ctx->pc = diagnosticFormatter + 0xc8cu;
        }
        return;
    case 0xc8cu:
        regs.setWord(v1, ::ga2::load<uint32_t>(frame + 0x44u));
        regs.ctx->pc = diagnosticFormatter + 0xc90u;
        return;
    case 0xc98u:
        finishDiagnosticLiteralCallback(regs);
        return;
    case 0xca8u:
        regs.setWord(s7, regs.word(s6) + 1u);
        regs.ctx->pc = diagnosticFormatter + 0xcacu;
        return;
    default:
        // Per-byte initialization and the terminator need no split-specific
        // state until the caller dispatches the terminator's JALR.
        Libc_AdvanceDiagnosticFormat();
        return;
    }
}

// A null string uses one fragment for all six callbacks. Its final branch
// returns to the dispatcher at the next-character fragment.
void Libc_AdvanceDiagnosticNullStringFragment()
{
    Registers regs;
    switch (regs.ctx->pc - diagnosticFormatter)
    {
    case 0x5a4u:
        if (beginDiagnosticString(regs))
        {
            regs.ctx->pc = diagnosticFormatter + 0x638u;
            return;
        }
        // The taken null branch reaches +0x5b4 inside this fragment.
        // Dispatch the first callback without returning to the scheduler.
        Libc_AdvanceDiagnosticFormat();
        return;
    case 0x630u:
        regs.set(a1, ::ga2::load<uint8_t>(regs.word(s6)));
        regs.ctx->branch_pc = diagnosticFormatter + 0x630u;
        regs.ctx->pc = diagnosticFormatter + 0xcacu;
        return;
    default:
        Libc_AdvanceDiagnosticFormat();
        return;
    }
}

// Resume a non-null string scan at the same dispatcher entry as the original.
void Libc_AdvanceDiagnosticStringFragment()
{
    Registers regs;
    const auto advance = [&](uint32_t target) { regs.ctx->pc = diagnosticFormatter + target; };
    switch (regs.ctx->pc - diagnosticFormatter)
    {
    case 0x638u:
        regs.set(s1, regs.get(v1));
        regs.ctx->branch_pc = diagnosticFormatter + 0x638u;
        if (!regs.get(v0))
        {
            advance(0x698u);
            return;
        }
        regs.set(s0, 0u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x640u;
        if (static_cast<int64_t>(regs.get(t0)) <= 0)
        {
            advance(0x684u);
            return;
        }
        regs.setWord(v0, ::ga2::load<int8_t>(regs.word(s1)));
        regs.setWord(s1, regs.word(s1) + 1u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x64cu;
        if (!regs.get(v0))
        {
            advance(0x684u);
            return;
        }
        setDiagnosticTextFlags(regs);
        advance(0x660u);
        return;
    case 0x660u:
        for (;;)
        {
            regs.setWord(s0, regs.word(s0) + 1u);
            regs.set(v0, static_cast<int64_t>(regs.get(s0)) < static_cast<int64_t>(regs.get(t0)));
            regs.set(a0, regs.get(s0));
            regs.ctx->branch_pc = diagnosticFormatter + 0x668u;
            if (!regs.get(v0))
            {
                advance(0x6e0u);
                return;
            }
            regs.setWord(v0, ::ga2::load<int8_t>(regs.word(s1)));
            regs.setWord(s1, regs.word(s1) + 1u);
            regs.ctx->branch_pc = diagnosticFormatter + 0x674u;
            if (!regs.get(v0))
            {
                finishDiagnosticString(regs, 0x67cu);
                return;
            }
            advance(0x660u);
            if (::ga2::g_env.runtime->eeCheckpointDue(32u))
                return;
        }
    case 0x684u:
        setDiagnosticTextFlags(regs);
        regs.set(a0, regs.get(s0));
        regs.ctx->branch_pc = diagnosticFormatter + 0x690u;
        advance(0x6e0u);
        return;
    case 0x698u:
        regs.setWord(v0, ::ga2::load<int8_t>(regs.word(s1)));
        regs.set(a0, 0u);
        regs.ctx->branch_pc = diagnosticFormatter + 0x69cu;
        if (!regs.get(v0))
        {
            advance(0x6d4u);
            return;
        }
        setDiagnosticTextFlags(regs);
        advance(0x6b0u);
        return;
    case 0x6b0u:
        for (;;)
        {
            regs.setWord(s1, regs.word(s1) + 1u);
            regs.setWord(a0, regs.word(a0) + 1u);
            regs.setWord(v0, ::ga2::load<int8_t>(regs.word(s1)));
            if (!regs.get(v0))
            {
                finishDiagnosticString(regs, 0x6ccu);
                return;
            }
            advance(0x6b0u);
            if (::ga2::g_env.runtime->eeCheckpointDue(32u))
                return;
        }
    case 0x6d4u:
        setDiagnosticTextFlags(regs);
        advance(0x6e0u);
        return;
    case 0x6e0u:
        finishDiagnosticString(regs, 0x6e0u);
        return;
    default:
        ::ga2::fatal("unexpected diagnostic string continuation at 0x%x", regs.ctx->pc);
    }
}

namespace
{
    constexpr uint32_t diagnosticQuotientEntries[]{0x27ba20u, 0x297620u, 0x27d4e0u, 0x2a43a0u, 0x2986a0u};
    constexpr uint32_t diagnosticRemainderEntries[]{0x27c0b8u, 0x297cb8u, 0x27db78u, 0x2a4a38u, 0x298d38u};
    constexpr uint32_t diagnosticQuotient = diagnosticQuotientEntries[GA2_DISC];
    constexpr uint32_t diagnosticRemainder = diagnosticRemainderEntries[GA2_DISC];

    void nativeDiagnosticLiteralFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        const uint32_t entry = ctx->pc - diagnosticFormatter;
        {
            ::ga2::abi::CallScope scope(ram, ctx, runtime);
            Libc_AdvanceDiagnosticLiteralFragment();
            if (entry != 0xc8cu && entry != 0xcd0u)
                return;
            Libc_PrepareDiagnosticEmitCall();
        }
        const uint32_t site = diagnosticFormatter + (entry == 0xc8cu ? 0xc90u : 0xcd8u);
        if (!runtime->dispatchGuestBranch(ram, ctx, ctx->pc, site, site + 8u,
                                          PS2Runtime::GuestBranchKind::IndirectCall, "diagnostic literal fragment"))
            return;
        {
            ::ga2::abi::CallScope scope(ram, ctx, runtime);
            Libc_AdvanceDiagnosticLiteralFragment();
        }
        if (entry == 0xcd0u)
            runtime->observeGuestReturn(ctx, ctx->pc);
    }

    void nativeDiagnosticNullStringFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        for (;;)
        {
            uint32_t site;
            {
                ::ga2::abi::CallScope scope(ram, ctx, runtime);
                Libc_AdvanceDiagnosticNullStringFragment();
                site = ctx->pc;
                if (site < diagnosticFormatter + 0x5c4u || site > diagnosticFormatter + 0x628u)
                    return;
                Libc_PrepareDiagnosticEmitCall();
            }
            if (!runtime->dispatchGuestBranch(ram, ctx, ctx->pc, site, site + 8u,
                                              PS2Runtime::GuestBranchKind::IndirectCall, "diagnostic null string fragment"))
                return;
        }
    }

    void nativeDiagnosticEmissionFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        for (;;)
        {
            uint32_t site;
            {
                ::ga2::abi::CallScope scope(ram, ctx, runtime);
                Libc_AdvanceDiagnosticEmissionFragment();
                site = ctx->pc;
                switch (site - diagnosticFormatter)
                {
                case 0x8a0u: case 0x8f0u: case 0x920u: case 0x958u:
                case 0x9bcu: case 0xa18u: case 0xa68u: case 0xac8u: case 0xb08u: case 0xb38u:
                case 0xb88u: case 0xbe8u: case 0xc28u: case 0xc58u:
                    Libc_PrepareDiagnosticEmitCall();
                    break;
                default:
                    return;
                }
            }
            if (!runtime->dispatchGuestBranch(ram, ctx, ctx->pc, site, site + 8u,
                                              PS2Runtime::GuestBranchKind::IndirectCall, "diagnostic emission fragment"))
                return;
        }
    }

    template <auto Function, auto... Args>
    void nativeDiagnosticCallTarget(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        {
            ::ga2::abi::CallScope scope(ram, ctx, runtime);
            Function(Args...);
        }
        runtime->observeGuestReturn(ctx, ctx->pc);
    }

    void nativeDiagnosticDecimalFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        for (;;)
        {
            uint32_t site, target;
            PS2Runtime::RecompiledFunction handler;
            {
                ::ga2::abi::CallScope scope(ram, ctx, runtime);
                Libc_AdvanceDiagnosticDecimalFragment();
                site = ctx->pc;
                switch (site - diagnosticFormatter)
                {
                case 0x430u:
                    target = diagnosticRemainder;
                    handler = &nativeDiagnosticCallTarget<&Libgcc_DiagnosticSignedRemainder10, diagnosticRemainder>;
                    break;
                case 0x448u:
                    target = diagnosticQuotient;
                    handler = &nativeDiagnosticCallTarget<&Libgcc_DiagnosticSignedQuotient10, diagnosticQuotient>;
                    break;
                case 0x4f0u:
                    target = kAddr_Libgcc_umoddi3;
                    handler = &nativeDiagnosticCallTarget<&Libgcc_UmodGuestEffects_C06056>;
                    break;
                case 0x508u:
                    target = kAddr_Libgcc_udivdi3;
                    handler = &nativeDiagnosticCallTarget<&Libgcc_UdivWordGuestEffects_C06055>;
                    break;
                default: return;
                }
                Libc_PrepareDiagnosticDecimalCall(target);
            }
            if (!runtime->dispatchGuestCallWithTarget(ram, ctx, target, site, site + 8u, handler))
                return;
        }
    }
}

void Libc_DiagnosticFloatArgsGuest(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
{
    if (ctx->pc == diagnosticFloatArgs)
    {
        {
            ::ga2::abi::CallScope scope(ram, ctx, runtime);
            Libc_AdvanceDiagnosticFloatArgs();
            Libc_PrepareDiagnosticFloatOutputCall();
        }
        constexpr uint32_t site = diagnosticFloatArgs + 0x24u;
        if (!runtime->dispatchGuestBranch(ram, ctx, ctx->pc, site, site + 8u,
                                          PS2Runtime::GuestBranchKind::DirectCall, "diagnostic variadic formatter"))
            return;
    }
    {
        ::ga2::abi::CallScope scope(ram, ctx, runtime);
        Libc_AdvanceDiagnosticFloatArgs();
    }
    runtime->observeGuestReturn(ctx, ctx->pc);
}

void Libc_DiagnosticFloatOutputGuest(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
{
    uint32_t link;
    {
        ::ga2::abi::CallScope scope(ram, ctx, runtime);
        const Registers regs;
        link = ctx->pc == diagnosticFloat ? regs.word(ra)
               : ::ga2::load<uint32_t>(regs.word(sp) + 0x70u);
    }
    while (ctx->pc != link)
    {
        const uint32_t site = ctx->pc;
        const uint32_t offset = site - diagnosticFloat;
        if (offset == 0x7cu || offset == 0x164u || offset == 0x1a0u)
        {
            {
                ::ga2::abi::CallScope scope(ram, ctx, runtime);
                Libc_PrepareDiagnosticFloatOutputCall();
            }
            if (offset == 0x7cu)
            {
                if (!runtime->dispatchGuestBranch(ram, ctx, ctx->pc, site, site + 8u,
                                                  PS2Runtime::GuestBranchKind::IndirectCall, "diagnostic float emitter"))
                    return;
            }
            else if (!runtime->dispatchGuestCallWithTarget(ram, ctx, ctx->pc, site, site + 8u, &Libc_DiagnosticFloatArgsGuest))
                return;
        }
        else
        {
            ::ga2::abi::CallScope scope(ram, ctx, runtime);
            Libc_AdvanceDiagnosticFloatOutput();
        }
    }
    runtime->observeGuestReturn(ctx, link);
}

namespace
{
    void runDiagnosticFormatterTo(uint32_t link, bool allowSplit);

    void nativeDiagnosticFormatterReturn(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::CallScope scope(ram, ctx, runtime);
        const uint32_t link = ::ga2::load<uint32_t>(Registers{}.word(sp) + 0x110u);
        runDiagnosticFormatterTo(link, true);
        runtime->observeGuestReturn(ctx, link);
    }

    void nativeDiagnosticFloatFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        for (;;)
        {
            const uint32_t entry = ctx->pc - diagnosticFormatter;
            {
                ::ga2::abi::CallScope scope(ram, ctx, runtime);
                Libc_AdvanceDiagnosticFloatFragment();
            }
            const uint32_t site = ctx->pc - diagnosticFormatter;
            if (site == 0x574u && entry != 0x574u)
                return;
            if (site != 0x544u && site != 0x574u && site != 0x588u)
                return;
            {
                ::ga2::abi::CallScope scope(ram, ctx, runtime);
                Libc_PrepareDiagnosticFloatOutputCall();
            }
            const uint32_t callPc = diagnosticFormatter + site;
            const auto handler = site == 0x544u ? &nativeDiagnosticCallTarget<&Libgcc_Truncdfsf2GuestEffects>
                               : site == 0x574u ? &nativeDiagnosticCallTarget<&Libgcc_Extendsfdf2GuestEffects>
                                                : &Libc_DiagnosticFloatOutputGuest;
            if (!runtime->dispatchGuestCallWithTarget(ram, ctx, ctx->pc, callPc, callPc + 8u, handler))
                return;
        }
    }

}

// The native registry installs these owners with C05841 and restores them as a group.
std::span<const ::ga2::native::Fragment> Libc_DiagnosticFormatter_C05841_Fragments()
{
    static const auto fragments = [] {
        std::vector<::ga2::native::Fragment> entries;
        const auto append = [&](PS2Runtime::RecompiledFunction function, std::initializer_list<uint32_t> offsets) {
            for (const uint32_t offset : offsets)
                entries.push_back({diagnosticFormatter + offset, function});
        };
        append(&nativeDiagnosticLiteralFragment, {0x59cu, 0xca8u, 0xcacu, 0x60u, 0xc7cu, 0xc8cu, 0xcd0u});
        append(&::ga2::abi::runNative<&Libc_AdvanceDiagnosticDirectiveFragment>,
               {0x80u, 0xbcu, 0xc4u, 0xccu, 0xd4u, 0xe0u, 0x10cu, 0x11cu, 0x150u, 0x168u,
               0x190u, 0x1a4u, 0x1acu, 0x1b4u, 0x1bcu});
        append(&nativeDiagnosticNullStringFragment, {0x5a4u});
        append(&::ga2::abi::runNative<&Libc_AdvanceDiagnosticStringFragment>,
               {0x638u, 0x660u, 0x684u, 0x698u, 0x6b0u, 0x6d4u, 0x6e0u});
        append(&::ga2::abi::runNative<&Libc_AdvanceDiagnosticCharacterFragment>, {0x6e8u, 0x7ccu, 0x7fcu});
        append(&::ga2::abi::runNative<&Libc_AdvanceDiagnosticRadixFragment>,
               {0x1c4u, 0x1dcu, 0x1ecu, 0x1f0u, 0x20cu, 0x220u, 0x230u, 0x264u, 0x268u, 0x26cu,
               0x278u, 0x2a4u, 0x2ccu, 0x2e4u, 0x2f4u, 0x2f8u, 0x314u, 0x32cu, 0x338u,
               0x528u, 0x52cu, 0x534u, 0x720u, 0x74cu, 0x760u, 0x770u, 0x79cu, 0x7a0u, 0x7a8u});
        append(&nativeDiagnosticDecimalFragment,
               {0x364u, 0x37cu, 0x38cu, 0x390u, 0x3b0u, 0x3c8u, 0x3d4u, 0x3d8u, 0x3f4u, 0x40cu,
               0x428u, 0x468u, 0x46cu, 0x474u, 0x47cu, 0x494u, 0x4a4u, 0x4a8u, 0x4c4u, 0x4d8u, 0x4e8u});
        append(&nativeDiagnosticFloatFragment, {0x540u, 0x574u});
        append(&::ga2::abi::runNative<&Libc_AdvanceDiagnosticPaddingFragment>,
               {0x800u, 0x84cu, 0x868u, 0x86cu, 0x978u});
        append(&nativeDiagnosticEmissionFragment,
               {0x888u, 0x8ccu, 0x8d0u, 0x8e0u, 0x908u, 0x910u, 0x940u, 0x948u,
               0x9a0u, 0x9ecu, 0x9f4u, 0xa00u, 0xa40u, 0xa50u, 0xa98u, 0xaa0u, 0xab0u, 0xaecu,
               0xaf8u, 0xb20u, 0xb28u, 0xb5cu, 0xb70u, 0xbb8u, 0xbc0u, 0xbd0u, 0xc0cu, 0xc18u, 0xc40u, 0xc48u});
        append(&nativeDiagnosticFormatterReturn,
               {0x438u, 0x450u, 0x4f8u, 0x510u, 0x57cu, 0x590u, 0x8a8u, 0x8f8u, 0x928u, 0x960u,
                0x9c4u, 0xa20u, 0xa70u, 0xad0u, 0xb10u, 0xb40u, 0xb90u, 0xbf0u, 0xc30u, 0xc60u, 0xc98u, 0xce0u});
        const auto appendLinks = [&](PS2Runtime::RecompiledFunction function, uint32_t base,
                                     std::initializer_list<uint32_t> offsets) {
            for (const uint32_t offset : offsets)
                entries.push_back({base + offset, function});
        };
        appendLinks(&Libc_DiagnosticFloatOutputGuest, diagnosticFloat, {0x84u, 0x16cu, 0x1a8u});
        appendLinks(&Libc_DiagnosticFloatArgsGuest, diagnosticFloatArgs, {0x2cu});
        // Callback links follow the stock owner's per-disc choice of frame.
        if constexpr (GA2_DISC == 0 || GA2_DISC == 4)
            append(&nativeDiagnosticNullStringFragment, {0x5ccu, 0x5e0u, 0x5f4u, 0x608u, 0x61cu, 0x630u});
        else
            append(&nativeDiagnosticFormatterReturn, {0x5ccu, 0x5e0u, 0x5f4u, 0x608u, 0x61cu, 0x630u});
        if constexpr (GA2_DISC == 1 || GA2_DISC == 3 || GA2_DISC == 4)
            append(&nativeDiagnosticFloatFragment, {0x54cu});
        else
            append(&nativeDiagnosticFormatterReturn, {0x54cu});
        return entries;
    }();
    return fragments;
}

namespace
{
    void runDiagnosticFormatter(bool allowSplit = false);

    void beginDiagnosticFloatNativeCall()
    {
        // The CPU's JAL link and argument delay slot are already in the guest context.
        Libc_PrepareDiagnosticFloatOutputCall();
        ::ga2::abi::spin(8u);
    }

    void callDiagnosticEmitter(uint32_t site)
    {
        auto &env = ::ga2::g_env;
        const Registers regs;
        const uint32_t target = regs.ctx->pc;
        if ((::ga2::diff::g_effectMode & 3u) == 2u)
        {
            const auto *native = ::ga2::native::findInstalled(target);
            if (!native || !native->entry || !native->entry->function)
            {
                const auto claim = ::ga2::abi::claimOf(regs.get(a0), regs.get(a1), regs.get(a2));
                uint64_t calleeCycles = 0;
                if (::ga2::diff::rawIndirectCallReplay(env.rdram, regs.ctx, target, claim, site, site + 8u, calleeCycles))
                    return;
            }
        }
        // The emitter is a jalr, even when the formatter itself was reached by a direct call.
        // Keep the guest frame and the real link through any callback continuations.
        const auto &scheduler = env.runtime->eeScheduler();
        ::ga2::diff::IndirectCall call;
        if ((::ga2::diff::g_effectMode & 3u) == 1u)
            call = ::ga2::diff::indirectCallBegin(env.rdram, regs.ctx, target,
                ::ga2::diff::IndirectCallBoundary{site, site + 8u, scheduler.eeCycleCount()});
        ::ga2::abi::calloutGuestFrame(target, site);
        if (call.logged)
            ::ga2::diff::indirectCallEnd(call, env.ctx, scheduler.eeCycleCount());
    }

    void runDiagnosticFloatArgs()
    {
        Libc_AdvanceDiagnosticFloatArgs();
        beginDiagnosticFloatNativeCall();
        runDiagnosticFormatter();
        Libc_AdvanceDiagnosticFloatArgs();
    }

    void runDiagnosticFloatOutput()
    {
        Libc_AdvanceDiagnosticFloatOutput();
        auto &env = ::ga2::g_env;
        if (env.ctx->pc == diagnosticFloat + 0x7cu)
        {
            const uint32_t site = env.ctx->pc;
            Libc_PrepareDiagnosticFloatOutputCall();
            callDiagnosticEmitter(site);
            Libc_AdvanceDiagnosticFloatOutput();
        }
        if (env.ctx->pc != diagnosticFloat + 0x164u)
            return;
        beginDiagnosticFloatNativeCall();
        runDiagnosticFloatArgs();
        Libc_AdvanceDiagnosticFloatOutput();
        beginDiagnosticFloatNativeCall();
        runDiagnosticFloatArgs();
        Libc_AdvanceDiagnosticFloatOutput();
    }

    void callDiagnosticSignedArithmetic(bool remainder)
    {
        const uint32_t entry = remainder ? diagnosticRemainder : diagnosticQuotient;
        Libc_PrepareDiagnosticDecimalCall(entry);
        ::ga2::abi::spin(8u);
        if (remainder)
            Libgcc_DiagnosticSignedRemainder10(entry);
        else
            Libgcc_DiagnosticSignedQuotient10(entry);
    }

    void runDiagnosticFormatter(bool allowSplit)
    {
        runDiagnosticFormatterTo(Registers{}.word(ra), allowSplit);
    }

    void runDiagnosticFormatterTo(uint32_t link, bool allowSplit)
    {
        auto &env = ::ga2::g_env;
        const bool split = allowSplit && (::ga2::diff::g_effectMode & 3u) == 0u &&
                           env.runtime->lookupFunction(diagnosticFormatter + 0x59cu) == &nativeDiagnosticLiteralFragment;
        while (env.ctx->pc != link)
        {
            const uint32_t site = env.ctx->pc;
            if (split && site == diagnosticFormatter + 0xc98u)
            {
                // On a real wake the guest frame and PC already describe a dispatcher continuation.
                if (Libc_YieldDiagnosticLiteralContinuation())
                    throw EeDispatcherTransfer{};
                continue;
            }
            switch (site - diagnosticFormatter)
            {
            case 0x80u: Libc_ParseDiagnosticDirective(); break;
            case 0x1c4u: case 0x278u: case 0x2a4u: case 0x720u:
                Libc_ConvertDiagnosticRadix(); break;
            case 0x47cu: case 0x4f8u: case 0x510u: Libc_ConvertDiagnosticUnsignedDecimal(); break;
            case 0x540u: case 0x54cu: case 0x57cu: case 0x590u: Libc_AdvanceDiagnosticFloat(); break;
            case 0x588u:
                beginDiagnosticFloatNativeCall();
                runDiagnosticFloatOutput();
                break;
            case 0x364u: case 0x428u: case 0x438u: case 0x450u:
                Libc_AdvanceDiagnosticSignedDecimal(); break;
            case 0x430u: case 0x448u: callDiagnosticSignedArithmetic(site == diagnosticFormatter + 0x430u); break;
            case 0x5a4u: case 0x6e8u: case 0x7ccu: Libc_ConvertDiagnosticText(); break;
            case 0x800u: Libc_PrepareDiagnosticPadding(); break;
            case 0x8a0u: case 0x8f0u: case 0x920u: case 0x958u: case 0x9bcu: case 0xa18u: case 0xa68u:
            case 0xac8u: case 0xb08u: case 0xb38u: case 0xb88u: case 0xbe8u: case 0xc28u: case 0xc58u:
            case 0x5c4u: case 0x5d8u: case 0x5ecu: case 0x600u: case 0x614u: case 0x628u:
            case 0xc90u: case 0xcd8u:
                Libc_PrepareDiagnosticEmitCall();
                callDiagnosticEmitter(site);
                break;
            case 0x8a8u: case 0x8f8u: case 0x928u: case 0x960u: case 0x9c4u: case 0xa20u: case 0xa70u:
            case 0xad0u: case 0xb10u: case 0xb40u: case 0xb90u: case 0xbf0u: case 0xc30u: case 0xc60u: case 0x59cu:
                Libc_ResumeDiagnosticEmission(); break;
            default: Libc_AdvanceDiagnosticFormat(); break;
            }
        }
    }
}

// orig zettai 0x2712d0, mugen-1 0x28ced0, mugen-2 0x272d90, eigou-1 0x299c50, eigou-2 0x28df50; cluster C05841
// Format diagnostics through the caller's guest emitter and preserve the original guest link.
int32_t Libc_DiagnosticFormatter_C05841(uint32_t, ::ga2::gptr<void>, uint32_t,
                                        ::ga2::gptr<const char>, ::ga2::gptr<const void>)
{
    runDiagnosticFormatter(true);
    return static_cast<int32_t>(Registers{}.word(v0));
}

namespace
{
    constexpr uint32_t memoryEmitEntry = kAddr_Libc_DiagnosticFormatter_C05841 + 0xd18u;
    constexpr uint32_t memoryEmitWrite = memoryEmitEntry + 0x14u;
    constexpr uint32_t memoryEmitTerminate = memoryEmitEntry + 0x4cu;

    bool beginMemoryEmission(Registers &regs)
    {
        regs.setWord(v1, ::ga2::load<uint32_t>(regs.word(a1)));
        regs.set(a3, regs.get(a0));
        if (regs.get(v1) == 0u)
        {
            regs.set(v0, 1u);
            regs.returnFrom(memoryEmitEntry + 0xcu);
            return true;
        }
        regs.ctx->branch_pc = memoryEmitEntry + 4u;
        regs.ctx->pc = memoryEmitWrite;
        return false;
    }

    bool writeMemoryEmission(Registers &regs)
    {
        const uint32_t cursor = regs.word(a3);
        if (static_cast<int64_t>(regs.get(a2)) >= 256)
        {
            regs.setWord(v1, ::ga2::load<uint32_t>(cursor));
            regs.set(v0, 0u);
            regs.ctx->branch_pc = memoryEmitEntry + 0x18u;
            regs.ctx->pc = memoryEmitTerminate;
            return false;
        }

        const uint32_t remaining = regs.word(a1);
        const bool lastByte = regs.get(v1) == 1u;
        regs.setWord(a0, ::ga2::load<uint32_t>(cursor));
        if (lastByte)
            regs.set(a2, 0u);
        ::ga2::store<uint8_t>(regs.word(a0), regs.word(a2));
        regs.set(v0, 1u);
        regs.setWord(a0, regs.word(a0) + 1u);
        regs.setWord(v1, ::ga2::load<uint32_t>(remaining));
        ::ga2::store<uint32_t>(cursor, regs.word(a0));
        regs.setWord(v1, regs.word(v1) - 1u);
        ::ga2::store<uint32_t>(remaining, regs.word(v1));
        regs.returnFrom(memoryEmitEntry + 0x44u);
        return true;
    }

    void terminateMemoryEmission(Registers &regs)
    {
        regs.set(v0, 0u);
        ::ga2::store<uint8_t>(regs.word(v1), 0u);
        regs.returnFrom(memoryEmitEntry + 0x50u);
    }
}

// An inline caller owns the continuation and charges its original dispatcher entries.
int64_t Libc_EmitDiagnosticMemoryChar(uint64_t, uint64_t, int64_t)
{
    Registers regs;
    if (beginMemoryEmission(regs))
        return 1;
    ::ga2::abi::spin(8u);
    regs.ctx = ::ga2::g_env.ctx;
    if (writeMemoryEmission(regs))
        return 1;
    ::ga2::abi::spin(8u);
    regs.ctx = ::ga2::g_env.ctx;
    terminateMemoryEmission(regs);
    return 0;
}

// A dispatcher caller returns at the original fragment boundaries, including the formatter's re-entry.
void Libc_EmitDiagnosticMemoryEntry()
{
    Registers regs;
    switch (regs.ctx->pc)
    {
    case memoryEmitWrite: writeMemoryEmission(regs); break;
    case memoryEmitTerminate: terminateMemoryEmission(regs); break;
    default: beginMemoryEmission(regs); break;
    }
}

// orig zettai 0x272040, mugen-1 0x28dc40, mugen-2 0x273b00, eigou-1 0x29a9c0, eigou-2 0x28ecc0; cluster C05842
// Accept a character from the diagnostic formatter and suppress its zero terminator.
int32_t Libc_EmitBufferedDiagnosticChar_C05842(uint64_t, uint64_t, int64_t)
{
    constexpr uint32_t entry = kAddr_Libc_EmitBufferedDiagnosticChar_C05842;
    constexpr uint32_t append = kAddr_Libc_BufferDiagnosticChar_C05837;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x10u;
    regs.setWord(sp, frame);
    regs.set(a0, regs.get(a2));
    ::ga2::store<uint64_t>(frame, regs.get(ra));
    if (regs.get(a0) != 0u)
    {
        const uint64_t epoch = ::ga2::g_env.runtime->eeScheduler().fiberEpoch();
        regs.ctx->branch_pc = entry + 8u;
        regs.call(entry + 0x10u, append, false);
        Libc_BufferDiagnosticChar_C05837(static_cast<int64_t>(regs.get(a0)));
        regs.resumeCall(entry + 0x18u, epoch);
    }
    regs.set(ra, ::ga2::load<uint64_t>(frame));
    regs.set(v0, 1u);
    regs.setWord(sp, frame + 0x10u);
    regs.returnFrom(entry + 0x20u);
    return 1;
}

// orig zettai 0x271068, mugen-1 0x28cc68, mugen-2 0x272b28, eigou-1 0x2999e8, eigou-2 0x28dce8; cluster C05839
// Round the scaled fractional digits for the diagnostic floating-point printer.
int64_t Libc_RoundDiagnosticFraction_C05839(uint64_t bits)
{
    constexpr uint32_t entry = kAddr_Libc_RoundDiagnosticFraction_C05839;
    Registers regs;
    const int32_t shift = static_cast<int32_t>((bits << 1u) >> 53u) - 1075;
    regs.setWord(a2, shift);
    if (shift < -53 || shift >= 13)
    {
        const bool tooSmall = shift < -53;
        const int64_t digits = tooSmall ? 0 : 9999;
        regs.set(a1, bits);
        regs.set(v0, digits);
        regs.returnFrom(entry + (tooSmall ? 0x1cu : 0x2cu));
        return digits;
    }

    constexpr uint64_t hiddenBit = uint64_t{1} << 52u;
    uint64_t digits = ((bits << 12u) >> 12u) | hiddenBit;
    regs.set(v1, hiddenBit);
    if (shift < 0)
    {
        const uint32_t distance = -shift;
        const int32_t roundingShift = static_cast<int32_t>(distance) - 2;
        const uint64_t guard = digits >> (static_cast<uint32_t>(roundingShift) & 63u);
        digits = (guard >> 2u) + ((guard & 3u) == 3u);
        regs.set(a0, guard & 3u);
        regs.set(a2, distance);
        regs.setWord(v1, roundingShift);
    }
    else
        digits <<= shift;

    const int64_t result = static_cast<int32_t>(digits);
    regs.set(a1, digits);
    regs.set(v0, result);
    regs.returnFrom(entry + 0x88u);
    return result;
}

// orig zettai 0x270f48, mugen-1 0x28cb48, mugen-2 0x272a08, eigou-1 0x2998c8, eigou-2 0x28dbc8; cluster C05836
// Wait for the diagnostic serial output to accept a byte.
int64_t Libc_WriteDiagnosticByte_C05836(int64_t)
{
    constexpr uint32_t entry = kAddr_Libc_WriteDiagnosticByte_C05836;
    constexpr uint32_t status = 0x1000f130u, transmit = 0x1000f180u;
    Registers regs;
    regs.setWord(v1, status);
    for (;;)
    {
        regs.ctx->pc = entry + 8u;
        regs.set(v0, ::ga2::load<uint32_t>(status) & 0x8000u);
        if (regs.get(v0) == 0u)
            break;
        ::ga2::abi::spin(32u);
        regs.ctx = ::ga2::g_env.ctx;
    }
    regs.set(v0, regs.get(a0));
    regs.setWord(v1, transmit);
    regs.ctx->pc = entry + 0x34u;
    regs.ctx->branch_pc = entry + 0x30u;
    regs.ctx->in_delay_slot = true;
    ::ga2::store<uint8_t>(transmit, regs.word(a0));
    regs.returnFrom(entry + 0x30u);
    return static_cast<int64_t>(regs.get(v0));
}

// orig zettai 0x271030, mugen-1 0x28cc30, mugen-2 0x272af0, eigou-1 0x2999b0, eigou-2 0x28dcb0; cluster C05838
// Insert a carriage return before an exact line-feed argument.
int64_t Libc_WriteDiagnosticChar_C05838(int64_t)
{
    constexpr uint32_t entry = kAddr_Libc_WriteDiagnosticChar_C05838;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x10u;
    regs.setWord(sp, frame);
    regs.set(v0, '\n');
    regs.ctx->branch_pc = entry + 8u;
    ::ga2::store<uint64_t>(frame, regs.get(ra));
    const bool newline = regs.get(a0) == regs.get(v0);
    if (newline)
    {
        const uint64_t epoch = ::ga2::g_env.runtime->eeScheduler().fiberEpoch();
        regs.set(a0, '\r');
        regs.call(entry + 0x10u, kAddr_Libc_WriteDiagnosticByte_C05836);
        Libc_WriteDiagnosticByte_C05836('\r');
        regs.resumeCall(entry + 0x18u, epoch);
        regs.set(a0, '\n');
    }
    regs.set(ra, ::ga2::load<uint64_t>(frame));
    regs.ctx->branch_pc = entry + (newline ? 0x20u : 0x2cu);
    regs.setWord(sp, frame + 0x10u);
    regs.ctx->pc = kAddr_Libc_WriteDiagnosticByte_C05836;
    return Libc_WriteDiagnosticByte_C05836(static_cast<int64_t>(regs.get(a0)));
}

// orig zettai 0x272068, mugen-1 0x28dc68, mugen-2 0x273b28, eigou-1 0x29a9e8, eigou-2 0x28ece8; cluster C05843
// The diagnostic formatter's character emitter suppresses a zero argument.
int32_t Libc_EmitDiagnosticChar_C05843(uint64_t, uint64_t, int64_t)
{
    constexpr uint32_t entry = kAddr_Libc_EmitDiagnosticChar_C05843;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x10u;
    regs.setWord(sp, frame);
    regs.set(a0, regs.get(a2));
    regs.ctx->branch_pc = entry + 8u;
    ::ga2::store<uint64_t>(frame, regs.get(ra));
    if (regs.get(a0) != 0u)
    {
        const uint64_t epoch = ::ga2::g_env.runtime->eeScheduler().fiberEpoch();
        regs.call(entry + 0x10u, kAddr_Libc_WriteDiagnosticChar_C05838, false);
        Libc_WriteDiagnosticChar_C05838(static_cast<int64_t>(regs.get(a0)));
        regs.resumeCall(entry + 0x18u, epoch);
    }
    regs.set(ra, ::ga2::load<uint64_t>(frame));
    regs.set(v0, 1u);
    regs.setWord(sp, frame + 0x10u);
    regs.returnFrom(entry + 0x20u);
    return 1;
}

// orig zettai 0x270c40, mugen-1 0x28c840, mugen-2 0x272700, eigou-1 0x2995c0, eigou-2 0x28d8c0; cluster C05833
// Translate LF to CR/LF in the terminal packet, then request and poll the Deci2 send.
int32_t Libc_WriteTerminal_C05833(::ga2::gptr<void>, int32_t)
{
    constexpr uint32_t entry = kAddr_Libc_WriteTerminal_C05833;
    constexpr uint32_t packet = (kTerminalControl + 0x30u) | kUncached;
    Registers regs;
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const auto checkpoint = [&](uint32_t resume) {
        regs.ctx->pc = resume;
        regs.ctx->in_delay_slot = false;
        ::ga2::abi::spin(32u);
        regs.ctx = ::ga2::g_env.ctx;
    };

    const uint32_t frame = regs.word(sp) - 0x80u;
    regs.setWord(sp, frame);
    ::ga2::store<uint64_t>(frame + 0x50u, regs.get(s5));
    ::ga2::store<uint64_t>(frame + 0x40u, regs.get(s4));
    regs.setWord(s5, kTerminalControlUpper);
    ::ga2::store<uint64_t>(frame + 0x30u, regs.get(s3));
    regs.set(s4, 0u);
    ::ga2::store<uint64_t>(frame + 0x20u, regs.get(s2));
    regs.setWord(s3, kTerminalControl);
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(s1));
    regs.set(s2, regs.get(a1));
    ::ga2::store<uint64_t>(frame, regs.get(s0));
    regs.set(s1, 0u);
    ::ga2::store<uint64_t>(frame + 0x70u, regs.get(ra));
    regs.set(s0, regs.get(a0));
    ::ga2::store<uint64_t>(frame + 0x60u, regs.get(s6));

    const uint32_t busyAddress = kTerminalControl + 0xcu;
    const bool busy = ::ga2::load<uint32_t>(busyAddress) != 0u;
    regs.ctx->branch_pc = entry + 0x40u;
    regs.setWord(v0, 0xffffffffu);
    if (!busy)
    {
        uint64_t epoch = scheduler.fiberEpoch();
        regs.call(entry + 0x48u, kAddr_DIntr, false);
        DIntr();
        regs.resumeCall(entry + 0x50u, epoch);
        regs.set(s6, regs.get(v0));
        ::ga2::store<uint32_t>(busyAddress, 1u);
        regs.setWord(a2, packet);
        regs.setWord(t0, 0xffffffffu);
        ::ga2::store<uint32_t>(kTerminalControl + 0x10u, packet);
        regs.set(a3, '\n');
        regs.set(a1, '\r');
        regs.setWord(a0, packet + 0xcu);
        for (;;)
        {
            regs.setWord(s2, regs.word(s2) - 1u);
            if (regs.get(s2) == regs.get(t0))
            {
                regs.ctx->branch_pc = entry + 0x84u;
                break;
            }

            const uint32_t source = regs.word(s0);
            const uint8_t byte = ::ga2::load<uint8_t>(source);
            regs.setWord(v0, static_cast<int8_t>(byte));
            regs.ctx->branch_pc = entry + 0x90u;
            regs.set(v1, ::ga2::load<uint8_t>(source));
            if (byte == '\n')
            {
                ::ga2::store<uint8_t>(regs.word(a0), '\r');
                regs.setWord(s1, regs.word(s1) + 1u);
                regs.set(v0, regs.word(s1) < 0x100u);
                regs.ctx->branch_pc = entry + 0xa4u;
                regs.setWord(a0, regs.word(a0) + 1u);
                if (regs.get(v0) == 0u)
                    break;
                regs.set(v1, ::ga2::load<uint8_t>(source));
            }
            ::ga2::store<uint8_t>(regs.word(a0), regs.word(v1));
            regs.setWord(s1, regs.word(s1) + 1u);
            regs.setWord(s0, source + 1u);
            regs.setWord(a0, regs.word(a0) + 1u);
            regs.set(v0, regs.word(s1) < 0x100u);
            regs.ctx->branch_pc = entry + 0xc4u;
            regs.setWord(s4, regs.word(s4) + 1u);
            if (regs.get(v0) == 0u)
                break;
            checkpoint(entry + 0x80u);
        }

        regs.setWord(s0, kTerminalControl);
        regs.setWord(v0, regs.word(s1) + 0xcu);
        ::ga2::store<uint32_t>(kTerminalControl + 4u, regs.word(v0));
        regs.setWord(v1, ::ga2::load<uint32_t>(kTerminalControl + 4u));
        regs.set(a1, static_cast<int64_t>(::ga2::load<int8_t>(packet + 7u)));
        regs.setWord(a0, ::ga2::load<uint32_t>(kTerminalControl));
        ::ga2::store<uint16_t>(packet, regs.word(v1));
        epoch = scheduler.fiberEpoch();
        regs.call(entry + 0xe4u, kAddr_Libc_RequestDeciSend_C06034);
        Libc_RequestDeciSend_C06034(static_cast<int32_t>(regs.word(a0)), static_cast<int32_t>(regs.word(a1)));
        regs.resumeCall(entry + 0xecu, epoch);

        const bool failed = static_cast<int64_t>(regs.get(v0)) < 0;
        if (failed)
        {
            ::ga2::store<uint32_t>(busyAddress, 0u);
            regs.ctx->branch_pc = entry + 0xf8u;
            regs.setWord(v0, 0xffffffffu);
        }
        else
        {
            regs.setWord(v0, ::ga2::load<uint32_t>(busyAddress));
            regs.ctx->branch_pc = entry + 0x114u;
            regs.set(s1, regs.get(s5));
            while (regs.get(v0) != 0u)
            {
                regs.setWord(a0, ::ga2::load<uint32_t>(kTerminalControl));
                epoch = scheduler.fiberEpoch();
                regs.call(entry + 0x124u, kAddr_Libc_PollDeciSend_C06035, false);
                Libc_PollDeciSend_C06035(static_cast<int32_t>(regs.word(a0)));
                regs.resumeCall(entry + 0x12cu, epoch);
                regs.setWord(v0, ::ga2::load<uint32_t>(busyAddress));
                if (regs.get(v0) != 0u)
                    checkpoint(entry + 0x120u);
            }
            regs.ctx->branch_pc = entry + 0x138u;
            regs.set(v0, regs.get(s4));
        }
        if (regs.get(s6) != 0u)
        {
            epoch = scheduler.fiberEpoch();
            const uint32_t site = entry + (failed ? 0x100u : 0x140u);
            regs.call(site, kAddr_EIntr, false);
            EIntr();
            regs.resumeCall(site + 8u, epoch);
            regs.set(v0, failed ? UINT64_MAX : regs.get(s4));
        }
    }
    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x70u));
    for (unsigned reg = s6; reg >= s0; --reg)
        regs.set(reg, ::ga2::load<uint64_t>(frame + (reg - s0) * 0x10u));
    regs.setWord(sp, frame + 0x80u);
    regs.returnFrom(entry + 0x16cu);
    return static_cast<int32_t>(regs.word(v0));
}

// orig zettai 0x270e88, mugen-1 0x28ca88, mugen-2 0x272948, eigou-1 0x299808, eigou-2 0x28db08; cluster C05835
// Initialize the terminal control record, packet header and byte ring after opening Deci2.
int32_t Libc_InitTerminal_C05835()
{
    constexpr uint32_t entry = kAddr_Libc_InitTerminal_C05835;
    constexpr uint32_t outgoing = (kTerminalControl + 0x30u) | kUncached;
    constexpr uint32_t incoming = (kTerminalControl + 0x170u) | kUncached;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x30u;
    regs.setWord(sp, frame);
    regs.set(a0, 0u);
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(s1));
    ::ga2::store<uint64_t>(frame, regs.get(s0));
    ::ga2::store<uint64_t>(frame + 0x20u, regs.get(ra));
    regs.setWord(s0, kTerminalControlUpper);
    regs.call(entry + 0x14u, kFlushCache);
    regs.syscall(kFlushCache, 0x64u);

    regs.setWord(s1, kTerminalControl);
    regs.set(a0, kTerminalProtocol);
    regs.setWord(a2, kTerminalCallback);
    regs.setWord(a1, kTerminalControl);
    regs.call(entry + 0x2cu, kAddr_Libc_OpenDeciChannel_C06032);
    Libc_OpenDeciChannel_C06032(kTerminalProtocol, ::ga2::gptr<void>(kTerminalControl), kTerminalCallback);
    regs.ctx = ::ga2::g_env.ctx;
    const uint32_t control = regs.word(s1);
    ::ga2::store<uint32_t>(control, regs.word(v0));
    regs.setWord(v0, ::ga2::load<uint32_t>(control));
    regs.setWord(a0, ((kTerminalControl + 0x170u + 0x8000u) & 0xffff0000u));

    if (static_cast<int32_t>(regs.word(v0)) >= 0)
    {
        ::ga2::store<uint32_t>(control + 0xcu, 0u);
        ::ga2::store<uint32_t>(control + 4u, 0u);
        ::ga2::store<uint32_t>(control + 8u, 0u);
        ::ga2::store<uint32_t>(control + 0x14u, incoming);
        ::ga2::store<uint32_t>(control + 0x10u, outgoing);
        regs.setWord(v0, outgoing);
        regs.set(a2, kTerminalProtocol);
        regs.set(a1, 'E');
        regs.set(v1, 'H');
        regs.set(a0, 0x100u);
        ::ga2::store<uint16_t>(outgoing + 4u, kTerminalProtocol);
        ::ga2::store<uint8_t>(outgoing + 6u, 'E');
        ::ga2::store<uint8_t>(outgoing + 7u, 'H');
        ::ga2::store<uint32_t>(outgoing + 8u, 0u);
        ::ga2::store<uint16_t>(outgoing + 2u, 0u);
        regs.call(entry + 0x98u, kAddr_Game_InitStaticRecord_C05829);
        const auto ring = Game_InitStaticRecord_C05829(0x100u);
        regs.ctx = ::ga2::g_env.ctx;
        ::ga2::store<uint32_t>(control + 0x18u, ring.addr);
        regs.set(v0, 1u);
    }
    else
        regs.set(v0, 0u);

    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x20u));
    regs.set(s1, ::ga2::load<uint64_t>(frame + 0x10u));
    regs.set(s0, ::ga2::load<uint64_t>(frame));
    regs.setWord(sp, frame + 0x30u);
    regs.returnFrom(entry + 0xb4u);
    return static_cast<int32_t>(regs.word(v0));
}

// orig zettai 0x26fd68, mugen-1 0x28b968, mugen-2 0x271828, eigou-1 0x2986e8, eigou-2 0x28c9e8; cluster C05797
// Read descriptor zero, initializing the terminal on its first successful open.
int32_t Libc_ReadTerminalDescriptor_C05797(int64_t, ::ga2::gptr<void>, int64_t)
{
    constexpr uint32_t entry = kAddr_Libc_ReadTerminalDescriptor_C05797;
    constexpr uint32_t initialized = kData_Word_2d251c;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x40u;
    regs.setWord(sp, frame);
    ::ga2::store<uint64_t>(frame + 0x20u, regs.get(s2));
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(s1));
    regs.set(s2, regs.get(a2));
    ::ga2::store<uint64_t>(frame + 0x30u, regs.get(ra));
    regs.set(s1, regs.get(a1));
    ::ga2::store<uint64_t>(frame, regs.get(s0));
    bool ready = regs.get(a0) == 0u;
    if (ready)
    {
        regs.setWord(s0, (initialized + 0x8000u) & 0xffff0000u);
        regs.setWord(v0, ::ga2::load<uint32_t>(initialized));
        regs.ctx->branch_pc = entry + 0x28u;
        regs.set(a0, regs.get(s1));
        if (regs.get(v0) == 0u)
        {
            regs.call(entry + 0x30u, kAddr_Libc_InitTerminal_C05835, false);
            Libc_InitTerminal_C05835();
            regs.ctx = ::ga2::g_env.ctx;
            ready = regs.get(v0) != 0u;
            if (ready)
            {
                regs.set(v0, 1u);
                ::ga2::store<uint32_t>(initialized, 1u);
                regs.set(a0, regs.get(s1));
            }
        }
    }
    if (ready)
    {
        regs.set(a1, regs.get(s2));
        regs.call(entry + 0x48u, kAddr_Libc_ReadTerminal_C05834);
        Libc_ReadTerminal_C05834(::ga2::gptr<void>(regs.word(a0)), static_cast<int64_t>(regs.get(a1)));
        regs.ctx = ::ga2::g_env.ctx;
    }
    else
        regs.setWord(v0, 0xffffffffu);
    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x30u));
    regs.set(s2, ::ga2::load<uint64_t>(frame + 0x20u));
    regs.set(s1, ::ga2::load<uint64_t>(frame + 0x10u));
    regs.set(s0, ::ga2::load<uint64_t>(frame));
    regs.setWord(sp, frame + 0x40u);
    regs.returnFrom(entry + 0x6cu);
    return static_cast<int32_t>(regs.word(v0));
}

namespace
{
template <uint32_t Target>
int32_t reentrantTerminalIo(uint32_t entry, auto transfer)
{
    constexpr uint32_t errorWord = kData_Word_4e6600;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x20u;
    regs.setWord(sp, frame);
    regs.setWord(v0, (errorWord + 0x8000u) & 0xffff0000u);
    ::ga2::store<uint64_t>(frame, regs.get(s0));
    regs.set(s0, regs.get(a0));
    ::ga2::store<uint64_t>(frame + 8u, regs.get(s1));
    regs.setWord(s1, errorWord);
    regs.set(a0, regs.get(a1));
    regs.set(a1, regs.get(a2));
    regs.set(a2, regs.get(a3));
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(ra));
    ::ga2::store<uint32_t>(errorWord, 0u);
    const uint64_t epoch = ::ga2::g_env.runtime->eeScheduler().fiberEpoch();
    regs.call(entry + 0x28u, Target);
    transfer(regs);
    regs.resumeCall(entry + 0x30u, epoch);
    regs.set(v1, regs.get(v0));
    regs.setWord(a0, 0xffffffffu);
    if (regs.get(v1) == regs.get(a0))
    {
        regs.setWord(v1, ::ga2::load<uint32_t>(regs.word(s1)));
        if (regs.get(v1) != 0u)
            ::ga2::store<uint32_t>(regs.word(s0), regs.word(v1));
    }
    regs.set(s0, ::ga2::load<uint64_t>(frame));
    regs.set(s1, ::ga2::load<uint64_t>(frame + 8u));
    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x10u));
    regs.setWord(sp, frame + 0x20u);
    regs.returnFrom(entry + 0x58u);
    return static_cast<int32_t>(regs.word(v0));
}
}

// orig zettai 0x26f148, mugen-1 0x28ad50, mugen-2 0x270bf8, eigou-1 0x297ad0, eigou-2 0x28bdc0; cluster C05725
// Clear the shared errno word and copy a nonzero read error into the caller's reentrancy record.
int32_t Libc_ReadReentrant_C05725(::ga2::gptr<void>, int64_t, ::ga2::gptr<void>, int64_t)
{
    return reentrantTerminalIo<kAddr_Libc_ReadTerminalDescriptor_C05797>(kAddr_Libc_ReadReentrant_C05725,
        [](const Registers &regs) {
            Libc_ReadTerminalDescriptor_C05797(static_cast<int64_t>(regs.get(a0)), ::ga2::gptr<void>(regs.word(a1)),
                                              static_cast<int64_t>(regs.get(a2)));
        });
}

// orig zettai 0x268868, mugen-1 0x284470, mugen-2 0x26a318, eigou-1 0x2911f0, eigou-2 0x2854e0; cluster C05664
// FILE read callback. Advance the cached offset on success or invalidate it on failure.
int32_t Libc_StreamRead_C05664(::ga2::gptr<void>, ::ga2::gptr<void>, int64_t)
{
    constexpr uint32_t entry = kAddr_Libc_StreamRead_C05664;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x10u;
    regs.setWord(sp, frame);
    regs.set(a3, regs.get(a2));
    ::ga2::store<uint64_t>(frame, regs.get(s0));
    regs.set(s0, regs.get(a0));
    ::ga2::store<uint64_t>(frame + 8u, regs.get(ra));
    regs.set(a2, regs.get(a1));
    regs.setWord(a0, ::ga2::load<uint32_t>(regs.word(s0) + 0x54u));
    regs.set(a1, static_cast<int64_t>(::ga2::load<int16_t>(regs.word(s0) + 0xeu)));
    regs.call(entry + 0x1cu, kAddr_Libc_ReadReentrant_C05725);
    Libc_ReadReentrant_C05725(::ga2::gptr<void>(regs.word(a0)), static_cast<int64_t>(regs.get(a1)),
                             ::ga2::gptr<void>(regs.word(a2)), static_cast<int64_t>(regs.get(a3)));
    regs.ctx = ::ga2::g_env.ctx;
    regs.setWord(a0, regs.word(v0));
    regs.set(v0, regs.get(a0));
    const uint32_t file = regs.word(s0);
    if (static_cast<int32_t>(regs.word(a0)) < 0)
    {
        regs.set(v1, ::ga2::load<uint16_t>(file + 0xcu) & 0xefffu);
        ::ga2::store<uint16_t>(file + 0xcu, regs.word(v1));
    }
    else
    {
        regs.setWord(v1, ::ga2::load<uint32_t>(file + 0x50u) + regs.word(a0));
        ::ga2::store<uint32_t>(file + 0x50u, regs.word(v1));
    }
    regs.set(s0, ::ga2::load<uint64_t>(frame));
    regs.set(ra, ::ga2::load<uint64_t>(frame + 8u));
    regs.setWord(sp, frame + 0x10u);
    regs.returnFrom(entry + 0x5cu);
    return static_cast<int32_t>(regs.word(v0));
}

// orig zettai 0x26fce8, mugen-1 0x28b8e8, mugen-2 0x2717a8, eigou-1 0x298668, eigou-2 0x28c968; cluster C05796
// Accept output descriptors 1 and 2, sharing the cached terminal initialization with the reader.
int32_t Libc_WriteTerminalDescriptor_C05796(int32_t, ::ga2::gptr<void>, int64_t)
{
    constexpr uint32_t entry = kAddr_Libc_WriteTerminalDescriptor_C05796;
    constexpr uint32_t initialized = kData_Word_2d251c;
    Registers regs;
    const uint32_t frame = regs.word(sp) - 0x40u;
    regs.setWord(sp, frame);
    const uint32_t descriptorIndex = regs.word(a0) - 1u;
    regs.setWord(a0, descriptorIndex);
    ::ga2::store<uint64_t>(frame + 0x20u, regs.get(s2));
    regs.set(a0, descriptorIndex < 2u);
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(s1));
    regs.set(s2, regs.get(a2));
    ::ga2::store<uint64_t>(frame + 0x30u, regs.get(ra));
    regs.set(s1, regs.get(a1));
    ::ga2::store<uint64_t>(frame, regs.get(s0));
    regs.ctx->branch_pc = entry + 0x20u;
    bool ready = regs.get(a0) != 0u;
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    if (ready)
    {
        regs.setWord(s0, (initialized + 0x8000u) & 0xffff0000u);
        regs.setWord(v0, ::ga2::load<uint32_t>(initialized));
        regs.ctx->branch_pc = entry + 0x30u;
        regs.set(a0, regs.get(s1));
        if (regs.get(v0) == 0u)
        {
            const uint64_t epoch = scheduler.fiberEpoch();
            regs.call(entry + 0x38u, kAddr_Libc_InitTerminal_C05835, false);
            Libc_InitTerminal_C05835();
            regs.resumeCall(entry + 0x40u, epoch);
            ready = regs.get(v0) != 0u;
            if (ready)
            {
                regs.set(v0, 1u);
                ::ga2::store<uint32_t>(initialized, 1u);
                regs.set(a0, regs.get(s1));
            }
        }
    }
    if (ready)
    {
        const uint64_t epoch = scheduler.fiberEpoch();
        regs.set(a1, regs.get(s2));
        regs.call(entry + 0x50u, kAddr_Libc_WriteTerminal_C05833);
        Libc_WriteTerminal_C05833(::ga2::gptr<void>(regs.word(a0)), static_cast<int32_t>(regs.word(a1)));
        regs.resumeCall(entry + 0x58u, epoch);
    }
    else
        regs.setWord(v0, 0xffffffffu);
    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x30u));
    regs.set(s2, ::ga2::load<uint64_t>(frame + 0x20u));
    regs.set(s1, ::ga2::load<uint64_t>(frame + 0x10u));
    regs.set(s0, ::ga2::load<uint64_t>(frame));
    regs.setWord(sp, frame + 0x40u);
    regs.returnFrom(entry + 0x74u);
    return static_cast<int32_t>(regs.word(v0));
}

// orig zettai 0x26c3d8, mugen-1 0x287fe0, mugen-2 0x26de88, eigou-1 0x294d60, eigou-2 0x289050; cluster C05693
// Forward the terminal write and publish a nonzero errno on failure.
int32_t Libc_WriteReentrant_C05693(::ga2::gptr<void>, int32_t, ::ga2::gptr<void>, int64_t)
{
    return reentrantTerminalIo<kAddr_Libc_WriteTerminalDescriptor_C05796>(kAddr_Libc_WriteReentrant_C05693,
        [](const Registers &regs) {
            Libc_WriteTerminalDescriptor_C05796(static_cast<int32_t>(regs.word(a0)), ::ga2::gptr<void>(regs.word(a1)),
                                               static_cast<int64_t>(regs.get(a2)));
        });
}

// orig zettai 0x2688d0, mugen-1 0x2844d8, mugen-2 0x26a380, eigou-1 0x291258, eigou-2 0x285548; cluster C05665
// Try the append seek when requested, then invalidate the cached offset and write.
int32_t Libc_StreamWrite_C05665(::ga2::gptr<void>, ::ga2::gptr<void>, int64_t)
{
    constexpr uint32_t entry = kAddr_Libc_StreamWrite_C05665;
    Registers regs;
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const uint32_t frame = regs.word(sp) - 0x20u;
    regs.setWord(sp, frame);
    ::ga2::store<uint64_t>(frame, regs.get(s0));
    regs.set(s0, regs.get(a0));
    ::ga2::store<uint64_t>(frame + 8u, regs.get(s1));
    regs.set(s1, regs.get(a1));
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(s2));
    regs.set(s2, regs.get(a2));
    ::ga2::store<uint64_t>(frame + 0x18u, regs.get(ra));
    const uint32_t file = regs.word(s0);
    regs.set(v0, ::ga2::load<uint16_t>(file + 0xcu) & 0x100u);
    regs.ctx->branch_pc = entry + 0x28u;
    regs.set(a2, 0u);
    if (regs.get(v0) != 0u)
    {
        regs.setWord(a0, ::ga2::load<uint32_t>(file + 0x54u));
        regs.set(a3, 2u);
        regs.set(a1, static_cast<int64_t>(::ga2::load<int16_t>(file + 0xeu)));
        const uint64_t epoch = scheduler.fiberEpoch();
        regs.call(entry + 0x38u, kAddr_Libc_SeekReentrant_C05704);
        Libc_SeekReentrant_C05704(::ga2::gptr<void>(regs.word(a0)), static_cast<int32_t>(regs.word(a1)), 0, 2);
        regs.resumeCall(entry + 0x40u, epoch);
    }
    regs.set(v0, ::ga2::load<uint16_t>(file + 0xcu));
    regs.set(a2, regs.get(s1));
    regs.set(a1, static_cast<int64_t>(::ga2::load<int16_t>(file + 0xeu)));
    regs.set(a3, regs.get(s2));
    regs.set(v0, regs.get(v0) & 0xefffu);
    regs.setWord(a0, ::ga2::load<uint32_t>(file + 0x54u));
    ::ga2::store<uint16_t>(file + 0xcu, regs.word(v0));
    const uint64_t epoch = scheduler.fiberEpoch();
    regs.call(entry + 0x58u, kAddr_Libc_WriteReentrant_C05693);
    Libc_WriteReentrant_C05693(::ga2::gptr<void>(regs.word(a0)), static_cast<int32_t>(regs.word(a1)),
                             ::ga2::gptr<void>(regs.word(a2)), static_cast<int64_t>(regs.get(a3)));
    regs.resumeCall(entry + 0x60u, epoch);
    regs.set(s0, ::ga2::load<uint64_t>(frame));
    regs.setWord(v0, regs.word(v0));
    regs.set(s1, ::ga2::load<uint64_t>(frame + 8u));
    regs.set(s2, ::ga2::load<uint64_t>(frame + 0x10u));
    regs.set(ra, ::ga2::load<uint64_t>(frame + 0x18u));
    regs.setWord(sp, frame + 0x20u);
    regs.returnFrom(entry + 0x78u);
    return static_cast<int32_t>(regs.word(v0));
}

GA2_END_DISC_NS
