// Axo model file accessors: the texture chunk ("TEX ", 0x20584554) of a model (N6, fast-path natives, group F). They assert
// (C05648, then `break`) on a null model pointer: those calls are declined. Everything else is reads, so there is nothing
// to hoist: the null test is the first thing the original does.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/field.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kTexTag = 0x20584554u; // "TEX " (little endian)
}

// orig zettai 0x0023d028, mugen-1 0x00256aa8, mugen-2 0x0023ead8, eigou-1 0x002637a8, eigou-2 0x00257b18; cluster 4915
// AxlAxoGetTextureNum (assert string of the program, axo line 0x148): the texture count (word +8 of the "TEX " chunk), 0
// without the chunk. Decline condition: the model pointer is null (the assert; UNVERIFIED), or not RAM.
uint32_t AxlAxoGetTextureNum(gptr<void> axo)
{
    if (axo.addr == 0u || Ps2IsSpecialAddress(axo.addr))
        ::ga2::decline("assert C05648 or pointer not RAM"); // UNVERIFIED: the assert (null model), or not RAM
    const gptr<void> chunk = Axl_FindChunk(axo, kTexTag);
    return chunk.addr == 0u ? 0u : field<uint32_t>(chunk, 8);
}

// orig zettai 0x0023d098, mugen-1 0x00256b18, mugen-2 0x0023eb48, eigou-1 0x00263818, eigou-2 0x00257b88; cluster 4916
// AxlAxoGetTextureName (assert string, line 0x163): the address of texture entry `index` (0x24 bytes each, from +0x14 of
// the "TEX " chunk), 0 when there is no chunk or the index is not below the count. Decline condition: null model pointer
// (the assert; UNVERIFIED), or not RAM.
uint32_t AxlAxoGetTextureName(gptr<void> axo, uint32_t index)
{
    if (axo.addr == 0u || Ps2IsSpecialAddress(axo.addr))
        ::ga2::decline("assert C05648 or pointer not RAM"); // UNVERIFIED: the assert (null model), or not RAM
    const gptr<void> chunk = Axl_FindChunk(axo, kTexTag);
    if (chunk.addr == 0u)
        return 0u;
    const uint32_t entry = chunk.addr + index * 0x24u + 0x14u;
    return index < field<uint32_t>(chunk, 8) ? entry : 0u;
}

// orig zettai 0x0023d130, mugen-1 0x00256bb0, mugen-2 0x0023ebe0, eigou-1 0x002638b0, eigou-2 0x00257c20; cluster 4917
// AxlAxoGetTextureNameByTextureId (assert string, line 0x17f): the address of the first word after the id word of the first
// texture entry (0x24 bytes each, from +0x10 of the "TEX " chunk) whose id word equals `id`; 0 when none (or no chunk).
// Decline condition: null model pointer (the assert; UNVERIFIED), or not RAM.
uint32_t AxlAxoGetTextureNameByTextureId(gptr<void> axo, int32_t id)
{
    if (axo.addr == 0u || Ps2IsSpecialAddress(axo.addr))
        ::ga2::decline("assert C05648 or pointer not RAM"); // UNVERIFIED: the assert (null model), or not RAM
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
// words (each only when its pointer is nonnull) and returns 1, else 0 (nothing written). Decline condition: the model
// pointer is null (the assert, then `break`; UNVERIFIED), or any address is not RAM. Nothing is written before the
// test; the loads and stores follow the original's order (an output may alias a later source word).
uint32_t AxlAxoCheckAxoModel(gptr<void> model, gptr<uint32_t> out1, gptr<uint32_t> out2, gptr<uint32_t> out3)
{
    if (model.addr == 0u || Ps2IsSpecialAddress(model.addr) || Ps2IsSpecialAddress(model.addr + 0x1fu) ||
        (out1.addr != 0u && Ps2IsSpecialAddress(out1.addr)) || (out2.addr != 0u && Ps2IsSpecialAddress(out2.addr)) ||
        (out3.addr != 0u && Ps2IsSpecialAddress(out3.addr)))
        ::ga2::decline("assert C05648 or pointer not RAM"); // UNVERIFIED: the assert (null model), or not RAM
    if (field<uint32_t>(model, 0) != 0x4f464e49u)
        return 0u;
    if (field<uint32_t>(model, 0x10) != 0x5f4f5841u)
        return 0u;
    if (out1.addr != 0u)
        *out1 = field<uint32_t>(model, 0x14);
    if (out2.addr != 0u)
        *out2 = field<uint32_t>(model, 0x18);
    if (out3.addr != 0u)
        *out3 = field<uint32_t>(model, 0x1c);
    return 1u;
}

// orig zettai 0x0023c538, mugen-1 0x00255fb8, mugen-2 0x0023dfe8, eigou-1 0x00262cb8, eigou-2 0x00257028; cluster 4891
// AxlAnimSetMotionData (name from the warning string "AxlAnimSetMotionData|WARNING: %s: "): clears the motion pointer
// (+0x1c) of the animation object and, when the data block has the "AMT_" tag (0x5f544d41) at +0x10 and the value 1
// at +0x14, stores the block there. Decline condition: the tag or the version is wrong (the original reports through
// C05648; UNVERIFIED). Hoisting: the original clears +0x1c first and then reads the block; the native declines when
// that store could alias the tag or version word, or a non-RAM address.
void AxlAnimSetMotionData(gptr<void> anim, gptr<void> data)
{
    if (Ps2IsSpecialAddress(anim.addr + 0x1cu) || Ps2IsSpecialAddress(anim.addr + 0x1fu) || Ps2IsSpecialAddress(data.addr + 0x10u) ||
        Ps2IsSpecialAddress(data.addr + 0x17u))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    if (((anim.addr + 0x1cu - (data.addr + 0x10u)) & PS2_RAM_MASK) < 8u || ((data.addr + 0x10u - (anim.addr + 0x1cu)) & PS2_RAM_MASK) < 4u)
        ::ga2::decline("write aliases a hoisted read"); // UNVERIFIED: the clearing store could change the words read after it
    if (field<uint32_t>(data, 0x10) != 0x5f544d41u || field<uint32_t>(data, 0x14) != 1u)
        ::ga2::decline("error report C05648"); // UNVERIFIED: the warning path
    field<uint32_t>(anim, 0x1c) = 0;
    field<uint32_t>(anim, 0x1c) = data.addr;
}

// orig zettai 0x0023bdf0, mugen-1 0x00255870, mugen-2 0x0023d8a0, eigou-1 0x00262570, eigou-2 0x002568e0; cluster 4887
// Size in bytes of a clump's data (clump words: +8 first count, +0x10 the material/texture entry array of 0x80-byte
// entries, +0x14 their count n): ((w8 * 5) & 0x0fffffff) + ((n & 0x7ffffff) * 2) + ((sum of the entries' +0x58) &
// 0x1ffffff) * 8, all times 16, plus 0x20 (32-bit arithmetic; the shifts of the original). The inlined accessors assert
// (strings AxlClumpGetMatTex, pClump != NULL, m_pMatTexTop != NULL, uiIdx < m_uiMatTexNum). Descriptive name.
// Decline condition: n > 0 and (the clump pointer is null or the entry array pointer is 0): the assert and `break`
// (UNVERIFIED). All reads: nothing is hoisted. A non-RAM array also declines.
uint32_t Axl_CalcClumpSize(gptr<void> clump)
{
    if (Ps2IsSpecialAddress(clump.addr) || Ps2IsSpecialAddress(clump.addr + 0x17u))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    const int32_t n = field<int32_t>(clump, 0x14);
    const uint32_t first = field<uint32_t>(clump, 0x8);
    uint32_t sum = 0;
    if (n > 0)
    {
        if (clump.addr == 0u)
            ::ga2::decline("assert C05648"); // UNVERIFIED: the assert (pClump != NULL)
        const uint32_t array = field<uint32_t>(clump, 0x10);
        if (array == 0u)
            ::ga2::decline("assert C05648"); // UNVERIFIED: the assert (m_pMatTexTop != NULL)
        if (Ps2IsSpecialAddress(array) || Ps2IsSpecialAddress(array + static_cast<uint32_t>(n) * 0x80u))
            ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
        for (int32_t i = 0; i < n; ++i)
            sum += field<uint32_t>(gptr<void>(array), static_cast<uint32_t>(i) * 0x80u + 0x58u);
    }
    const uint32_t a = ((first * 5u) << 4) >> 4;
    const uint32_t b = (static_cast<uint32_t>(n) << 5) >> 4;
    const uint32_t c = (sum << 7) >> 4;
    return ((a + b + c) << 4) + 0x20u;
}

// orig zettai 0x0022b538, mugen-1 0x00244f90, mugen-2 0x0022cfe8, eigou-1 0x00251c90, eigou-2 0x00246000; cluster 4677
// AxlTexMgrSetTextureAllocator (name from the error string "AxlTexMgrSetTextureAllocator|ERROR: %s: "): stores the
// 12-byte allocator description (or zeros when null) at +0x2020 of the block at kData_BlockTable_7f96e8 (words +0x2020, +0x2024,
// +0x2028; null clears +0x2028, +0x2020, +0x2024 in that order) and returns 1. The original reports through C05648 and returns 0 when bit 0 of the block's first word is set
// or the used count (+0x202c) is not zero. Decline condition: those two cases (UNVERIFIED). Nothing is written before the
// tests. The copy loads all 12 bytes before it stores (an 8-byte unaligned load and store, then a word).
uint32_t AxlTexMgrSetTextureAllocator(gptr<void> desc)
{
    const gptr<void> block(kData_BlockTable_7f96e8);
    if ((field<uint32_t>(block, 0) & 1u) != 0u || field<int32_t>(block, 0x202c) != 0)
        ::ga2::decline("error report C05648"); // UNVERIFIED: the error report path
    if (desc.addr == 0u)
    {
        field<uint32_t>(block, 0x2028) = 0; // (the delay slot of the null test)
        field<uint32_t>(block, 0x2020) = 0;
        field<uint32_t>(block, 0x2024) = 0;
        return 1u;
    }
    if (Ps2IsSpecialAddress(desc.addr) || Ps2IsSpecialAddress(desc.addr + 0xbu))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    uint64_t lo;
    std::memcpy(&lo, desc.get(), 8);
    const uint32_t hi = field<uint32_t>(desc, 8);
    std::memcpy(gptr<void>(kData_BlockTable_7f96e8 + 0x2020u).get(), &lo, 8);
    field<uint32_t>(block, 0x2028) = hi;
    return 1u;
}

GA2_END_DISC_NS
