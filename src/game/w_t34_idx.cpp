// Wave t34: readers of CIdxRead tables. Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::field;
using ::ga2::types::CIdxRead;

// orig zettai 0x13a4d8, mugen-1 0x13b0b8, mugen-2 0x13ad20, eigou-1 0x13b218, eigou-2 0x13bdd0; cluster C01000
// Reads every key of the selected section of the reader as three comma separated ints (CIdxRead_GetIntsFromIdx for the ids
// 0 .. count - 1 into a stack triple). The triples that read exactly three ints with a non-negative first one are collected in a
// new buffer (C00061, 12 bytes per key) and *outCount is the number kept; with none kept the buffer is released and 0 is returned
// (the count is stored as 0). With no keys (count <= 0) *outCount = count and 0 is returned.
gptr<int32_t> Game_ReadIdxIntTriples_C01000(gptr<CIdxRead> self, gptr<int32_t> outCount)
{
    ::ga2::GuestFrame frame(0x60);
    const int32_t keyCount = CIdxRead_GetKeyCount(self);
    if (keyCount <= 0)
    {
        field<int32_t>(outCount, 0) = keyCount;
        return gptr<int32_t>(0u);
    }
    const uint32_t bytes = static_cast<uint32_t>(keyCount) * 12u;
    gptr<int32_t> buffer(C00061(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(bytes)))).addr);
    uint32_t cursor = buffer.addr;
    int32_t index = 0;
    int32_t kept = 0;
    const gptr<int32_t> triple = frame.ptr<int32_t>(0);
    do
    {
        const int32_t id = index;
        index = index + 1;
        if (CIdxRead_GetIntsFromIdx(self, id, triple, 3) == 3)
        {
            const int32_t first = field<int32_t>(triple, 0);
            const int32_t second = field<int32_t>(triple, 4);
            const int32_t third = field<int32_t>(triple, 8);
            if (first >= 0)
            {
                field<int32_t>(gptr<void>(cursor), 0) = first;
                kept = kept + 1;
                field<int32_t>(gptr<void>(cursor), 4) = second;
                field<int32_t>(gptr<void>(cursor), 8) = third;
                cursor += 12u;
            }
        }
    } while (index < keyCount);
    if (kept != 0)
    {
        field<int32_t>(outCount, 0) = kept;
        return buffer;
    }
    if (buffer.addr != 0u)
        (void)C00062(gptr<void>(buffer.addr));
    field<int32_t>(outCount, 0) = 0;
    return gptr<int32_t>(0u);
}

GA2_END_DISC_NS
