#include "ga2gen.h"

#include "ga2/ee.h"
#include "ps2_runtime.h"

#include "w_terminal_addresses.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x270db8, mugen-1 0x28c9b8, mugen-2 0x272878, eigou-1 0x299738, eigou-2 0x28da38; cluster C05834
// Read bytes from the terminal ring until the limit, CR or LF.
int32_t Libc_ReadTerminal_C05834(::ga2::gptr<void>, int64_t)
{
    constexpr uint32_t entry = kAddr_Libc_ReadTerminal_C05834;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, sp = 29u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto word = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
    const auto put = [&](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
    const auto putWord = [&](unsigned reg, uint32_t value) {
        put(reg, static_cast<int64_t>(static_cast<int32_t>(value)));
    };
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const auto checkpoint = [&](uint32_t next, uint32_t cycles) {
        const uint64_t epoch = scheduler.fiberEpoch();
        ctx->pc = next;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(cycles);
        ctx = ::ga2::g_env.ctx;
        return scheduler.fiberEpoch() != epoch;
    };
    const auto dispatchFragment = [&](uint32_t offset) {
        ctx->pc = entry + offset;
        if (!scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        ctx = ::ga2::g_env.ctx;
    };
    const auto ring = [&] { return ::ga2::load<uint32_t>(kTerminalControl + 0x18u); };

    const uint32_t frame = word(sp) - 0x60u;
    putWord(sp, frame);
    for (unsigned reg = s0; reg <= s4; ++reg)
        ::ga2::store<uint64_t>(frame + (reg - s0) * 0x10u, get(reg));
    ::ga2::store<uint64_t>(frame + 0x50u, get(ra));
    put(v1, 0u);
    put(s4, get(a0));
    put(s2, get(a1));
    ctx->branch_pc = entry + 0x24u;

    const bool wantsBytes = static_cast<int64_t>(get(s2)) > 0;
    if (wantsBytes)
    {
        putWord(s3, kTerminalControlUpper);
        putWord(v0, kTerminalControlUpper);
        bool inResumeFragments = false;
        for (;;)
        {
            putWord(s1, word(v1) + 1u);
            putWord(a0, ring());
            putWord(s0, word(s4) + word(v1));
            if (inResumeFragments)
                dispatchFragment(0x48u);
            for (;;)
            {
                putWord(v0, ::ga2::load<uint32_t>(word(a0) + 4u));
                if (get(v0))
                    break;
                // A parked back edge resumes the generated split loop.
                inResumeFragments |= checkpoint(entry + 0x48u, 32u);
            }

            putWord(a1, kTerminalControl);
            putWord(v0, ring());
            putWord(v1, ::ga2::load<uint32_t>(word(v0) + 8u));
            put(a0, ::ga2::load<uint8_t>(word(v1)));
            ::ga2::store<uint8_t>(word(s0), word(a0));
            putWord(a0, ring());
            putWord(ra, entry + 0x80u);
            ctx->branch_pc = entry + 0x78u;
            const bool parkedAtPop = checkpoint(kAddr_Libc_AdvanceIoRingRead_C05831, 8u);
            Libc_AdvanceIoRingRead_C05831(::ga2::gptr<void>(word(a0)));
            ctx = ::ga2::g_env.ctx;
            if (parkedAtPop)
            {
                dispatchFragment(0x80u);
                inResumeFragments = false;
            }

            const uint8_t byte = ::ga2::load<uint8_t>(word(s0));
            put(v1, byte == '\n' ? byte : get(s1));
            put(v0, 13u);
            ctx->branch_pc = entry + (byte == '\n' ? 0x88u : 0x90u);
            if (byte == '\n' || byte == '\r')
            {
                if (inResumeFragments)
                    dispatchFragment(0x98u);
                put(v0, get(s1));
                ctx->branch_pc = entry + 0x98u;
                if (inResumeFragments)
                    dispatchFragment(0xb0u);
                break;
            }

            if (inResumeFragments)
                dispatchFragment(0xa0u);
            const bool more = static_cast<int64_t>(get(s1)) < static_cast<int64_t>(get(s2));
            putWord(v0, kTerminalControlUpper);
            ctx->branch_pc = entry + 0xa4u;
            if (!more)
            {
                if (inResumeFragments)
                    dispatchFragment(0xacu);
                put(v0, get(v1));
                if (inResumeFragments)
                    dispatchFragment(0xb0u);
                break;
            }
            if (inResumeFragments)
                dispatchFragment(0x38u);
            else
                inResumeFragments = checkpoint(entry + 0x38u, 32u);
        }
    }
    else
        put(v0, 0u);
    for (unsigned reg = s0; reg <= s4; ++reg)
        put(reg, ::ga2::load<uint64_t>(frame + (reg - s0) * 0x10u));
    put(ra, ::ga2::load<uint64_t>(frame + 0x50u));
    putWord(sp, frame + 0x60u);
    ctx->pc = word(ra);
    ctx->branch_pc = entry + 0xc8u;
    ctx->in_delay_slot = false;
    return static_cast<int32_t>(word(v0));
}

GA2_END_DISC_NS
