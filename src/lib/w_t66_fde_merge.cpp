// t66, lib: the libgcc frame-description-entry merge of the exception frame registration (SDK symbol fde_merge).
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x2619a0, mugen-1 0x27d5a8, mugen-2 0x263450, eigou-1 0x28a328, eigou-2 0x27e618; cluster C05554
// SDK symbol fde_merge (unwind-dw2-fde.c shape, the comparison inlined: the signed difference of the words at +8 of the two
// entries): merges the second vector (pointer array at +0, count at +4) into the first, from the back. Each element of the
// second vector, last to first, is inserted behind the elements of the first vector it does not precede: while the first
// vector has elements left and its last remaining element's key minus the inserted element's key (a 32 bit subtraction) is
// positive, that element moves up to the slot count + index; then the element is stored in the slot (remaining + index).
// The first vector's count (+4) becomes the sum. Nothing is written when the second vector is empty.
void Libgcc_fde_merge(::ga2::gptr<void> first, ::ga2::gptr<void> second)
{
    using ::ga2::field;
    using ::ga2::gptr;
    const uint32_t count2 = field<uint32_t>(second, 4);
    if (count2 == 0u)
        return;
    const uint32_t count1 = field<uint32_t>(first, 4);
    const uint32_t base1 = field<uint32_t>(first, 0);
    const uint32_t base2 = field<uint32_t>(second, 0);
    uint32_t cursor2 = base2 + (count2 << 2);
    uint32_t last1 = base1 + (count1 << 2) - 4u;
    uint32_t remaining = count1;
    uint32_t offset = count1 << 2;
    uint32_t index2 = count2;
    do
    {
        cursor2 -= 4u;
        index2 -= 1u;
        const uint32_t entry = field<uint32_t>(gptr<void>(cursor2), 0);
        if (remaining != 0u)
        {
            const uint32_t candidate = field<uint32_t>(gptr<void>(last1), 0);
            const uint32_t key = field<uint32_t>(gptr<void>(entry), 8);
            int32_t difference = static_cast<int32_t>(field<uint32_t>(gptr<void>(candidate), 8) - key);
            if (difference > 0)
            {
                uint32_t a2 = offset;
                uint32_t destination = a2 + (index2 << 2);
                uint32_t source = a2 + base1 - 4u;
                uint32_t moved = field<uint32_t>(gptr<void>(source), 0);
                for (;;)
                {
                    source -= 4u;
                    const uint32_t slot = destination + base1;
                    destination -= 4u;
                    a2 -= 4u;
                    remaining -= 1u;
                    field<uint32_t>(gptr<void>(slot), 0) = moved;
                    last1 -= 4u;
                    offset -= 4u;
                    if (remaining == 0u)
                        break;
                    const uint32_t next = field<uint32_t>(gptr<void>(base1 + a2 - 4u), 0);
                    difference = static_cast<int32_t>(field<uint32_t>(gptr<void>(next), 8) - key);
                    if (difference <= 0)
                        break;
                    moved = field<uint32_t>(gptr<void>(source), 0);
                }
            }
        }
        field<uint32_t>(gptr<void>(base1 + ((remaining + index2) << 2)), 0) = entry;
    } while (index2 != 0u);
    field<uint32_t>(first, 4) = count1 + count2;
}
GA2_END_DISC_NS
