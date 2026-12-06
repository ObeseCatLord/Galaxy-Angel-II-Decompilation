// The classification of the named-table blocks (wave t17): C00955 searches the same four names and the 0x30-byte name list
// as Common_NamedBlocksFit (src/common/w_t9_misc.cpp) and returns a small status. Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_wave_t5.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    // The original's search loop (repeated seven times in it): the named table has entries of 0x40 bytes (word at +0, name at
    // +0x10; kData_NamedTableEntries_7ea410 is the first word). The count word is tested once, then again after every
    // strcmp; the word of the first entry whose name equals `name`, or -1.
    int32_t findNamedWord(uint32_t name)
    {
        if (!(at<int32_t>(kData_NamedTableCount_2bcaa4) > 0))
            return -1;
        int32_t i = 0;
        do
        {
            const int32_t r = Libc_strcmp(gptr<const char>(kData_NamedTableEntries_7ea410 + 0x10u + (static_cast<uint32_t>(i) << 6)),
                                          gptr<const char>(name));
            const int32_t count = at<int32_t>(kData_NamedTableCount_2bcaa4);
            const uint32_t entry = static_cast<uint32_t>(i) << 6;
            i = i + 1;
            if (r == 0)
                return at<int32_t>(kData_NamedTableEntries_7ea410 + entry);
            if (!(i < count))
                return -1;
        } while (true);
    }
}

// orig zettai 0x00137868, mugen-1 0x001383a8, mugen-2 0x00138090, eigou-1 0x00138508, eigou-2 0x001390a8; cluster C00955
// Returns 0 when bit 0 of kData_Word_2bcaa0 is set; (Common_NamedBlocksFit() == 0) when bit 1 is set. Otherwise looks up the
// four names kData_Str_2bcca1, kData_Str_2dc810, kData_Str_2bcdfc and kData_Str_2bccc0 in the named table (word or -1) and
// sets `missing` when one of them is not there, `differs` when the first word is above 0, or the second is not 0x3c4, or the
// third is not kData_Word_2bce60, or the fourth is not kData_Word_2bce74 (a word that is -1 is skipped, except the first,
// which is only tested for > 0), or when bit 3 of kData_Word_2bcaa0 is set. Then for each of the kData_Word_2bce7c names of
// the list at kData_Ptr_2bcea0 (0x30 bytes each): not in the table sets `missing`; a word other than kData_Word_2bce78
// sets `differs`; with that word, `differs` is also set when the name occurs among the first kData_State_2bcab0 names of
// the list with the word +0x2c of that name equal to 4. Result: 3 when `differs`; else (Common_NamedBlocksFit() == 0) ? 4 : 3
// when `missing`, and (Common_NamedBlocksFit() == 0) ? 1 : 2 otherwise.
int32_t Common_NamedBlocksStatus()
{
    const uint32_t flags = at<uint32_t>(kData_Word_2bcaa0);
    if ((flags & 1u) != 0u)
        return 0;
    if ((flags & 2u) != 0u)
        return Common_NamedBlocksFit() == 0u ? 1 : 0;
    uint32_t differs = 0; // the original's stack word at sp + 0
    uint32_t missing = 0; // the original's stack word at sp + 4
    const int32_t first = findNamedWord(kData_Str_2bcca1);
    const int32_t second = findNamedWord(kData_Str_2dc810);
    const int32_t third = findNamedWord(kData_Str_2bcdfc);
    const int32_t fourth = findNamedWord(kData_Str_2bccc0);
    if (first < 0 || second < 0 || third < 0 || fourth < 0)
        missing = 1;
    if (first > 0 || (second >= 0 && second != 0x3c4) || (third >= 0 && third != at<int32_t>(kData_Word_2bce60)) ||
        (fourth >= 0 && fourth != at<int32_t>(kData_Word_2bce74)))
        differs = 1;
    if ((at<uint32_t>(kData_Word_2bcaa0) & 8u) != 0u)
        differs = 1;
    if (at<int32_t>(kData_Word_2bce7c) > 0)
    {
        uint32_t offset = 0u; // 0x30 * the name's index (the original keeps it twice)
        int32_t index = 0;
        do
        {
            const int32_t word = findNamedWord(at<uint32_t>(kData_Ptr_2bcea0) + offset);
            if (word < 0)
                missing = 1;
            else if (word != at<int32_t>(kData_Word_2bce78))
                differs = 1;
            else
            {
                const uint32_t name = at<uint32_t>(kData_Ptr_2bcea0) + offset;
                uint32_t found = 0u;
                if (at<int32_t>(kData_State_2bcab0) > 0)
                {
                    int32_t k = 0;
                    uint32_t step = 0u;
                    do
                    {
                        const int32_t r = Libc_strcmp(gptr<const char>(at<uint32_t>(kData_Ptr_2bcea0) + step), gptr<const char>(name));
                        if (r == 0)
                        {
                            found = (at<int32_t>(at<uint32_t>(kData_Ptr_2bcea0) + step + 0x2cu) == 4) ? 1u : 0u;
                            break;
                        }
                        const int32_t count = at<int32_t>(kData_State_2bcab0);
                        k = k + 1;
                        step = step + 0x30u;
                        if (!(k < count))
                            break;
                    } while (true);
                }
                if (found != 0u)
                    differs = 1;
            }
            index = index + 1;
            offset = offset + 0x30u;
        } while (index < at<int32_t>(kData_Word_2bce7c));
    }
    if (differs != 0u)
        return 3;
    if (missing != 0u)
        return Common_NamedBlocksFit() == 0u ? 4 : 3;
    return Common_NamedBlocksFit() == 0u ? 1 : 2;
}
GA2_END_DISC_NS
