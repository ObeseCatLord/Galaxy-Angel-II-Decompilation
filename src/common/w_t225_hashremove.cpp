// t225: removal from the chained hash table with callbacks.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0021b1b8, mugen-2 0x0021cc68; cluster C07233
// Removes the entry of *key. Table: +0 the functions (+0 compare(key, key): 0 = equal, +4 hash(key)), +4 bucket count,
// +8 entry count, +0xc bucket array; entry: +4 key, +8 value, +0xc next. On a removal the stored key replaces *key, the
// value goes to *value (when value is not 0), the entry is freed and the result is 1. An empty bucket clears *value and
// returns 0; a chain without the key returns 0 and leaves *value. Frame 0x30.
uint32_t Asn_RemoveEntry_C07233(gptr<void> table, gptr<uint32_t> key, gptr<uint32_t> value)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);
    const auto compare = [table](uint32_t a, uint32_t b)
    {
        const uint32_t functions = at<uint32_t>(table.addr);
        return ::ga2::call<uint64_t(uint32_t, uint32_t)>(at<uint32_t>(functions), a, b);
    };

    const uint32_t hash = ::ga2::call<uint32_t(uint32_t)>(at<uint32_t>(at<uint32_t>(table.addr) + 4u), at<uint32_t>(key.addr));
    const uint32_t buckets = at<uint32_t>(table.addr + 4u);
    if (buckets == 0u)
        trap::breakAt(kAddr_Asn_RemoveEntry_C07233 + 0x44u, kAddr_Asn_RemoveEntry_C07233 + 0x40u);
    const uint32_t offset = (buckets == 0u ? hash : hash % buckets) << 2;
    const uint32_t slot = offset + at<uint32_t>(table.addr + 0xcu);
    const uint32_t head = at<uint32_t>(slot);
    if (head == 0u)
    {
        if (value.addr != 0u)
            at<uint32_t>(value.addr) = 0u;
        return 0u;
    }

    const uint32_t wanted = at<uint32_t>(key.addr);
    const uint32_t stored = at<uint32_t>(head + 4u);
    if (wanted == stored || compare(wanted, stored) == 0u)
    {
        const uint32_t bucket = offset + at<uint32_t>(table.addr + 0xcu);
        const uint32_t next = at<uint32_t>(head + 0xcu);
        const uint32_t left = at<uint32_t>(table.addr + 8u) - 1u;
        at<uint32_t>(bucket) = next;
        at<uint32_t>(table.addr + 8u) = left;
        if (value.addr != 0u)
            at<uint32_t>(value.addr) = at<uint32_t>(head + 8u);
        at<uint32_t>(key.addr) = at<uint32_t>(head + 4u);
        (void)Asn_FreeBlock_C04487(gptr<void>(head));
        return 1u;
    }

    uint32_t previous = head;
    uint32_t entry = at<uint32_t>(head + 0xcu);
    while (entry != 0u)
    {
        const uint32_t candidate = at<uint32_t>(entry + 4u);
        const uint32_t search = at<uint32_t>(key.addr);
        if (candidate == search || compare(candidate, search) == 0u)
        {
            const uint32_t found = at<uint32_t>(previous + 0xcu);
            const uint32_t left = at<uint32_t>(table.addr + 8u) - 1u;
            at<uint32_t>(previous + 0xcu) = at<uint32_t>(found + 0xcu);
            at<uint32_t>(table.addr + 8u) = left;
            if (value.addr != 0u)
                at<uint32_t>(value.addr) = at<uint32_t>(found + 8u);
            at<uint32_t>(key.addr) = at<uint32_t>(found + 4u);
            (void)Asn_FreeBlock_C04487(gptr<void>(found));
            return 1u;
        }
        previous = at<uint32_t>(previous + 0xcu);
        entry = at<uint32_t>(previous + 0xcu);
    }
    return 0u;
}
#endif
GA2_END_DISC_NS
