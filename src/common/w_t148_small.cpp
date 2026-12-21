// t148, common: four small routines of the gap areas start_to_memmgr (C00004), fileset_to_cidxread (C00223),
// filecache_to_screambank (C00741) and plg_skin_clump_to_scream (C04996). No symbols: the names are descriptive; every number that
// differs between the discs is a kData_ address (data_addr_wave_t148.h) taken from that disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t148.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x1003f8, mugen-1 0x100458, mugen-2 0x100480, eigou-1 0x100458, eigou-2 0x100458; cluster C00004
// Descriptive name: the main heap is carved out of Libc_Memalign(0x10, size) and initialised in the heap object (the tag word is
// the address of a global of its own); a non-zero second argument (the whole register is tested) then also initialises the pool
// object over that heap with the low word of it. Returns nothing.
void Common_InitHeapAndPool_C00004(uint32_t size, uint64_t poolArg)
{
    const gptr<void> memory = Libc_Memalign(0x10u, size);
    Common_HeapInit_C00012(gptr<void>(kData_Heap_2b6420_t148), memory.addr, size, kData_Tag_2d7180_t148);
    if (poolArg != 0u)
        Common_PoolInit_C00036(gptr<void>(kData_Pool_2b6490_t148), kData_Heap_2b6420_t148, static_cast<uint32_t>(poolArg));
}

// orig zettai 0x10dad8, mugen-1 0x10db40, mugen-2 0x10db58, eigou-1 0x10db40, eigou-2 0x10db40; cluster C00223
// Descriptive name: the file set record `set` is told the loaded data. Mode 0 (the whole register is tested): +0x1c = data,
// +0x24 = 1 and, when the file set the word +0xc points at starts with the magic 0x53545346 (the bytes "FSTS"), its header words
// (+4 count, +8 table offset, +0xc base delta) drive a relocation of the first word of each 0x10-byte table entry (entry word +=
// header + delta; the count is compared as the sign-extended word of the listing), then +8 = the table and +4 = the header. Mode 1
// (a beql on the whole register): +0x1c = data. Any other mode does nothing.
void Common_RelocateStsfFileSet_C00223(uint64_t mode, uint32_t data, gptr<void> set)
{
    if (mode == 0u)
    {
        field<uint32_t>(set, 0x1C) = data;
        field<uint32_t>(set, 0x24) = 1u;
        const uint32_t header = field<uint32_t>(set, 0xC);
        if (at<uint32_t>(header) != 0x53545346u)
            return;
        const uint32_t count = at<uint32_t>(header + 4u);
        const uint32_t tableOffset = at<uint32_t>(header + 8u);
        const uint32_t delta = at<uint32_t>(header + 0xCu);
        const uint32_t table = header + tableOffset;
        const uint32_t add = header + delta;
        const uint64_t limit = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(count))); // lw: sign-extended
        if (0u < limit)
        {
            uint64_t index = 0;
            uint32_t entry = table;
            do
            {
                const uint32_t word = at<uint32_t>(entry);
                ++index;
                at<uint32_t>(entry) = word + add;
                entry += 0x10u;
            } while (index < limit);
        }
        field<uint32_t>(set, 8) = table;
        field<uint32_t>(set, 4) = header;
    }
    else if (mode == 1u)
    {
        field<uint32_t>(set, 0x1C) = data;
    }
}

// orig zettai 0x12a540, mugen-1 0x12adb8, mugen-2 0x12ac00, eigou-1 0x12af18, eigou-2 0x12adb8; cluster C00741
// Descriptive name: the circular list whose head is the word at +0x78 of self (link word at +0 of each node) holds entries that start
// 0x88 bytes before their node; the first entry whose text (at its start) equals `name` (Libc_strcmp == 0) gives its word +0x80. 0 when no entry matches (or
// the matching entry sits at address 0).
uint32_t Common_FindWord80ByName_C00741(gptr<void> self, gptr<const char> name)
{
    const uint32_t head = self.addr + 0x78u;
    uint32_t node = at<uint32_t>(head);
    uint32_t entry = 0u;
    while (node != head)
    {
        const uint32_t candidate = node - 0x88u;
        if (Libc_strcmp(gptr<const char>(candidate), name) == 0)
        {
            entry = candidate;
            break;
        }
        node = at<uint32_t>(node);
    }
    if (entry == 0u)
        return 0u;
    return field<uint32_t>(gptr<void>(entry), 0x80);
}

// orig zettai 0x242760, mugen-1 0x25c360, mugen-2 0x244210, eigou-1 0x269060, eigou-2 0x25d3d0; cluster C04996
// Descriptive name: rebases one pointer word between two structures (gap file plg_skin_clump_to_scream). The global record gives two
// offsets (word +0x50 for the pointer words, +0x4c for the base words). The word at src + that offset, when it is not 0, is stored
// at dst + the same offset as (word - the base word at oldBase) + the base word at newBase. Returns 1.
uint32_t Game_RebasePointerWord_C04996(uint32_t dst, uint32_t src, uint32_t newBase, uint32_t oldBase)
{
    const uint32_t wordOffset = at<uint32_t>(kData_Obj_2cf8c0_t148 + 0x50u);
    const uint32_t baseOffset = at<uint32_t>(kData_Obj_2cf8c0_t148 + 0x4Cu);
    const uint32_t word = at<uint32_t>(src + wordOffset);
    const uint32_t target = dst + wordOffset;
    if (word != 0u)
    {
        const uint32_t oldWord = at<uint32_t>(oldBase + baseOffset);
        const uint32_t newWord = at<uint32_t>(newBase + baseOffset);
        at<uint32_t>(target) = newWord + (word - oldWord);
    }
    return 1u;
}
GA2_END_DISC_NS
