// Wave t133, axl: C04992, the copy of a clump entry array (source file plg_skin/plg_skin_clump.c, string anchor; the same file as C04994).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t133.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // lw / addu / addiu results are sign-extended into the 64-bit register
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x00242388, mugen-1 0x0025bf88, mugen-2 0x00243e38, eigou-1 0x00268c88, eigou-2 0x0025cff8; cluster C04992
// Descriptive name (source plg_skin/plg_skin_clump.c). With the global offset word kData_Word_C04994_Offset_t133 (the same word as
// C04994) the record src = a1 + offset (+0 array pointer, +4 count) is copied to dst = a0 + offset: an empty source clears dst
// (+0, +4) and returns. Otherwise the array (count entries of the size word kData_Word_C04992_ElemSize_t133) is allocated by the
// function in slot +4 of the heap record a2 (a2 +0 = heap; arguments heap, size, 0x10, string A, the file name string, 0x126) and
// copied with Libc_memcpy; each copied entry's word +4, when non-zero, is replaced by Axl_FindClumpEntry_C04854(a0, the word it
// points to); finally the words +8 of the entries (entry stride 0x90) link each entry to the next one when that one's first word
// is non-zero (0 otherwise), the last one gets 0. The second walk is kept with the register widths of the original: a count
// of 0 makes its limit -1 (64-bit). v0 = 1. Frame 0x30: s0 .. s4 at +0 .. +0x20, ra at +0x28.
uint32_t Axl_CopyClumpEntries_C04992(gptr<void> a0, gptr<void> a1, gptr<void> a2)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kRa);
    const uint32_t offset = at<uint32_t>(kData_Word_C04994_Offset_t133);
    const uint32_t src = a1.addr + offset; // s0
    const uint32_t dst = a0.addr + offset; // s2
    if (at<uint32_t>(src) == 0u)
    {
        at<uint32_t>(dst + 4u) = 0u;
        at<uint32_t>(dst) = 0u;
        return 1u;
    }
    uint32_t count = at<uint32_t>(src + 4u); // v1
    at<uint32_t>(dst + 4u) = count;
    const uint32_t heap = field<uint32_t>(a2, 0u);
    const uint32_t allocate = field<uint32_t>(a2, 4u);
    const uint32_t elementSize = at<uint32_t>(kData_Word_C04992_ElemSize_t133);
    const uint64_t block = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
        allocate, widen(heap), widen(count * elementSize), 0x10u, kData_Str_C04992_A_t133, kData_Str_C04994_t133, 0x126u);
    count = at<uint32_t>(dst + 4u);
    const uint32_t copySize = count * at<uint32_t>(kData_Word_C04992_ElemSize_t133);
    at<uint32_t>(dst) = static_cast<uint32_t>(block);
    (void)Libc_memcpy(gptr<void>(static_cast<uint32_t>(block)), gptr<const void>(at<uint32_t>(src)), copySize);
    uint32_t from = at<uint32_t>(src); // s1
    uint32_t array = at<uint32_t>(dst); // t0
    uint32_t v1 = at<uint32_t>(dst + 4u);
    uint32_t to = array; // s0
    if (v1 != 0u)
    {
        uint32_t index = 0u; // s3
        do
        {
            at<uint32_t>(to + 4u) = 0u;
            const uint32_t pointer = at<uint32_t>(from + 4u);
            from += 0x90u;
            if (pointer != 0u)
            {
                const gptr<void> found = Axl_FindClumpEntry_C04854(a0, widen(at<uint32_t>(pointer)));
                v1 = at<uint32_t>(dst + 4u);
                at<uint32_t>(to + 4u) = found.addr;
            }
            ++index;
            to += 0x90u;
        } while (index < v1);
        array = at<uint32_t>(dst);
    }
    const uint64_t limit = widen(v1 - 1u); // t1 (addiu v0, v1, -1)
    uint64_t counter = 0u;                  // a3
    if (limit != 0u)
    {
        uint32_t entry = array; // a2
        do
        {
            const uint32_t next = entry + 0x90u; // v1
            counter = widen(static_cast<uint32_t>(counter) + 1u);
            const uint32_t first = at<uint32_t>(next);
            at<uint32_t>(entry + 8u) = first != 0u ? next : 0u;
            entry = next;
        } while (counter < limit);
    }
    const uint32_t last = ((static_cast<uint32_t>(counter) * 9u) << 4) + array;
    at<uint32_t>(last + 8u) = 0u;
    return 1u;
}

GA2_END_DISC_NS
