// libgcc exception frame support (wave t88): add_fdes of the unwinder (symbol database match), which gathers the frame
// description entries of one object into an array while tracking the lowest and highest pc covered.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00262260, mugen-1 0x0027de68, mugen-2 0x00263d10, eigou-1 0x0028abe8, eigou-2 0x0027eed8; cluster C05562
// add_fdes (SDK symbol database match). `fde` points at the first entry of a list of length-prefixed records (the word at +0 is
// the length of the rest of the record, 0 ends the list; the next record starts at length + 4 bytes on). A record with a nonzero
// CIE pointer (+4) and a nonzero pc_begin (+8) is a frame description entry: when the word at `array` is nonzero it is the
// pointer table and the record is appended (table[count] = fde, count = word array + 4 incremented), the length is read again
// after that store; the minimum of *beginOut and pc_begin and the maximum of *endOut and pc_begin + pc_range (+0xc) are kept
// (unsigned 32 bit compares). *beginOut and *endOut are written when the walk ends, in that order, also for an empty list.
void Libgcc_add_fdes_C05562(gptr<void> fde, gptr<void> array, gptr<uint32_t> beginOut, gptr<uint32_t> endOut)
{
    uint32_t length = field<uint32_t>(fde, 0);
    uint32_t lowest = *beginOut;
    uint32_t highest = *endOut;
    uint32_t record = fde.addr;
    if (length != 0u)
    {
        do
        {
            if (at<uint32_t>(record + 4u) != 0u)
            {
                const uint32_t pcBegin = at<uint32_t>(record + 8u);
                if (pcBegin != 0u)
                {
                    const bool below = pcBegin < lowest;
                    const uint32_t table = field<uint32_t>(array, 0);
                    uint32_t range = 0u;
                    if (table == 0u)
                    {
                        range = at<uint32_t>(record + 0xCu);
                    }
                    else
                    {
                        const uint32_t count = field<uint32_t>(array, 4);
                        field<uint32_t>(array, 4) = count + 1u;
                        at<uint32_t>((count << 2) + table) = record;
                        length = at<uint32_t>(record);
                        range = at<uint32_t>(record + 0xCu);
                    }
                    if (below)
                        lowest = pcBegin;
                    const uint32_t end = pcBegin + range;
                    if (highest < end)
                        highest = end;
                }
            }
            record = record + length + 4u;
            length = at<uint32_t>(record);
        } while (length != 0u);
    }
    *beginOut = lowest;
    *endOut = highest;
}
GA2_END_DISC_NS
