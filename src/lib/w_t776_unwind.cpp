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
// Both libgcc entries build a register image for the unwinder. The rethrow
// frame also retains its caller's exception-table cursor.
template <bool Again> void unwind776(uint32_t cursor)
{
    constexpr uint32_t entries[] = {0x260d98u, 0x27c900u, 0x262848u, 0x289680u, 0x27d970u};
    constexpr auto entry = entries[GA2_DISC] + (Again ? 0x150u : 0u);
    constexpr uint32_t bytes = Again ? 0x5a0u : 0x590u, save = bytes - 0x100u, ra = save + 0x90u;
    constexpr auto site = entry + (Again ? 0x98u : 0x88u);
    constexpr auto landing = site + 0x20u;
    auto &ctx = *::ga2::g_env.ctx;
    const auto put = [&](unsigned reg, uint32_t value) {
        ::ga2::abi::setScalarReg(ctx.r[reg], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    };
    const auto original = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29]));
    const auto sp = original - bytes;
    put(29, sp);
    for (unsigned i = 0; i < 9u; ++i)
        std::memcpy(::ga2::g_env.rdram + sp + save + 16u * i, &ctx.r[i == 8u ? 30u : 16u + i], 16);
    store<uint64_t>(sp + ra, static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[31])));
    for (unsigned i = 20; i <= 31; ++i)
        store<float>(sp + ra + 8u * (i - 19u), ctx.f[i]);
    put(30, sp);
    if (Again)
        store<uint32_t>(sp + 0x488u, cursor);
    const auto eh = ::ga2::call<uint32_t()>(load<uint32_t>(kData_Word_EhInfoFn_t111));
    const auto infoSlot = sp + (Again ? 0x48cu : 0x488u);
    store<uint32_t>(infoSlot + 4u, sp);
    store<uint32_t>(infoSlot, eh);
    if (!load<uint32_t>(eh + 8u))
        Libc_CallTerminateHandler_C05515();
    if (Again)
        store<uint32_t>(eh + 12u, load<uint32_t>(sp + 0x488u));
    const auto state = __frame_state_for(site, gptr<void>(sp));
    store<uint32_t>(infoSlot + 4u, state.addr);
    if (!state.addr)
        Libc_CallTerminateHandler_C05515();
    store<uint32_t>(state.addr, original);
    const auto pc = load<uint32_t>(sp + ra) - 1u;
    const auto target =
        throw_helper(gptr<void>(eh), static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(pc))), state,
                     gptr<uint64_t>(sp + 0x480u));
    const auto shift = load<uint32_t>(sp + 0x480u);
    store<uint32_t>(sp + ra, landing);
    for (unsigned i = 0; i < 9u; ++i)
        std::memcpy(&ctx.r[i == 8u ? 30u : 16u + i], ::ga2::g_env.rdram + sp + save + 16u * i, 16);
    for (unsigned i = 20; i <= 31; ++i)
        ctx.f[i] = load<float>(sp + ra + 8u * (i - 19u));
    ::ga2::abi::setScalarReg(ctx.r[31], load<uint64_t>(sp + ra));
    put(2, load<uint32_t>(infoSlot));
    put(3, shift);
    put(4, target);
    put(5, landing);
    put(29, original + shift);
    ctx.pc = target;
    ctx.branch_pc = landing;
    ctx.in_delay_slot = false;
    throw EeDispatcherTransfer{};
}
} // namespace
// orig zettai 0x260d98, mugen-1 0x27c900, mugen-2 0x262848, eigou-1 0x289680, eigou-2 0x27d970; cluster C05539
void Libc_Throw_C05539()
{
    unwind776<false>(0u);
}
// orig zettai 0x260ee8, mugen-1 0x27ca50, mugen-2 0x262998, eigou-1 0x2897d0, eigou-2 0x27dac0; cluster C05540
void Libc_Rethrow_C05540(uint32_t cursor)
{
    unwind776<true>(cursor);
}
GA2_END_DISC_NS
