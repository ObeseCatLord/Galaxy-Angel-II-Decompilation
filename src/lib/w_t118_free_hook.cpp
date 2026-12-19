// t118, lib: the counted release-or-notify routine at the start of the 368 byte chunk C04406.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00217430, mugen-1 0x00230c60, mugen-2 0x00218ee0, eigou-1 0x0023d960, eigou-2 0x00231cd0; cluster C04406
// Descriptive name (no string, symbol or RTTI evidence). The function database holds the whole 368 bytes as one function; the
// instructions after the first routine's `jr ra` (a getter, two table copies, a table search and an arithmetic routine) are not
// reachable from this entry, and nothing in the function database calls them, so only the first routine is translated.
// It decrements the word kData_Word_2ce410_t118 (stored before the branch) and, when the hook word kData_Word_2ce40c_t118 is
// zero, jumps (j, frame popped, ra reloaded) to Libc_Free with the register a0 passed on whole. A set hook is called with
// jalr (a1 is the hook, a0 passed on untouched, ga2::call claims only a0; frame 0x10 with ra at +0) and its whole v0 is
// returned. Libc_Free reads its argument, sp and ra from the guest context (it ignores its C++ parameter): entered at the
// original's entry the context is left as the J leaves it before that native runs and finishes the return (same hand-over as
// Libc_eh_context_free_C05518); the result is then the v0 it left. A C++ call sets a0 in the context first.
uint64_t Libc_FreeOrCallHook_C04406(uint64_t a0)
{
    constexpr uint32_t entry = kAddr_Libc_FreeOrCallHook_C04406;
    auto *ctx = ::ga2::g_env.ctx;
    const bool guest = ctx && ctx->pc == entry;
    const uint32_t hook = ::ga2::at<uint32_t>(kData_Word_2ce40c_t118);
    ::ga2::at<uint32_t>(kData_Word_2ce410_t118) = ::ga2::at<uint32_t>(kData_Word_2ce410_t118) - 1u;
    if (hook != 0u)
    {
        ::ga2::GuestFrame frame(0x10u);
        ::ga2::store<uint64_t>(frame.addr(), static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[31])));
        return ::ga2::call<uint64_t(uint64_t)>(hook, a0);
    }
    if (guest)
    {
        const uint32_t sp = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29]));
        const uint64_t ra = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[31]));
        const uint32_t frameSp = sp - 0x10u;
        ::ga2::abi::setScalarReg(ctx->r[29], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(frameSp))));
        ::ga2::store<uint64_t>(frameSp, ra); // sd ra,0(sp)
        ::ga2::abi::setScalarReg(ctx->r[31], ::ga2::load<uint64_t>(frameSp)); // ld ra,0(sp)
        ::ga2::abi::setScalarReg(ctx->r[29], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(frameSp + 0x10u)))); // delay slot of the J
        ctx->in_delay_slot = false;
        ctx->branch_pc = entry + 0x2cu; // the J
        ctx->pc = kAddr_Libc_Free;
    }
    else if (ctx)
        ::ga2::abi::setScalarReg(ctx->r[4], a0); // a C++ caller has not set the argument register the callee reads
    Libc_Free(gptr<void>(static_cast<uint32_t>(a0)));
    return ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[2])) : 0u;
}
GA2_END_DISC_NS
