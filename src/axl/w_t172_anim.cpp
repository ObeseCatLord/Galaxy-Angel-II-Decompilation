// t172: creation of the animation object of a clump (axl_anim.c).
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t172.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void print(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t t0 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, a3, t0, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x0023abf8, mugen-1 0x00254678, mugen-2 0x0023c6a8, eigou-1 0x00261378, eigou-2 0x002556e8; cluster C04883
// AxlAnimCreate (assert string of the program, axl_anim.c line 0x61): builds the animation object of `clump` in one block
// from `allocator` (two words: heap and allocate function, asserted nonzero): a 0x20-byte header, one 0x50-byte record per
// frame (clump word +8), one 0x20-byte record per material texture (clump word +0x14), then 0x80 bytes per element of the
// textures' element lists. Returns the block, 0 when the allocation fails.
gptr<void> AxlAnimCreate(gptr<void> clump, uint64_t allocator)
{
    if (allocator == 0u)
        trap::assertionFailed({kData_Str_ClumpAssertFormat_fp, kData_Str_AnimAllocFile_t172, 0x61u,
                               kData_Str_AnimCreateFunction_t172, kData_Str_AnimAllocExpression_t172},
                              kAddr_AxlAnimCreate + 0x60u);
    const uint32_t alloc = static_cast<uint32_t>(allocator);
    const uint32_t size = Axl_CalcClumpSize(clump);
    const uint32_t heap = at<uint32_t>(alloc);
    const uint32_t function = at<uint32_t>(alloc + 4u);
    const uint64_t result = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
        function, sext(heap), sext(size), 0x10u, sext(kData_Str_AnimAllocName_t172), sext(kData_Str_AnimAllocFile_t172), 0x65u);
    if (result == 0u)
        return gptr<void>(0u);
    const uint32_t anim = static_cast<uint32_t>(result);
    const int32_t frames = at<int32_t>(clump.addr + 8u);
    const int32_t textures = at<int32_t>(clump.addr + 0x14u);
    const uint32_t frameRecords = anim + 0x20u;
    const uint32_t textureRecords = frameRecords + static_cast<uint32_t>(frames) * 0x50u;
    uint32_t elements = textureRecords + (static_cast<uint32_t>(textures) << 5);
    Axl_ClearRecordFields(gptr<void>(anim));
    at<uint32_t>(anim + 0xcu) = clump.addr;
    at<uint32_t>(anim + 0x10u) = alloc;
    if (frames > 0)
    {
        uint32_t record = frameRecords;
        int32_t left = frames;
        do
        {
            const uint32_t self = record;
            record += 0x50u;
            --left;
            Axl_InitVecRecord_23c940(gptr<void>(self));
        } while (left != 0);
    }
    Axl_SetRecordHalf8(gptr<void>(anim), static_cast<uint32_t>(frames) & 0xffffu);
    Axl_SetRecordWord14(gptr<void>(anim), frameRecords);
    if (textures > 0)
    {
        uint32_t record = textureRecords;
        int32_t left = textures;
        do
        {
            const uint32_t self = record;
            record += 0x20u;
            --left;
            Axl_InitVecRecord_23c9d0(gptr<void>(self));
        } while (left != 0);
    }
    Axl_SetRecordHalfA(gptr<void>(anim), static_cast<uint32_t>(textures) & 0xffffu);
    Axl_SetRecordWord18(gptr<void>(anim), textureRecords);

    uint32_t record = textureRecords;
    int32_t i = 0;
    if (at<uint16_t>(anim + 0xau) == 0u)
        return gptr<void>(anim);
    do
    {
        const uint32_t owner = at<uint32_t>(anim + 0xcu);
        if (owner == 0u)
            trap::assertionFailed({kData_Str_ClumpAssertFormat_fp, kData_Str_ClumpAssertFile_fp, 0x1d4u,
                                   kData_Str_ClumpMatTexFunction_fp, kData_Str_ClumpPointerExpression_fp},
                                  kAddr_AxlAnimCreate + 0x1a8u);
        if (at<uint32_t>(owner + 0x10u) == 0u)
            trap::assertionFailed({kData_Str_ClumpAssertFormat_fp, kData_Str_ClumpAssertFile_fp, 0x1d5u,
                                   kData_Str_ClumpMatTexFunction_fp, kData_Str_ClumpMatTexTopExpression_fp},
                                  kAddr_AxlAnimCreate + 0x1d4u);
        if (!(static_cast<uint32_t>(i) < at<uint32_t>(owner + 0x14u)))
        {
            print(kData_Str_ClumpAssertMessageFormat_fp, sext(kData_Str_ClumpAssertFile_fp), 0x1d6u,
                  sext(kData_Str_ClumpMatTexFunction_fp), sext(kData_Str_ClumpMatTexIndexExpression_fp));
            print(kData_Str_ClumpMatTexIndexMessage_fp, sext(static_cast<uint32_t>(i)), sext(at<uint32_t>(owner + 0x14u)));
            print(kData_Str_ClumpNewline_fp);
            trap::breakAt(kAddr_AxlAnimCreate + 0x228u);
        }
        const uint32_t texture = at<uint32_t>(owner + 0x10u) + (static_cast<uint32_t>(i) << 7);
        ::ga2::store128(record, ::ga2::load128(texture + 0x10u));
        const uint32_t n = at<uint32_t>(texture + 0x58u);
        at<uint32_t>(record + 0x10u) = n;
        if (n != 0u)
        {
            at<uint32_t>(record + 0x14u) = elements;
            uint32_t k = 0u;
            uint32_t count;
            do
            {
                const uint32_t element = at<uint32_t>(record + 0x14u) + (k << 7);
                ++k;
                Axl_InitVecRecord_23ca18(gptr<void>(element));
                count = at<uint32_t>(record + 0x10u);
            } while (k < count);
            elements += count << 7;
        }
        ++i;
        record += 0x20u;
    } while (i < static_cast<int32_t>(at<uint16_t>(anim + 0xau)));
    return gptr<void>(anim);
}
GA2_END_DISC_NS
