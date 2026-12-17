// t60, lib: extract_cie_info of the C++ exception frame code (cluster C05566).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t60.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstring>

GA2_BEGIN_DISC_NS
// orig zettai 0x00262658, mugen-1 0x0027e260, mugen-2 0x00264108, eigou-1 0x0028afe0, eigou-2 0x0027f2d0; cluster C05566
// extract_cie_info (SDK symbol database match, libgcc frame code). Reads the CIE at `cie` and fills the record `ci`:
// +0 the augmentation string (cie - word at cie+4 + 0xd), +4 the unaligned word behind an "eh" augmentation's terminator
// (else 0), +8 the unsigned LEB128 that follows (Common_DecodeUleb128 C05552), +0xc the signed one (C05553), +0x10 the
// next byte. Returns the pointer after that byte, plus the unsigned LEB128 and its length-skip when the augmentation
// starts with 'z'. Returns 0 (after the +0 store) when the augmentation is neither "" nor "eh" and does not start with 'z'.
::ga2::gptr<const uint8_t> Libgcc_ExtractCieInfo_C05566(::ga2::gptr<const void> cie, ::ga2::gptr<void> ci)
{
    using ::ga2::field;
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x30u); // the original's frame; the local unsigned LEB128 is at its sp + 0
    const uint32_t local = frame.addr();
    field<uint32_t>(ci, 0u) = cie.addr - field<uint32_t>(cie, 4u) + 0xdu;
    uint32_t aug = field<uint32_t>(ci, 0u);
    if (Libc_strcmp(gptr<const char>(aug), gptr<const char>(kData_Str_CieAugEmpty)) != 0)
    {
        aug = field<uint32_t>(ci, 0u);
        if (Libc_strcmp(gptr<const char>(aug), gptr<const char>(kData_Str_CieAugEh)) != 0)
        {
            aug = field<uint32_t>(ci, 0u);
            if (field<int8_t>(gptr<void>(aug), 0u) != 0x7a)
                return gptr<const uint8_t>(0u);
        }
    }
    const uint32_t length = Libc_strlen(gptr<const char>(field<uint32_t>(ci, 0u)));
    const uint32_t end = field<uint32_t>(ci, 0u) + length;
    uint32_t p = end + 1u;
    if (Libc_strcmp(gptr<const char>(field<uint32_t>(ci, 0u)), gptr<const char>(kData_Str_CieAugEh)) != 0)
    {
        field<uint32_t>(ci, 4u) = 0u;
    }
    else
    {
        uint32_t word;
        std::memcpy(&word, gptr<void>(p).get(), 4); // lwl / lwr
        p = end + 5u;
        field<uint32_t>(ci, 4u) = word;
    }
    uint32_t q = Common_DecodeUleb128(gptr<const uint8_t>(p), gptr<uint32_t>(ci.addr + 8u)).addr;
    q = Common_DecodeSleb128_C05553(gptr<const uint8_t>(q), gptr<uint32_t>(ci.addr + 0xcu)).addr;
    const uint32_t augStart = field<uint32_t>(ci, 0u);
    field<uint32_t>(ci, 0x10u) = field<uint8_t>(gptr<void>(q), 0u);
    const int8_t first = field<int8_t>(gptr<void>(augStart), 0u);
    q += 1u;
    if (first == 0x7a)
    {
        const uint32_t next = Common_DecodeUleb128(gptr<const uint8_t>(q), gptr<uint32_t>(local)).addr;
        q = next + field<uint32_t>(gptr<void>(local), 0u);
    }
    return gptr<const uint8_t>(q);
}
GA2_END_DISC_NS
