#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x25a6f0, mugen-1 0x2742f0, mugen-2 0x25c1a0, eigou-1 0x281070, eigou-2 0x275360; cluster C05369
// mceDecEccAll (SDK symbol database): runs mceDecEcc over size / 128 blocks (rounded toward zero) of 128 data bytes and
// 3 ECC bytes. Stops at the first negative result and returns it (-1 includes a block that was repaired), else 0.
int32_t Sce_mceDecEccAll_C05369(int64_t size, gptr<uint8_t> data, gptr<const uint8_t> ecc)
{
    // slt on the whole register picks size itself or the 32-bit size + 0x7f; sra takes the low word.
    const uint32_t biased = size > -1 ? static_cast<uint32_t>(size) : static_cast<uint32_t>(size) + 0x7fu;
    const int32_t blocks = static_cast<int32_t>(biased) >> 7;
    uint32_t d = data.addr, e = ecc.addr;
    for (int32_t i = 0; i < blocks; ++i)
    {
        const int32_t result = Sce_mceDecEcc_C05368(gptr<uint8_t>(d), gptr<const uint8_t>(e));
        if (result < 0)
            return result;
        d += 0x80u;
        e += 3u;
    }
    return 0;
}

GA2_END_DISC_NS
