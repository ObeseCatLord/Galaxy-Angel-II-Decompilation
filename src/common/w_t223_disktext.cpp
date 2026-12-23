// t223: the text that names the drive status and the disk type. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t223.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
    uint64_t sxDisk223(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void print223(uint32_t out, uint32_t format, uint64_t a2, uint64_t a3)
    {
        (void)Libc_sprintf_C05663(gptr<char>(out), gptr<const char>(format), a2, a3, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x00107ba8, mugen-1 0x00107c08, mugen-2 0x00107c30, eigou-1 0x00107c08, eigou-2 0x00107c08; cluster C00149
// descriptive name: formats "status(type)" of the drive into a fixed buffer and returns it. A disk type without a name is
// first formatted with its number into the frame; the format then also gets whatever name address the comparisons left
// in a3. The status picks one of eight names through a 33 entry jump table (statuses of 33 and above, and every other
// value the table does not name, take the last one). Frame 0x30: the text of the number at +0, s0 +0x20, ra +0x28.
gptr<char> Common_DiscStatusText_C00149()
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kRa);
    const int32_t status = sceCdStatus();
    const int32_t type = sceCdGetDiskType();

    uint32_t name = 0u;
    uint32_t left = 0u; // a3 on the way to the number format
    switch (type)
    {
    case 0x00: name = kData_StrDiskNoDisc_t223; break;
    case 0x01: name = kData_StrDiskDetecting_t223; break;
    case 0x05: name = kData_StrDiskUnknown_t223; break;
    case 0x10: name = kData_StrDiskPsCd_t223; break;
    case 0x11: name = kData_StrDiskPsCdda_t223; break;
    case 0x12: name = kData_StrDiskPs2Cd_t223; break;
    case 0x13: name = kData_StrDiskPs2Cdda_t223; break;
    case 0x14: name = kData_StrDiskPs2Dvd_t223; break;
    case 0xfd: name = kData_StrDiskCdda_t223; break;
    case 0xfe: name = kData_StrDiskDvdVideo_t223; break;
    case 0xff: name = kData_StrDiskIllegal_t223; break;
    default:
        if (type < 6)
            left = kData_StrDiskDetecting_t223;
        else if (type < 0x13)
            left = kData_StrDiskPsCdda_t223;
        else if (type < 0xfe)
            left = kData_StrDiskPs2Dvd_t223;
        else
            left = kData_StrDiskDvdVideo_t223;
        print223(sp, kData_Str_CdUnknownType_t223, sxDisk223(static_cast<uint32_t>(type)), sxDisk223(left));
        name = sp;
        break;
    }

    uint32_t slot = 7u;
    switch (status)
    {
    case 0: slot = 1u; break;
    case 1: slot = 0u; break;
    case 2: slot = 2u; break;
    case 6: slot = 3u; break;
    case 10: slot = 4u; break;
    case 18: slot = 5u; break;
    case 32: slot = 6u; break;
    default: break;
    }
    const uint32_t text = load<uint32_t>(kData_Ptr_CdStatusNames_t223 + slot * 4u);
    const uint32_t out = kData_Buf_CdDiskText_t223;
    print223(out, kData_Str_CdDiskTextFmt_t223, sxDisk223(text), sxDisk223(name));
    return gptr<char>(out);
}
GA2_END_DISC_NS
