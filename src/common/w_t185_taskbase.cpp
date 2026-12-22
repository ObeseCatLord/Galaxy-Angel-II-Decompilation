// The constructor and the deleting destructor of the task base class (t185). CTaskBase is the RTTI name of the destructor's
// vtable slot (db/vtables.tsv); the fields: +0 / +4 sibling links, +8 / +0x24 / +0x2c the vtable words, +0xc parent,
// +0x10 / +0x14 / +0x18 the child list (head, tail, count), +0x30 the object handle, +0x34 the group.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    // The handle table object of the pointer word, created when the word is 0.
    uint32_t createTables185()
    {
        const uint32_t tables = C00059(0x144Cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(tables));
        at<uint32_t>(kData_Ptr_HandleTables_t105) = tables;
        return tables;
    }
}

// orig zettai 0x105658, mugen-1 0x1056b8, mugen-2 0x1056e0, eigou-1 0x1056b8, eigou-2 0x1056b8; cluster C00086
// Constructor: clears the links, stores the vtables and the group, then links the object into the handle table group
// (C00079, atFront is a whole register) and keeps the handle at +0x30. Returns the handle (the v0 the listing leaves).
// Frame 0x40: s0..s5 +0..+0x28, ra +0x30.
uint32_t Common_ConstructTaskBase_C00086(gptr<void> self, uint32_t group, uint64_t atFront)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    uint32_t tables = at<uint32_t>(kData_Ptr_HandleTables_t105); // read before the object is written
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x30, w114::kRa);
    const uint32_t s = self.addr;
    at<uint32_t>(s + 0x18u) = 0u;
    at<uint32_t>(s + 0x08u) = kData_Vtbl_TaskBaseRoot_t185;
    at<uint32_t>(s + 0x00u) = 0u;
    at<uint32_t>(s + 0x24u) = kData_Vtbl_TaskBaseSecondBase_t185;
    at<uint32_t>(s + 0x04u) = 0u;
    at<uint32_t>(s + 0x2cu) = kData_Vtbl_TaskBaseThirdBase_t185;
    at<uint32_t>(s + 0x20u) = 0u;
    at<uint32_t>(s + 0x28u) = 0u;
    at<uint32_t>(s + 0x08u) = kData_Vtbl_TaskBase_t185;
    at<uint32_t>(s + 0x24u) = kData_Vtbl_TaskBaseSecond_t185;
    at<uint32_t>(s + 0x2cu) = kData_Vtbl_TaskBaseThird_t185;
    at<uint32_t>(s + 0x0cu) = 0u;
    at<uint32_t>(s + 0x10u) = 0u;
    at<uint32_t>(s + 0x14u) = 0u;
    at<uint32_t>(s + 0x1cu) = 0u;
    at<uint32_t>(s + 0x30u) = 0u;
    at<uint32_t>(s + 0x34u) = group;
    at<uint32_t>(s + 0x3cu) = 0u;
    at<uint32_t>(s + 0x40u) = 0u;
    at<uint32_t>(s + 0x44u) = 0u;
    if (tables == 0u)
        tables = createTables185();
    const uint32_t handle = Common_LinkObjectIntoGroup_C00079(gptr<void>(tables), self, group, atFront);
    at<uint32_t>(s + 0x30u) = handle;
    return handle;
}

// orig zettai 0x105890, mugen-1 0x1058f0, mugen-2 0x105918, eigou-1 0x1058f0, eigou-2 0x1058f0; cluster C00088
// CTaskBase::vfn_1, the deleting destructor: unlinks the children that name this object as parent, unlinks the object
// from its parent's child list, releases its handle, and with bit 0 of flags releases the object (C00060, its v0 is
// returned); else v0 is the last vtable stored. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
uint64_t CTaskBase_vfn_1(gptr<void> self, uint32_t flags)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x20, w114::kRa);
    const uint32_t s = self.addr;
    uint32_t child = at<uint32_t>(s + 0x10u);
    at<uint32_t>(s + 0x08u) = kData_Vtbl_TaskBase_t185;
    at<uint32_t>(s + 0x24u) = kData_Vtbl_TaskBaseSecond_t185;
    at<uint32_t>(s + 0x2cu) = kData_Vtbl_TaskBaseThird_t185;
    while (child != 0u)
    {
        const uint32_t owner = at<uint32_t>(child + 0x0cu);
        const uint32_t next = at<uint32_t>(child);
        if (owner == s)
        {
            const uint32_t previous = at<uint32_t>(child + 4u);
            at<uint32_t>(child + 0x0cu) = 0u;
            if (previous == 0u)
                at<uint32_t>(s + 0x10u) = next;
            else
                at<uint32_t>(previous) = next;
            const uint32_t following = at<uint32_t>(child);
            const uint32_t before = at<uint32_t>(child + 4u);
            if (following == 0u)
                at<uint32_t>(s + 0x14u) = before;
            else
                at<uint32_t>(following + 4u) = before;
            const uint32_t count = at<uint32_t>(s + 0x18u);
            at<uint32_t>(child + 4u) = 0u;
            at<uint32_t>(child) = 0u;
            at<uint32_t>(s + 0x18u) = count - 1u;
        }
        child = next;
    }

    const uint32_t parent = at<uint32_t>(s + 0x0cu);
    if (parent != 0u)
    {
        uint32_t list = parent + 0x10u;
        const uint32_t previous = at<uint32_t>(s + 4u);
        at<uint32_t>(s + 0x0cu) = 0u;
        if (previous == 0u)
            at<uint32_t>(list) = at<uint32_t>(s);
        else
            at<uint32_t>(previous) = at<uint32_t>(s);
        const uint32_t following = at<uint32_t>(s);
        const uint32_t before = at<uint32_t>(s + 4u);
        if (following == 0u)
            at<uint32_t>(list + 4u) = before;
        else
            at<uint32_t>(following + 4u) = before;
        list += 8u;
        at<uint32_t>(s) = 0u;
        const uint32_t count = at<uint32_t>(list);
        at<uint32_t>(s + 4u) = 0u;
        at<uint32_t>(list) = count - 1u;
    }

    uint32_t handle = at<uint32_t>(s + 0x30u);
    if (handle != at<uint32_t>(kData_Word_NoSlotHandle_t175))
    {
        uint32_t tables = at<uint32_t>(kData_Ptr_HandleTables_t105);
        if (tables == 0u)
        {
            tables = createTables185();
            handle = at<uint32_t>(s + 0x30u);
        }
        (void)Common_UnlinkObjectByHandle_C00080(gptr<void>(tables), handle);
    }
    at<uint32_t>(s + 0x08u) = kData_Vtbl_TaskBaseRoot_t185;
    if ((flags & 1u) != 0u)
        return C00060(self);
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kData_Vtbl_TaskBaseRoot_t185)));
}
GA2_END_DISC_NS
