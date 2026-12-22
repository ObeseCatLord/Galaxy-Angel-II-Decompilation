// t172: what the clump loader (C04845) and the clump copy (C04846) share: the inlined checks of AxlClumpGetMatTex
// (axl_clump.h) with axl_clump.c's strings, and the inlined walks over the frame tree and the material textures' atoms.
#pragma once
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t172.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace t172
{
    inline uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    inline void print(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t t0 = 0u)
    {
        (void)Libc_printf(::ga2::gptr<const char>(format), a1, a2, a3, t0, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }

    // The checks of AxlClumpGetMatTex(clump, index) before the entry is used; the break offsets are the call site's
    // (`nullBreak` 0: the site has no clump pointer check).
    inline void checkMatTex(uint32_t clump, uint32_t index, uint32_t nullBreak, uint32_t topBreak, uint32_t indexBreak)
    {
        if (nullBreak != 0u && clump == 0u)
            trap::assertionFailed({kData_Str_ClumpAssertFormat_t172, kData_Str_ClumpMatTexFile_t172, 0x1d4u,
                                   kData_Str_ClumpMatTexFunction_t172, kData_Str_ClumpPointerExpression_t172},
                                  nullBreak);
        if (::ga2::at<uint32_t>(clump + 0x10u) == 0u)
            trap::assertionFailed({kData_Str_ClumpAssertFormat_t172, kData_Str_ClumpMatTexFile_t172, 0x1d5u,
                                   kData_Str_ClumpMatTexFunction_t172, kData_Str_ClumpMatTexTopExpression_t172},
                                  topBreak);
        if (!(index < ::ga2::at<uint32_t>(clump + 0x14u)))
        {
            print(kData_Str_ClumpMessageFormat_t172, sext(kData_Str_ClumpMatTexFile_t172), 0x1d6u,
                  sext(kData_Str_ClumpMatTexFunction_t172), sext(kData_Str_ClumpIndexExpression_t172));
            print(kData_Str_ClumpIndexMessage_t172, sext(index), sext(::ga2::at<uint32_t>(clump + 0x14u)));
            print(kData_Str_ClumpNewline_t172);
            trap::breakAt(indexBreak);
        }
    }

    // The inlined loop after the frames are linked: every node of the list at `node` (next at +0x18, never empty here) gets
    // world = parent * local (+0x70 from +0x30), and its first child (+0x20) is concatenated below it.
    inline void concatFrames(uint32_t node, uint32_t parent)
    {
        do
        {
            sceVu0MulMatrix(::ga2::gptr<float>(node + 0x70u), ::ga2::gptr<float>(parent), ::ga2::gptr<float>(node + 0x30u));
            const uint32_t child = ::ga2::at<uint32_t>(node + 0x20u);
            if (child != 0u)
                Axl_ConcatNodeMatrices(::ga2::gptr<void>(child), ::ga2::gptr<float>(node + 0x70u));
            node = ::ga2::at<uint32_t>(node + 0x18u);
        } while (node != 0u);
    }

    // Adds a reference to every element of the list of one material texture.
    inline void addTextureRefs(uint32_t texture)
    {
        const uint32_t count = Axl_GetWord_58(::ga2::gptr<void>(texture));
        if (count == 0u)
            return;
        uint32_t k = 0u;
        do
        {
            const uint32_t element = Axl_GetListElementWord0(::ga2::gptr<void>(texture), k);
            ++k;
            if (element != 0u)
                Axl_AddRef(::ga2::gptr<void>(element));
        } while (k < count);
    }
}
GA2_END_DISC_NS
