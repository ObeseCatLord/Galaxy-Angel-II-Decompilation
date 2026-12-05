// Axl multistream file handle accessors (N6, fast-path natives, group F, multistream/axl_ms.c). A file handle is
// (generation << 16) | index; the file table (kData_MsFileBlock_7f6400 + 0x1a8: entries of 0xb8 bytes, +0x1ac: count)
// holds the handle at +0x84 of a live entry and its state at +0x80. The originals report an unknown handle, or reach the
// assert handler (C05648; the first also `break`), through the handler: those calls are declined (all reads, so nothing
// is hoisted: the tests are the first thing the originals do).
#include "ga2gen.h"

#include "ga2/data_addr_n6_f.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // The live entry of a handle, or 0 (no such entry). *special: the entry address is not RAM (the caller declines).
    uint32_t findEntry(uint32_t handle, bool &special)
    {
        special = false;
        const uint32_t index = handle & 0xffffu;
        if (!(static_cast<int32_t>(index) < at<int32_t>(kData_MsFileBlock_7f6400 + 0x1acu)))
            return 0u;
        const uint32_t entry = at<uint32_t>(kData_MsFileBlock_7f6400 + 0x1a8u) + index * 0xb8u;
        if (Ps2IsSpecialAddress(entry) || Ps2IsSpecialAddress(entry + 0x8fu))
        {
            special = true;
            return 0u;
        }
        return at<uint32_t>(entry + 0x84u) == handle ? entry : 0u;
    }
} // namespace

// orig zettai 0x00218b68, mugen-1 0x00232398, mugen-2 0x0021a618, eigou-1 0x0023f098, eigou-2 0x00233408; cluster 4422
// AxlMsFileGetStatus (assert string of the program, multistream/axl_ms.c line 0x5e3): maps the entry's state word (+0x80)
// of a file handle to a status: 1 -> 3, 2 -> 1, 3 -> 2, 4 -> 4; 0 for an unknown handle. Decline condition: the entry
// exists and its state is none of 1..4 (the assert, then `break`; UNVERIFIED), or the entry is not RAM.
uint32_t AxlMsFileGetStatus(uint32_t handle)
{
    bool special;
    const uint32_t entry = findEntry(handle, special);
    if (special)
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    if (entry == 0u)
        return 0u;
    switch (at<uint32_t>(entry + 0x80u))
    {
    case 1u:
        return 3u;
    case 2u:
        return 1u;
    case 3u:
        return 2u;
    case 4u:
        return 4u;
    default:
        ::ga2::decline("assert C05648"); // UNVERIFIED: the assert (unknown state)
    }
}

// orig zettai 0x0021a228, mugen-1 0x00233a58, mugen-2 0x0021bcd8, eigou-1 0x00240758, eigou-2 0x00234ac8; cluster 4439
// AxlMsFileGetFileId (name from the error string "AxlMsFileGetFileId|ERROR: %s: "): for a file in state 3 the entry's
// handle index (low half of +0x84) | 0x10000000, else 0xffffffff. Decline condition: unknown handle (the original calls
// the handler C05648 to print an error and returns -1; UNVERIFIED), or the entry is not RAM.
uint32_t AxlMsFileGetFileId(uint32_t handle)
{
    bool special;
    const uint32_t entry = findEntry(handle, special);
    if (special || entry == 0u)
        ::ga2::decline("error report C05648 or pointer not RAM"); // UNVERIFIED: unknown handle (error report), or not RAM
    if (at<uint32_t>(entry + 0x80u) == 3u)
        return at<uint16_t>(entry + 0x84u) | 0x10000000u;
    return 0xffffffffu;
}

// orig zettai 0x0021a2d8, mugen-1 0x00233b08, mugen-2 0x0021bd88, eigou-1 0x00240808, eigou-2 0x00234b78; cluster 4440
// AxlMsFileGetSize (name from the error string "AxlMsFileGetSize|ERROR: %s: "): word +0x8c of an entry in state 3 or 4,
// else 0. Decline condition: unknown handle (error report through C05648; UNVERIFIED), or the entry is not RAM.
uint32_t AxlMsFileGetSize(uint32_t handle)
{
    bool special;
    const uint32_t entry = findEntry(handle, special);
    if (special || entry == 0u)
        ::ga2::decline("error report C05648 or pointer not RAM"); // UNVERIFIED: unknown handle (error report), or not RAM
    return (at<uint32_t>(entry + 0x80u) - 3u) < 2u ? at<uint32_t>(entry + 0x8cu) : 0u;
}

// orig zettai 0x0021a178, mugen-1 0x002339a8, mugen-2 0x0021bc28, eigou-1 0x002406a8, eigou-2 0x00234a18; cluster 4438
// AxlMsFileGetInfo (name from the error string "AxlMsFileGetInfo|ERROR: %s: "): the address of the entry's info block
// (+0x88) for an entry in state 3 or 4, else 0. Decline condition: unknown handle (error report through C05648;
// UNVERIFIED), or the entry is not RAM.
uint32_t AxlMsFileGetInfo(uint32_t handle)
{
    bool special;
    const uint32_t entry = findEntry(handle, special);
    if (special || entry == 0u)
        ::ga2::decline("error report C05648 or pointer not RAM"); // UNVERIFIED: unknown handle (error report), or not RAM
    return (at<uint32_t>(entry + 0x80u) - 3u) < 2u ? entry + 0x88u : 0u;
}

GA2_END_DISC_NS
