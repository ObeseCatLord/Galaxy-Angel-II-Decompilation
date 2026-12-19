// t119, common: C00852, the per-frame pass over the keyed slot table (kData_Ptr_2badf0_t119, the table of t112's
// Common_ReleaseKeyedSlot_C00855: free head +0x28, intrusive list head +0x20, object pointers +0x2c, key words +0x82c, free stack
// +0x102c, free count +0x182c). Each object is asked through a vtable slot whether it is finished; the ones that are not get an
// update call, the finished ones give their key back (as C00855 does), leave the list and are released.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t119.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    struct VSlot
    {
        uint32_t self;
        uint32_t function;
    };
    // lw v1, 0(object); addiu v1, v1, slot; lh a0, 0(v1); lw v0, 4(v1); addu a0, object, a0
    VSlot slotOf(uint32_t object, uint32_t slot)
    {
        const uint32_t entry = at<uint32_t>(object) + slot;
        return VSlot{object + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(entry))), at<uint32_t>(entry + 4u)};
    }
}

// orig zettai 0x00130868, mugen-1 0x001311b0, mugen-2 0x00130f28, eigou-1 0x00131310, eigou-2 0x001311b0; cluster C00852
// Descriptive name. Does nothing unless the word +4 of the table (an owner object) is not zero and the word +8 is zero. Then
// Common_UpdateMatrixSource(owner, dt) runs and the list of the table (head word +0x20, sentinel = table + 0x20; a link is the
// word at +0 of the node, the object is node - 4) is walked, the next link being read before the object is touched. Per object
// the vtable slot +0x28 (halfword adjustment at +0, function at +4; ga2::call returning the whole v0) is asked: 0 calls the slot +0x20
// with (adjusted this, f12 = dt); a non-zero answer, with the key word of the object (word +0xC) equal to the slot's key word
// (index key & 0x1FF, words at table + 0x82C + 4 * index; the generation key >> 9 is advanced, 0x7FFFFF wrapping to 1) stores
// the new key word, hands the slot's pointer the free head (+0x28), pushes the index on the free stack (+0x102C + 4 * count)
// and counts it (+0x182C); either way a non-zero answer then unlinks the node (previous.next = next, next.previous = previous)
// and calls the slot +0x18 with (adjusted this, 3). The table pointer is read again wherever the listing reads it again. The
// original keeps dt in f20 (saved at +0x48 of its 0x50 byte frame: s0 +0 .. s7 +0x38, ra +0x40).
void Common_UpdateKeyedSlotObjects_C00852(float dt)
{
    ::ga2::GuestFrame frame(0x50u);
    auto *ctx = ::ga2::g_env.ctx;
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, 16u + i);
    w114::save(frame, 0x40, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x48u, std::bit_cast<uint32_t>(ctx->f[20]));
    ctx->f[20] = dt; // mov.s f20, f12
    const uint32_t tableWord = kData_Ptr_2badf0_t119;
    uint32_t table = at<uint32_t>(tableWord);
    const uint32_t owner = at<uint32_t>(table + 4u);
    if (owner != 0u && at<uint32_t>(table + 8u) == 0u)
    {
        Common_UpdateMatrixSource(gptr<void>(owner), dt);
        table = at<uint32_t>(tableWord);
        const uint32_t sentinel = table + 0x20u; // s3
        uint32_t node = at<uint32_t>(sentinel);  // s0
        while (node != sentinel)
        {
            const uint32_t object = node - 4u; // s1
            const uint32_t next = at<uint32_t>(node); // s2
            const VSlot ask = slotOf(object, 0x28u);
            const uint64_t finished = ::ga2::call<uint64_t(gptr<void>)>(ask.function, gptr<void>(ask.self));
            if (finished == 0u)
            {
                const VSlot update = slotOf(object, 0x20u);
                ::ga2::call<void(gptr<void>, float)>(update.function, gptr<void>(update.self), dt);
            }
            else
            {
                const uint32_t key = at<uint32_t>(object + 0xCu); // t2
                const uint32_t base = at<uint32_t>(tableWord);    // a1
                const uint32_t index = key & 0x1FFu;              // a3
                const uint32_t offset = index << 2;               // t3
                const uint32_t pointers = base + 0x2Cu;           // t0
                const uint32_t head = base + 0x28u;               // t4
                const uint32_t keyWord = pointers + offset + 0x800u; // t1
                // sltiu index, 0x200 is always true after the mask
                const uint32_t current = at<uint32_t>(keyWord);
                const uint32_t generation = current >> 9;
                const uint32_t advanced = (generation != 0x7FFFFFu) ? generation + 1u : 1u;
                if (current == key)
                {
                    const uint32_t freeHead = at<uint32_t>(head);
                    at<uint32_t>(keyWord) = (advanced << 9) | index;
                    at<uint32_t>(pointers + offset) = freeHead;
                    const uint32_t count = at<uint32_t>(head + 0x1804u);
                    at<uint32_t>(pointers + (count << 2) + 0x1000u) = index;
                    const uint32_t counter = base + 0x182Cu;
                    at<uint32_t>(counter) = at<uint32_t>(counter) + 1u;
                }
                // unlink the node
                uint32_t following = at<uint32_t>(node);
                uint32_t previous = at<uint32_t>(node + 4u);
                at<uint32_t>(previous) = following;
                previous = at<uint32_t>(node + 4u);
                following = at<uint32_t>(node);
                at<uint32_t>(following + 4u) = previous;
                const VSlot release = slotOf(object, 0x18u);
                ::ga2::call<void(gptr<void>, int32_t)>(release.function, gptr<void>(release.self), 3);
            }
            node = next;
        }
    }
    ctx->f[20] = std::bit_cast<float>(::ga2::load<uint32_t>(frame.addr() + 0x48u)); // lwc1 f20, 0x48(sp)
}
GA2_END_DISC_NS
