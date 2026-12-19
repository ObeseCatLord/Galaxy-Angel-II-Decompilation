// t118: a keyed lookup into the global 512 entry table followed by a walk of a list of objects (C00861).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t118.h"
#include "w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00131660, mugen-1 0x00131fe0, mugen-2 0x00131d20, eigou-1 0x00132140, eigou-2 0x00131fe0; cluster C00861
// Descriptive name. The global table pointer (kData_Ptr_Table_2badf0) points at a table with 512 key words at +0x82c and 512
// list head pointers at +0x2c. The slot is key & 0x1ff; it is used when its key word, sign-extended, equals the whole register
// `key`. The list head pointer P at the slot gives the first link as the word at P + 4; the list ends at the link
// table + 0x20 (the table pointer read again). Every link L is the member at +4 of an object (L - 4): the walk reads the next
// link (word at L) before calling slot 0x30 (adjusted this at +0x30, function at +0x34) of that object's vtable, and stops
// at the first call whose whole v0 is nonzero, returning the word at object + 0xc. Returns 0 for no slot, no list or no hit.
// The first argument is not read.
int32_t Common_FindKeyedObject_C00861(uint64_t unk_a0, uint64_t key)
{
    (void)unk_a0;
    ::ga2::GuestFrame frame(0x20u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 31u);
    const uint32_t table = ::ga2::at<uint32_t>(kData_Ptr_Table_2badf0);
    const uint32_t index = static_cast<uint32_t>(key) & 0x1ffu; // always < 0x200: the listing's range test never fails
    uint32_t slot = 0u;
    if (t115::word(::ga2::at<uint32_t>(table + index * 4u + 0x82cu)) == key)
        slot = table + 0x28u + index * 4u + 4u;
    uint32_t link = 0u;
    if (slot != 0u)
        link = ::ga2::at<uint32_t>(slot);
    if (link == 0u)
        return 0;
    link = ::ga2::at<uint32_t>(link + 4u);
    const uint32_t end = ::ga2::at<uint32_t>(kData_Ptr_Table_2badf0) + 0x20u;
    while (link != end)
    {
        const uint32_t object = link - 4u;
        link = ::ga2::at<uint32_t>(link);
        const t115::Slot slotInfo = t115::slotOf(object, 0x30u);
        if (::ga2::call<uint64_t(gptr<void>)>(slotInfo.function, gptr<void>(slotInfo.self)) != 0u)
            return static_cast<int32_t>(::ga2::at<uint32_t>(object + 0xcu));
    }
    return 0;
}
GA2_END_DISC_NS
