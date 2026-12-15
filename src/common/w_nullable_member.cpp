#include "ga2gen.h"

#include "ga2/abi.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x0027e458, mugen-1 0x00299fb8, mugen-2 0x0027ff18, eigou-1 0x002a6d38, eigou-2 0x0029b038; cluster C06092
// The JR delay slot selects zero when the word at +0x1c is zero.
::ga2::gptr<void> Common_OffsetNullableMember_C06092(::ga2::gptr<void> self)
{
    auto &ctx = *::ga2::g_env.ctx;
    const int32_t member = ::ga2::load<int32_t>(self.addr + 0x1cu);
    const uint32_t result = member == 0 ? 0u : static_cast<uint32_t>(member) - 0x1cu;
    ::ga2::abi::setScalarReg(ctx.r[3], static_cast<uint64_t>(static_cast<int64_t>(member)));
    ::ga2::abi::setScalarReg(ctx.r[2], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(result))));
    ctx.branch_pc = kAddr_Common_OffsetNullableMember_C06092 + 8u;
    ctx.pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[31]));
    ctx.in_delay_slot = false;
    return ::ga2::gptr<void>(result);
}

GA2_END_DISC_NS
