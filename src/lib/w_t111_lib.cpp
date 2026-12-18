// t111, C library: __get_eh_info (C05520, a call through a stored function pointer).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t111.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x0025fe30, mugen-1 0x0027b998, mugen-2 0x002618e0, eigou-1 0x00288718, eigou-2 0x0027ca08; cluster C05520
// SDK symbol database name __get_eh_info. Calls the function whose address is stored in the word kData_Word_EhInfoFn_t111
// (the original's target is C05522 per Ghidra; it takes no argument, a0 is not set) and returns its v0 plus 8, as a 32-bit
// sign-extended value (ADDIU). The original saves ra at the base of a 0x10-byte frame around the jalr; the callee runs below
// it, so the native lowers sp the same way and stores ra there.
// Indirect call typed `uint32_t()`: no argument registers are claimed (the listing sets none), the result is the 32-bit v0
// the ADDIU narrows.
uint32_t Libc_GetEhInfo_C05520()
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[31])));
    const uint32_t target = ::ga2::at<uint32_t>(kData_Word_EhInfoFn_t111);
    const uint32_t v0 = ::ga2::call<uint32_t()>(target);
    return v0 + 8u;
}

GA2_END_DISC_NS
