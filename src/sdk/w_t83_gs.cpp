// libgs packet setup of wave t83: sceGsSetDefStoreImage (C05124), the sibling of sceGsSetDefTexEnv in w_t21_sce_sif.cpp.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x00248290, mugen-1 0x00261e90, mugen-2 0x00249d40, eigou-1 0x0026ec08, eigou-2 0x00262f00; cluster C05124
// sceGsSetDefStoreImage(sp, sbp, sbw, spsm, x, y, w, h) (SDK symbol match; the eight arguments are all in registers a0..a3,
// t0..t3, the halfwords are the low 16 bits sign-extended) fills the 0x70 byte GS image store packet at sp: a quadword of zeros
// at +0x10 (SQ) which the next two doublewords are read back from and masked (+0x10: (old & ~0x7fff) | 5 | 0x8000, then its
// top four bits cleared and 0x1000000000000000 set; +0x18: (old & ~0xf) | 0xe), the words +4 = 0x06008000, +8 = 0x13000000,
// +0xc = 0x50000006, and the GIF A+D pairs: +0x20 = BITBLTBUF = sbp | sbw << 16 | spsm << 24 (+0x28 = 0x50), +0x30 = TRXPOS =
// x | y << 16 (+0x38 = 0x51), +0x40 = TRXREG = w | h << 32 (+0x48 = 0x52), +0x58 = 0x61 (FINISH register), +0x60 = 1,
// +0x68 = 0x53 (TRXDIR), +0x50 = 0, +0 = 0. The packing is done with 64 bit shifts of sign-extended values (a negative field
// smears its sign upward, as the original's does). Returns 7. SYNC is ignored by the reference.
int32_t sceGsSetDefStoreImage(::ga2::gptr<void> sp, int16_t sbp, int16_t sbw, int16_t spsm, int16_t x, int16_t y, int16_t w, int16_t h)
{
    using ::ga2::field;
    const uint32_t base = sp.addr;
    ::ga2::store128(base + 0x10u, _mm_setzero_si128());
    const int64_t sbwWord = static_cast<int32_t>(static_cast<uint32_t>(static_cast<int32_t>(sbw)) << 16);
    const int64_t yWord = static_cast<int32_t>(static_cast<uint32_t>(static_cast<int32_t>(y)) << 16);
    uint64_t t4 = ::ga2::at<uint64_t>(base + 0x10u);
    uint64_t t5 = ::ga2::at<uint64_t>(base + 0x18u);
    t4 &= 0xFFFFFFFFFFFF8000ull;
    t4 |= 5u;
    t4 |= 0x8000u;
    t4 &= 0x0FFFFFFFFFFFFFFFull;
    t5 &= 0xFFFFFFFFFFFFFFF0ull;
    auto up48 = [](int16_t v) { return static_cast<int64_t>(static_cast<uint64_t>(static_cast<int64_t>(v)) << 48); };
    const int64_t sbpWord = static_cast<int64_t>(sbp);
    const int64_t spsmWord = up48(spsm) >> 24;
    const int64_t hWord = up48(h) >> 16;
    int64_t bitBltBuf = sbwWord | sbpWord;
    bitBltBuf |= spsmWord;
    const int64_t trxPos = yWord | static_cast<int64_t>(x);
    const int64_t trxReg = static_cast<int64_t>(w) | hWord;
    t4 |= static_cast<uint64_t>(0x8000) << 45;
    t5 |= 0xEu;
    field<uint32_t>(sp, 4) = 0x06008000u;
    field<uint64_t>(sp, 0x68) = 0x53u;
    field<uint32_t>(sp, 8) = 0x13000000u;
    field<uint32_t>(sp, 0xC) = 0x50000006u;
    field<uint64_t>(sp, 0x10) = t4;
    field<uint64_t>(sp, 0x18) = t5;
    field<int64_t>(sp, 0x20) = bitBltBuf;
    field<uint64_t>(sp, 0x28) = 0x50u;
    field<int64_t>(sp, 0x30) = trxPos;
    field<uint64_t>(sp, 0x38) = 0x51u;
    field<int64_t>(sp, 0x40) = trxReg;
    field<uint64_t>(sp, 0x48) = 0x52u;
    field<uint64_t>(sp, 0x58) = 0x61u;
    field<uint64_t>(sp, 0x60) = 1u;
    field<uint32_t>(sp, 0) = 0u;
    field<uint64_t>(sp, 0x50) = 0u;
    return 7;
}
GA2_END_DISC_NS
