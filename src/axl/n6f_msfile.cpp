// Axl multistream file handle accessors (N6, group F, multistream/axl_ms.c). A file handle is (generation << 16) | index;
// the file table (kData_MsFileBlock_7f6400 + 0x1a8: entries of 0xb8 bytes, +0x1ac: count) holds the handle at +0x84 of a
// live entry and its state at +0x80.
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t word(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The live entry of a handle, or 0 (no such entry).
    uint32_t findEntry(uint32_t handle)
    {
        const uint32_t index = handle & 0xffffu;
        if (!(static_cast<int32_t>(index) < at<int32_t>(kData_MsFileBlock_7f6400 + 0x1acu)))
            return 0u;
        const uint32_t entry = at<uint32_t>(kData_MsFileBlock_7f6400 + 0x1a8u) + index * 0xb8u;
        return at<uint32_t>(entry + 0x84u) == handle ? entry : 0u;
    }

    // The report of an unknown handle: "ERROR: %s: " with the function's name, then the message with the handle.
    void reportBadHandle(uint32_t functionName, uint32_t handle)
    {
        (void)Libc_printf(gptr<const char>(kData_Str_MsFileErrorFormat_fp), word(functionName), 0u, 0u, 0u, 0u, 0u, 0u,
                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        (void)Libc_printf(gptr<const char>(kData_Str_MsFileHandleMessage_fp), word(handle), 0u, 0u, 0u, 0u, 0u, 0u,
                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
} // namespace

// orig zettai 0x00218b68, mugen-1 0x00232398, mugen-2 0x0021a618, eigou-1 0x0023f098, eigou-2 0x00233408; cluster 4422
// AxlMsFileGetStatus (assert string of the program, multistream/axl_ms.c line 0x5e3): maps the entry's state word (+0x80)
// of a file handle to a status: 1 -> 3, 2 -> 1, 3 -> 2, 4 -> 4; 0 for an unknown handle. Any other state asserts and
// returns 0.
uint32_t AxlMsFileGetStatus(uint32_t handle)
{
    const uint32_t entry = findEntry(handle);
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
        trap::assertionFailed({kData_Str_MsAssertFormat_fp, kData_Str_MsAssertFile_fp, 0x5e3u, kData_Str_MsFileStatusFunction_fp,
                                      kData_Str_MsFileStatusExpression_fp},
                                     kAddr_AxlMsFileGetStatus + 0xc4u);
        return 0u;
    }
}

// orig zettai 0x0021a228, mugen-1 0x00233a58, mugen-2 0x0021bcd8, eigou-1 0x00240758, eigou-2 0x00234ac8; cluster 4439
// AxlMsFileGetFileId (name from the error string "AxlMsFileGetFileId|ERROR: %s: "): for a file in state 3 the entry's
// handle index (low half of +0x84) | 0x10000000, else 0xffffffff. An unknown handle is reported and returns -1.
uint32_t AxlMsFileGetFileId(uint32_t handle)
{
    const uint32_t entry = findEntry(handle);
    if (entry == 0u)
    {
        reportBadHandle(kData_Str_MsFileGetFileIdName_fp, handle);
        return 0xffffffffu;
    }
    if (at<uint32_t>(entry + 0x80u) == 3u)
        return at<uint16_t>(entry + 0x84u) | 0x10000000u;
    return 0xffffffffu;
}

// orig zettai 0x0021a2d8, mugen-1 0x00233b08, mugen-2 0x0021bd88, eigou-1 0x00240808, eigou-2 0x00234b78; cluster 4440
// AxlMsFileGetSize (name from the error string "AxlMsFileGetSize|ERROR: %s: "): word +0x8c of an entry in state 3 or 4,
// else 0. An unknown handle is reported and returns 0.
uint32_t AxlMsFileGetSize(uint32_t handle)
{
    const uint32_t entry = findEntry(handle);
    if (entry == 0u)
    {
        reportBadHandle(kData_Str_MsFileGetSizeName_fp, handle);
        return 0u;
    }
    return (at<uint32_t>(entry + 0x80u) - 3u) < 2u ? at<uint32_t>(entry + 0x8cu) : 0u;
}

// orig zettai 0x0021a178, mugen-1 0x002339a8, mugen-2 0x0021bc28, eigou-1 0x002406a8, eigou-2 0x00234a18; cluster 4438
// AxlMsFileGetInfo (name from the error string "AxlMsFileGetInfo|ERROR: %s: "): the address of the entry's info block
// (+0x88) for an entry in state 3 or 4, else 0. An unknown handle is reported and returns 0.
uint32_t AxlMsFileGetInfo(uint32_t handle)
{
    const uint32_t entry = findEntry(handle);
    if (entry == 0u)
    {
        reportBadHandle(kData_Str_MsFileGetInfoName_fp, handle);
        return 0u;
    }
    return (at<uint32_t>(entry + 0x80u) - 3u) < 2u ? entry + 0x88u : 0u;
}

GA2_END_DISC_NS
