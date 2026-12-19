// t119, common: C00113 (all slot lists of a slot owner updated) and the two routines over the keyed slot table whose pointer is
// the word kData_Ptr_2badf0_t119 (t112's Ptr_KeyedSlotTable_C00855: keys +0x82c, pointers +0x2c, free head +0x28; the word +0x20
// is the head of an intrusive list). Each makes an indirect call through a vtable slot of an object it finds.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t119.h"
#include "ga2/field.h"
#include "w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00106688, mugen-1 0x001066e8, mugen-2 0x00106710, eigou-1 0x001066e8, eigou-2 0x001066e8; cluster C00113
// Descriptive name: Common_UpdateSlotLists_C00084 over the slots 0 .. 0xFF (first 0, last 0x100) of `base`; f12 (`scale`) and
// a0 pass through untouched. The original's frame is 0x10 bytes (ra at 0).
void Common_UpdateAllSlotLists_C00113(float scale, gptr<void> base)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    Common_UpdateSlotLists_C00084(scale, base, 0, 0x100);
}

// orig zettai 0x00132990, mugen-1 0x00133328, mugen-2 0x00133050, eigou-1 0x00133488, eigou-2 0x00133328; cluster C00921
// Descriptive name: walks the intrusive list whose head is the word +0x20 of the keyed slot table (the sentinel is the table
// + 0x20 itself; a node is the word at +0 of the link, its object is link - 4). For each object, in list order (the next link
// is read before the call), the object's vtable slot +0x30 (halfword adjustment at +0, function at +4) is called with the
// adjusted this; the first call whose whole v0 is not zero ends the walk with the object's word +0xC as the result. An empty
// list, or no call answering, gives 0. The original's frame is 0x20 bytes (s0 at 0, s1 at 8, s2 at 0x10, ra at 0x18).
int32_t Common_FindKeyedListObject_C00921()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t sentinel = at<uint32_t>(kData_Ptr_2badf0_t119) + 0x20u;
    uint32_t link = at<uint32_t>(sentinel);
    while (link != sentinel)
    {
        const uint32_t object = link - 4u;
        link = at<uint32_t>(link);
        const uint32_t entry = at<uint32_t>(object) + 0x30u;
        const int16_t adjust = at<int16_t>(entry);
        const uint32_t function = at<uint32_t>(entry + 4u);
        const uint32_t self = object + static_cast<uint32_t>(static_cast<int32_t>(adjust));
        if (::ga2::call<uint64_t(gptr<void>)>(function, gptr<void>(self)) != 0u)
            return at<int32_t>(object + 0xCu);
    }
    return 0;
}

// orig zettai 0x00132a78, mugen-1 0x00133410, mugen-2 0x00133138, eigou-1 0x00133570, eigou-2 0x00133410; cluster C00923
// Descriptive name: looks `key` up in the keyed slot table: index = key & 0x1FF; when the key word at table + 0x82C + index * 4
// equals the whole register `key` (sign-extended word), the slot is at table + 0x2C + index * 4 and its word is the object. For
// an object, the vtable slot +0x38 (halfword adjustment, function at +4) is called with (object + adjustment, arg). The first
// argument register is not used. Without an object nothing is called and v0 is what the original leaves there: 0 when the key
// did not match, the address of the slot when its word is 0; after a call v0 is the callee's whole register. The original's
// frame is 0x10 bytes (ra at 0).
uint64_t Common_CallKeyedSlotObject_C00923(uint64_t unused_a0, uint64_t key, uint64_t arg)
{
    (void)unused_a0;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const uint32_t table = at<uint32_t>(kData_Ptr_2badf0_t119);
    const uint32_t offset = (static_cast<uint32_t>(key) & 0x1FFu) << 2; // sltiu index, 0x200: always true
    uint32_t slot = 0u;
    if (static_cast<uint64_t>(static_cast<int64_t>(at<int32_t>(table + offset + 0x82Cu))) == key)
        slot = table + 0x28u + offset + 4u;
    uint32_t object = 0u;
    if (slot != 0u)
        object = at<uint32_t>(slot);
    if (object == 0u)
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(slot)));
    const uint32_t entry = at<uint32_t>(object) + 0x38u;
    const int16_t adjust = at<int16_t>(entry);
    const uint32_t function = at<uint32_t>(entry + 4u);
    const uint32_t self = object + static_cast<uint32_t>(static_cast<int32_t>(adjust));
    return ::ga2::call<uint64_t(gptr<void>, uint64_t)>(function, gptr<void>(self), arg);
}
GA2_END_DISC_NS
