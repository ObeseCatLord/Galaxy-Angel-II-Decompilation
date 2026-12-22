// Wave t175, common: linking an object into a task group by a new handle and unlinking it by that handle, and the insert of
// the 16 byte hash table object (two instances). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    uint64_t sx175t(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x00104e98, mugen-1 0x00104ef8, mugen-2 0x00104f20, eigou-1 0x00104ef8, eigou-2 0x00104ef8; cluster C00079
// descriptive name: takes a slot of the pool at `self` (C06081; the handle goes into the stack word), stores `object` in it,
// links the node at object +0x1c at the front (atFront != 0, a whole register) or the back of the list `group` (12 bytes
// each from self +0x30: head, tail, count), records the group at object +0x34 and inserts the handle into the trees at
// self +0x143c selected by the mask at object +0x40. Returns the handle, or the global word when there is no slot.
uint32_t Common_LinkObjectIntoGroup_C00079(gptr<void> self, gptr<void> object, uint32_t group, uint64_t atFront)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x30, w114::kRa);
    const uint32_t sp = frame.addr();
    at<uint32_t>(sp) = 0u;
    const uint32_t slot = Common_AcquireSlot_C06081(self, gptr<void>(sp));
    if (slot == 0u)
        return at<uint32_t>(kData_Word_NoSlotHandle_t175);
    const uint32_t obj = object.addr;
    at<uint32_t>(slot) = obj;
    const uint32_t node = obj != 0u ? obj + 0x1cu : 0u;
    const uint32_t list = self.addr + group * 12u + 0x30u;
    if (atFront != 0u)
    {
        if (at<uint32_t>(list) != 0u)
        {
            at<uint32_t>(node) = at<uint32_t>(list);
            at<uint32_t>(node + 4u) = 0u;
            at<uint32_t>(at<uint32_t>(list) + 4u) = node;
            at<uint32_t>(list) = node;
        }
        else
        {
            at<uint32_t>(list + 4u) = node;
            at<uint32_t>(list) = node;
            at<uint32_t>(node + 4u) = 0u;
            at<uint32_t>(node) = 0u;
        }
    }
    else
    {
        if (at<uint32_t>(list + 4u) != 0u)
        {
            at<uint32_t>(node + 4u) = at<uint32_t>(list + 4u);
            at<uint32_t>(node) = 0u;
            at<uint32_t>(at<uint32_t>(list + 4u)) = node;
            at<uint32_t>(list + 4u) = node;
        }
        else
        {
            at<uint32_t>(list + 4u) = node;
            at<uint32_t>(list) = node;
            at<uint32_t>(node + 4u) = 0u;
            at<uint32_t>(node) = 0u;
        }
    }
    at<uint32_t>(list + 8u) = at<uint32_t>(list + 8u) + 1u;
    at<uint32_t>(obj + 0x34u) = group;
    Common_InsertKeyInMaskedGroups_C00132(gptr<void>(self.addr + 0x143cu), at<uint32_t>(sp),
                                          gptr<const uint32_t>(obj + 0x40u));
    return at<uint32_t>(sp);
}

// orig zettai 0x00104fc8, mugen-1 0x00105028, mugen-2 0x00105050, eigou-1 0x00105028, eigou-2 0x00105028; cluster C00080
// descriptive name: the reverse of C00079. Looks the handle up; for an object, erases the handle from the trees, unlinks
// its node from its group list and, when C00125 says so, its node at +0x28 from the singly linked list at self +0x1430
// (head, tail at +0x1434, count at +0x1438), then releases the slot (C06100). Returns 1, or 0 for no object.
uint32_t Common_UnlinkObjectByHandle_C00080(gptr<void> self, uint32_t handle)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x20, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t s = self.addr;
    at<uint32_t>(sp) = handle;
    at<uint32_t>(sp + 4u) = handle;
    const uint32_t slot = HandleTable_Get(self, handle).addr;
    const uint32_t obj = slot != 0u ? at<uint32_t>(slot) : 0u;
    if (obj == 0u)
        return 0u;
    Common_EraseKeyFromMaskedGroups_C00140(gptr<void>(s + 0x143cu), at<uint32_t>(sp), gptr<const uint32_t>(obj + 0x40u));
    const uint32_t group = at<uint32_t>(obj + 0x34u);
    const uint32_t node = obj + 0x1cu;
    const uint32_t previous = at<uint32_t>(node + 4u);
    const uint32_t list = s + group * 12u + 0x30u;
    if (previous == 0u)
        at<uint32_t>(list) = at<uint32_t>(node);
    else
        at<uint32_t>(previous) = at<uint32_t>(node);
    const uint32_t next = at<uint32_t>(node);
    const uint32_t before = at<uint32_t>(node + 4u);
    if (next == 0u)
        at<uint32_t>(list + 4u) = before;
    else
        at<uint32_t>(next + 4u) = before;
    at<uint32_t>(node + 4u) = 0u;
    const uint32_t members = at<uint32_t>(list + 8u);
    at<uint32_t>(node) = 0u;
    at<uint32_t>(list + 8u) = members - 1u;

    if (Common_TestFlagBits3C(gptr<void>(obj)) != 0u)
    {
        const uint32_t second = obj + 0x28u;
        uint32_t current = at<uint32_t>(s + 0x1430u);
        if (current == second)
        {
            const uint32_t following = at<uint32_t>(current);
            const uint32_t count = at<uint32_t>(s + 0x1438u);
            at<uint32_t>(s + 0x1430u) = following;
            at<uint32_t>(current) = 0u;
            at<uint32_t>(s + 0x1438u) = count - 1u;
            if (at<uint32_t>(s + 0x1438u) == 0u)
                at<uint32_t>(s + 0x1434u) = 0u;
        }
        else if (current != 0u)
        {
            uint32_t trail = 0u;
            do
            {
                if (current == second)
                {
                    if (at<uint32_t>(s + 0x1434u) == current)
                        at<uint32_t>(s + 0x1434u) = trail;
                    const uint32_t count = at<uint32_t>(s + 0x1438u);
                    const uint32_t following = at<uint32_t>(current);
                    at<uint32_t>(trail) = following;
                    at<uint32_t>(s + 0x1438u) = count - 1u;
                    at<uint32_t>(current) = 0u;
                    break;
                }
                trail = current;
                current = at<uint32_t>(current);
            } while (current != 0u);
        }
    }
    Game_C06100(self, sx175t(at<uint32_t>(sp)));
    return 1u;
}

namespace
{
    // The shared body of the two inserts (table: +0 traits object whose vtable word +4 hashes a key, +4 bucket count, +8
    // element count, +0xc buckets; node: hash, key, value, next). The load factor test is signed, the bucket unsigned.
    gptr<void> insert175(gptr<void> table, uint64_t key, uint32_t value, uint32_t base, void (*grow)(gptr<void>))
    {
        const uint32_t t = table.addr;
        const uint32_t traits = at<uint32_t>(t);
        const uint32_t hashFunction = at<uint32_t>(traits + 4u);
        const uint32_t hash = ::ga2::call<uint32_t(uint64_t)>(hashFunction, key);
        const uint32_t n = at<uint32_t>(t + 4u);
        uint32_t remainder = hash; // HI of a divu by zero is the dividend
        if (n == 0u)
            trap::breakAt(base + 0x48u, base + 0x44u);
        else
            remainder = hash % n;
        const int32_t elements = at<int32_t>(t + 8u);
        if (n == 0u)
            trap::breakAt(base + 0x64u, base + 0x60u);
        if (!(trap::divLo(elements, static_cast<int32_t>(n)) < 6))
        {
            grow(table);
            const uint32_t grown = at<uint32_t>(t + 4u);
            if (grown == 0u)
            {
                trap::breakAt(base + 0x8cu, base + 0x88u);
                remainder = hash;
            }
            else
                remainder = hash % grown;
        }
        const uint32_t node = C04484(0x10u).addr;
        const uint32_t buckets = at<uint32_t>(t + 0xcu);
        at<uint32_t>(node) = hash;
        const uint32_t bucket = remainder * 4u + buckets;
        at<uint32_t>(node + 4u) = static_cast<uint32_t>(key);
        at<uint32_t>(node + 8u) = value;
        at<uint32_t>(t + 8u) = at<uint32_t>(t + 8u) + 1u;
        at<uint32_t>(node + 0xcu) = at<uint32_t>(bucket);
        at<uint32_t>(bucket) = node;
        return gptr<void>(node);
    }
    void saveInsert175(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kS3);
        w114::save(frame, 0x20, w114::kS4);
        w114::save(frame, 0x28, w114::kRa);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x002355b8, eigou-1 0x002422b8, eigou-2 0x00236628; cluster C04472
// descriptive name: the asn/st.c instance of the hash table insert (grows through C04460; the file and line it loads for
// the allocation are ignored by C04484). Returns the new node.
gptr<void> Common_HashTableInsert_C04472(gptr<void> table, uint64_t key, uint32_t value)
{
    ::ga2::GuestFrame frame(0x30u);
    saveInsert175(frame);
    return insert175(table, key, value, kAddr_Common_HashTableInsert_C04472, &Common_RehashPrimeTable_C04460);
}
#else
// orig zettai 0x0021baf0, mugen-2 0x0021d5a0; cluster C07241
// descriptive name: inserts (hash(key), key, value) at the head of its bucket, growing the table through C07244 when the
// element count reaches 6 per bucket. Returns the new node.
gptr<void> Common_HashTableInsert_C07241(gptr<void> table, uint64_t key, uint32_t value)
{
    ::ga2::GuestFrame frame(0x30u);
    saveInsert175(frame);
    return insert175(table, key, value, kAddr_Common_HashTableInsert_C07241, &Common_RehashPrimeTable_C07244);
}
#endif
GA2_END_DISC_NS
