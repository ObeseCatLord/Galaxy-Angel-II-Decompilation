// t69, common: the pick of the next name to report (C00945): four fixed names, then every 0x30 byte entry of a table.
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t69.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // jal strcpy(buffer, name); jal C00967(name); sw 0x3e, state
    void takeName(uint32_t name)
    {
        (void)Libc_strcpy(gptr<char>(kData_Buffer_C00945), gptr<const char>(name));
        (void)Common_ClearNamedSlot_C00967(gptr<const char>(name));
        at<uint32_t>(kData_State_C00945) = 0x3Eu;
    }
}

// orig zettai 0x1342f0, mugen-1 0x134d48, mugen-2 0x1349b0, eigou-1 0x134ea8, eigou-2 0x134d48; cluster C00945
// descriptive name (strings "icon.sys" and the table of 0x30 byte entries, C00966 / C00967 / C00970 are the named word table
// calls): picks the first of these names and reports it: copies it to kData_Buffer_C00945, clears its slot with C00967 and
// sets the state word kData_State_C00945 to 0x3e. In order: (1) the name at base + 1 when C00966 gives a positive word; (2) the
// string "icon.sys" when its word is not negative and not 0x3c4 (the nine bytes are copied as they are: eight loaded as one
// doubleword and the ninth, all loads before the stores); (3) the name at base + 0x15c when its word is not negative and
// differs from the word at base + 0x1c0 (read first); (4) the name at base + 0x20 when bit 3 of the flag word is set or its
// word is not negative and differs from the word at base + 0x1d4 (both read before the lookup); the flag bit is cleared once
// it is picked; (5) every 0x30 byte entry of the table (pointer word kData_Ptr_C00945, count at base + 0x1dc re-read at the
// end of each pass): the entry when C00970 returns non-zero for it or its word is not negative and differs from the word at
// base + 0x1d8 (read after C00970); the word at entry + 0x28 then loses bit 0 (the table pointer is read again). The state word
// is 0x3f when nothing qualified.
void Common_PickChangedName_C00945()
{
    const uint32_t base = kData_Base_C00945;
    const uint32_t first = base + 1u;
    if (Common_FindWordByName(gptr<const char>(first)) > 0)
    {
        takeName(first);
        return;
    }
    {
        const uint32_t icon = kData_Str_Icon_C00945;
        const int32_t found = Common_FindWordByName(gptr<const char>(icon));
        if (found >= 0 && found != 0x3C4)
        {
            const uint64_t head = at<uint64_t>(icon);
            const uint8_t tail = at<uint8_t>(icon + 8u);
            at<uint64_t>(kData_Buffer_C00945) = head;
            at<uint8_t>(kData_Buffer_C00945 + 8u) = tail;
            (void)Common_ClearNamedSlot_C00967(gptr<const char>(icon));
            at<uint32_t>(kData_State_C00945) = 0x3Eu;
            return;
        }
    }
    {
        const uint32_t name = base + 0x15Cu;
        const int32_t expected = at<int32_t>(base + 0x1C0u);
        const int32_t found = Common_FindWordByName(gptr<const char>(name));
        if (found >= 0 && found != expected)
        {
            takeName(name);
            return;
        }
    }
    {
        const uint32_t name = base + 0x20u;
        const int32_t flags = at<int32_t>(kData_Flags_C00945);
        const int32_t expected = at<int32_t>(base + 0x1D4u);
        const uint32_t bit = static_cast<uint32_t>(flags >> 3) & 1u;
        const int32_t found = Common_FindWordByName(gptr<const char>(name));
        if (bit != 0u || (found >= 0 && found != expected))
        {
            takeName(name);
            at<uint32_t>(kData_Flags_C00945) = at<uint32_t>(kData_Flags_C00945) & 0xFFFFFFF7u;
            return;
        }
    }
    if (at<int32_t>(base + 0x1DCu) > 0)
    {
        int32_t index = 0;
        uint32_t offset = 0u;
        do
        {
            const uint32_t probe = at<uint32_t>(kData_Ptr_C00945) + offset;
            const uint32_t kind4 = Common_IsNamedEntryKind4_C00970(gptr<const char>(probe));
            const int32_t expected = at<int32_t>(base + 0x1D8u);
            const uint32_t entry = at<uint32_t>(kData_Ptr_C00945) + offset;
            offset += 0x30u;
            const int32_t found = Common_FindWordByName(gptr<const char>(entry));
            if (kind4 != 0u || (found >= 0 && found != expected))
            {
                takeName(entry);
                const uint32_t record = at<uint32_t>(kData_Ptr_C00945) + static_cast<uint32_t>(index) * 0x30u;
                at<uint32_t>(record + 0x28u) = at<uint32_t>(record + 0x28u) & 0xFFFFFFFEu;
                return;
            }
            index += 1;
        } while (index < at<int32_t>(base + 0x1DCu));
    }
    at<uint32_t>(kData_State_C00945) = 0x3Fu;
}
GA2_END_DISC_NS
