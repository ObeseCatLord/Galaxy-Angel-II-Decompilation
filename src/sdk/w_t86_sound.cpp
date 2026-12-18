// SOUND_GetMIHInfo (the name is in the program's own diagnostic strings, '>>>> Error: SOUND_GetMIHInfo'): reads the entry of a
// sound header file (MIH) by index. Every number that differs between the discs is taken from that disc's instruction listing;
// the strings are the per-disc data of data_addr_wave_t86.h.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t86.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A 32 bit result (addiu / lw) lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    // The diagnostic printer with the registers the listing leaves unset passed as 0 (a1..t3 are caller-saved and hold whatever
    // the previous call left; the format strings below consume at most a1 and a2).
    void say(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u);
    }
}

// orig zettai 0x0020cb70, mugen-1 0x002263a0, mugen-2 0x0020e620, eigou-1 0x002330a0, eigou-2 0x00227410; cluster C04253
// SOUND_GetMIHInfo (program strings): copies the header of the MIH file `header` into `info` (word +0 to +0; byte +4 to +4; word +4
// shifted right by 8 to +0x1c; words +8, +0x10, +0x14, +0xc to +8, +0x10, +0x14, +0x18) and fetches the entry `index` (a whole register,
// unsigned, against the file count word +8): an index not below the count prints the error, the count and the index and returns -1;
// otherwise, when the end offset (+0x1c of info) is below half the track size (word +0x10 >> 1) it prints the warning block (the
// rule line, the warning, the end offset with the half size, the track size, the forced offset, the FPacker hint, the rule line again)
// and forces +0x1c of info to half the track size; then the entry word at header + 0x18 + 4 * index goes to +0xc of info and 0
// is returned.
int32_t Sound_GetMIHInfo_C04253(gptr<void> header, gptr<void> info, uint64_t index)
{
    field<uint32_t>(info, 0u) = field<uint32_t>(header, 0u);
    field<uint32_t>(info, 4u) = field<uint8_t>(header, 4u);
    const uint32_t endOffset = field<uint32_t>(header, 4u) >> 8;
    field<uint32_t>(info, 0x1Cu) = endOffset;
    const uint32_t count = field<uint32_t>(header, 8u);
    field<uint32_t>(info, 8u) = count;
    const uint64_t inRange = index < widen(count) ? 1u : 0u;
    field<uint32_t>(info, 0x18u) = field<uint32_t>(header, 0xCu);
    const uint32_t trackSize = field<uint32_t>(header, 0x10u);
    field<uint32_t>(info, 0x10u) = trackSize;
    const uint64_t tooShort = endOffset < (trackSize >> 1) ? 1u : 0u;
    field<uint32_t>(info, 0x14u) = field<uint32_t>(header, 0x14u);
    if (inRange == 0u)
    {
        say(kData_MihMsgError_2e72d8, inRange, tooShort);
        say(kData_MihMsgFileCount_2e72f8, widen(field<uint32_t>(info, 8u)));
        say(kData_MihMsgRequested_2e7318, index);
        return -1;
    }
    if (tooShort != 0u)
    {
        say(kData_MihMsgRule_2e7340, inRange, tooShort);
        say(kData_MihMsgWarning_2e7388);
        say(kData_MihMsgEndOffset_2e73a8, widen(field<uint32_t>(info, 0x1Cu)), widen(field<uint32_t>(info, 0x10u) >> 1));
        say(kData_MihMsgTrackSize_2e73e8, widen(field<uint32_t>(info, 0x10u)));
        say(kData_MihMsgForcing_2e7400, widen(field<uint32_t>(info, 0x10u) >> 1));
        say(kData_MihMsgRecreate_2e7420);
        say(kData_MihMsgRule_2e7340);
        field<uint32_t>(info, 0x1Cu) = field<uint32_t>(info, 0x10u) >> 1;
    }
    const uint32_t entry = (header.addr + 0x18u) + (static_cast<uint32_t>(index) << 2);
    field<uint32_t>(info, 0xCu) = at<uint32_t>(entry);
    return 0;
}
GA2_END_DISC_NS
