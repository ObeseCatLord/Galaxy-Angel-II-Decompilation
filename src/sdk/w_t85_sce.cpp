// SDK-area functions of wave t85: PowerOffCB (C05204, SDK symbol database match) which registers the SIF command 0x80000012
// handler with interrupts disabled, and mceDecEcc (C05368, SDK symbol database match) which checks 128 data bytes against their
// stored ECC and flips the bad bit of the data when it can.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t85.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // C05203, the handler PowerOffCB registers: the function that ends 4 bytes before PowerOffCB (0x54 bytes long, 0x58 before it on
    // every disc: zettai 0x24bd88 / 0x24bde0, mugen-1 0x265988 / 0x2659e0, mugen-2 0x24d838 / 0x24d890, eigou-1 0x272700 /
    // 0x272758, eigou-2 0x2669f8 / 0x266a50). It is recompiled, so only its address is needed.
    constexpr uint32_t kPowerOffHandler = kAddr_PowerOffCB - 0x58u;
}

// orig zettai 0x0024bde0, mugen-1 0x002659e0, mugen-2 0x0024d890, eigou-1 0x00272758, eigou-2 0x00266a50; cluster C05204
// SDK symbol database match PowerOffCB. Sets the word Word_2cfda4 to 1 (in the delay slot of the DIntr call), runs
// sceSifAddCmdHandler(0xffffffff80000012, C05203, 0) with interrupts disabled (EIntr afterwards only when DIntr reported them
// enabled), sets Word_2cfda4 back to 0 and Word_2cfdc8 to 1 and returns 1. The handler address is that of the recompiled C05203.
int32_t PowerOffCB()
{
    at<uint32_t>(kData_Word_2cfda4_t85) = 1u;
    const int32_t enabled = DIntr();
    sceSifAddCmdHandler(static_cast<int64_t>(static_cast<int32_t>(0x80000012u)), kPowerOffHandler, 0u);
    if (enabled != 0)
        (void)EIntr();
    at<uint32_t>(kData_Word_2cfda4_t85) = 0u;
    at<uint32_t>(kData_Word_2cfdc8_t85) = 1u;
    return 1;
}

// orig zettai 0x0025a5d8, mugen-1 0x002741d8, mugen-2 0x0025c088, eigou-1 0x00280f58, eigou-2 0x00275248; cluster C05368
// SDK symbol database match mceDecEcc. The ECC of the 128 data bytes is recomputed (Sce_mceEncEcc_C05367 into a 3 byte local at
// sp + 0) and xored with the three stored bytes: d0, d1, d2. Let n = (d0 & 0xf) ^ (d0 >> 4) (4 bits) and m = d2 ^ d1 (the
// listing's a3):
//   d0 = d1 = d2 = 0                          -> 0 (data intact)
//   d2 != 0 or d1 != 0 or d0 != 0, m == 0x7f and n == 7
//                                             -> data[d2] ^= 1 << (d0 >> 4) (one data bit flipped back), -1
//   otherwise popcount(m) + popcount(n) == 1  -> -2 (the damage is in the stored ECC), else -3 (not correctable).
// The listing keeps the sign-extended 32 bit result; the data pointer is only used as an address.
int32_t Sce_mceDecEcc_C05368(gptr<uint8_t> data, gptr<const uint8_t> ecc)
{
    ::ga2::GuestFrame frame(0x40u);
    const gptr<uint8_t> computed = frame.ptr<uint8_t>();
    Sce_mceEncEcc_C05367(gptr<const uint8_t>(data.addr), computed);
    const uint32_t d0 = static_cast<uint32_t>(field<uint8_t>(ecc, 0)) ^ field<uint8_t>(computed, 0);
    const uint32_t d1 = static_cast<uint32_t>(field<uint8_t>(ecc, 1)) ^ field<uint8_t>(computed, 1);
    const uint32_t d2 = static_cast<uint32_t>(field<uint8_t>(ecc, 2)) ^ field<uint8_t>(computed, 2);
    const uint32_t high = d0 >> 4;
    const uint32_t nibble = (d0 & 0xfu) ^ high;
    uint32_t mix = d2 ^ d1;
    if (d2 == 0u && d1 == 0u && d0 == 0u)
        return 0;
    if (mix == 0x7fu && nibble == 7u)
    {
        field<uint8_t>(data, d2) = static_cast<uint8_t>(field<uint8_t>(data, d2) ^ (1u << (high & 31u)));
        return -1;
    }
    uint32_t ones = 0u;
    for (int bit = 7; bit >= 0; --bit)
    {
        ones += mix & 1u;
        mix >>= 1;
    }
    uint32_t rest = nibble;
    for (uint32_t bit = 0; bit < 4u; ++bit)
    {
        ones += rest & 1u;
        rest >>= 1;
    }
    return (ones ^ 1u) != 0u ? -3 : -2;
}
GA2_END_DISC_NS
