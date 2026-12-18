// SDK-area functions of wave t83: the SIF RPC serve data removal (sceSifRemoveRpc, C05879), the table entry allocator that
// brackets its search with DIntr / EIntr (C05863), the three-word comparison C05895 beside Sce_ThreeWordsAllDiffer (C05939), and
// the libgs store image packet setup sceGsSetDefStoreImage (C05124). Names are SDK symbol database matches where the dossiers
// give one, descriptive otherwise.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t83.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x00274578, mugen-1 0x00290178, mugen-2 0x00276038, eigou-1 0x0029cef8, eigou-2 0x002911f8; cluster C05895
// Three 4-byte memcmps in order: (Word_833ba8, Word_2d2518), (Word_833ba8, *Ptr_2d25d0), (Word_2d2518, *Ptr_2d25d0), where
// *Ptr_2d25d0 is the pointer stored in that word (re-read before each use). An equal pair in the first two ends the function with
// 0; the result is whether the third differs (1) or not (0). The same shape as Sce_ThreeWordsAllDiffer (C05939), which
// compares Word_834068 instead. Descriptive name.
int32_t Sce_ThreeWordsAllDiff_C05895()
{
    const gptr<const void> a(kData_Word_833ba8_t83);
    const gptr<const void> b(kData_Word_2d2518_t83);
    if (Libc_memcmp(a, b, 4u) == 0)
        return 0;
    if (Libc_memcmp(a, gptr<const void>(at<uint32_t>(kData_Ptr_2d25d0_t83)), 4u) == 0)
        return 0;
    return Libc_memcmp(b, gptr<const void>(at<uint32_t>(kData_Ptr_2d25d0_t83)), 4u) != 0 ? 1 : 0;
}

// orig zettai 0x002737d8, mugen-1 0x0028f3d8, mugen-2 0x00275298, eigou-1 0x0029c158, eigou-2 0x00290458; cluster C05879
// sceSifRemoveRpc(sd, qd) (SDK symbol match), with interrupts disabled: unlinks the serve data sd from the chain of the queue qd
// (head word at qd + 8, links at +0x38; the register comparisons are on the whole 64 bit registers, so sd is a u64 and the
// words read with LW are compared sign-extended). The head is replaced by sd's link; otherwise the chain is walked and the
// node in front of sd takes sd's link. Returns the node that pointed at sd, sd itself when it was the head, or 0 when it is not
// in the chain; EIntr's result is discarded.
gptr<void> sceSifRemoveRpc(uint64_t sd, gptr<void> qd)
{
    (void)DIntr();
    uint64_t node = widen(field<uint32_t>(qd, 8));
    if (node == sd)
    {
        field<uint32_t>(qd, 8) = at<uint32_t>(static_cast<uint32_t>(node) + 0x38u);
    }
    else if (node != 0u)
    {
        uint64_t next = widen(at<uint32_t>(static_cast<uint32_t>(node) + 0x38u));
        if (next == sd)
        {
            at<uint32_t>(static_cast<uint32_t>(node) + 0x38u) = at<uint32_t>(static_cast<uint32_t>(sd) + 0x38u);
        }
        else
        {
            for (;;)
            {
                node = next;
                if (node == 0u)
                    break;
                const uint64_t following = widen(at<uint32_t>(static_cast<uint32_t>(node) + 0x38u));
                if (following == sd)
                {
                    at<uint32_t>(static_cast<uint32_t>(node) + 0x38u) = at<uint32_t>(static_cast<uint32_t>(sd) + 0x38u);
                    break;
                }
                next = following;
            }
        }
    }
    (void)EIntr();
    return gptr<void>(static_cast<uint32_t>(node));
}

// orig zettai 0x00272c70, mugen-1 0x0028e870, mugen-2 0x00274730, eigou-1 0x0029b5f0, eigou-2 0x0028f8f0; cluster C05863
// Allocates a free entry of a table of 0x40 byte entries, with interrupts disabled. table: +0 id counter, +4 the entries, +8 their
// count (signed). The first entry whose flag word +0x10 has bit 0 clear is taken: +0x10 = (index << 16) | 5, the counter is
// incremented and its new value is the id (a counter that becomes 1 gives id 1 and is stored as old + 2), the entry's +0x14 is its
// own address and +0x18 the id. EIntr (result discarded) and the entry's address come back; with no free entry EIntr runs
// and 0 comes back. Descriptive name.
gptr<void> Sce_AllocTableEntry_C05863(gptr<void> table)
{
    (void)DIntr();
    int32_t index = 0;
    const int32_t count = static_cast<int32_t>(field<uint32_t>(table, 8));
    uint32_t entry = field<uint32_t>(table, 4);
    if (count > 0)
    {
        do
        {
            if ((at<uint32_t>(entry + 0x10u) & 1u) == 0u)
            {
                at<uint32_t>(entry + 0x10u) = (static_cast<uint32_t>(index) << 16) | 5u;
                const uint32_t old = field<uint32_t>(table, 0);
                uint32_t id = old + 1u;
                field<uint32_t>(table, 0) = id;
                if (id == 1u)
                {
                    id = 1u;
                    field<uint32_t>(table, 0) = old + 2u;
                }
                at<uint32_t>(entry + 0x14u) = entry;
                at<uint32_t>(entry + 0x18u) = id;
                (void)EIntr();
                return gptr<void>(entry);
            }
            ++index;
            entry += 0x40u;
        } while (index < count);
    }
    (void)EIntr();
    return gptr<void>(0u);
}
GA2_END_DISC_NS
