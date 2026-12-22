// Wave t154, common: a chained hash table lookup and the pair (node vector destructor, node reference release).
// Names are descriptive (no symbols); every per-disc number comes from that disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t154.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t reg154(unsigned index)
    {
        return ::ga2::g_env.ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index])) : 0u;
    }

    uint64_t sign154(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x0021b818, mugen-1 0x002352d8, mugen-2 0x0021d2c8, eigou-1 0x00241fd8, eigou-2 0x00236348; cluster C04470
// descriptive name: find in a chained hash table. table: word +0 -> functions {+0 compare(key, nodeKey), +4 hash(key)}, +4
// bucket count, +0xc bucket heads. Nodes: {hash, key, value, next}. A node matches when its hash equals the whole v0 of hash()
// and its key equals the whole key register or compare() returns 0. Returns 1 (and stores the value at out when out != 0), else 0.
uint64_t Common_HashTableFind_C04470(gptr<void> table, uint64_t key, uint64_t out)
{
    ::ga2::GuestFrame frame(0x30u);
    for (unsigned i = 0; i < 5u; ++i)
        store<uint64_t>(frame.addr() + 8u * i, reg154(16u + i));
    store<uint64_t>(frame.addr() + 0x28u, reg154(31u));

    const uint32_t self = table.addr;
    const uint64_t hash = ::ga2::call<uint64_t(uint64_t)>(load<uint32_t>(load<uint32_t>(self) + 4u), key);
    const uint32_t buckets = load<uint32_t>(self + 4u);
    uint32_t index = static_cast<uint32_t>(hash);
    if (buckets == 0u)
    {
        // divu by zero leaves the dividend in HI; `break 0, 7` sits in the slot of the branch at entry + 0x44.
        if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
        {
            const uint32_t branch = kAddr_Common_HashTableFind_C04470 + 0x44u;
            ctx->lo = UINT64_MAX;
            ctx->hi = sign154(index);
            const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
            ctx->branch_pc = branch;
            ctx->pc = branch + 4u;
            ctx->in_delay_slot = true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->in_delay_slot = false;
            ctx->pc = savedPc;
        }
    }
    else
        index %= buckets;

    uint32_t node = load<uint32_t>(load<uint32_t>(self + 0xCu) + (index << 2));
    if (node == 0u)
        return 0u;

    const auto matches = [&](uint32_t candidate) {
        const uint64_t nodeKey = sign154(load<uint32_t>(candidate + 4u));
        if (key == nodeKey)
            return true;
        return ::ga2::call<uint64_t(uint64_t, uint64_t)>(load<uint32_t>(load<uint32_t>(self)), key, nodeKey) == 0u;
    };

    bool found = sign154(load<uint32_t>(node)) == hash && matches(node);
    while (!found)
    {
        const uint32_t next = load<uint32_t>(node + 0xCu);
        if (next == 0u)
            return 0u;
        if (sign154(load<uint32_t>(next)) == hash)
        {
            const uint64_t nodeKey = sign154(load<uint32_t>(next + 4u));
            if (key != nodeKey)
            {
                const uint64_t differs =
                    ::ga2::call<uint64_t(uint64_t, uint64_t)>(load<uint32_t>(load<uint32_t>(self)), key, nodeKey);
                // the slot of the bnez reloads the link from the previous node after the call
                const uint32_t again = load<uint32_t>(node + 0xCu);
                node = again;
                if (differs != 0u)
                    continue;
            }
            else
                node = next;
            found = true;
            break;
        }
        node = next;
    }
    if (node == 0u)
        return 0u;
    if (out != 0u)
        store<uint32_t>(static_cast<uint32_t>(out), load<uint32_t>(node + 8u));
    return 1u;
}

// orig zettai 0x00114e70, mugen-1 0x00114f38, mugen-2 0x00114ef0, eigou-1 0x00114f38, eigou-2 0x00114f38; cluster C00370
// descriptive name (common/repalloc.h line 0x86): destructor of an object holding a vector of node pointers [+4, +8). A node
// of kind 4 (word +0) releases the reference it holds at +0x24 (C00376) before it is freed (C00060). The vector's block goes
// to the default heap; bit 0 of flags frees the object itself.
void Common_DestroyNodeVector_C00370(gptr<void> self, uint32_t flags)
{
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned i = 0; i < 4u; ++i)
        store<uint64_t>(frame.addr() + 0x10u + 8u * i, reg154(16u + i));
    store<uint64_t>(frame.addr() + 0x30u, reg154(31u));

    uint32_t cursor = load<uint32_t>(self.addr + 4u);
    if (cursor != load<uint32_t>(self.addr + 8u))
    {
        uint32_t node = load<uint32_t>(cursor);
        for (;;)
        {
            if (load<uint32_t>(node) == 4u)
            {
                const uint32_t child = load<uint32_t>(node + 0x24u);
                if (child != 0u)
                {
                    (void)Common_ReleaseNodeRef_C00376(sign154(child));
                    node = load<uint32_t>(cursor);
                }
            }
            cursor += 4u;
            (void)C00060(gptr<void>(node));
            if (cursor == load<uint32_t>(self.addr + 8u))
                break;
            node = load<uint32_t>(cursor);
        }
    }
    const uint32_t block = load<uint32_t>(self.addr + 4u);
    store<uint32_t>(frame.addr(), block);
    if (block != 0u)
        (void)C00024(gptr<void>(kData_Heap_Default_t154), gptr<void>(block), sign154(kData_Str_RepallocFile_C00370_t154), 0x86u);
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

// orig zettai 0x00115900, mugen-1 0x001159c8, mugen-2 0x00115980, eigou-1 0x001159c8, eigou-2 0x001159c8; cluster C00376
// descriptive name: drops one reference (count word +0x24); at zero or below the object is destroyed and freed by C00370
// (flags 3) unless the whole a0 register is 0. Returns the new count.
int32_t Common_ReleaseNodeRef_C00376(uint64_t object)
{
    ::ga2::GuestFrame frame(0x10u);
    store<uint64_t>(frame.addr(), reg154(16u));
    store<uint64_t>(frame.addr() + 8u, reg154(31u));
    const uint32_t address = static_cast<uint32_t>(object);
    const int32_t count = static_cast<int32_t>(load<uint32_t>(address + 0x24u) - 1u);
    store<int32_t>(address + 0x24u, count);
    if (count <= 0 && object != 0u)
        Common_DestroyNodeVector_C00370(gptr<void>(address), 3u);
    return count;
}

GA2_END_DISC_NS
