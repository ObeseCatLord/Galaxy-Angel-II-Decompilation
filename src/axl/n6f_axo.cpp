// Axo model file accessors and neighbours (N6, group F): the texture chunk ("TEX ", 0x20584554) of a model, the model
// header check, the motion data of an animation object, a clump's size and the texture allocator.
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/field.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kTexTag = 0x20584554u; // "TEX " (little endian)

    uint64_t word(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void print(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t t0 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, a3, t0, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    // The null-model assertion of the accessors (axl_axo.c).
    void assertModel(uint32_t line, uint32_t function, uint32_t breakPc)
    {
        trap::assertionFailed({kData_Str_AxoAssertFormat_fp, kData_Str_AxoAssertFile_fp, line, function, kData_Str_AxoModelExpression_fp}, breakPc);
    }
}

// orig zettai 0x0023d028, mugen-1 0x00256aa8, mugen-2 0x0023ead8, eigou-1 0x002637a8, eigou-2 0x00257b18; cluster 4915
// AxlAxoGetTextureNum (assert string of the program, axo line 0x148): the texture count (word +8 of the "TEX " chunk), 0
// without the chunk. A null model asserts and goes on with address 0.
uint32_t AxlAxoGetTextureNum(gptr<void> axo)
{
    if (axo.addr == 0u)
        assertModel(0x148u, kData_Str_AxoTextureNumFunction_fp, kAddr_AxlAxoGetTextureNum + 0x3cu);
    const gptr<void> chunk = Axl_FindChunk(axo, kTexTag);
    return chunk.addr == 0u ? 0u : field<uint32_t>(chunk, 8);
}

// orig zettai 0x0023d098, mugen-1 0x00256b18, mugen-2 0x0023eb48, eigou-1 0x00263818, eigou-2 0x00257b88; cluster 4916
// AxlAxoGetTextureName (assert string, line 0x163): the address of texture entry `index` (0x24 bytes each, from +0x14 of
// the "TEX " chunk), 0 when there is no chunk or the index is not below the count. A null model asserts and goes on.
uint32_t AxlAxoGetTextureName(gptr<void> axo, uint32_t index)
{
    if (axo.addr == 0u)
        assertModel(0x163u, kData_Str_AxoTextureNameFunction_fp, kAddr_AxlAxoGetTextureName + 0x44u);
    const gptr<void> chunk = Axl_FindChunk(axo, kTexTag);
    if (chunk.addr == 0u)
        return 0u;
    const uint32_t entry = chunk.addr + index * 0x24u + 0x14u;
    return index < field<uint32_t>(chunk, 8) ? entry : 0u;
}

// orig zettai 0x0023d130, mugen-1 0x00256bb0, mugen-2 0x0023ebe0, eigou-1 0x002638b0, eigou-2 0x00257c20; cluster 4917
// AxlAxoGetTextureNameByTextureId (assert string, line 0x17f): the address of the first word after the id word of the first
// texture entry (0x24 bytes each, from +0x10 of the "TEX " chunk) whose id word equals `id`; 0 when none (or no chunk).
// A null model asserts and goes on.
uint32_t AxlAxoGetTextureNameByTextureId(gptr<void> axo, int32_t id)
{
    if (axo.addr == 0u)
        assertModel(0x17fu, kData_Str_AxoTextureByIdFunction_fp, kAddr_AxlAxoGetTextureNameByTextureId + 0x44u);
    const gptr<void> chunk = Axl_FindChunk(axo, kTexTag);
    if (chunk.addr == 0u)
        return 0u;
    const uint32_t count = field<uint32_t>(chunk, 8);
    uint32_t entry = chunk.addr + 0x10u;
    for (uint32_t i = 0; i < count; ++i, entry += 0x24u)
        if (field<int32_t>(gptr<void>(entry), 0) == id)
            return entry + 4u;
    return 0u;
}

// orig zettai 0x0023cae8, mugen-1 0x00256568, mugen-2 0x0023e598, eigou-1 0x00263268, eigou-2 0x002575d8; cluster 4910
// AxlAxoCheckAxoModel (assert string of the program, axl_axo.c line 0x32): checks that the model starts with "INFO" and
// has "AXO_" at +0x10 (words 0x4f464e49 and 0x5f4f5841); if so copies the words +0x14, +0x18, +0x1c to the three output
// words (each only when its pointer is nonnull) and returns 1, else 0 (nothing written). A null model asserts and goes
// on reading at address 0. The loads and stores follow the original's order (an output may alias a later source word).
uint32_t AxlAxoCheckAxoModel(gptr<void> model, gptr<uint32_t> out1, gptr<uint32_t> out2, gptr<uint32_t> out3)
{
    if (model.addr == 0u)
        assertModel(0x32u, kData_Str_AxoCheckFunction_fp, kAddr_AxlAxoCheckAxoModel + 0x54u);
    if (at<uint32_t>(model.addr) != 0x4f464e49u)
        return 0u;
    if (at<uint32_t>(model.addr + 0x10u) != 0x5f4f5841u)
        return 0u;
    if (out1.addr != 0u)
        *out1 = at<uint32_t>(model.addr + 0x14u);
    if (out2.addr != 0u)
        *out2 = at<uint32_t>(model.addr + 0x18u);
    if (out3.addr != 0u)
        *out3 = at<uint32_t>(model.addr + 0x1cu);
    return 1u;
}

// orig zettai 0x0023c538, mugen-1 0x00255fb8, mugen-2 0x0023dfe8, eigou-1 0x00262cb8, eigou-2 0x00257028; cluster 4891
// AxlAnimSetMotionData (name from the warning string "AxlAnimSetMotionData|WARNING: %s: "): clears the motion pointer
// (+0x1c) of the animation object and, when the data block has the "AMT_" tag (0x5f544d41) at +0x10 and the value 1
// at +0x14, stores the block there. A wrong tag or version is reported; the pointer stays 0. The clearing store comes
// before the block is read, as in the original.
void AxlAnimSetMotionData(gptr<void> anim, gptr<void> data)
{
    field<uint32_t>(anim, 0x1c) = 0;
    if (field<uint32_t>(data, 0x10) != 0x5f544d41u)
    {
        print(kData_Str_AnimMotionWarningFormat_fp, word(kData_Str_AnimSetMotionName_fp));
        print(kData_Str_AnimMotionTagMessage_fp);
        return;
    }
    if (field<uint32_t>(data, 0x14) != 1u)
    {
        print(kData_Str_AnimMotionWarningFormat_fp, word(kData_Str_AnimSetMotionName_fp));
        const uint32_t version = field<uint32_t>(data, 0x14);
        print(kData_Str_AnimMotionVersionMessage_fp, word(version), 1u);
        return;
    }
    field<uint32_t>(anim, 0x1c) = data.addr;
}

// orig zettai 0x0023bdf0, mugen-1 0x00255870, mugen-2 0x0023d8a0, eigou-1 0x00262570, eigou-2 0x002568e0; cluster 4887
// Size in bytes of a clump's data (clump words: +8 first count, +0x10 the material/texture entry array of 0x80-byte
// entries, +0x14 their count n): ((w8 * 5) & 0x0fffffff) + ((n & 0x7ffffff) * 2) + ((sum of the entries' +0x58) &
// 0x1ffffff) * 8, all times 16, plus 0x20 (32-bit arithmetic; the shifts of the original). The inlined accessors assert
// (strings AxlClumpGetMatTex, pClump != NULL, m_pMatTexTop != NULL, uiIdx < m_uiMatTexNum). Descriptive name.
// With n > 0 each pass asserts a null clump, a null array and an index at or above the clump's count (re-read), and goes
// on; n is read once, the array pointer and the count every pass.
uint32_t Axl_CalcClumpSize(gptr<void> clump)
{
    const uint32_t c0 = clump.addr;
    const int32_t n = at<int32_t>(c0 + 0x14u);
    const uint32_t first = at<uint32_t>(c0 + 0x8u);
    uint32_t sum = 0;
    for (int32_t i = 0; i < n; ++i)
    {
        if (c0 == 0u)
            trap::assertionFailed({kData_Str_ClumpAssertFormat_fp, kData_Str_ClumpAssertFile_fp, 0x1d4u, kData_Str_ClumpMatTexFunction_fp,
                                          kData_Str_ClumpPointerExpression_fp},
                                         kAddr_Axl_CalcClumpSize + 0x7cu);
        if (at<uint32_t>(c0 + 0x10u) == 0u)
            trap::assertionFailed({kData_Str_ClumpAssertFormat_fp, kData_Str_ClumpAssertFile_fp, 0x1d5u, kData_Str_ClumpMatTexFunction_fp,
                                          kData_Str_ClumpMatTexTopExpression_fp},
                                         kAddr_Axl_CalcClumpSize + 0xacu);
        if (!(static_cast<uint32_t>(i) < at<uint32_t>(c0 + 0x14u)))
        {
            print(kData_Str_ClumpAssertMessageFormat_fp, word(kData_Str_ClumpAssertFile_fp), 0x1d6u, word(kData_Str_ClumpMatTexFunction_fp),
                  word(kData_Str_ClumpMatTexIndexExpression_fp));
            const uint32_t count = at<uint32_t>(c0 + 0x14u);
            print(kData_Str_ClumpMatTexIndexMessage_fp, word(static_cast<uint32_t>(i)), word(count));
            print(kData_Str_ClumpNewline_fp);
            trap::breakAt(kAddr_Axl_CalcClumpSize + 0x100u);
        }
        sum += at<uint32_t>(at<uint32_t>(c0 + 0x10u) + (static_cast<uint32_t>(i) << 7) + 0x58u);
    }
    const uint32_t a = ((first * 5u) << 4) >> 4;
    const uint32_t b = (static_cast<uint32_t>(n) << 5) >> 4;
    const uint32_t c = (sum << 7) >> 4;
    return ((a + b + c) << 4) + 0x20u;
}

// orig zettai 0x0022b538, mugen-1 0x00244f90, mugen-2 0x0022cfe8, eigou-1 0x00251c90, eigou-2 0x00246000; cluster 4677
// AxlTexMgrSetTextureAllocator (name from the error string "AxlTexMgrSetTextureAllocator|ERROR: %s: "): stores the
// 12-byte allocator description (or zeros when null) at +0x2020 of the block at kData_BlockTable_7f96e8 (words +0x2020, +0x2024,
// +0x2028; null clears +0x2028, +0x2020, +0x2024 in that order) and returns 1. It reports and returns 0 when bit 0 of the
// block's first word is set, or the used count (+0x202c) is positive or negative (a message each). The copy loads all 12
// bytes before it stores (an 8-byte unaligned load and store, then a word).
uint32_t AxlTexMgrSetTextureAllocator(gptr<void> desc)
{
    const gptr<void> block(kData_BlockTable_7f96e8);
    const auto prefix = [] { print(kData_Str_TexMgrErrorFormat_fp, word(kData_Str_TexSetAllocatorName_fp)); };
    if ((field<uint32_t>(block, 0) & 1u) != 0u)
    {
        prefix();
        print(kData_Str_TexAllocatorStateMessage_fp);
        return 0u;
    }
    const int32_t used = field<int32_t>(block, 0x202c);
    if (used != 0)
    {
        prefix();
        const uint32_t count = field<uint32_t>(block, 0x202c);
        print(used > 0 ? kData_Str_TexAllocatorUsedMessage_fp : kData_Str_TexAllocatorNegativeMessage_fp, word(count));
        return 0u;
    }
    if (desc.addr == 0u)
    {
        field<uint32_t>(block, 0x2028) = 0; // (the delay slot of the null test)
        field<uint32_t>(block, 0x2020) = 0;
        field<uint32_t>(block, 0x2024) = 0;
        return 1u;
    }
    uint64_t lo;
    std::memcpy(&lo, desc.get(), 8);
    const uint32_t hi = field<uint32_t>(desc, 8);
    std::memcpy(gptr<void>(kData_BlockTable_7f96e8 + 0x2020u).get(), &lo, 8);
    field<uint32_t>(block, 0x2028) = hi;
    return 1u;
}

GA2_END_DISC_NS
