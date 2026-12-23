#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x001676e0, mugen-1 0x001720a0, mugen-2 0x00169180, eigou-1 0x00175d70, eigou-2 0x00172bc0; cluster C01782
// CLODModel virtual slot 5 loads its child at +4 in the selector JAL delay slot.
uint32_t CLODModel_vfn_5(::ga2::gptr<void> self, int32_t index)
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_CLODModel_vfn_5;
    const auto word = [](uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); };
    // The index travels to the callee in a1. A call from C++ (C02330, C02343) does not load the register, so it is done here.
    if (static_cast<int32_t>(_mm_cvtsi128_si64(ctx->r[5])) != index)
        ::ga2::abi::setScalarReg(ctx->r[5], word(static_cast<uint32_t>(index)));
    uint32_t frame = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29])) - 0x10u;
    ::ga2::abi::setScalarReg(ctx->r[29], word(frame));
    ::ga2::store<uint64_t>(frame, static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[31])));
    ::ga2::abi::setScalarReg(ctx->r[31], entry + 0x10u);
    const uint32_t child = ::ga2::load<uint32_t>(self.addr + 4u);
    ::ga2::abi::setScalarReg(ctx->r[4], word(child));
    ctx->branch_pc = entry + 8u;
    ctx->pc = kAddr_Common_SelectEntryByIndex;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);

    ctx = ::ga2::g_env.ctx;
    const uint32_t currentChild = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[4]));
    const int32_t currentIndex = static_cast<int32_t>(_mm_cvtsi128_si64(ctx->r[5]));
    const uint32_t result = Common_SelectEntryByIndex(::ga2::gptr<void>(currentChild), currentIndex);
    frame = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29]));
    const uint64_t returnRa = ::ga2::load<uint64_t>(frame);
    ::ga2::abi::setScalarReg(ctx->r[31], returnRa);
    ::ga2::abi::setScalarReg(ctx->r[29], word(frame + 0x10u));
    ctx->branch_pc = entry + 0x14u;
    ctx->pc = static_cast<uint32_t>(returnRa);
    ctx->in_delay_slot = false;
    return result;
}

GA2_END_DISC_NS
