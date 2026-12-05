// Axl input code helpers (N4, group A): the table that maps an input code to a small index and the function that records
// the current code and its index.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
}

// orig zettai 0x0023e650, mugen-1 0x002580d0, mugen-2 0x00240100, eigou-1 0x00264dd0, eigou-2 0x00259140; cluster 4927
// Maps an input code to an index: bit 0x200 gives 5; bit 0x1000 gives 0xd (bit 0 set) or 0xc; the exact codes
// 1 2 4 6 -> 2 1 3 3, 0x101 0x102 0x106 -> 0xb 0xa 0xa, 0x401 0x402 -> 6, 0x406 -> 8, 0x801 0x802 -> 7, 0x806 -> 9 and
// 0x901 0x902 0x906 -> 0xb 0xa 0xa; every other code gives 0. The original is a tree of unsigned range compares; the
// results are the same as this table walk for every code (checked by the tests against a transcription of the compares).
uint32_t Axl_MapInputCodeToIndex(uint32_t code)
{
    if ((code & 0x200u) != 0u)
        return 5u;
    if ((code & 0x1000u) != 0u)
        return (code & 1u) != 0u ? 0xdu : 0xcu;
    if (code < 0x403u)
    {
        if (code >= 0x401u)
            return 6u;
        if (code == 6u)
            return 3u;
        if (code < 7u)
        {
            if (code == 2u)
                return 1u;
            if (code < 3u)
            {
                if (code == 1u)
                    return 2u;
                return 0u;
            }
            if (code == 4u)
                return 3u;
            return 0u;
        }
        if (code == 0x102u)
            return 0xau;
        if (code < 0x103u)
        {
            if (code == 0x101u)
                return 0xbu;
            return 0u;
        }
        if (code == 0x106u)
            return 0xau;
        return 0u;
    }
    if (code == 0x806u)
        return 9u;
    if (code < 0x807u)
    {
        if (code == 0x406u)
            return 8u;
        if (code < 0x406u)
            return 0u;
        if (code >= 0x803u)
            return 0u;
        if (code < 0x801u)
            return 0u;
        return 7u;
    }
    if (code == 0x902u)
        return 0xau;
    if (code < 0x903u)
    {
        if (code == 0x901u)
            return 0xbu;
        return 0u;
    }
    if (code == 0x906u)
        return 0xau;
    return 0u;
}

// orig zettai 0x0023f3c0, mugen-1 0x00258f00, mugen-2 0x00240e70, eigou-1 0x00265c00, eigou-2 0x00259f70; cluster 4944
// Stores the code at +4 and Axl_MapInputCodeToIndex(code) at +8 of the block at zettai 0x2cf7c0; returns 0.
int32_t Axl_SetInputCodeAndIndex(uint32_t code)
{
    const uint32_t b = kData_InputCode_2cf7c0;
    at<uint32_t>(b + 4u) = code;
    at<uint32_t>(b + 8u) = Axl_MapInputCodeToIndex(code);
    return 0;
}
GA2_END_DISC_NS
