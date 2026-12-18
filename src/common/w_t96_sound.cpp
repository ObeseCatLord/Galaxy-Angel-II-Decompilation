// Wave t96, sound area (owner unknown): SOUND_GetChannelSPUAddress (C04395) and SOUND_SetMemHooks (C04404), named by their diagnostic
// strings. Every per-disc address comes from db/wave/t96.data.tsv and was checked against each disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t96.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x216aa0, mugen-1 0x2302d0, mugen-2 0x218550, eigou-1 0x23cfd0, eigou-2 0x231340; cluster C04395
// SOUND_GetChannelSPUAddress (string kData_Str_2e7f88_t96 ">>>>> ERROR: SOUND_GetChannelSPUAddress"): the word at index `channel` of the
// 48 word table kData_Table_2ce310_t96 when the whole register is below 0x30 (unsigned). Otherwise the message and
// "SPU channel %d out of range (must be 0-47)" (with the whole register as its argument) go through
// Libc_PrintBufferedDiagnostic_C05848 and 0 is returned.
uint32_t Common_SoundGetChannelSPUAddress_C04395(uint64_t channel)
{
    if (channel < 0x30u)
        return at<uint32_t>(kData_Table_2ce310_t96 + (static_cast<uint32_t>(channel) << 2));
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7f88_t96), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7fb8_t96), channel, 0u, 0u, 0u, 0u, 0u, 0u);
    return 0u;
}

// orig zettai 0x217388, mugen-1 0x230bb8, mugen-2 0x218e38, eigou-1 0x23d8b8, eigou-2 0x231c28; cluster C04404
// SOUND_SetMemHooks (string kData_Str_2e8570_t96 "ERROR: SOUND_SetMemHooks() - Things are probably going to go bang - !"): when the
// allocation flag word kData_Word_2ce410_t96 is zero the two hook words are stored (allocate at kData_Word_2ce408_t96, free at
// kData_Word_2ce40c_t96) and 0 is returned. Otherwise the two diagnostics (their formats have no conversions) are printed and -1 is
// returned without a store.
int32_t Common_SoundSetMemHooks_C04404(uint32_t allocateHook, uint32_t freeHook)
{
    if (at<uint32_t>(kData_Word_2ce410_t96) != 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e8570_t96), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e85b8_t96), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        return -1;
    }
    at<uint32_t>(kData_Word_2ce408_t96) = allocateHook;
    at<uint32_t>(kData_Word_2ce40c_t96) = freeHook;
    return 0;
}
GA2_END_DISC_NS
