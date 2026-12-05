// Callers of other common-library natives (wave t5): a default blend set-up, the re-insertion of an object's sorted
// nodes shifted by a delta, and the store of a named record into a buffer. Names are descriptive.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00128d58, mugen-1 0x001295d0, mugen-2 0x00129418, eigou-1 0x00129730, eigou-2 0x001295d0; cluster C00717
// Common_SetBlend with the default arguments: a2 = 0x80000000 (lui 0x8000) and t = 0.5f (lui 0x3f00), the caller's third
// argument passed as `restart`; a mode of 0 returns at once. (v0 is the callee's, not meaningful.)
void Common_SetBlendDefault(gptr<void> self, int32_t mode, uint32_t restart)
{
    if (mode == 0)
        return;
    Common_SetBlend(self, mode, 0x80000000u, restart, ::ga2::floatFromBits(0x3f000000u));
}

// orig zettai 0x00121d10, mugen-1 0x00121f28, mugen-2 0x00121d90, eigou-1 0x00121f28, eigou-2 0x00121f28; cluster C00590
// For an object of kind 4 (the word at +8): walks its table of nodes (the pointer at +0x2c, the count in the word at +0x14
// of the object at +0x28) and calls Common_ReinsertSortedNode for each with the node's key (word +0xc) moved by delta, in
// 64-bit register arithmetic as the original does it (a key above 0x7ffffffe is treated as unsigned and a positive delta
// that would overflow loads -1 first; a negative sum from a small key becomes the delta itself). Returns 1, or 0 for a
// null object or another kind.
uint32_t Common_ReinsertNodesShifted(gptr<void> head, gptr<void> obj, int32_t delta)
{
    if (obj.addr == 0)
        return 0;
    if (field<uint32_t>(obj, 8) != 4u)
        return 0;
    const uint32_t count = field<uint32_t>(gptr<void>(field<uint32_t>(obj, 0x28)), 0x14);
    const uint64_t s0 = static_cast<uint64_t>(static_cast<int64_t>(delta)); // the register holds the sign-extended word
    uint32_t i = 0;
    while (i < count)
    {
        const gptr<void> table(field<uint32_t>(obj, 0x2c));
        const gptr<void> node(field<uint32_t>(table, i * 4u));
        uint64_t a2 = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(field<uint32_t>(node, 0xc))));
        ++i;
        const auto add32 = [](uint64_t x, uint64_t y) {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(x + y))));
        };
        bool common = true; // the code from the second `lui v0, 0x8000` on
        if (!(0x7ffffffeull < a2))
        {
            if (static_cast<int64_t>(s0) < 0)
            {
                if (static_cast<int64_t>(add32(a2, s0)) < 0)
                {
                    a2 = 0; // delay slot of the branch to the final addu
                    a2 = add32(a2, s0);
                    common = false;
                }
            }
        }
        if (common)
        {
            const uint64_t v0 = 0xffffffff80000000ull; // lui v0, 0x8000
            if (!(v0 < a2))
            {
                a2 = add32(a2, s0);
            }
            else if (static_cast<int64_t>(s0) <= 0)
            {
                a2 = add32(a2, s0);
            }
            else
            {
                const uint64_t room = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(0xffffffffu - static_cast<uint32_t>(a2))));
                if (room < s0)
                    a2 = 0xffffffffffffffffull; // movn a2, v1(-1), v0
                a2 = add32(a2, s0);
            }
        }
        Common_ReinsertSortedNode(head, node, static_cast<uint32_t>(a2), 0);
    }
    return 1;
}

// orig zettai 0x0021cb08, mugen-1 0x00236500, mugen-2 0x0021e5b8, eigou-1 0x00243200, eigou-2 0x00237570; cluster C04492
// Stores the record rec (the word +0, the halfword +8 a count of 4-byte slots, the halfword +0xa the expected n, the
// word +0xc) for the name p into the buffer self (words +4 start, +8 size, +0xc and +0x1c the current and previous record
// pointers, +0x10 lowest and +0x18 highest record, +0x20 the saved word): 7 when n is not the halfword at +0xa, 0xb when
// the record does not fit (both after a Common_GetIndexedPtrBounded(p, *rec) whose result is dropped), else 0. With a
// non-zero flag the record goes to the current pointer (+0xc), else to the previous one (+0x1c); for n > 0 the n words
// before the current pointer are moved behind its 0x30-byte header, the header gets the name (strcpy at +4, unless the
// pointer at +0x24 already is p and flag is 0), the count at +0x2a and the halfword at +0x28.
uint32_t Common_StoreRecord(gptr<void> self, gptr<void> p, gptr<void> rec, int32_t n, uint32_t flag)
{
    uint32_t a2 = field<uint16_t>(rec, 0xa);
    const uint32_t v1 = a2;
    if (static_cast<int64_t>(n) != static_cast<int64_t>(static_cast<int16_t>(a2)))
    {
        (void)Common_GetIndexedPtrBounded(p, field<int32_t>(rec, 0));
        return 7;
    }
    const uint32_t s0 = flag == 0 ? field<uint32_t>(self, 0x1c) : field<uint32_t>(self, 0xc);
    const uint32_t off = static_cast<uint32_t>(static_cast<int32_t>(v1 << 16) >> 14);
    const uint32_t need = s0 + off + 0x30u;
    const uint32_t have = field<uint32_t>(self, 4) + field<uint32_t>(self, 8);
    if (have < need)
    {
        (void)Common_GetIndexedPtrBounded(p, field<int32_t>(rec, 0));
        return 0xb;
    }
    const uint32_t s4 = static_cast<uint32_t>(n) << 2;
    if (n > 0)
    {
        Libc_memmove(gptr<void>(s0 + 0x30u), gptr<const void>(field<uint32_t>(self, 0xc) - s4), s4);
        a2 = field<uint16_t>(rec, 0xa);
    }
    const gptr<void> s0p(s0);
    field<uint16_t>(s0p, 0x28) = static_cast<uint16_t>(a2);
    if (flag != 0)
    {
        const uint32_t cur = field<uint32_t>(self, 0x1c);
        const uint32_t end = field<uint32_t>(self, 0xc);
        field<uint32_t>(s0p, 0x24) = p.addr;
        field<uint32_t>(s0p, 0) = end - cur;
        Libc_strcpy(gptr<char>(s0 + 4u), gptr<const char>(p.addr + 4u));
        const uint32_t count = field<uint16_t>(rec, 8);
        const uint32_t saved = field<uint32_t>(self, 0x20);
        field<uint16_t>(s0p, 0x2a) = static_cast<uint16_t>(count);
        field<uint32_t>(s0p, 0x2c) = saved;
    }
    else
    {
        if (field<uint32_t>(s0p, 0x24) != p.addr)
        {
            field<uint32_t>(s0p, 0x24) = p.addr;
            Libc_strcpy(gptr<char>(s0 + 4u), gptr<const char>(p.addr + 4u));
        }
        field<uint16_t>(s0p, 0x2a) = field<uint16_t>(rec, 8);
    }
    const uint32_t slots = static_cast<uint32_t>(static_cast<int32_t>(field<int16_t>(rec, 8))) << 2;
    const uint32_t newEnd = s0 + slots + 0x30u;
    field<uint32_t>(self, 0xc) = newEnd;
    if (field<uint32_t>(self, 0x18) < newEnd)
        field<uint32_t>(self, 0x18) = newEnd;
    const uint32_t keep = field<uint32_t>(rec, 0xc);
    field<uint32_t>(self, 0x1c) = s0;
    field<uint32_t>(self, 0x20) = keep;
    if (s0 < field<uint32_t>(self, 0x10))
        field<uint32_t>(self, 0x10) = s0;
    return 0;
}
GA2_END_DISC_NS
