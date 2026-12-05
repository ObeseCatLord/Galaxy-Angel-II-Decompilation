// Small leaf functions of the common library (wave t14): event handlers that clear a program word when called with
// (1, 0xffff), object and record initialisers, word and float copies, a clamp, empty functions and a forwarding stub.
// Names are descriptive (the objects' classes are not decompiled); members are named by offset only.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t14.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001060a8, mugen-1 0x00106108, mugen-2 0x00106130, eigou-1 0x00106108, eigou-2 0x00106108; cluster C00096
// (C00096, C00134, C00316, C00299 and C00754 are the shape of GCC's __static_initialization_and_destruction_0(initialize_p,
// priority): the recompiled caller C00126 passes (1, 0xffff). The "Event" in their names is a placeholder for that; a
// rename is left to the coordinator.)
// Clears the program word kData_Word_4e67c8 when called with a0 == 1 and a1 == 0xffff (both tested as whole registers).
// (v0 is not meaningful: it is set by the delay slots.)
void Common_ClearWordOnEvent1FFFF_4e67c8(int64_t a0, int64_t a1)
{
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_4e67c8) = 0;
}

// orig zettai 0x00107350, mugen-1 0x001073b0, mugen-2 0x001073d8, eigou-1 0x001073b0, eigou-2 0x001073b0; cluster C00134
// The same for kData_Word_4e67d0.
void Common_ClearWordOnEvent1FFFF_4e67d0(int64_t a0, int64_t a1)
{
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_4e67d0) = 0;
}

// orig zettai 0x00113af8, mugen-1 0x00113ba8, mugen-2 0x00113b78, eigou-1 0x00113ba8, eigou-2 0x00113ba8; cluster C00316
// The same for kData_Word_7e92c0.
void Common_ClearWordOnEvent1FFFF_7e92c0(int64_t a0, int64_t a1)
{
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7e92c0) = 0;
}

// orig zettai 0x00112ff0, mugen-1 0x00113080, mugen-2 0x00113070, eigou-1 0x00113080, eigou-2 0x00113080; cluster C00299
// When a1 == 0xffff and a0 == 1 clears three pairs of program words (the second word of each pair first).
void Common_ClearWordPairsOnEvent1FFFF(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return;
    if (a0 != 1)
        return;
    at<uint32_t>(kData_PairA_2b6618 + 4u) = 0;
    at<uint32_t>(kData_PairA_2b6618) = 0;
    at<uint32_t>(kData_PairB_2b6620 + 4u) = 0;
    at<uint32_t>(kData_PairB_2b6620) = 0;
    at<uint32_t>(kData_PairC_2b6628 + 4u) = 0;
    at<uint32_t>(kData_PairC_2b6628) = 0;
}

// orig zettai 0x0012bb18, mugen-1 0x0012c390, mugen-2 0x0012c1d8, eigou-1 0x0012c4f0, eigou-2 0x0012c390; cluster C00754
// When a1 == 0xffff and a0 == 1 stores the identity 4x4 float matrix at kData_Matrix_2b6900 (the last row's words first:
// +0x38 = 0, +0x3c = 1, then +0 .. +0x34).
void Common_InitIdentityMatrixOnEvent1FFFF(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return;
    if (a0 != 1)
        return;
    const uint32_t m = kData_Matrix_2b6900;
    const uint32_t zero = 0u, one = 0x3f800000u;
    at<uint32_t>(m + 0x38) = zero;
    at<uint32_t>(m + 0x3c) = one;
    at<uint32_t>(m + 0x00) = one;
    at<uint32_t>(m + 0x04) = zero;
    at<uint32_t>(m + 0x08) = zero;
    at<uint32_t>(m + 0x0c) = zero;
    at<uint32_t>(m + 0x10) = zero;
    at<uint32_t>(m + 0x14) = one;
    at<uint32_t>(m + 0x18) = zero;
    at<uint32_t>(m + 0x1c) = zero;
    at<uint32_t>(m + 0x20) = zero;
    at<uint32_t>(m + 0x24) = zero;
    at<uint32_t>(m + 0x28) = one;
    at<uint32_t>(m + 0x2c) = zero;
    at<uint32_t>(m + 0x30) = zero;
    at<uint32_t>(m + 0x34) = zero;
}

// orig zettai 0x001065b8, mugen-1 0x00106618, mugen-2 0x00106640, eigou-1 0x00106618, eigou-2 0x00106618; cluster C00111
// For each of `count` word indices (the array at `indices`) sets bit 0 of the word at self + index * 4 + 0xc30 when `flag`
// is not 0 and clears it otherwise. A count of 0 or less does nothing.
void Common_SetBit0OfIndexedWords(gptr<void> self, int64_t flag, gptr<int32_t> indices, int32_t count)
{
    if (count <= 0)
        return;
    uint32_t next = indices.addr;
    do
    {
        const int32_t index = at<int32_t>(next);
        next += 4u;
        const uint32_t word = self.addr + (static_cast<uint32_t>(index) << 2) + 0xc30u;
        if (flag != 0)
            at<uint32_t>(word) = at<uint32_t>(word) | 1u;
        else
            at<uint32_t>(word) = at<uint32_t>(word) & 0xfffffffeu;
        --count;
    } while (count != 0);
}

// orig zettai 0x00107408, mugen-1 0x00107468, mugen-2 0x00107490, eigou-1 0x00107468, eigou-2 0x00107468; cluster C00138
// Clears the words at +0xc, +4 and +8.
void Common_ClearWordsC4And8(gptr<void> self)
{
    field<uint32_t>(self, 0xc) = 0;
    field<uint32_t>(self, 0x4) = 0;
    field<uint32_t>(self, 0x8) = 0;
}

// orig zettai 0x00109d18, mugen-1 0x00109d78, mugen-2 0x00109d98, eigou-1 0x00109d78, eigou-2 0x00109d78; cluster C00166
// Rebuilds the program's list of 0x20 entries of 0xbc bytes (kData_Pool_4e7108): clears the three words at
// kData_ListA_4e8888 and the header (count +0, first +4, last +8) at kData_ListB_4e8898, then appends every entry in
// order: entry +0 = its index, +4 and +0xb8 (the link to the next) = 0; the previous last entry's +0xb8 (or the header's
// first) points to it.
void Common_InitFreeListPool32()
{
    const uint32_t listA = kData_ListA_4e8888;
    const uint32_t header = kData_ListB_4e8898;
    uint32_t entry = kData_Pool_4e7108;
    at<uint32_t>(listA + 8u) = 0;
    at<uint32_t>(listA + 4u) = 0;
    at<uint32_t>(listA) = 0;
    at<uint32_t>(header) = 0;
    at<uint32_t>(header + 4u) = 0;
    at<uint32_t>(header + 8u) = 0;
    int32_t index = 0;
    do
    {
        const int32_t count = at<int32_t>(header);
        at<int32_t>(entry) = index;
        ++index;
        at<uint32_t>(entry + 0xb8u) = 0;
        at<uint32_t>(entry + 4u) = 0;
        if (count == 0)
        {
            at<uint32_t>(header + 4u) = entry;
        }
        else
        {
            const uint32_t last = at<uint32_t>(header + 8u);
            at<uint32_t>(last + 0xb8u) = entry;
        }
        at<uint32_t>(header + 8u) = entry;
        at<int32_t>(header) = count + 1;
        entry += 0xbcu;
    } while (index < 0x20);
}

// orig zettai 0x0010d750, mugen-1 0x0010d7b8, mugen-2 0x0010d7d0, eigou-1 0x0010d7b8, eigou-2 0x0010d7b8; cluster C00215
// Initialises the 8 records of 0x28 bytes at kData_Records_4e90f8: every word 0 except +0x18 = -1 (words +0 .. +0x1c and
// +0x24 are written; +0x20 is left alone).
void Common_InitRecords28x8()
{
    uint32_t record = kData_Records_4e90f8;
    int32_t k = 7;
    do
    {
        --k;
        at<uint32_t>(record + 0x00) = 0;
        at<uint32_t>(record + 0x04) = 0;
        at<uint32_t>(record + 0x08) = 0;
        at<uint32_t>(record + 0x0c) = 0;
        at<uint32_t>(record + 0x14) = 0;
        at<uint32_t>(record + 0x10) = 0;
        at<uint32_t>(record + 0x18) = 0xffffffffu;
        at<uint32_t>(record + 0x1c) = 0;
        at<uint32_t>(record + 0x24) = 0;
        record += 0x28u;
    } while (k >= 0);
}

// orig zettai 0x00113358, mugen-1 0x00113408, mugen-2 0x001133d8, eigou-1 0x00113408, eigou-2 0x00113408; cluster C00306
// Stores `value` in the word at +4.
void Common_SetWord4_C00306(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 4) = value;
}

// orig zettai 0x00113378, mugen-1 0x00113428, mugen-2 0x001133f8, eigou-1 0x00113428, eigou-2 0x00113428; cluster C00308
// The address of the 8-byte entry `index` of the table the word at +0x28 points to.
gptr<void> Common_GetEntryAddress8(gptr<void> self, int32_t index)
{
    return gptr<void>(field<uint32_t>(self, 0x28) + (static_cast<uint32_t>(index) << 3));
}

// orig zettai 0x001189c0, mugen-1 0x00118b18, mugen-2 0x00118a40, eigou-1 0x00118b18, eigou-2 0x00118b18; cluster C00441
// Initialises a block of floats and zero words: +0x80 = the program pointer kData_Obj_2d3f80 (the virtual table of CLight,
// db/classes.tsv), the floats 0.7 (0x3f333333),
// 0.8 (0x3f4ccccc), 1.0 and 0.2 (0x3e4ccccc) at the offsets below, everything else in +0 .. +0x7c zero.
void Common_InitFloatBlock80(gptr<void> self)
{
    const uint32_t f1_0 = 0x3f800000u; // $f2
    const uint32_t f0_2 = 0x3e4ccccc; // $f3
    const uint32_t f0_8 = 0x3f4ccccc; // $f1
    const uint32_t f0_7 = 0x3f333333; // $f0
    field<uint32_t>(self, 0x7c) = f1_0;
    field<uint32_t>(self, 0x80) = kData_Obj_2d3f80;
    field<uint32_t>(self, 0x00) = f0_7;
    field<uint32_t>(self, 0x38) = f0_8;
    field<uint32_t>(self, 0x78) = f0_2;
    field<uint32_t>(self, 0x04) = f1_0;
    field<uint32_t>(self, 0x08) = f0_2;
    field<uint32_t>(self, 0x0c) = 0;
    field<uint32_t>(self, 0x60) = f1_0;
    field<uint32_t>(self, 0x30) = f0_8;
    field<uint32_t>(self, 0x34) = f0_8;
    field<uint32_t>(self, 0x3c) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x1c) = 0;
    field<uint32_t>(self, 0x64) = f1_0;
    field<uint32_t>(self, 0x40) = 0;
    field<uint32_t>(self, 0x44) = 0;
    field<uint32_t>(self, 0x48) = 0;
    field<uint32_t>(self, 0x4c) = 0;
    field<uint32_t>(self, 0x20) = 0;
    field<uint32_t>(self, 0x24) = 0;
    field<uint32_t>(self, 0x28) = 0;
    field<uint32_t>(self, 0x2c) = 0;
    field<uint32_t>(self, 0x68) = f1_0;
    field<uint32_t>(self, 0x50) = 0;
    field<uint32_t>(self, 0x54) = 0;
    field<uint32_t>(self, 0x58) = 0;
    field<uint32_t>(self, 0x5c) = 0;
    field<uint32_t>(self, 0x70) = f0_2;
    field<uint32_t>(self, 0x74) = f0_2; // (the delay slot of the return)
}

// orig zettai 0x00118b30, mugen-1 0x00118c88, mugen-2 0x00118bb0, eigou-1 0x00118c88, eigou-2 0x00118c88; cluster C00444
// Copies the four floats (bit patterns) at `src` to +0x70 .. +0x7c, one at a time.
void Common_CopyFloats4To70(gptr<void> self, gptr<const void> src)
{
    field<uint32_t>(self, 0x70) = field<uint32_t>(src, 0x0);
    field<uint32_t>(self, 0x74) = field<uint32_t>(src, 0x4);
    field<uint32_t>(self, 0x78) = field<uint32_t>(src, 0x8);
    field<uint32_t>(self, 0x7c) = field<uint32_t>(src, 0xc);
}

// orig zettai 0x001192c0, mugen-1 0x00119418, mugen-2 0x00119340, eigou-1 0x00119418, eigou-2 0x00119418; cluster C00460
// Stores -1 at +0x18 and clears the six words +0x14, +0x10, +0xc, +8, +4, +0 (in that order).
void Common_ResetWords0To18(gptr<void> self)
{
    field<uint32_t>(self, 0x18) = 0xffffffffu;
    uint32_t p = self.addr + 0x14u;
    int32_t k = 5;
    do
    {
        --k;
        at<uint32_t>(p) = 0;
        p -= 4u;
    } while (k >= 0);
}

// orig zettai 0x0011a260, mugen-1 0x0011a3b8, mugen-2 0x0011a2e0, eigou-1 0x0011a3b8, eigou-2 0x0011a3b8; cluster C00474
// Let r be the record the word at +4 points to. When r+0 is not 0: r+8 = 1 if r+4 is 1, else 2. (v0 is not meaningful.)
void Common_UpdateStateWord8(gptr<void> self)
{
    const gptr<void> r(field<uint32_t>(self, 4));
    if (field<int32_t>(r, 0) == 0)
        return;
    const int32_t state = field<int32_t>(r, 4);
    if (state != 1)
    {
        field<int32_t>(r, 8) = 2;
        return;
    }
    field<int32_t>(r, 8) = state;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0011aa48, eigou-1 0x0011aa48, eigou-2 0x0011aa48; cluster C00487
// Initialises an object: +0 = the program pointer kData_Vtbl_C00487 (the virtual table of CPadVibrateManager, db/classes.tsv),
// +0x1c = 1.0, the words +4, +8, +0xc, +0x10, +0x14, +0x18 zero. (The function does not exist on zettai and mugen-2.)
void Common_InitObjectWithTable1C(gptr<void> self)
{
    field<uint32_t>(self, 0x04) = 0;
    field<uint32_t>(self, 0x1c) = 0x3f800000u;
    field<uint32_t>(self, 0x00) = kData_Vtbl_C00487;
    field<uint32_t>(self, 0x08) = 0;
    field<uint32_t>(self, 0x0c) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
}

// orig mugen-1 0x0011abe0, eigou-1 0x0011abe0, eigou-2 0x0011abe0; cluster C00493
// Stores min(value, 5.0) at +0x18 (a value that is not below 5.0 gives 5.0). (The function does not exist on zettai and
// mugen-2.)
void Common_SetFloat18Max5(gptr<void> self, float value)
{
    const float limit = 5.0f; // lui 0x40a0
    if (!(value < limit))
        value = limit;
    field<float>(self, 0x18) = value;
}
#endif

// orig zettai 0x00128c68, mugen-1 0x001294e0, mugen-2 0x00129328, eigou-1 0x00129640, eigou-2 0x001294e0; cluster C00713
// Initialises a record: +0 = 0, +0xc = 0.5, +8 = 0x80000000, +4 = 0.
void Common_InitHalfFloatRecord(gptr<void> self)
{
    field<uint32_t>(self, 0x0) = 0;
    field<float>(self, 0xc) = 0.5f; // lui 0x3f00
    field<uint32_t>(self, 0x8) = 0x80000000u;
    field<uint32_t>(self, 0x4) = 0;
}

// orig zettai 0x00131730, mugen-1 0x001320b0, mugen-2 0x00131df0, eigou-1 0x00132210, eigou-2 0x001320b0; cluster C00862
// An empty function (jr ra).
void Common_EmptyFn862()
{
}

// orig zettai 0x00131dd0, mugen-1 0x00132750, mugen-2 0x00132490, eigou-1 0x001328b0, eigou-2 0x00132750; cluster C00889
// An empty function (jr ra).
void Common_EmptyFn889()
{
}

// orig zettai 0x00132788, mugen-1 0x00133120, mugen-2 0x00132e48, eigou-1 0x00133280, eigou-2 0x00133120; cluster C00911
// Jumps (a tail call, after saving and restoring ra on the stack) to Common_SetMatrixSource with its three arguments
// unchanged; the result is the callee's (not meaningful).
void Common_SetMatrixSourceTail(gptr<void> self, gptr<void> matrix, uint32_t mode)
{
    Common_SetMatrixSource(self, matrix, mode);
}

// orig zettai 0x00132b20, mugen-1 0x001334b8, mugen-2 0x001331e0, eigou-1 0x00133618, eigou-2 0x001334b8; cluster C00925
// Clears the words at +0x8c, +0x84, +0x88, +0x9c, +0x94, +0x98 and the byte at +0.
void Common_ClearBlock80And90(gptr<void> self)
{
    const uint32_t a = self.addr + 0x80u;
    const uint32_t b = self.addr + 0x90u;
    at<uint32_t>(a + 0xc) = 0;
    at<uint32_t>(a + 0x4) = 0;
    at<uint32_t>(a + 0x8) = 0;
    at<uint32_t>(b + 0xc) = 0;
    at<uint32_t>(b + 0x4) = 0;
    at<uint32_t>(b + 0x8) = 0;
    field<uint8_t>(self, 0) = 0;
}
GA2_END_DISC_NS
