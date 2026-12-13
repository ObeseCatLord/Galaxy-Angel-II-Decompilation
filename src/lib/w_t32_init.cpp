// RTTI and libc initialization leaves from wave t32.
#include "ga2gen.h"
#include "w_stdio_addresses.h"

#include "ga2/data_addr_wave_t32.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00265850, mugen-1 0x00281458, mugen-2 0x00267300, eigou-1 0x0028e1d8, eigou-2 0x002824c8; cluster C05624
// SDK symbol database identifies __sinit. It initializes three stdio records by the native Libc_std helper.
void Libc___sinit_C05624(gptr<void> self)
{
    const gptr<void> first(self.addr + 0x1e4u);
    field<uint32_t>(self, 0x3c) = kStdioCleanup;
    field<uint32_t>(self, 0x38) = 1u;
    Libc_std(first, 4, 0, self.addr);
    Libc_std(gptr<void>(self.addr + 0x23cu), 9, 1, self.addr);
    Libc_std(gptr<void>(self.addr + 0x294u), 10, 2, self.addr);
    field<uint32_t>(self, 0x1d8) = 0u;
    field<uint32_t>(self, 0x1e0) = first.addr;
    field<uint32_t>(self, 0x1dc) = 3u;
}

// orig zettai 0x0027e828, mugen-1 0x0029a388, mugen-2 0x002802e8, eigou-1 0x002a7108, eigou-2 0x0029b408; cluster C06104
// RTTI name hint: __tft13CListItemBase1Z12tagHIERARCHY. The one-time guard and user_type_info constructor follow the
// recorded static typeinfo initialization sequence.
gptr<void> __tft13CListItemBase1Z12tagHIERARCHY_C06104()
{
    const gptr<void> object(kData_TypeInfo_C06104);
    if (field<uint32_t>(object, 0) == 0u)
        __user_type_info___user_type_info(object.addr, kData_Name_C06104);
    return object;
}

GA2_END_DISC_NS
