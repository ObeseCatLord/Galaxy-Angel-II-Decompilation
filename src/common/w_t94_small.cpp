// Wave t94, small functions of the common / sound area (owner unknown): the SOUND_ routines
// C04323 (SOUND_GetMIHFileID), C04334 (SOUND_AddData), C04352 (SOUND_GetGroupMasterVolume) with their diagnostic strings, and the byte
// event ring C05824 with iSignalSema. Names are descriptive except where the SOUND_ strings give them; every per-disc address comes from
// db/wave/t94.data.tsv and was checked against each disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t94.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
} // namespace

// orig zettai 0x00213880, mugen-1 0x0022d0b0, mugen-2 0x00215330, eigou-1 0x00239db0, eigou-2 0x0022e120; cluster C04323
// SOUND_GetMIHFileID (string kData_Str_2e75a0_t94 ">>>> Error: SOUND_GetMIHFileID"): the word at table + 0x18 + 4 * index when the whole
// register `index` is below the unsigned compare with the sign extended count word at table + 8. Otherwise three diagnostics (the
// message, the count, the index) go through Libc_PrintBufferedDiagnostic_C05848 and -1 is returned.
int32_t Common_SoundGetMIHFileID_C04323(uint64_t index, gptr<void> table)
{
    const uint32_t count = field<uint32_t>(table, 8);
    const uint32_t entry = (table.addr + 0xCu) + (static_cast<uint32_t>(index) << 2);
    if (index < widen(count))
        return field<int32_t>(gptr<void>(entry), 0xC);
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e75a0_t94), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e72f8_t94), widen(count), 0u, 0u, 0u, 0u, 0u, 0u);
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7318_t94), index, 0u, 0u, 0u, 0u, 0u, 0u);
    return -1;
}

// orig zettai 0x00213f60, mugen-1 0x0022d790, mugen-2 0x00215a10, eigou-1 0x0023a490, eigou-2 0x0022e800; cluster C04334
// SOUND_AddData (string "Error: SOUND_AddData"): appends the low halfword of `value` to the halfword queue (kData_Buf_7ec200_t94) at
// the index of the counter word, which then grows by one (the byte offset is the 32 bit sll of the index); when the flag halfword
// (kData_Half_2ce120_t94, signed) is 1 nothing is stored and the two diagnostics "Error: SOUND_AddData" and "RPC buffer full. Call
// SOUND_FlushIOPCommand" are printed instead (their formats have no conversions, so the registers left in a1 / a2 are not observable).
void Common_SoundAddData_C04334(int16_t value)
{
    if (at<int16_t>(kData_Half_2ce120_t94) == 1)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6b20_t94), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6b38_t94), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        return;
    }
    const uint32_t index = at<uint32_t>(kData_Word_2ce3e0_t94);
    at<int16_t>(kData_Buf_7ec200_t94 + (index << 1)) = value;
    at<uint32_t>(kData_Word_2ce3e0_t94) = index + 1u;
}

// orig zettai 0x00214b20, mugen-1 0x0022e350, mugen-2 0x002165d0, eigou-1 0x0023b050, eigou-2 0x0022f3c0; cluster C04352
// SOUND_GetGroupMasterVolume (string kData_Str_2e7938_t94): the group value `group` (a whole register) has its upper halfword (srl of the
// low word by 16, 1 .. 4 when valid) select an entry of two halfword tables (index (value - 1) * 2 in 32 bit arithmetic). With that
// value below 5 and the register not zero, the result is the first table's halfword shifted left by 16 (a sign extended word) or-ed with
// the sign extended halfword of the second table. Otherwise the diagnostics "Error: SOUND_GetGroupMasterVolume" and (with the whole
// register as its argument) "Group value 0x%x not a master group number" are printed and -1 is returned.
int64_t Common_SoundGetGroupMasterVolume_C04352(uint64_t group)
{
    const uint32_t value = static_cast<uint32_t>(group) >> 16;
    if (value < 5u && group != 0u)
    {
        const uint32_t offset = (value - 1u) << 1;
        const int32_t first = at<int16_t>(kData_Table_2ce3d0_t94 + offset);
        const int32_t second = at<int16_t>(kData_Table_2ce3d8_t94 + offset);
        const int32_t high = static_cast<int32_t>(static_cast<uint32_t>(first) << 16);
        return static_cast<int64_t>(high) | static_cast<int64_t>(second);
    }
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7938_t94), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7960_t94), group, 0u, 0u, 0u, 0u, 0u, 0u);
    return -1;
}

// orig zettai 0x00270680, mugen-1 0x0028c280, mugen-2 0x00272140, eigou-1 0x00299000, eigou-2 0x0028d300; cluster C05824
// descriptive name: pushes a two byte record (1, value) onto the 0x200 entry ring kData_Buf_8300b0_t94 (the counter word kData_Word_8300ac_t94
// masked with 0x1ff is the slot and grows by one) and signals the semaphore named by the word kData_Word_8300a0_t94 with iSignalSema. Only
// when the whole register `value` is below 0x80 and the enable word kData_Word_2d2524_t94 is not zero; otherwise returns -1. Returns the
// value as the whole register (both byte stores happen before the signal).
int64_t Common_QueueByteEventAndSignal_C05824(uint64_t value)
{
    if (!(value < 0x80u))
        return -1;
    if (at<uint32_t>(kData_Word_2d2524_t94) == 0u)
        return -1;
    const uint32_t semaphore = at<uint32_t>(kData_Word_8300a0_t94);
    const uint32_t slot = at<uint32_t>(kData_Word_8300ac_t94) & 0x1FFu;
    at<uint32_t>(kData_Word_8300ac_t94) = slot + 1u;
    at<uint8_t>(kData_Buf_8300b0_t94 + (slot << 1)) = 1u;
    at<uint8_t>(kData_Buf_8300b0_t94 + (slot << 1) + 1u) = static_cast<uint8_t>(value);
    (void)iSignalSema(widen(semaphore));
    return static_cast<int64_t>(value);
}
GA2_END_DISC_NS
