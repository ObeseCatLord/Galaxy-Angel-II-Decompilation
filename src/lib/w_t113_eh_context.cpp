// Wave t113, lib: __get_eh_context (C05519, SDK symbol database match), a trampoline through a function pointer variable.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t113.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;

// orig zettai 0x0025fe08, mugen-1 0x0027b970, mugen-2 0x002618b8, eigou-1 0x002886f0, eigou-2 0x0027c9e0; cluster C05519
// __get_eh_context (SDK symbol database name): calls the function whose address is stored in the pointer variable
// kData_Ptr_2d1cfc_t113 (the original loads it with lui / lw and does a jalr with nothing in its delay slot, so the argument
// registers pass through untouched; the function takes none) and returns the callee's whole v0. The original saves ra at the
// base of a 0x10-byte frame around the jalr, which the callee sees.
uint64_t __get_eh_context()
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(31))));
    const uint32_t handler = at<uint32_t>(kData_Ptr_2d1cfc_t113);
    return ::ga2::call<uint64_t()>(handler);
}

GA2_END_DISC_NS
