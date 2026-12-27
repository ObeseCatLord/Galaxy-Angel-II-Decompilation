#include "ga2gen.h"
#include "ga2/data_addr_wave_t111.h"
#include "runtime/ee_scheduler.h"
#include <cstring>
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
constexpr uint32_t sjEntry774[] = {0x260368u, 0x27bed0u, 0x261e18u, 0x288c50u, 0x27cf40u};
void sjRegister774(unsigned reg, uint32_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg],
                             static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
}
// These frames never return. The landing pad supplies its own SP and FP.
uint32_t sjSave774(bool pop)
{
    auto &ctx = *::ga2::g_env.ctx;
    const auto sp = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29])) - 0x750u;
    sjRegister774(29, sp);
    for (unsigned i = 0; i < 8; ++i)
        std::memcpy(::ga2::g_env.rdram + sp + 0x650u + 16u * i, &ctx.r[16 + i], 16);
    std::memcpy(::ga2::g_env.rdram + sp + 0x6d0u, &ctx.r[30], 16);
    store<uint64_t>(sp + 0x6e0u, static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[31])));
    for (unsigned i = 20; i <= 31; ++i)
        store<float>(sp + 0x6e8u + 8u * (i - 20u), ctx.f[i]);
    if (!pop)
        sjRegister774(30, sp);
    return sp;
}
void sjCleanup774(uint32_t sp, uint32_t slot, uint32_t record, uint32_t resume)
{
    const uint32_t chain = record + 4u;
    if (!load<uint32_t>(chain))
        return;
    store<uint32_t>(sp, record);
    store<uint32_t>(sp + 4u, 0u);
    store<uint32_t>(sp + 8u, sp);
    store<uint32_t>(sp + 12u, resume);
    store<uint32_t>(sp + 16u, sp);
    store<uint32_t>(slot, sp);
    while (const uint32_t item = load<uint32_t>(chain))
    {
        const auto arg = load<uint32_t>(item + 8u);
        store<uint32_t>(chain, load<uint32_t>(item));
        ::ga2::call<void(gptr<void>, uint32_t)>(load<uint32_t>(item + 4u), gptr<void>(arg), 2u);
    }
    store<uint32_t>(slot, load<uint32_t>(sp));
}
} // namespace
// orig zettai 0x260368, mugen-1 0x27bed0, mugen-2 0x261e18, eigou-1 0x288c50, eigou-2 0x27cf40; cluster C05528
void Libc_SjThrow_C05528()
{
    constexpr auto entry = sjEntry774[GA2_DISC];
    const auto sp = sjSave774(false);
    const auto eh = ::ga2::call<uint32_t()>(load<uint32_t>(kData_Word_EhInfoFn_t111));
    const auto slot = eh + 4u;
    const auto record = load<uint32_t>(slot);
    store<uint32_t>(sp + 0x640u, eh);
    store<uint32_t>(sp + 0x644u, slot);
    store<uint32_t>(sp + 0x648u, record + 4u);
    sjCleanup774(sp, slot, record, entry + 0xb0u);
    if (!load<uint32_t>(eh + 8u))
        Libc_CallTerminateHandler_C05515();
    const auto landing = load<uint32_t>(slot);
    const auto previous = load<uint32_t>(landing);
    if (!previous)
        Libc_CallTerminateHandler_C05515();
    sjRegister774(2, landing + 8u);
    sjRegister774(4, slot);
    sjRegister774(6, eh);
    sjRegister774(29, load<uint32_t>(landing + 16u));
    store<uint32_t>(slot, previous);
    const auto target = load<uint32_t>(landing + 12u);
    sjRegister774(3, target);
    sjRegister774(30, load<uint32_t>(landing + 8u));
    auto &ctx = *::ga2::g_env.ctx;
    ctx.branch_pc = entry + 0x158u;
    ctx.pc = target;
    ctx.in_delay_slot = false;
    // A throw from a cleanup returns to one of the local setjmp landing pads.
    // Both set v0 to one and branch to terminate instead of resuming the chain.
    if (target == entry + 0xb0u || target == entry + 0x210u)
    {
        sjRegister774(2, 1u);
        Libc_CallTerminateHandler_C05515();
    }
    throw EeDispatcherTransfer{};
}
// orig zettai 0x2604c8, mugen-1 0x27c030, mugen-2 0x261f78, eigou-1 0x288db0, eigou-2 0x27d0a0; cluster C05529
void Libc_SjPopAndThrow_C05529()
{
    constexpr auto entry = sjEntry774[GA2_DISC] + 0x160u;
    const auto sp = sjSave774(true);
    const auto slot = ::ga2::call<uint32_t()>(load<uint32_t>(kData_Word_EhInfoFn_t111)) + 4u;
    const auto record = load<uint32_t>(slot);
    store<uint32_t>(sp + 0x640u, slot);
    store<uint32_t>(sp + 0x644u, record + 4u);
    sjCleanup774(sp, slot, record, entry + 0xb0u);
    store<uint32_t>(slot, load<uint32_t>(load<uint32_t>(slot)));
    sjRegister774(31, entry + 0x128u);
    Libc_SjThrow_C05528();
}
GA2_END_DISC_NS
