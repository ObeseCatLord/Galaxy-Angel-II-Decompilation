// Small leaf functions of the common library (wave t2): word getters and setters, a constant return, an identity, two
// accessors with per-disc object offsets, forwarding stubs and the virtual slots of classes in db/classes.tsv that do
// nothing. Names are descriptive except the RTTI slot names; members are named by offset only.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // Offsets from the object of the two accessors C00703 and C00704 (`lui 1; addu a0; lw -0x5480(..)` and the like: the
    // object is larger than 0x8000 bytes, so the compiler reached the members through +0x10000 and a negative
    // displacement). The listings differ per disc only in this displacement.
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTailBase = 0x10000u - 0x7c80u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTailBase = 0x10000u - 0x2780u;
#else // MUGEN_1 and EIGOU_2 (and ZETTAI, where the two functions do not exist)
    constexpr uint32_t kTailBase = 0x10000u - 0x5480u;
#endif
}

// orig zettai 0x0012a660, mugen-1 0x0012aed8, mugen-2 0x0012ad20, eigou-1 0x0012b038, eigou-2 0x0012aed8; cluster C00747
// The word at +0x94.
uint32_t Common_GetWord94(gptr<void> self)
{
    return field<uint32_t>(self, 0x94);
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001275b8; cluster C00673
// The word at +0xa8 (the cluster exists on eigou-1 only).
uint32_t Common_GetWordA8(gptr<void> self)
{
    return field<uint32_t>(self, 0xa8);
}
#endif

// orig zettai 0x001318e0, mugen-1 0x00132260, mugen-2 0x00131fa0, eigou-1 0x001323c0, eigou-2 0x00132260; cluster C00868
// CSpaceSoundSourceControlKeep1 virtual slot 5 (RTTI class 29CSpaceSoundSourceControlKeep1, db/vtables.tsv): returns 0.
uint32_t CSpaceSoundSourceControlKeep1_vfn_5(gptr<void> self)
{
    (void)self;
    return 0;
}

// orig zettai 0x00118d90, mugen-1 0x00118ee8, mugen-2 0x00118e10, eigou-1 0x00118ee8, eigou-2 0x00118ee8; cluster C00447
// CCamera virtual slot 2 (RTTI class 7CCamera, db/vtables.tsv): does nothing (the cluster is only `jr ra`).
void CCamera_vfn_2(gptr<void> self)
{
    (void)self;
}

// orig zettai 0x00132878, mugen-1 0x00133210, mugen-2 0x00132f38, eigou-1 0x00133370, eigou-2 0x00133210; cluster C00915
// Returns its argument unchanged (`daddu v0, a0, zero`: the whole 64-bit register, so the type is u64).
uint64_t Common_ReturnArg0(uint64_t value)
{
    return value;
}

// orig zettai 0x0011acc0, mugen-1 0x0011aed8, mugen-2 0x0011ad40, eigou-2 0x0011aed8; cluster C06694
// The signed byte at +2 of the entry `index` bytes into the block the word at +8 of the object the first word of self
// points to addresses: *(int8_t *)(((u32 *)*self)[2] + index + 2). (Same code as Common_GetIndexedByte2B, which is the
// cluster C00502 of eigou-1.)
int32_t Common_GetIndexedByte2(gptr<void> self, uint32_t index)
{
    const gptr<void> inner(field<uint32_t>(self, 0));
    const uint32_t block = field<uint32_t>(inner, 8) + index;
    return field<int8_t>(gptr<void>(block), 2);
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0011aed8; cluster C00502
// The same function as Common_GetIndexedByte2 (the cluster tool split eigou-1's copy off): the signed byte at +2 of the
// block the word at +8 of the object *self points to addresses, plus index.
int32_t Common_GetIndexedByte2B(gptr<void> self, uint32_t index)
{
    const gptr<void> inner(field<uint32_t>(self, 0));
    const uint32_t block = field<uint32_t>(inner, 8) + index;
    return field<int8_t>(gptr<void>(block), 2);
}
#endif

#if !GA2_DISC_IS(ZETTAI)
// orig mugen-1 0x00128e38, mugen-2 0x00128c80, eigou-1 0x00128f98, eigou-2 0x00128e38; cluster C00703
// 1 when the sign bit of the word kTailBase bytes into the object is clear, else 0 (`nor`, then srl 31). The offset is
// 0xab80 on mugen-1 and eigou-2, 0x8380 on mugen-2 and 0xd880 on eigou-1.
uint32_t Common_WordTailNonNegative(gptr<void> self)
{
    const uint32_t w = field<uint32_t>(self, kTailBase);
    return ~w >> 31;
}

// orig mugen-1 0x00128e50, mugen-2 0x00128c98, eigou-1 0x00128fb0, eigou-2 0x00128e50; cluster C00704
// Selects a word of the object: when bit 0 of the word at kTailBase + 0x38 is set the word at kTailBase + 0x24, else the
// word at kTailBase (the member Common_WordTailNonNegative tests).
uint32_t Common_SelectTailWord(gptr<void> self)
{
    if ((field<uint32_t>(self, kTailBase + 0x38u) & 1u) != 0)
        return field<uint32_t>(self, kTailBase + 0x24u);
    return field<uint32_t>(self, kTailBase);
}
#endif

// orig zettai 0x00131f28, mugen-1 0x001328a8, mugen-2 0x001325e8, eigou-1 0x00132a08, eigou-2 0x001328a8; cluster C00893
// Common_SetMatrixSource on the object at +4 of the object the program's pointer variable kData_KeyedEntryTablePtr (the
// variable Common_SetKeyedFloat1C reads) points to: its first argument is replaced, the matrix and the mode pass
// through (the callee tests the mode as a whole register; the caller's upper half is not seen here).
void Common_SetMatrixSourceOfGlobal(gptr<void> unused, gptr<void> matrix, uint32_t mode)
{
    (void)unused;
    const gptr<void> global(at<uint32_t>(kData_KeyedEntryTablePtr));
    Common_SetMatrixSource(gptr<void>(field<uint32_t>(global, 4)), matrix, mode);
}

// orig zettai 0x00132948, mugen-1 0x001332e0, mugen-2 0x00133008, eigou-1 0x00133440, eigou-2 0x001332e0; cluster C00919
// A block of the fixed-size pool at kData_FixedPool_838aa0 (AxlFixedMemPool_Alloc; a tail call in the original).
gptr<void> Common_AllocFromFixedPool_838aa0()
{
    return AxlFixedMemPool_Alloc(gptr<void>(kData_FixedPool_838aa0));
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x00133050, eigou-1 0x001331b0, eigou-2 0x00133050; cluster C00908
// Stores the word at +0, the floats f12, f13, f14, f15 and f16 at +0x10, +0x14, +0x18, +0x1c and +0x20.
void Common_SetWordAndFloats5(gptr<void> self, uint32_t word, float f12, float f13, float f14, float f15, float f16)
{
    field<uint32_t>(self, 0x0) = word;
    field<float>(self, 0x1c) = f15;
    field<float>(self, 0x10) = f12;
    field<float>(self, 0x14) = f13;
    field<float>(self, 0x18) = f14;
    field<float>(self, 0x20) = f16;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001326c0, mugen-2 0x00132d80; cluster C06715
// Stores the word at +0 and the floats f12, f13, f14 and f15 at +0x10, +0x14, +0x18 and +0x1c (the four-float sibling of
// Common_SetWordAndFloats5, on zettai and mugen-2).
void Common_SetWordAndFloats4(gptr<void> self, uint32_t word, float f12, float f13, float f14, float f15)
{
    field<uint32_t>(self, 0x0) = word;
    field<float>(self, 0x1c) = f15;
    field<float>(self, 0x10) = f12;
    field<float>(self, 0x14) = f13;
    field<float>(self, 0x18) = f14;
}
#endif
GA2_END_DISC_NS
