// Wave t106, sdk: the stdio semaphore creation _sceFsIobSemaMK (C05884, SDK symbol database match), InsertAlarm (C05998, SDK symbol
// database match) and iFreeTimerCounter (C06005, SDK symbol database match) from the libkernel timer code. Per-disc data addresses
// come from the t106 data header (checked against each listing's lui / addiu pairs in the tests).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00273b60, mugen-1 0x0028f760, mugen-2 0x00275620, eigou-1 0x0029c4e0, eigou-2 0x002907e0; cluster C05884
// _sceFsIobSemaMK (SDK symbol database name): while the semaphore id word kData_Word_2d25c8_t106 is still -1, the parameter block
// of the original's own 0x40 byte frame gets maxCount +4 = 1, initCount +8 = 1 and the option pointer +0x14 (the string "SceStdioIobSema",
// kData_Str_4e5a80_t106) and CreateSema's result goes to that word; the option pointer then becomes "SceStdioQueSema"
// (kData_Str_4e5a90_t106) and the second CreateSema's result goes to kData_Word_2d25cc_t106. The other block words keep what the stack held.
void _sceFsIobSemaMK()
{
    if (at<int32_t>(kData_Word_2d25c8_t106) != -1)
        return;
    ::ga2::GuestFrame frame(0x40u);
    const gptr<void> block(frame.addr());
    field<uint32_t>(block, 4) = 1u;
    field<uint32_t>(block, 0x14) = kData_Str_4e5a80_t106;
    field<uint32_t>(block, 8) = 1u;
    at<int32_t>(kData_Word_2d25c8_t106) = CreateSema(block.addr);
    field<uint32_t>(block, 0x14) = kData_Str_4e5a90_t106;
    at<int32_t>(kData_Word_2d25cc_t106) = CreateSema(block.addr);
}

// orig zettai 0x00279b18, mugen-1 0x00295718, mugen-2 0x0027b5d8, eigou-1 0x002a2498, eigou-2 0x00296798; cluster C05998
// InsertAlarm (SDK symbol database name): the alarm node a0 (links: next +0, previous +4; doublewords +0x10, +0x18 and +0x20) goes into
// the doubly linked list whose head word is kData_Word_2d3588_t106, before the first entry whose key is greater. The key of a node is
// the unsigned 64-bit (dword +0x20 + dword +0x10) - dword +0x18. Equal keys stay in front of the new node. Returns nothing (v0 is scratch).
void InsertAlarm(gptr<void> node)
{
    const uint64_t key = (field<uint64_t>(node, 0x20) + field<uint64_t>(node, 0x10)) - field<uint64_t>(node, 0x18);
    uint32_t previous = 0u;
    uint32_t next = at<uint32_t>(kData_Word_2d3588_t106);
    for (;;)
    {
        if (next == 0u)
        {
            field<uint32_t>(node, 4) = previous;
            break;
        }
        const gptr<void> entry(next);
        const uint64_t entryKey = (field<uint64_t>(entry, 0x20) + field<uint64_t>(entry, 0x10)) - field<uint64_t>(entry, 0x18);
        if (key < entryKey)
        {
            field<uint32_t>(node, 4) = previous;
            break;
        }
        previous = next;
        next = field<uint32_t>(entry, 0);
    }
    field<uint32_t>(node, 0) = next;
    if (next != 0u)
        field<uint32_t>(gptr<void>(next), 4) = node.addr;
    if (previous != 0u)
        field<uint32_t>(gptr<void>(previous), 0) = node.addr;
    else
        at<uint32_t>(kData_Word_2d3588_t106) = node.addr;
}

// orig zettai 0x0027a008, mugen-1 0x00295c08, mugen-2 0x0027bac8, eigou-1 0x002a2988, eigou-2 0x00296c88; cluster C06005
// iFreeTimerCounter (SDK symbol database name): the id (a0, whole register) selects the 0x40 byte entry (low word >> 10) << 6 whose
// word +8 must equal the low ten bits of the id. A negative id (the whole register) or another word gives 0x80008002; an id equal to the
// word kData_Word_2d358c_t106 (sign extended, compared with the whole register) gives 0x80000010. Otherwise a flag bit 1 in word +0xC
// first unlinks the entry with C05999, then words +8 and +0xC are cleared, the entry's word +0 gets the free list head
// kData_Word_2d3584_t106 and becomes the head, the count word kData_Word_2d3580_t106 is decremented and 0 is returned.
int32_t iFreeTimerCounter(int64_t id)
{
    const uint32_t entry = (static_cast<uint32_t>(id) >> 10) << 6;
    if (id < 0 || (static_cast<uint32_t>(id) & 0x3FFu) != field<uint32_t>(gptr<void>(entry), 8))
        return static_cast<int32_t>(0x80008002u);
    if (static_cast<int64_t>(at<int32_t>(kData_Word_2d358c_t106)) == id)
        return static_cast<int32_t>(0x80000010u);
    const gptr<void> object(entry);
    if ((field<uint32_t>(object, 0xC) & 2u) != 0u)
        (void)Sce_UnlinkNodeAndClearPrev_C05999(object);
    field<uint32_t>(object, 8) = 0u;
    field<uint32_t>(object, 0xC) = 0u;
    const uint32_t head = at<uint32_t>(kData_Word_2d3584_t106);
    const uint32_t count = at<uint32_t>(kData_Word_2d3580_t106);
    field<uint32_t>(object, 0) = head;
    at<uint32_t>(kData_Word_2d3584_t106) = object.addr;
    at<uint32_t>(kData_Word_2d3580_t106) = count - 1u;
    return 0;
}
GA2_END_DISC_NS
