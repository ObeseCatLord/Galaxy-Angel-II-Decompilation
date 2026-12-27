// orig zettai 0x100008, mugen-1 0x100008, mugen-2 0x100008,
// eigou-1 0x100008, eigou-2 0x100008; cluster C00001.
// Process entry, before there is a guest stack. Both optional crt hooks are
// linked to zero on every disc. The game loop does not return to the exit tail.
#include "ga2gen.h"
#include "ga2/ee.h"
#include <cstring>
GA2_BEGIN_DISC_NS
void Common_ProcessEntry_C00001()
{
    constexpr uint32_t begin[] = {0x4e6480u, 0x504000u, 0x4e8100u, 0x512880u, 0x505480u};
    constexpr uint32_t end[] = {0x83991cu, 0x5574dcu, 0x83b5acu, 0x565d7cu, 0x55895cu};
    constexpr uint32_t global[] = {0x4ee3f0u, 0x50bf70u, 0x4f0070u, 0x51a7f0u, 0x50d3f0u};
    constexpr uint32_t args = begin[GA2_DISC] + 0x200u;
    auto &env = ::ga2::g_env;
    auto &ctx = *env.ctx;
    for (unsigned i = 1; i < 32u; ++i)
        if (i != 26u && i != 27u)
            ctx.r[i] = _mm_setzero_si128();
    ctx.hi = ctx.hi1 = ctx.lo = ctx.lo1 = 0;
    ctx.sa = 0;
    for (float &f : ctx.f)
        f = 0.0f;
    ctx.f_acc = 0.0f;
    ctx.fcr31 = 0u;
    std::memset(env.rdram + begin[GA2_DISC], 0, end[GA2_DISC] - begin[GA2_DISC]);
    const auto put = [&](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx.r[reg], value); };
    put(28, global[GA2_DISC]);
    put(4, global[GA2_DISC]);
    put(5, 0x1fe0000u);
    put(6, 0x20000u);
    put(7, args);
    put(8, 0x100250u);
    put(3, 0x3cu);
    ctx.pc = 0x1001ccu;
    env.runtime->handleSyscall(env.rdram, &ctx);
    put(29, static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[2])));
    put(4, end[GA2_DISC]);
    put(5, UINT64_MAX);
    put(3, 0x3du);
    ctx.pc = 0x1001e8u;
    env.runtime->handleSyscall(env.rdram, &ctx);
    const auto jal = [&](uint32_t site, uint32_t target) {
        ctx.branch_pc = site;
        put(31, site + 8u);
        ctx.pc = target;
        ctx.in_delay_slot = false;
    };
    jal(0x1001e8u, kAddr__InitSys);
    _InitSys();
    jal(0x1001f0u, kAddr_FlushCache);
    put(4, 0u);
    (void)FlushCache(0u);
    // The linker left both optional crt hooks unresolved on all five discs.
    constexpr uint32_t initHook = 0u, finiHook = 0u;
    put(16, initHook);
    if (initHook != 0u)
        ::ga2::call<void()>(initHook);
    put(4, finiHook);
    if (finiHook != 0u)
        (void)Libc_atexit(finiHook);
    ::ga2::cop0::ei();
    const auto argc = ::ga2::load<int32_t>(args);
    put(4, static_cast<uint64_t>(static_cast<int64_t>(argc)));
    put(5, args + 4u);
    jal(0x100238u, 0x100258u);
    Common_RunGame_C00003(argc, ::ga2::gptr<void>(args + 4u));
    // Preserve the crt tail transfer if the game's entry ever returns.
    const uint64_t status = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[2]));
    put(4, status);
    ctx.branch_pc = 0x100240u;
    ctx.pc = kAddr_Libc_exit_C05617;
    ctx.in_delay_slot = false;
    Libc_exit_C05617(status);
}
GA2_END_DISC_NS
