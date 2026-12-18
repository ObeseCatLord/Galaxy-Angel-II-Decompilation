// SDK routine of wave t82: the memory card ECC encoder of libmc (symbol mceEncEcc of the SDK database).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t82.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x0025a558, mugen-1 0x00274158, mugen-2 0x0025c008, eigou-1 0x00280ed8, eigou-2 0x002751c8; cluster C05367
// SDK symbol match mceEncEcc: the three ECC bytes of the 128 data bytes at data. For every byte value b of the data the table
// entry e = table[b] is looked at: the first ECC accumulator takes e (always), and when bit 7 of e is set the index i of the
// byte is xored into the third accumulator and its complement into the second. ecc[0] = ~a & 0x77, ecc[1] = ~b & 0x7f,
// ecc[2] = ~c & 0x7f (stored in the order +2, +0, +1).
void Sce_mceEncEcc_C05367(gptr<const uint8_t> data, gptr<uint8_t> ecc)
{
    uint32_t t0 = 0u, t1 = 0u, t2 = 0u;
    for (uint32_t i = 0; i != 0x80u; ++i)
    {
        const uint32_t entry = at<uint8_t>(kData_Table_C05367_t82 + field<uint8_t>(data, i));
        t0 ^= entry;
        if ((entry & 0x80u) != 0u)
        {
            t2 ^= i;
            t1 ^= ~i;
        }
    }
    field<uint8_t>(ecc, 2) = static_cast<uint8_t>(~t2 & 0x7Fu);
    field<uint8_t>(ecc, 0) = static_cast<uint8_t>(~t0 & 0x77u);
    field<uint8_t>(ecc, 1) = static_cast<uint8_t>(~t1 & 0x7Fu);
}
GA2_END_DISC_NS
