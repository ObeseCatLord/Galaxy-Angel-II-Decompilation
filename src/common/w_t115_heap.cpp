// t115: memmgr.c (common library): the delayed-release list. Records hold a countdown; when it runs out the record's
// callback is called, or its block is released through C00014, and the record goes back to the free list.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t115.h"
#include "../common/w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kTimerCount = 0x10000000u; // the hardware timer 0 count register the original reads and discards
}

// orig zettai 0x00101ca0, mugen-1 0x00101d00, mugen-2 0x00101d28, eigou-1 0x00101d00, eigou-2 0x00101d00; cluster C00019
// descriptive name (common/memmgr.c; the original's line number 0xdc6 is passed to C00014). Object layout: +8 the free list
// of records, +0xc the list of pending records (next link at +0x10 of a record), +0x10 the pending count. A record is
// (+0 owner heap, +4 callback, +8 payload, +0xc countdown, +0x10 next). `count` is a whole register: for a count of 0 or less the
// countdowns are set to 0, otherwise each is reduced by it (32-bit subtraction). A record whose countdown is still above 0
// is kept; any other one expires: the callback (when set) is called with (payload, owner), else a payload that is set is released
// through C00014 on the owner heap (on the sub-heap word kData_Word_C00019 instead when the owner is the default heap
// kData_Heap_C00019, that word is set and bit 25 of the payload's header word at -8 is set), with kData_File_C00019 and line 0xdc6,
// the hardware timer being read once before the owner test and (unless the sub-heap is used) once after the release. The
// record is unlinked from the pending list (the previous kept record's +0x10, or +0xc), cleared (+0, +8, +0xc) and pushed on
// the free list. The pending count is reduced by the number of records expired, which is the result.
int32_t Common_ExpireDelayedRecords_C00019(gptr<void> self, int64_t count)
{
    ::ga2::GuestFrame frame(0x50u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 19u);
    t115::spill(frame, 0x20u, 20u);
    t115::spill(frame, 0x28u, 21u);
    t115::spill(frame, 0x30u, 22u);
    t115::spill(frame, 0x38u, 23u);
    t115::spill(frame, 0x40u, 30u);
    t115::spill(frame, 0x48u, 31u);
    int32_t expired = 0;
    uint32_t record = ::ga2::field<uint32_t>(self, 0xcu);
    if (record == 0u)
        return 0;
    uint32_t kept = 0u;
    do
    {
        const uint32_t next = ::ga2::field<uint32_t>(gptr<void>(record), 0x10u);
        uint32_t link = next;
        if (count <= 0)
            ::ga2::field<uint32_t>(gptr<void>(record), 0xcu) = 0u;
        else
            ::ga2::field<uint32_t>(gptr<void>(record), 0xcu) =
                ::ga2::field<uint32_t>(gptr<void>(record), 0xcu) - static_cast<uint32_t>(count);
        if (static_cast<int32_t>(::ga2::field<uint32_t>(gptr<void>(record), 0xcu)) > 0)
        {
            kept = record;
        }
        else
        {
            const uint32_t callback = ::ga2::field<uint32_t>(gptr<void>(record), 4u);
            if (callback != 0u)
            {
                ::ga2::call<void(uint64_t, uint64_t)>(callback, t115::word(::ga2::field<uint32_t>(gptr<void>(record), 8u)),
                                                      t115::word(::ga2::field<uint32_t>(gptr<void>(record), 0u)));
                link = ::ga2::field<uint32_t>(gptr<void>(record), 0x10u);
            }
            else
            {
                const uint32_t payload = ::ga2::field<uint32_t>(gptr<void>(record), 8u);
                if (payload != 0u)
                {
                    (void)::ga2::load<uint32_t>(kTimerCount);
                    const uint32_t owner = ::ga2::field<uint32_t>(gptr<void>(record), 0u);
                    uint32_t heap = owner;
                    bool timerAgain = true;
                    if (t115::word(owner) == t115::word(kData_Heap_C00019))
                    {
                        const uint32_t subHeap = ::ga2::field<uint32_t>(gptr<void>(kData_Word_C00019), 0u);
                        if (subHeap != 0u && (::ga2::field<uint32_t>(gptr<void>(payload - 8u), 0u) & 0x2000000u) != 0u)
                        {
                            heap = subHeap;
                            timerAgain = false;
                        }
                    }
                    (void)C00014(gptr<void>(heap), gptr<void>(payload), kData_File_C00019, 0xdc6u);
                    if (timerAgain)
                        (void)::ga2::load<uint32_t>(kTimerCount);
                    link = ::ga2::field<uint32_t>(gptr<void>(record), 0x10u);
                }
            }
            ++expired;
            if (kept == 0u)
                ::ga2::field<uint32_t>(self, 0xcu) = link;
            else
                ::ga2::field<uint32_t>(gptr<void>(kept), 0x10u) = link;
            ::ga2::field<uint32_t>(gptr<void>(record), 0u) = 0u;
            ::ga2::field<uint32_t>(gptr<void>(record), 8u) = 0u;
            const uint32_t freeHead = ::ga2::field<uint32_t>(self, 8u);
            ::ga2::field<uint32_t>(gptr<void>(record), 0xcu) = 0u;
            ::ga2::field<uint32_t>(gptr<void>(record), 0x10u) = freeHead;
            ::ga2::field<uint32_t>(self, 8u) = record;
        }
        record = next;
    } while (record != 0u);
    ::ga2::field<uint32_t>(self, 0x10u) = ::ga2::field<uint32_t>(self, 0x10u) - static_cast<uint32_t>(expired);
    return expired;
}
GA2_END_DISC_NS
