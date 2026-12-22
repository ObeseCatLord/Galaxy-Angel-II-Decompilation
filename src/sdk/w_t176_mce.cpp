#include "ga2gen.h"

#include "ga2/data_addr_wave_t176.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x25a778, mugen-1 0x274378, mugen-2 0x25c228, eigou-1 0x2810f8, eigou-2 0x2753e8; cluster C05370
// mceExtractSliceData(slice) (SDK symbol match). slice: +8 bytes per slice, +0xc bytes to deliver, +0x10 slice count, +0x14
// bytes per source block. Gathers the source blocks 1 .. count-1 (0x100 apart) into one buffer, then per slice corrects it
// with its ECC (behind the data) and copies min(left, +8) bytes to the running destination, through the cached and the
// uncached view; returns the first non-zero ECC result, else 0.
int32_t mceExtractSliceData(::ga2::gptr<void> slice)
{
    using ::ga2::field;
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x70u);
    uint32_t to = kData_Obj_MceSliceBuffer_t176;
    for (int32_t i = 1; i < field<int32_t>(slice, 0x10u);)
    {
        const uint32_t from = kData_Obj_MceSliceSource_t176 + (static_cast<uint32_t>(i) << 8);
        (void)Libc_memcpy(gptr<void>(to), gptr<const void>(from), field<uint32_t>(slice, 0x14u));
        ++i;
        to += field<uint32_t>(slice, 0x14u);
    }

    int32_t left = field<int32_t>(slice, 0xcu);
    uint32_t data = kData_Obj_MceSliceBuffer_t176;
    if (left > 0)
    {
        int32_t bytes = field<int32_t>(slice, 0x8u);
        do
        {
            const int32_t status = Sce_mceDecEccAll_C05369(bytes, gptr<uint8_t>(data),
                                                           gptr<const uint8_t>(data + static_cast<uint32_t>(bytes)));
            if (status != 0)
                return status;
            int32_t n = field<int32_t>(slice, 0x8u);
            const uint32_t destination = ::ga2::load<uint32_t>(kData_Word_MceSliceDestination_t176);
            if (left < n)
                n = left;
            left = static_cast<int32_t>(static_cast<uint32_t>(left) - static_cast<uint32_t>(n));
            (void)Libc_memcpy(gptr<void>(destination), gptr<const void>(data), static_cast<uint32_t>(n));
            const uint32_t uncached = ::ga2::load<uint32_t>(kData_Word_MceSliceDestination_t176) | 0x20000000u;
            (void)Libc_memcpy(gptr<void>(uncached), gptr<const void>(data), static_cast<uint32_t>(n));
            bytes = field<int32_t>(slice, 0x8u);
            const uint32_t advanced = ::ga2::load<uint32_t>(kData_Word_MceSliceDestination_t176) + static_cast<uint32_t>(n);
            // the ECC is bytes / 32 (rounded toward zero) long
            const int32_t rounded = bytes >= 0 ? bytes : static_cast<int32_t>(static_cast<uint32_t>(bytes) + 0x1fu);
            ::ga2::store<uint32_t>(kData_Word_MceSliceDestination_t176, advanced);
            data += static_cast<uint32_t>(bytes) + static_cast<uint32_t>(rounded >> 5);
        } while (left > 0);
    }
    return 0;
}
GA2_END_DISC_NS
