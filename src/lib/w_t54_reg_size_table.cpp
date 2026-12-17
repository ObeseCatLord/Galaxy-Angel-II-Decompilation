// t54: libgcc's init_reg_size_table (SDK symbol database match, all five discs): fills the table of the byte sizes of the
// machine registers (the DWARF unwinder's reg size table) and sets its ready flag.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t54.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    struct SizeRange
    {
        uint32_t first, last; // register numbers, both included
        uint8_t size;
    };
    // Entries 0-30 get 8, 31 is left as it is, 32-63 get 4, 64-66 get 16, 67-75 get 4, 76-78 get 8, 79-89 get 0 and 90-121 get 8.
    constexpr SizeRange kRanges[] = {
        {0x00, 0x1E, 8}, {0x20, 0x3F, 4}, {0x40, 0x42, 16}, {0x43, 0x4B, 4}, {0x4C, 0x4E, 8}, {0x4F, 0x59, 0}, {0x5A, 0x79, 8},
    };
}

// orig zettai 0x0025fe58, mugen-1 0x0027b9c0, mugen-2 0x00261908, eigou-1 0x00288740, eigou-2 0x0027ca30; cluster C05521
// Stores the size of every register in the 0x7a byte table (entry 0x1f is not touched) and 1 in the flag word after it. The
// original leaves the table address in v0; the function has no result.
void Libgcc_InitRegSizeTable()
{
    for (const SizeRange &range : kRanges)
        for (uint32_t reg = range.first; reg <= range.last; ++reg)
            ::ga2::at<uint8_t>(kData_Tbl_RegSize + reg) = range.size;
    ::ga2::at<uint32_t>(kData_Val_RegSizeReady) = 1u;
}

GA2_END_DISC_NS
