// t128, lib: __eh_free (SDK symbol database), the release routine of the exception-handling context allocator of libgcc's
// eh support (next to __get_eh_context, C05519, w_t113_eh_context.cpp, and eh_context_free, C05518, w_t99_eh_free.cpp).
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "common/w_t115_vcall.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
}

// orig zettai 0x002602b0, mugen-1 0x0027be18, mugen-2 0x00261d60, eigou-1 0x00288b98, eigou-2 0x0027ce88; cluster C05526
// __eh_free (SDK symbol database name): `payload` (a0 whole register; only its low word is used by the arithmetic) is a pointer
// into the context block returned by __get_eh_context (a2, whole register, used as a base: low word). The distance
// d = payload - context (32 bit) minus 0x10 must be below 0xC0 (unsigned), otherwise the block was not inside the context and the
// routine tail-calls Libc_Free with the payload (the frame is popped first, then J). Inside, the slot number is
// (d - 0x10) >> 4 (the original's `movn` that would use d - 1 for a negative value never fires: the value is below 0xC0
// unsigned, so never negative as a signed word) and the bit of that number in the bitmap word at context + 0xD0 is toggled; the
// toggle carries upward: every set bit above it (checked by the shifting mask) is toggled and the carry goes on until a clear bit
// ends it. The word is stored back. v0 is 0 at the return. Frame 0x10: s0 +0, ra +8, saved before __get_eh_context is called.
// Libc_Free reads its argument, sp and ra from the guest context (it ignores its C++ parameter): a0 is set to the payload and,
// entered at the original's entry, the context is left as the J leaves it (sp and ra of the caller, branch_pc at the J) before that
// native runs and finishes the return; the same hand-over as Libc_eh_context_free_C05518.
void __eh_free(uint64_t payload)
{
    constexpr uint32_t entry = kAddr___eh_free;
    auto *ctx = ::ga2::g_env.ctx;
    const bool guest = ctx && ctx->pc == entry;
    const uint64_t entrySp = static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(29u)));
    const uint64_t entryRa = static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(31u)));
    uint32_t context = 0u;
    uint32_t difference = 0u;
    uint32_t offset = 0u;
    {
        ::ga2::GuestFrame frame(0x10u);
        t115::spill(frame, 0x00u, 16u);
        t115::spill(frame, 0x08u, 31u);
        const uint64_t block = __get_eh_context();
        context = static_cast<uint32_t>(block);
        difference = static_cast<uint32_t>(payload) - context; // subu
        offset = difference - 0x10u;                           // addiu a1
    }
    if (offset >= 0xC0u)
    {
        if (ctx)
        {
            ::ga2::abi::setScalarReg(ctx->r[4], payload); // a0 = s0 (the delay slot of the BEQZ)
            if (guest)
            {
                ::ga2::abi::setScalarReg(ctx->r[29], entrySp);
                ::ga2::abi::setScalarReg(ctx->r[31], entryRa);
                ctx->in_delay_slot = false;
                ctx->branch_pc = entry + 0x88u; // the J
                ctx->pc = kAddr_Libc_Free;
            }
        }
        Libc_Free(::ga2::gptr<void>(static_cast<uint32_t>(payload)));
        return;
    }
    uint32_t slot = offset;
    if (static_cast<int32_t>(slot) < 0) // movn: never taken here (slot < 0xC0)
        slot = difference - 1u;
    uint32_t bit = 1u << ((static_cast<int32_t>(slot) >> 4) & 31);
    uint32_t word = ::ga2::at<uint32_t>(context + 0xD0u) ^ bit;
    for (;;)
    {
        bit <<= 1;
        if ((word & bit) == 0u)
            break;
        word ^= bit;
    }
    ::ga2::at<uint32_t>(context + 0xD0u) = word;
    if (guest)
    {
        ctx->in_delay_slot = false;
        ctx->branch_pc = entry + 0x78u; // the JR
    }
}
GA2_END_DISC_NS
