// Wave t226, common: the copy of a chained hash table. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace
{
    using ::ga2::load;
    using ::ga2::store;

    // ldl / ldr of both doublewords, then sdl / sdr: 16 bytes, read before the first write.
    void copy16_226(uint32_t to, uint32_t from)
    {
        uint8_t block[16];
        std::memcpy(block, &::ga2::at<uint8_t>(from), 16);
        std::memcpy(&::ga2::at<uint8_t>(to), block, 16);
    }
}

// orig zettai 0x0021b060, mugen-2 0x0021cb10; cluster C07232
// Copies a hash table (+4 bucket count, +0xc bucket array) with its 16 byte chain nodes (+0xc next); each copy's chain is
// in reverse order. Null when the table or a node cannot be had; a failed node releases the new array and table, the
// nodes already copied stay allocated. Frame 0x40: s0..s5 +0..+0x28, ra +0x30.
::ga2::gptr<void> Common_CloneHashTable_C07232(::ga2::gptr<const void> source)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t from = source.addr;
    const uint32_t buckets = load<uint32_t>(from + 4u);
    const uint32_t table = C04484(0x10u).addr;
    if (table == 0u)
        return gptr<void>(0u);
    copy16_226(table, from);
    uint32_t array = Common_AllocZeroed_C04485(static_cast<int32_t>(buckets), 4).addr;
    store<uint32_t>(table + 0xcu, array);
    const auto release = [table] {
        (void)Asn_FreeBlock_C04487(gptr<void>(table));
        return gptr<void>(0u);
    };
    if (array == 0u)
        return release();
    for (int32_t i = 0; i < static_cast<int32_t>(buckets); ++i)
    {
        const uint32_t offset = static_cast<uint32_t>(i) << 2u;
        const uint32_t chains = load<uint32_t>(from + 0xcu);
        store<uint32_t>(offset + array, 0u);
        uint32_t node = load<uint32_t>(offset + chains);
        while (node != 0u)
        {
            const uint32_t copy = C04484(0x10u).addr;
            if (copy == 0u)
            {
                (void)Asn_FreeBlock_C04487(gptr<void>(load<uint32_t>(table + 0xcu)));
                return release();
            }
            const uint32_t current = load<uint32_t>(table + 0xcu);
            copy16_226(copy, node);
            array = current;
            store<uint32_t>(copy + 0xcu, load<uint32_t>(offset + current));
            store<uint32_t>(offset + current, copy);
            node = load<uint32_t>(node + 0xcu);
        }
    }
    return gptr<void>(table);
}
#endif
GA2_END_DISC_NS
