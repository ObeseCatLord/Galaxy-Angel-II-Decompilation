// Wave t95, lib: _mprec_log10 of the program's newlib (SDK symbol database match; C05724).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t95.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x0026f0d8, mugen-1 0x0028ace0, mugen-2 0x00270b88, eigou-1 0x00297a60, eigou-2 0x0028bd50; cluster C05724
// _mprec_log10 (newlib mprec.c, SDK symbol database): 10^digits as a double (in v0). A whole register below 0x18 (signed 64 bit
// compare, so a negative one too) indexes the table of doubles by the low word of digits * 8 (sll, added to the table address as a
// 32 bit value); otherwise 1.0 is multiplied by 10.0 through the soft-float Libgcc_muldf3 for as long as the counter, lowered by a
// 32 bit addiu (sign-extended) each time, is positive.
uint64_t Libc_mprec_log10(int64_t digits)
{
    if (digits < 0x18)
    {
        const uint32_t offset = static_cast<uint32_t>(digits) << 3;
        return ::ga2::at<uint64_t>(kData_Tab_Mprec_Tens + offset);
    }
    uint64_t result = 0x3FF0000000000000ull; // 1.0
    int64_t counter = digits;
    while (counter > 0)
    {
        result = Libgcc_muldf3(result, 0x4024000000000000ull); // 10.0
        counter = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(counter) - 1u));
    }
    return result;
}
GA2_END_DISC_NS
