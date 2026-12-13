#include "ga2gen.h"

GA2_BEGIN_DISC_NS
namespace
{
    uint32_t executeLeaf(R5900Context &ctx, uint32_t pc, uint32_t ordinal)
    {
        ::ga2::abi::setScalarReg(ctx.r[3], ordinal);
        ctx.pc = pc + 8u; // The generated SYSCALL presents its JR continuation.
        auto &env = ::ga2::g_env;
        env.runtime->handleSyscall(env.rdram, &ctx);
        ctx.pc = static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[31]));
        return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[2]));
    }
}

// orig zettai 0x00278e88, mugen-1 0x00294a88, mugen-2 0x0027a948, eigou-1 0x002a1808, eigou-2 0x00295b08; cluster C05965
uint32_t FindAddress(uint64_t start, uint64_t end, uint64_t target)
{
    auto &ctx = *::ga2::g_env.ctx;
    if (ctx.pc != kAddr_FindAddress)
    {
        ::ga2::abi::setScalarReg(ctx.r[4], start);
        ::ga2::abi::setScalarReg(ctx.r[5], end);
        ::ga2::abi::setScalarReg(ctx.r[6], target);
    }
    return executeLeaf(ctx, kAddr_FindAddress, 0x83u);
}

// orig zettai 0x00278fd0, mugen-1 0x00294bd0, mugen-2 0x0027aa90, eigou-1 0x002a1950, eigou-2 0x00295c50; cluster C05968
int32_t SetSyscall(uint64_t ordinal, uint64_t handler)
{
    auto &ctx = *::ga2::g_env.ctx;
    if (ctx.pc != kAddr_SetSyscall)
    {
        ::ga2::abi::setScalarReg(ctx.r[4], ordinal);
        ::ga2::abi::setScalarReg(ctx.r[5], handler);
    }
    return static_cast<int32_t>(executeLeaf(ctx, kAddr_SetSyscall, 0x74u));
}

GA2_END_DISC_NS
