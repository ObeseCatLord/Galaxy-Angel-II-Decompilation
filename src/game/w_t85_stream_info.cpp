// SOUND_GetStreamInfo (wave t85, C04258): fills a 0x4c byte stream information record from the sound system's per-stream tables.
// The name is the program's own: the out-of-range message starts with ">>>>>ERROR: SOUND_GetStreamInfo".
#include "ga2gen.h"

#include "ga2/data_addr_wave_t85.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x0020d3c0, mugen-1 0x00226bf0, mugen-2 0x0020ee70, eigou-1 0x002338f0, eigou-2 0x00227c60; cluster C04258
// Record fields (offsets in the record out): the global words +0 +0x2c +0x30 +0x3c and bytes +4..+9 are copied first (always, also
// for a stream that is out of range). A stream number that is not below the stream count (a signed compare of the whole register)
// prints the five message lines (the second with the number) and returns -1. Otherwise the stream's state byte (a signed byte)
// decides: 0 and 3 leave +0x11 = 0 and the time fields (+0x20 +0x42 +0x43 +0x44 +0x48) 0; 2 and 5 do the same with +0x11 = 6; any
// other state has +0x11 = 1, +0x20 = the sign-extended halfword of the stream and the time word of the stream split with unsigned
// divisions (the program's hardware divisions DIVU / DIVU1) into +0x42 = value % 60, +0x43 = value / 60 % 60, +0x44 = value / 3600
// % 60 (bytes) and +0x48 = value / 216000 & 0xff. The per-stream words, halfwords and bytes follow in all three cases. Table
// indices are 32 bit address arithmetic on the low word of the stream number. Returns 0.
int32_t Game_SoundGetStreamInfo_C04258(int64_t stream, gptr<void> out)
{
    const uint32_t index = static_cast<uint32_t>(stream);
    field<uint32_t>(out, 0) = at<uint32_t>(kData_Word_2ce0ec_t85);
    field<uint8_t>(out, 9) = at<uint8_t>(kData_Byte_2cdc58_t85);
    field<uint8_t>(out, 7) = at<uint8_t>(kData_Byte_2cdc54_t85);
    field<uint8_t>(out, 8) = at<uint8_t>(kData_Byte_2cdc44_t85);
    field<uint8_t>(out, 4) = at<uint8_t>(kData_Byte_2ce0d0_t85);
    field<uint8_t>(out, 5) = at<uint8_t>(kData_Byte_2ce0d2_t85);
    field<uint8_t>(out, 6) = at<uint8_t>(kData_Byte_2ce0d1_t85);
    field<uint32_t>(out, 0x2c) = at<uint32_t>(kData_Word_2ce0fc_t85);
    field<uint32_t>(out, 0x30) = at<uint32_t>(kData_Word_2ce100_t85);
    field<uint32_t>(out, 0x3c) = at<uint32_t>(kData_Word_2ce118_t85);
    if (!(stream < static_cast<int64_t>(static_cast<int32_t>(at<uint32_t>(kData_Word_2ce0f4_t85)))))
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7688_t85), 0, 0, 0, 0, 0, 0, 0);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6bf8_t85), static_cast<uint64_t>(stream), 0, 0, 0, 0, 0, 0);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6c18_t85), 0, 0, 0, 0, 0, 0, 0);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e76b0_t85), 0, 0, 0, 0, 0, 0, 0);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e76d8_t85), 0, 0, 0, 0, 0, 0, 0);
        return -1;
    }
    const uint32_t word = index << 2, half = index << 1;
    const int8_t state = static_cast<int8_t>(at<uint8_t>(kData_Bytes_7ed708_t85 + index));
    if (state == 0 || state == 3)
    {
        field<uint8_t>(out, 0x11) = 0;
        field<uint32_t>(out, 0x20) = 0;
        field<uint8_t>(out, 0x42) = 0;
        field<uint8_t>(out, 0x43) = 0;
        field<uint8_t>(out, 0x44) = 0;
        field<uint32_t>(out, 0x48) = 0;
    }
    else if (state == 2 || state == 5)
    {
        field<uint32_t>(out, 0x20) = 0;
        field<uint8_t>(out, 0x11) = 6;
        field<uint8_t>(out, 0x42) = 0;
        field<uint8_t>(out, 0x43) = 0;
        field<uint8_t>(out, 0x44) = 0;
        field<uint32_t>(out, 0x48) = 0;
    }
    else
    {
        field<uint8_t>(out, 0x11) = 1;
        field<int32_t>(out, 0x20) = static_cast<int16_t>(at<uint16_t>(kData_Halves_2cdc90_t85 + half));
        const uint32_t value = at<uint32_t>(kData_Words_7ed648_t85 + word);
        field<uint8_t>(out, 0x42) = static_cast<uint8_t>(value % 0x3cu);
        field<uint8_t>(out, 0x43) = static_cast<uint8_t>((value / 0x3cu) % 0x3cu);
        field<uint8_t>(out, 0x44) = static_cast<uint8_t>((value / 0xe10u) % 0x3cu);
        field<uint32_t>(out, 0x48) = (value / 0x34bc0u) & 0xffu;
    }
    field<uint32_t>(out, 0x38) = at<uint32_t>(kData_Words_7ed9f0_t85 + word);
    field<uint16_t>(out, 0x40) = static_cast<uint16_t>(at<uint16_t>(kData_Halves_2cdcf0_t85 + half) & 0x7fffu);
    field<uint32_t>(out, 0xC) = at<uint32_t>(kData_Words_7edac0_t85 + word);
    field<uint8_t>(out, 0x10) = at<uint8_t>(kData_Bytes_7ed768_t85 + index);
    field<uint8_t>(out, 0x12) = at<uint8_t>(kData_Bytes_7ed7c8_t85 + index);
    field<uint8_t>(out, 0x13) = at<uint8_t>(kData_Bytes_7ed798_t85 + index);
    field<uint32_t>(out, 0x18) = at<uint32_t>(kData_Words_7ed588_t85 + word);
    field<uint32_t>(out, 0x1c) = at<uint32_t>(kData_Words_7ed888_t85 + word);
    field<uint32_t>(out, 0x24) = at<uint32_t>(kData_Words_7ed888_t85 + word);
    field<uint8_t>(out, 0x14) = at<uint8_t>(kData_Bytes_7ed7f8_t85 + index);
    field<uint32_t>(out, 0x34) = at<uint32_t>(kData_Words_7edb80_t85 + word);
    field<uint16_t>(out, 0x16) = at<uint16_t>(kData_Halves_7ed828_t85 + half);
    field<uint32_t>(out, 0x28) = at<uint32_t>(kData_Words_7edc40_t85 + word);
    return 0;
}
GA2_END_DISC_NS
