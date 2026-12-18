// Sound command queue helpers of the common area (wave t93): the halfword RPC buffer writers SOUND_AddString C04332 and
// SOUND_AddLongData C04333 (strings "Error: SOUND_AddString" / "Error: SOUND_AddLongData" / "RPC buffer full. Call
// SOUND_FlushIOPCommand"), SOUND_AddMultiChannelPitch C04392 (strings ">>>>> ERROR: SOUND_AddMultiChannelPitch" and
// "SPU channel %d out of range (must be 0-47") and the staffroll constant copy retry C04373 (sibling of C04388). Names are
// descriptive (no symbols); every per-disc address comes from the t93 data header (checked against each listing by the tests).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t93.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x00213e18, mugen-1 0x0022d648, mugen-2 0x002158c8, eigou-1 0x0023a348, eigou-2 0x0022e6b8; cluster C04332
// SOUND_AddString (string kData_Str_2e6b88_t93): appends the string str (with its terminator) to the halfword RPC buffer at
// the fill index kData_Word_2ce3e0_t93 (halfwords). When the full flag (halfword kData_Half_2ce120_t93) is exactly 1 it prints
// "Error: SOUND_AddString" and "RPC buffer full..." instead (a1 is the string, a2 is 1 in both calls; the strings have no
// conversions) and returns 0. Otherwise the index advances (re-read after the copy) by (len + 2) / 2 (signed halving: the
// listing adds the sign bit) and that count is returned.
int32_t Common_SoundAddString_C04332(gptr<const char> str)
{
    if (at<int16_t>(kData_Half_2ce120_t93) == 1)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6b88_t93), str.addr, 1u, 0u, 0u, 0u, 0u, 0u);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6b38_t93), str.addr, 1u, 0u, 0u, 0u, 0u, 0u);
        return 0;
    }
    const uint32_t dest = kData_Buf_7ec200_t93 + (at<uint32_t>(kData_Word_2ce3e0_t93) << 1);
    (void)Libc_strcpy(gptr<char>(dest), str);
    const uint32_t length = Libc_strlen(str);
    const uint32_t index = at<uint32_t>(kData_Word_2ce3e0_t93);
    at<uint8_t>(dest + length) = 0;
    const uint32_t total = length + 2u;
    const int32_t words = static_cast<int32_t>(total + (total >> 31)) >> 1;
    at<uint32_t>(kData_Word_2ce3e0_t93) = index + static_cast<uint32_t>(words);
    return words;
}

// orig zettai 0x00213ed8, mugen-1 0x0022d708, mugen-2 0x00215988, eigou-1 0x0023a408, eigou-2 0x0022e778; cluster C04333
// SOUND_AddLongData (string kData_Str_2e6b68_t93): appends the 32 bit value as two halfwords to the RPC buffer (high half first)
// and advances the fill index by 2; the result is the new index (the whole register, sign-extended). With the full flag exactly 1
// it prints "Error: SOUND_AddLongData" (a1 = 1, a3 = value, t0 = value >> 16) and then, by a tail jump, "RPC buffer full..." and
// returns the printer's result. value is a whole register (a3), only its low word is stored or shifted.
int64_t Common_SoundAddLongData_C04333(uint64_t value)
{
    const uint32_t high = static_cast<uint32_t>(value) >> 16;
    if (at<int16_t>(kData_Half_2ce120_t93) == 1)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6b68_t93), 1u, 0u, value, widen(high), 0u, 0u, 0u);
        return Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6b38_t93), 1u, 0u, value, widen(high), 0u, 0u, 0u);
    }
    const uint32_t index = at<uint32_t>(kData_Word_2ce3e0_t93);
    const uint32_t first = (index << 1) + kData_Buf_7ec200_t93;
    const uint32_t second = ((index + 1u) << 1) + kData_Buf_7ec200_t93;
    at<uint16_t>(first) = static_cast<uint16_t>(high);
    at<uint32_t>(kData_Word_2ce3e0_t93) = index + 2u;
    at<uint16_t>(second) = static_cast<uint16_t>(value);
    return static_cast<int64_t>(widen(index + 2u));
}

// orig zettai 0x002169a8, mugen-1 0x002301d8, mugen-2 0x00218458, eigou-1 0x0023ced8, eigou-2 0x00231248; cluster C04392
// SOUND_AddMultiChannelPitch (strings kData_Str_2e7e60_t93 / _2e7e90_t93 / _2e7eb8_t93): sets the bit of channel in the two mask
// words (channels 0..0x17 in kData_Word_2cdc1c_t93, 0x18..0x2f in kData_Word_2cdc20_t93) and returns 0, provided the init flag
// kData_Word_2cdc28_t93 is exactly 1 (the shifted value is that flag). Without it prints the ">>>>> ERROR" line and "...not
// called" (a2 = the flag word) and returns -1; a channel that is not below 0x30 (unsigned, the whole register) prints the
// ">>>>> ERROR" line and "SPU channel %d out of range" (a1 = channel, a2 = 1) and returns -1.
int32_t Common_SoundAddMultiChannelPitch_C04392(uint64_t channel)
{
    const uint32_t flag = at<uint32_t>(kData_Word_2cdc28_t93);
    if (widen(flag) != 1u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7e60_t93), 0u, widen(flag), 0u, 0u, 0u, 0u, 0u);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7e90_t93), 0u, widen(flag), 0u, 0u, 0u, 0u, 0u);
        return -1;
    }
    if (channel >= 0x30u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7e60_t93), 0u, 1u, 0u, 0u, 0u, 0u, 0u);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7eb8_t93), channel, 1u, 0u, 0u, 0u, 0u, 0u);
        return -1;
    }
    if (channel < 0x18u)
        at<uint32_t>(kData_Word_2cdc1c_t93) = at<uint32_t>(kData_Word_2cdc1c_t93) | (flag << (static_cast<uint32_t>(channel) & 31u));
    else
        at<uint32_t>(kData_Word_2cdc20_t93) =
            at<uint32_t>(kData_Word_2cdc20_t93) | (flag << ((static_cast<uint32_t>(channel) - 0x18u) & 31u));
    return 0;
}

// orig zettai 0x00215aa0, mugen-1 0x0022f2d0, mugen-2 0x00217550, eigou-1 0x0023bfd0, eigou-2 0x00230340; cluster C04373
// Runs Unknown_CopyStaffrollConstants_C04388(dest) once when the word kData_Word_2ce3f0_t93 is nonzero; with it zero the byte
// kData_Byte_2ce3f4_t93 is cleared before every call and the call repeats while that byte (signed) is exactly 1 afterwards.
// Returns the byte as it was on entry (sign-extended). dest reaches the callee unchanged in a0 in both paths. Descriptive name.
int32_t Unknown_RetryCopyStaffrollConstants_C04373(gptr<void> dest)
{
    const int32_t saved = at<int8_t>(kData_Byte_2ce3f4_t93);
    if (at<uint32_t>(kData_Word_2ce3f0_t93) == 0u)
    {
        do
        {
            at<uint8_t>(kData_Byte_2ce3f4_t93) = 0u;
            Unknown_CopyStaffrollConstants_C04388(dest);
        } while (at<int8_t>(kData_Byte_2ce3f4_t93) == 1);
    }
    else
    {
        Unknown_CopyStaffrollConstants_C04388(dest);
    }
    return saved;
}
GA2_END_DISC_NS
