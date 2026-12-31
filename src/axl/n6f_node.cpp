// Axl node-list accessors and the two frame-matrix updates that use them (N6, group F).
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
namespace vu0 = ::ga2::vu0;
using vu0::Vec;
using vu0::XYZW;
using vu0::bc;
using vu0::lqc2;
using vu0::sqc2;

namespace
{
    uint64_t word(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void print(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t t0 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, a3, t0, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    // The inlined accessors of axl_clump.h (in Axl_UpdateClumpFrames).
    void assertClump(uint32_t line, uint32_t function, uint32_t expression, uint32_t breakOffset)
    {
        trap::assertionFailed({kData_Str_ClumpAssertFormat_fp, kData_Str_ClumpAssertFile_fp, line, function, expression},
                                     kAddr_Axl_UpdateClumpFrames + breakOffset);
    }

    // The n-th element of the circular node list whose head is at obj + 0x50 (item = node - 0x10). An empty list, or one
    // that comes back to its head before n links, is reported (two printf calls, no `break`) and gives 0.
    uint32_t listItem(uint32_t obj, uint32_t n)
    {
        const uint32_t head = obj + 0x50u;
        uint32_t node = at<uint32_t>(head);
        bool found = node != head;
        for (uint32_t i = 0; found && i < n; ++i)
        {
            node = at<uint32_t>(node);
            found = node != head;
        }
        if (!found)
        {
            print(kData_Str_ListErrorFormat_fp, word(kData_Str_ListElementName_fp));
            const uint32_t count = at<uint32_t>(obj + 0x58u);
            print(kData_Str_ListIndexMessage_fp, word(n), word(count - 1u));
            return 0u;
        }
        return node - 0x10u;
    }

    // The per-frame matrix of the update loops: S = scale (frame + 0x30..0x38) on the unit matrix, R = QuatToMatrix of
    // frame + 0x40, local = R * S in frame-local storage, then dst + 0x30 = local with the translation (frame + 0x10)
    // added (sceVu0TransMatrix). F is the guest frame the original keeps in its stack.
    void frameLocal(uint32_t F, uint32_t src, uint32_t dst)
    {
        sceVu0UnitMatrix(gptr<float>(F + 0x40u));
        sceVu0UnitMatrix(gptr<float>(F + 0x80u));
        at<uint32_t>(F + 0x40u) = at<uint32_t>(src + 0x30u);
        at<uint32_t>(F + 0x54u) = at<uint32_t>(src + 0x34u);
        at<uint32_t>(F + 0x68u) = at<uint32_t>(src + 0x38u);
        Axl_QuatToMatrix(gptr<float>(F + 0x80u), gptr<float>(src + 0x40u));
        sceVu0MulMatrix(gptr<float>(F), gptr<float>(F + 0x80u), gptr<float>(F + 0x40u));
        sceVu0TransMatrix(gptr<float>(dst + 0x30u), gptr<float>(F), gptr<float>(src + 0x10u));
    }

    // The per-element matrix of the second loops: the 16-byte constant at `konst` (two 64-bit loads) is copied to
    // F + 0xc0, the matrices at F, F + 0x40 and F + 0x80 start as unit matrices, entries are patched from the constant (its
    // first two words, then negated by vmulx with -1.0f from f20) and the source element `elem`; RotMatrixZ of the
    // element's angle (elem + 0x28) goes on F + 0x40, and the result is F + 0x40 * local, then F + 0x80 * (that) stored at
    // elem + 0x40. Returns elem + 0x40.
    uint32_t elemMatrix(uint32_t F, uint32_t elem, uint32_t konst)
    {
        at<uint64_t>(F + 0xc0u) = at<uint64_t>(konst);
        at<uint64_t>(F + 0xc8u) = at<uint64_t>(konst + 8u);
        sceVu0UnitMatrix(gptr<float>(F));
        sceVu0UnitMatrix(gptr<float>(F + 0x40u));
        sceVu0UnitMatrix(gptr<float>(F + 0x80u));
        at<uint32_t>(F + 0xa0u) = at<uint32_t>(F + 0xc0u);
        at<uint32_t>(F + 0xa4u) = at<uint32_t>(F + 0xc4u);
        Vec vf4 = lqc2(F + 0xc0u);
        const Vec vf5 = vu0::qmtc2AfterMfc1(-1.0f, 25); // mfc1 $t9, $f20 (f20 = -1.0f); qmtc2.ni $t9, $vf5
        vf4 = vu0::mul<XYZW>(vf4, vf4, bc<vu0::x>(vf5));
        sqc2(F + 0xc0u, vf4);
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        at<uint32_t>(F + 0x60u) = at<uint32_t>(F + 0xc0u);
        at<uint32_t>(F + 0x64u) = at<uint32_t>(F + 0xc4u);
        sceVu0RotMatrixZ(gptr<float>(F + 0x40u), gptr<float>(F + 0x40u), at<float>(elem + 0x28u));
        at<uint32_t>(F + 0x20u) = at<uint32_t>(elem + 0x10u);
        at<uint32_t>(F + 0x24u) = at<uint32_t>(elem + 0x14u);
        at<uint32_t>(F + 0x80u) = at<uint32_t>(elem + 0x30u);
        at<uint32_t>(F + 0x94u) = at<uint32_t>(elem + 0x34u);
        sceVu0MulMatrix(gptr<float>(F), gptr<float>(F + 0x40u), gptr<float>(F));
        const uint32_t out = elem + 0x40u;
        sceVu0MulMatrix(gptr<float>(out), gptr<float>(F + 0x80u), gptr<float>(F));
        return out;
    }

    void clumpUpdateBody(uint32_t clump)
    {
        ::ga2::GuestFrame frame(0x140u); // the original's frame (locals at sp + 0 .. 0xcf)
        const uint32_t F = frame.addr();
        uint32_t H = at<uint32_t>(clump + 0xcu);
        if (H == 0u)
            assertClump(0x1c3u, kData_Str_ClumpGetFrameFunction_fp, kData_Str_ClumpPointerExpression_fp, 0x68u);
        if (at<uint32_t>(H + 4u) == 0u)
            assertClump(0x1c4u, kData_Str_ClumpGetFrameFunction_fp, kData_Str_ClumpFrameTopExpression_fp, 0xa0u);
        if (at<uint32_t>(H + 8u) == 0u)
        {
            print(kData_Str_ClumpAssertMessageFormat_fp, word(kData_Str_ClumpAssertFile_fp), 0x1c5u, word(kData_Str_ClumpGetFrameFunction_fp),
                  word(kData_Str_ClumpFrameIndexExpression_fp));
            print(kData_Str_ClumpFrameIndexMessage_fp, 0u, word(at<uint32_t>(H + 8u)));
            print(kData_Str_ClumpNewline_fp);
            trap::breakAt(kAddr_Axl_UpdateClumpFrames + 0xf8u);
        }
        uint32_t d = at<uint32_t>(H + 4u);
        uint32_t count = at<uint16_t>(clump + 8u);
        if (count != 0u)
        {
            uint32_t f = at<uint32_t>(clump + 0x14u);
            uint32_t k = 0;
            do
            {
                if ((at<uint32_t>(f) & 1u) == 0u)
                {
                    frameLocal(F, f, d);
                    at<uint32_t>(d + 0xb0u) = at<uint32_t>(f + 4u);
                    count = at<uint16_t>(clump + 8u);
                }
                ++k;
                f += 0x50u;
                d += 0xc0u;
            } while (static_cast<int32_t>(k) < static_cast<int32_t>(count));
        }
        const uint32_t count2 = at<uint16_t>(clump + 0xau);
        uint32_t s3 = at<uint32_t>(clump + 0x18u);
        if (count2 == 0u)
            return;
        uint32_t limit = count2;
        uint32_t j = 0;
        do
        {
            H = at<uint32_t>(clump + 0xcu);
            if (H == 0u)
                assertClump(0x1d4u, kData_Str_ClumpMatTexFunction_fp, kData_Str_ClumpPointerExpression_fp, 0x290u);
            if (at<uint32_t>(H + 0x10u) == 0u)
                assertClump(0x1d5u, kData_Str_ClumpMatTexFunction_fp, kData_Str_ClumpMatTexTopExpression_fp, 0x2c8u);
            if (!(j < at<uint32_t>(H + 0x14u)))
            {
                print(kData_Str_ClumpAssertMessageFormat_fp, word(kData_Str_ClumpAssertFile_fp), 0x1d6u, word(kData_Str_ClumpMatTexFunction_fp),
                      word(kData_Str_ClumpMatTexIndexExpression_fp));
                print(kData_Str_ClumpMatTexIndexMessage_fp, word(j), word(at<uint32_t>(H + 0x14u)));
                print(kData_Str_ClumpNewline_fp);
                trap::breakAt(kAddr_Axl_UpdateClumpFrames + 0x324u);
            }
            const uint32_t fp = at<uint32_t>(H + 0x10u) + (j << 7);
            ::ga2::store128(fp + 0x10u, ::ga2::load128(s3));
            if (at<uint32_t>(s3 + 0x10u) != 0u)
            {
                uint32_t m = 0;
                do
                {
                    const uint32_t elem = at<uint32_t>(s3 + 0x14u) + (m << 7);
                    const uint32_t out = elemMatrix(F, elem, kData_ClumpVec_2ec3e0);
                    (void)Axl_SetListElementWordC(gptr<void>(fp), m, out);
                    ++m;
                } while (m < at<uint32_t>(s3 + 0x10u));
            }
            ++j;
            limit = at<uint16_t>(clump + 0xau);
            s3 += 0x20u;
        } while (static_cast<int32_t>(j) < static_cast<int32_t>(limit));
    }

    void objUpdateBody(uint32_t X)
    {
        ::ga2::GuestFrame frame(0x130u); // the original's frame (locals at sp + 0 .. 0xcf)
        const uint32_t F = frame.addr();
        uint32_t s1 = at<uint32_t>(X + 8u);
        uint32_t a0 = at<uint32_t>(X + 4u);
        uint32_t count = at<uint16_t>(a0 + 8u);
        if (count != 0u)
        {
            uint32_t k = 0;
            do
            {
                const uint32_t s0 = at<uint32_t>(s1 + 0xcu);
                const uint32_t s2 = at<uint32_t>(s1 + 4u);
                if ((at<uint32_t>(s0) & 1u) == 0u)
                {
                    frameLocal(F, s0, s2);
                    const uint32_t f0 = at<uint32_t>(s0 + 4u);
                    s1 = at<uint32_t>(s1 + 0x18u);
                    at<uint32_t>(s2 + 0xb0u) = f0;
                    a0 = at<uint32_t>(X + 4u);
                }
                else
                    s1 = at<uint32_t>(s1 + 0x18u);
                count = at<uint16_t>(a0 + 8u);
                ++k;
            } while (static_cast<int32_t>(k) < static_cast<int32_t>(count));
        }
        s1 = at<uint32_t>(X + 8u);
        uint32_t limit = at<uint16_t>(a0 + 0xau);
        if (limit == 0u)
            return;
        uint32_t k = 0;
        do
        {
            const uint32_t s3 = at<uint32_t>(s1 + 8u), P = at<uint32_t>(s1 + 0x10u);
            const auto element = ::ga2::load128(P);
            ::ga2::setGpr128(25, element);
            ::ga2::store128(s3 + 0x10u, element);
            if (at<uint32_t>(P + 0x10u) != 0u)
            {
                const uint32_t out = elemMatrix(F, at<uint32_t>(s1 + 0x14u), kData_ObjVec_2dbbb0);
                (void)Axl_SetListElementWordC(gptr<void>(s3), 0u, out);
            }
            const uint32_t v1 = at<uint32_t>(X + 4u);
            ++k;
            limit = at<uint16_t>(v1 + 0xau);
            s1 = at<uint32_t>(s1 + 0x18u);
        } while (static_cast<int32_t>(k) < static_cast<int32_t>(limit));
    }
} // namespace

// orig zettai 0x0023a278, mugen-1 0x00253cf8, mugen-2 0x0023bd28, eigou-1 0x002609f8, eigou-2 0x00254d68; cluster 4871
// Returns the first word of the n-th element of the circular node list at obj + 0x50 (each element's list link is at
// +0x10 of the element; the list head's link words are at obj + 0x50), or 0 when the element address is 0 or the list is
// too short (reported).
uint32_t Axl_GetListElementWord0(gptr<void> obj, uint32_t n)
{
    const uint32_t item = listItem(obj.addr, n);
    return item == 0u ? 0u : at<uint32_t>(item);
}

// orig zettai 0x0023a5f0, mugen-1 0x00254070, mugen-2 0x0023c0a0, eigou-1 0x00260d70, eigou-2 0x002550e0; cluster 4875
// Stores `value` at +0xc of the n-th element of the circular node list at obj + 0x50 and returns 1 (0 when the element
// address is 0 or the list is too short (reported): nothing stored).
uint32_t Axl_SetListElementWordC(gptr<void> obj, uint32_t n, uint32_t value)
{
    const uint32_t item = listItem(obj.addr, n);
    if (item == 0u)
        return 0u;
    at<uint32_t>(item + 0xcu) = value;
    return 1u;
}

// orig zettai 0x0023b840, mugen-1 0x002552c0, mugen-2 0x0023d2f0, eigou-1 0x00261fc0, eigou-2 0x00256330; cluster 4886
// Rebuilds the matrices of a clump (the asserts in it are from axl_clump.h: AxlClumpGetFrame / AxlClumpGetMatTex). Clump
// words: +8 (u16) frame count, +0xa (u16) element-group count, +0xc header (+4 destination frame array, 0xc0-byte
// records; +8 must be nonzero; +0x10 group array of 0x80-byte records; +0x14 its count), +0x14 source frames (0x50-byte
// records), +0x18 element groups (0x20-byte records: +0x10 count, +0x14 elements of 0x80 bytes). Loop 1: for each source
// frame whose flag (bit 0 of word +0) is clear, dst + 0x30 = (QuatToMatrix(frame + 0x40) * scale(frame + 0x30..0x38)) with
// the translation frame + 0x10 added, and the word frame + 4 goes to dst + 0xb0. Loop 2: for each group j, the quadword
// at the group record is copied to group-array record j + 0x10; for each element m the matrix from elemMatrix (a stack
// constant at the program's 16-byte vector, RotMatrixZ of the element's angle, products) is stored at element + 0x40 and
// the word C of the m-th list node of record j (C04875) is set to its address. VU0 registers and Q follow the original
// (the natives called and the inline unit/product sequences are the original's).
// The header checks come first; the group checks repeat for every group. A failed one asserts and the code goes on.
// The original's stack locals (frame 0x140) are a GuestFrame of the same size; the register-saving stores are omitted.
void Axl_UpdateClumpFrames(gptr<void> clump)
{
    clumpUpdateBody(clump.addr);
}

// orig zettai 0x001254e0, mugen-1 0x001256b0, mugen-2 0x00125560, eigou-1 0x001256b0, eigou-2 0x001256b0; cluster 643
// The same update as Axl_UpdateClumpFrames for an object whose word +4 is the clump and +8 a chain of nodes (+4 destination
// frame record, +0xc source frame record, +8 target object, +0x10 element source, +0x14 elements, +0x18 next): returns at
// once for a null object or chain; loop 1 follows the chain once per frame count of the clump, loop 2 once per element-group
// count. Each element source with a nonzero count word (+0x10 of the source) gets the element matrix and word C of the first
// list node of its target object (C04875 with index 0). No assert string of its own.
void Common_UpdateObjectFrames(gptr<void> obj)
{
    const uint32_t X = obj.addr;
    if (X == 0u || at<uint32_t>(X + 8u) == 0u)
        return;
    objUpdateBody(X);
}

GA2_END_DISC_NS
