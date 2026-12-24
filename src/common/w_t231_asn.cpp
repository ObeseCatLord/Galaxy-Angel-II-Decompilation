// t231, common: allocation of an ASN script VM's working block (zettai and mugen-2 only). Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x2203f0, mugen-2 0x221ea0; cluster C07245
// Allocates one block for `codeBytes` bytes, `slots` words and a bitmap of `bits` bits (rounded up to words, the division
// rounding toward zero) and initialises the VM with its three parts. Returns 1 and sets self +0; 0 when the allocation or the
// initialisation fails (the block is then freed). Frame 0x40: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, s5 +0x28, s6 +0x30,
// ra +0x38.
uint32_t Asn_CreateVm_C07245(::ga2::gptr<void> self, uint32_t codeBytes, uint32_t slots, uint32_t bits, uint32_t unk_t0)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x38u, w114::kRa);
    const int32_t rounded = static_cast<int32_t>(bits + 0x1fu);
    const int32_t words = rounded < 0 ? static_cast<int32_t>(bits + 0x3eu) : rounded;
    const uint32_t bitmapBytes = static_cast<uint32_t>(words >> 5) << 2;
    const uint32_t slotBytes = slots << 2;
    const uint32_t total = codeBytes + slotBytes + bitmapBytes;
    ::ga2::store<uint32_t>(self.addr + 4u, 0u);
    ::ga2::store<uint32_t>(self.addr + 0x68u, 0u);
    const uint32_t block = C04484(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(total)))).addr;
    if (block == 0u)
        return 0u;
    const uint32_t second = block + codeBytes;
    if (Asn_InitVm_C04500(self, codeBytes, slots, bits, block, second, second + slotBytes, unk_t0) != 0u)
    {
        ::ga2::store<uint32_t>(self.addr, 1u);
        return 1u;
    }
    (void)Asn_FreeBlock_C04487(::ga2::gptr<void>(block));
    return 0u;
}
#endif
GA2_END_DISC_NS
