// t224: put (insert or update), clone and remove of the 16 byte hash table object of asn/st.c (C04466/C07237
// constructors, C07244/C04460 growth). Table: +0 traits block {compare(a, b) -> 0 when equal, hash(key)},
// +4 bucket count, +8 element count, +0xc buckets. Node: +0 hash, +4 key, +8 value, +0xc next. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sxHash224(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // Returns 1 when an entry with the key existed (its value is replaced), 0 when a node was added.
    int32_t put224(gptr<void> table, uint64_t key, uint32_t value, uint32_t base, void (*grow)(gptr<void>))
    {
        const uint32_t t = table.addr;
        const uint32_t hashFunction = load<uint32_t>(load<uint32_t>(t) + 4u);
        const uint64_t hash = ::ga2::call<uint64_t(uint64_t)>(hashFunction, key);
        const uint32_t h = static_cast<uint32_t>(hash);
        uint32_t count = load<uint32_t>(t + 4u);
        uint32_t remainder = h; // HI of a divu by zero is the dividend
        if (count == 0u)
            trap::breakAt(base + 0x4cu, base + 0x48u);
        else
            remainder = h % count;
        uint32_t node = load<uint32_t>(load<uint32_t>(t + 0xcu) + (remainder << 2u));
        if (node != 0u)
        {
            // the chain: equal hash (whole registers), then the same key word or compare() == 0
            const auto same = [&](uint32_t entry)
            {
                if (sxHash224(load<uint32_t>(entry)) != hash)
                    return false;
                const uint64_t stored = sxHash224(load<uint32_t>(entry + 4u));
                if (stored == key)
                    return true;
                const uint32_t compare = load<uint32_t>(load<uint32_t>(t));
                return ::ga2::call<uint64_t(uint64_t, uint64_t)>(compare, key, stored) == 0u;
            };
            if (!same(node))
            {
                for (;;)
                {
                    node = load<uint32_t>(node + 0xcu);
                    if (node == 0u || same(node))
                        break;
                }
            }
            if (node != 0u)
            {
                store<uint32_t>(node + 8u, value);
                return 1;
            }
            count = load<uint32_t>(t + 4u);
        }
        const int32_t elements = load<int32_t>(t + 8u);
        if (count == 0u)
            trap::breakAt(base + 0x10cu, base + 0x108u);
        if (!(trap::divLo(elements, static_cast<int32_t>(count)) < 6))
        {
            grow(table);
            const uint32_t grown = load<uint32_t>(t + 4u);
            if (grown == 0u)
            {
                trap::breakAt(base + 0x138u, base + 0x134u);
                remainder = h;
            }
            else
                remainder = h % grown;
        }
        const uint32_t added = C04484(0x10u).addr;
        const uint32_t buckets = load<uint32_t>(t + 0xcu);
        store<uint32_t>(added, h);
        store<uint32_t>(added + 4u, static_cast<uint32_t>(key));
        const uint32_t bucket = buckets + (remainder << 2u);
        store<uint32_t>(added + 8u, value);
        const uint32_t head = load<uint32_t>(bucket);
        const uint32_t elementsNow = load<uint32_t>(t + 8u);
        store<uint32_t>(added + 0xcu, head);
        store<uint32_t>(bucket, added);
        store<uint32_t>(t + 8u, elementsNow + 1u);
        return 0;
    }

    void savePut224(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x28u, w114::kS5);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x30u, w114::kRa);
    }

    void copy16_224(uint32_t to, uint32_t from)
    {
        uint8_t block[16];
        std::memcpy(block, &::ga2::at<uint8_t>(from), 16);
        std::memcpy(&::ga2::at<uint8_t>(to), block, 16);
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0021aeb8, mugen-2 0x0021c968; cluster C07231
// Put: replaces the value of the key's entry (returns 1) or adds one at the head of its bucket (returns 0), growing the
// table through C07244 when it holds 6 elements per bucket. Frame 0x40.
int32_t Common_HashTablePut_C07231(gptr<void> table, uint64_t key, uint32_t value)
{
    ::ga2::GuestFrame frame(0x40u);
    savePut224(frame);
    return put224(table, key, value, kAddr_Common_HashTablePut_C07231, &Common_RehashPrimeTable_C07244);
}
#else
// orig mugen-1 0x002346e8, eigou-1 0x002413e8, eigou-2 0x00235758; cluster C04459
// The asn/st.c instance of C07231 (growth through C04460; the file and line of the allocation are ignored by C04484).
int32_t Common_HashTablePut_C04459(gptr<void> table, uint64_t key, uint32_t value)
{
    ::ga2::GuestFrame frame(0x40u);
    savePut224(frame);
    return put224(table, key, value, kAddr_Common_HashTablePut_C04459, &Common_RehashPrimeTable_C04460);
}

// orig mugen-1 0x002349e8, eigou-1 0x002416e8, eigou-2 0x00235a58; cluster C04461
// Clone: a new table with the same traits and counts and copies of every node (each chain reversed). 0 when an allocation
// fails (the new bucket array and table are released, not the nodes copied before). Frame 0x50.
gptr<void> Common_HashTableClone_C04461(gptr<void> source)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x38u, 23u);
    w114::save(frame, 0x40u, w114::kRa);
    const uint32_t src = source.addr;
    const int32_t count = load<int32_t>(src + 4u);
    const uint32_t table = C04484(0x10u).addr;
    if (table == 0u)
        return gptr<void>(0u);
    copy16_224(table, src);
    const uint32_t array = Common_AllocZeroed_C04485(count, 4).addr;
    store<uint32_t>(table + 0xcu, array);
    if (array == 0u)
    {
        (void)Asn_FreeBlock_C04487(gptr<void>(table));
        return gptr<void>(0u);
    }
    uint32_t target = array;
    for (int32_t bucket = 0; bucket < count; ++bucket)
    {
        const uint32_t offset = static_cast<uint32_t>(bucket) << 2u;
        const uint32_t sourceArray = load<uint32_t>(src + 0xcu);
        store<uint32_t>(target + offset, 0u);
        for (uint32_t node = load<uint32_t>(sourceArray + offset); node != 0u; node = load<uint32_t>(node + 0xcu))
        {
            const uint32_t copy = C04484(0x10u).addr;
            if (copy == 0u)
            {
                (void)Asn_FreeBlock_C04487(gptr<void>(load<uint32_t>(table + 0xcu)));
                (void)Asn_FreeBlock_C04487(gptr<void>(table));
                return gptr<void>(0u);
            }
            target = load<uint32_t>(table + 0xcu);
            copy16_224(copy, node);
            const uint32_t slot = target + offset;
            store<uint32_t>(copy + 0xcu, load<uint32_t>(slot));
            store<uint32_t>(slot, copy);
        }
    }
    return gptr<void>(table);
}

// orig mugen-1 0x00234b90, eigou-1 0x00241890, eigou-2 0x00235c00; cluster C04462
// Remove: unlinks and releases the entry of *key, hands back its value (*value, when given) and its stored key (*key) and
// returns 1. Without such an entry returns 0; only an empty bucket also clears *value. Frame 0x30.
int32_t Common_HashTableRemove_C04462(gptr<void> table, gptr<uint32_t> key, gptr<uint32_t> value)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t t = table.addr;
    const uint32_t keyAt = key.addr;
    const uint32_t out = value.addr;
    const uint32_t hashFunction = load<uint32_t>(load<uint32_t>(t) + 4u);
    const uint32_t hash =
        static_cast<uint32_t>(::ga2::call<uint64_t(uint64_t)>(hashFunction, sxHash224(load<uint32_t>(keyAt))));
    const uint32_t count = load<uint32_t>(t + 4u);
    uint32_t remainder = hash;
    if (count == 0u)
        trap::breakAt(kAddr_Common_HashTableRemove_C04462 + 0x44u, kAddr_Common_HashTableRemove_C04462 + 0x40u);
    else
        remainder = hash % count;
    const uint32_t buckets = load<uint32_t>(t + 0xcu);
    const uint32_t offset = remainder << 2u;
    uint32_t node = load<uint32_t>(buckets + offset);
    if (node == 0u)
    {
        if (out != 0u)
            store<uint32_t>(out, 0u);
        return 0;
    }
    const auto compare = [&](uint64_t first, uint64_t second)
    {
        const uint32_t function = load<uint32_t>(load<uint32_t>(t));
        return ::ga2::call<uint64_t(uint64_t, uint64_t)>(function, first, second);
    };
    const uint32_t wanted = load<uint32_t>(keyAt);
    const uint32_t headKey = load<uint32_t>(node + 4u);
    uint32_t headArray = buckets;
    bool isHead = wanted == headKey;
    if (!isHead && compare(sxHash224(wanted), sxHash224(headKey)) == 0u)
    {
        headArray = load<uint32_t>(t + 0xcu);
        isHead = true;
    }
    if (isHead)
    {
        const uint32_t elements = load<uint32_t>(t + 8u);
        const uint32_t next = load<uint32_t>(node + 0xcu);
        store<uint32_t>(headArray + offset, next);
        store<uint32_t>(t + 8u, elements - 1u);
        if (out != 0u)
            store<uint32_t>(out, load<uint32_t>(node + 8u));
        store<uint32_t>(keyAt, load<uint32_t>(node + 4u));
        (void)Asn_FreeBlock_C04487(gptr<void>(node));
        return 1;
    }
    // node is the predecessor of the candidate
    for (uint32_t candidate = load<uint32_t>(node + 0xcu); candidate != 0u;)
    {
        const uint32_t stored = load<uint32_t>(candidate + 4u);
        const uint32_t searched = load<uint32_t>(keyAt);
        bool equal = stored == searched;
        if (!equal && compare(sxHash224(stored), sxHash224(searched)) == 0u)
        {
            candidate = load<uint32_t>(node + 0xcu);
            equal = true;
        }
        if (equal)
        {
            const uint32_t elements = load<uint32_t>(t + 8u);
            const uint32_t next = load<uint32_t>(candidate + 0xcu);
            store<uint32_t>(node + 0xcu, next);
            store<uint32_t>(t + 8u, elements - 1u);
            if (out != 0u)
                store<uint32_t>(out, load<uint32_t>(candidate + 8u));
            store<uint32_t>(keyAt, load<uint32_t>(candidate + 4u));
            (void)Asn_FreeBlock_C04487(gptr<void>(candidate));
            return 1;
        }
        node = load<uint32_t>(node + 0xcu);
        candidate = load<uint32_t>(node + 0xcu);
    }
    return 0;
}
#endif
GA2_END_DISC_NS
