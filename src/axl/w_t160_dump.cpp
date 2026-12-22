// Wave t160, axl: the texture page dump (C04697). Descriptive name from its banner string 'DUMP TEXPAGE INFO'.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    void print160(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t a4 = 0u, uint64_t a5 = 0u)
    {
        Libc_printf(::ga2::gptr<const char>(format), a1, a2, a3, a4, a5, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                    0.0f);
    }

    uint64_t word160(uint32_t address)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(::ga2::load<int32_t>(address)));
    }
}

// orig zettai 0x0022e6d8, mugen-1 0x00248130, mugen-2 0x00230188, eigou-1 0x00254e30, eigou-2 0x002491a0; cluster C04697
// Prints the banner, then one line per page record i in [s16 +0x2004, s16 +0x200a) of the table: records of 16 bytes from
// +4 (flags, unused, raster, C count); the printed bp is i * 32. Flags: 4 resident, 1 used (2 picks the indented or plain form). The count is read again
// after every line. Frame 0x50: s0..s7 +0..+0x38, fp +0x40, ra +0x48. Returns 0.
int32_t Axl_DumpTexPageInfo_C04697()
{
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40u, 30u);
    w114::save(frame, 0x48u, w114::kRa);
    print160(kData_Str_DumpRule_C04697_t160);
    print160(kData_Str_DumpTitle_C04697_t160);
    print160(kData_Str_DumpRule_C04697_t160);
    const uint32_t table = kData_TexPages_t160;
    const int32_t end = ::ga2::load<int16_t>(table + 0x200Au);
    int32_t page = ::ga2::load<int16_t>(table + 0x2004u);
    if (page < end)
    {
        do
        {
            const uint32_t record = table + 4u + (static_cast<uint32_t>(page) << 4);
            const uint32_t flags = ::ga2::load<uint32_t>(record);
            const uint64_t index = static_cast<uint64_t>(static_cast<int64_t>(page));
            const uint64_t block = static_cast<uint64_t>(
                static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(page) << 5)));
            if ((flags & 4u) != 0u)
            {
                const uint64_t users = word160(record + 0xCu);
                const uint64_t raster = word160(record + 8u);
                print160((flags & 2u) != 0u ? kData_Str_ResidentPlain_C04697_t160 : kData_Str_Resident_C04697_t160, index,
                         block, raster, users);
            }
            else if ((flags & 1u) != 0u)
            {
                const uint64_t raster = word160(record + 8u);
                const uint64_t users = word160(record + 0xCu);
                const uint32_t format = (flags & 2u) != 0u ? kData_Str_UsedPlain_C04697_t160 : kData_Str_Used_C04697_t160;
                const uint32_t state = ::ga2::load<uint32_t>(static_cast<uint32_t>(raster));
                const uint32_t lock = (state & 0x10000u) != 0u ? kData_Str_Locked_C04697_t160 : kData_Str_Unlocked_C04697_t160;
                print160(format, index, block, raster, users, lock);
            }
            else
                print160(kData_Str_Free_C04697_t160, index);
            ++page;
        } while (page < ::ga2::load<int16_t>(table + 0x200Au));
    }
    return 0;
}

GA2_END_DISC_NS
