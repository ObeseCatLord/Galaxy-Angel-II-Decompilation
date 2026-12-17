// t57: small routines of the common library (a list unlink, a global object release, a slot search, a directory part copy).
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t57.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // A loaded word as the 64-bit register LW leaves it (sign-extended).
    uint64_t word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
}

// orig zettai 0x1027f0, mugen-1 0x102850, mugen-2 0x102878, eigou-1 0x102850, eigou-2 0x102850; cluster C00033
// descriptive name: unlinks the node self from the singly linked list of its owner. self is a whole register: it is compared
// with the sign-extended list words (the head, then every node of the walk) and addresses use its low 32 bits. The owner is
// the word at +0x10 of self (C00034); a null self or owner does nothing at all. The owner's head pointer is at +0x14 and the
// next pointer of a node at +0x18. An empty list clears +0x10 of self; when self is the head the owner's head becomes the
// next of self; else the list is walked and the word at +8 (not +0x18: kept as the listing has it) of the predecessor of self
// is set to the next of self. Every path that gets as far as the head clears +0x10 of self (also when self is not found).
void Common_UnlinkFromOwner_C00033(uint64_t self)
{
    if (self == 0u)
        return;
    const gptr<void> node(static_cast<uint32_t>(self));
    const int32_t owner = Common_GetWord_C00034(node);
    if (owner == 0)
        return;
    const gptr<void> ownerPtr(static_cast<uint32_t>(owner));
    const uint32_t head = field<uint32_t>(ownerPtr, 0x14);
    if (head == 0u)
    {
        field<uint32_t>(node, 0x10) = 0u;
        return;
    }
    if (word(head) == self)
        field<uint32_t>(ownerPtr, 0x14) = field<uint32_t>(node, 0x18);
    else
    {
        uint32_t previous = 0u;
        uint32_t current = head;
        while (current != 0u)
        {
            if (word(current) == self)
            {
                field<uint32_t>(gptr<void>(previous), 8) = field<uint32_t>(node, 0x18);
                break;
            }
            previous = current;
            current = field<uint32_t>(gptr<void>(current), 0x18);
        }
    }
    field<uint32_t>(node, 0x10) = 0u;
}

// orig zettai 0x128bb0, mugen-1 0x129428, mugen-2 0x129270, eigou-1 0x129588, eigou-2 0x129428; cluster C00712
// descriptive name: when the global pointer word Ptr_C00712_Object is non-null, releases that object through C00714 with
// flags 3 (bit 0: delete it) and then clears the word.
void Common_ReleaseGlobalObject_C00712()
{
    const gptr<void> word(kData_Ptr_C00712_Object);
    const uint32_t object = field<uint32_t>(word, 0);
    if (object == 0u)
        return;
    C00714(gptr<void>(object), 3u);
    field<uint32_t>(word, 0) = 0u;
}

// orig zettai 0x126e18, mugen-1 0x126fe8, mugen-2 0x126e98, eigou-1 0x1270a8, eigou-2 0x126fe8; cluster C00661
// descriptive name: looks at the words of four 0x48 byte records starting at +0xd4 of self (+0xfc on eigou-1) and returns
// the index (0..3) of the first one for which Common_LookupMaskedByte48 (C04302; the word passed sign-extended to 64 bits)
// returns 0; -1 when none does.
int32_t Common_FindZeroLookupSlot_C00661(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    uint32_t cursor = self.addr + 0xfcu;
#else
    uint32_t cursor = self.addr + 0xd4u;
#endif
    int32_t index = 0;
    for (;;)
    {
        const int32_t word = field<int32_t>(gptr<void>(cursor), 0);
        cursor += 0x48u;
        if (Common_LookupMaskedByte48(static_cast<uint64_t>(static_cast<int64_t>(word))) == 0)
            return index;
        ++index;
        if (!(index < 4))
            return -1;
    }
}

// orig zettai 0x10a708, mugen-1 0x10a768, mugen-2 0x10a788, eigou-1 0x10a768, eigou-2 0x10a768; cluster C00177
// descriptive name: copies the directory part of path (up to and including the last '/', else the last '\\') to dst. With a
// separator at index k (path + k): when k >= size (size is a whole signed register) strncpy(dst, path, size - 1) and a zero
// byte at dst + size - 1; else strncpy(dst, path, k + 1) as a tail call (no terminator). Without a separator dst[0] = 0 when
// size > 0. The result is the callee's strncpy result (dst) when a separator was found and 0 (the failed strrchr) otherwise.
gptr<char> Common_CopyDirectoryPart_C00177(gptr<char> dst, gptr<const char> path, int64_t size)
{
    gptr<char> separator = Libc_strrchr(path, 0x2f);
    if (separator.addr == 0u)
    {
        separator = Libc_strrchr(path, 0x5c);
        if (separator.addr == 0u)
        {
            if (size > 0)
                field<uint8_t>(gptr<void>(dst.addr), 0) = 0u;
            return separator;
        }
    }
    const int32_t index = static_cast<int32_t>(separator.addr - path.addr);
    if (static_cast<int64_t>(index) < size)
        return Libc_strncpy(dst, path, static_cast<uint32_t>(index) + 1u);
    const gptr<char> result = Libc_strncpy(dst, path, static_cast<uint32_t>(size) - 1u);
    field<uint8_t>(gptr<void>(dst.addr + static_cast<uint32_t>(size) - 1u), 0) = 0u;
    return result;
}
GA2_END_DISC_NS
