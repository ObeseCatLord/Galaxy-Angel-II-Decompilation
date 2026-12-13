#pragma once
#include "ga2gen.h"
#include <initializer_list>
#include <utility>

GA2_BEGIN_DISC_NS
// The typed caller handles the result. Mirror the other scalar writes and
// final delay-slot branch only on a direct guest entry.
inline void sceneState(uint32_t entry, uint32_t branchOffset,
                       std::initializer_list<std::pair<unsigned, uint64_t>> registers)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != entry)
        return;
    for (const auto &[reg, value] : registers)
        ::ga2::abi::setScalarReg(ctx->r[reg], value);
    ctx->branch_pc = entry + branchOffset;
    ctx->in_delay_slot = false;
}
GA2_END_DISC_NS
