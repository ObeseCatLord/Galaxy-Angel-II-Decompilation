#include "ga2gen.h"

#include "ga2/data_addr_wave_t170.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x225060, mugen-1 0x23eab8, mugen-2 0x226b10, eigou-1 0x24b7b8, eigou-2 0x23fb28; cluster C04608
// When no chain is held (+0x48) and a start was stamped (+0x94 >= 0): reads the state's timer; if GS_CSR reports FINISH
// (bit 1), acknowledges it and stores the ticks since the stamp at +0xb8 into +0xc8. Then SYNC and EI. The name is
// descriptive: no symbol is known.
int32_t Axl_GsFinishHandler_C04608()
{
    const uint32_t state = kData_Obj_Gs_C04608;
    if (at<uint32_t>(state + 0x48u) == 0u && at<int32_t>(state + 0x94u) >= 0)
    {
        const uint64_t now = Timer_ReadTicks(gptr<void>(state + 0x98u));
        const uint64_t csr = ::ga2::load<uint64_t>(0x12001000u);
        if ((csr & 2u) != 0u)
        {
            const uint64_t start = at<uint64_t>(state + 0xb8u);
            ::ga2::store<uint64_t>(0x12001000u, 2u);
            at<uint64_t>(state + 0xc8u) = now - start;
        }
    }
    ::ga2::cop0::ei();
    return 0;
}

GA2_END_DISC_NS
