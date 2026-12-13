#pragma once
// EE machine state outside the GPRs and FPU, as the recompiled code has it (the reference: the recompiler's COP0
// translator and ps2_runtime_macros.h). Native functions reach it through the context of the call being served
// (ga2::g_env.ctx), so a native function that uses these behaves exactly as its original on the same thread state;
// the lockstep harness compares this state after every sample (COP0 and VU0 registers).
//
//   COP0      MFC0 reads a register (the GPR gets it sign-extended); DI/EI clear/set Status.EIE (bit 16); MTC0 writes
//             with the translator's masks. Nothing else happens: the reference delivers interrupts by its scheduler,
//             not by Status, and SYNC/SYNC.L/SYNC.P are no-ops.
//   128 bit   LQ/SQ/LQC2/SQC2 ignore the low four address bits; a special address (scratchpad, hardware) goes through
//             the runtime's 128-bit slow path, one access (one logged effect), as READ128/WRITE128 do.
#include "ga2/guest.h"

#include <cstdint>
#include <cstring>

namespace ga2
{
    namespace cop0
    {
        inline R5900Context &context() { return *g_env.ctx; }

        // MFC0 rt, <reg>: the 32-bit register (the caller sign-extends it into the GPR, as SET_GPR_S32 does)
        inline uint32_t status() { return context().cop0_status; }
        inline uint32_t count() { return context().cop0_count; }
        inline uint32_t tagLo() { return context().cop0_taglo; }
        inline uint32_t compare() { return context().cop0_compare; }
        inline uint32_t cause() { return context().cop0_cause; }
        inline uint32_t epc() { return context().cop0_epc; }
        inline uint32_t prid() { return context().cop0_prid; }
        inline uint32_t config() { return context().cop0_config; }

        // Status.EIE: the bit DI clears and EI sets
        constexpr uint32_t kStatusEie = 0x00010000u;

        // DI / EI
        inline void di() { context().cop0_status &= ~kStatusEie; }
        inline void ei() { context().cop0_status |= kStatusEie; }

        // MTC0 rt, <reg> (the translator's write masks)
        inline void setStatus(uint32_t v) { context().cop0_status = v & 0xFF57FFFFu; }
        inline void setCount(uint32_t v) { context().cop0_count = v; }
        inline void setCompare(uint32_t v)
        {
            context().cop0_compare = v;
            context().cop0_cause &= ~0x8000u;
        }
        inline void setEpc(uint32_t v) { context().cop0_epc = v; }

        // SYNC, SYNC.L, SYNC.P: ordering points only; the reference does nothing.
        inline void sync() {}
    } // namespace cop0

    // LQ / LQC2: 16 bytes from address & ~15.
    inline __m128i load128(uint32_t address)
    {
        address &= ~15u;
        if (needsSlowPath(address)) [[unlikely]]
            return g_env.runtime->Load128(g_env.rdram, g_env.ctx, address);
        __m128i v;
        std::memcpy(&v, hostAddress(address), 16);
        return v;
    }
    // SQ / SQC2: 16 bytes to address & ~15.
    inline void store128(uint32_t address, __m128i value)
    {
        address &= ~15u;
        if (needsSlowPath(address)) [[unlikely]]
        {
            g_env.runtime->Store128(g_env.rdram, g_env.ctx, address, value);
            return;
        }
        std::memcpy(hostAddress(address), &value, 16);
    }

    // The full 128-bit GPR of the call being served (LQ/SQ/QMTC2/QMFC2 move all of it; a 32/64-bit write such as
    // MFC1 or LUI leaves the upper 64 bits as they were).
    inline __m128i gpr128(unsigned reg) { return reg == 0u ? _mm_setzero_si128() : g_env.ctx->r[reg]; }
    // Leaves a GPR as the original leaves it when a later callee reads it (e.g. t0 after QMFC2 in the Axl VU0 trig bodies,
    // which the next trig call folds into vf6's upper lanes); never for $zero.
    inline void setGpr128(unsigned reg, __m128i value)
    {
        if (reg != 0u)
            g_env.ctx->r[reg] = value;
    }
} // namespace ga2
