// A per-object depth/visibility update (N6, group F).
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00118720, mugen-1 0x00118878, mugen-2 0x001187a0, eigou-1 0x00118878, eigou-2 0x00118878; cluster 437
// The assert string inlined in it is AxlAtomicGetBoundingBox's "pFrame != NULL" (axl_clump.h line 0x266; name hint of the
// cluster). Descriptive name: updates the object's flag (+0x10) and depth (+0xc). Object words: +0x20 frame object,
// +0x24 model/atomic object, +0x28 force flag. With the force flag set the flag becomes 1; otherwise the model object (+0x24) is
// consulted: nonzero words +0x14 or +0x18 give depth 0 and return without touching the flag; else the flag is 1 when
// 0 < float(+0xd4) < 1.0, else 0, and a zero word +0xd8 gives depth -1.0f and returns. A flag of 0 gives depth 0.
// Otherwise the depth is the z of the vector (model +0x70..+0x78) + (frame's frame +0x18..+0x20, 1.0) transformed by
// the matrix at kData_Matrix_2cefe0 (sceVu0ApplyMatrix on a 16-byte stack local; the VU0 state follows).
// A null frame object word (+0x20) on the path that reaches it asserts and goes on, reading the frame at address 0.
void Common_UpdateAtomicDepth(gptr<void> obj)
{
    ::ga2::GuestFrame local(0x30);
    if (field<int32_t>(obj, 0x28) == 0)
    {
        const uint32_t model = field<uint32_t>(obj, 0x24);
        if (at<int32_t>(model + 0x14u) != 0 || at<int32_t>(model + 0x18u) != 0)
        {
            field<int32_t>(obj, 0xc) = 0; // no flag store on this path
            return;
        }
        const float alpha = at<float>(model + 0xd4u);
        field<int32_t>(obj, 0x10) = (alpha < 1.0f && 0.0f < alpha) ? 1 : 0;
        if (at<int32_t>(model + 0xd8u) == 0) // read after the flag store
        {
            field<uint32_t>(obj, 0xc) = 0xbf800000u;
            return;
        }
    }
    else
        field<int32_t>(obj, 0x10) = 1;
    if (field<int32_t>(obj, 0x10) == 0)
    {
        field<int32_t>(obj, 0xc) = 0;
        return;
    }
    const uint32_t frame = field<uint32_t>(obj, 0x20); // s1
    if (frame == 0u)
        trap::assertionFailed({kData_Str_AtomicAssertFormat_fp, kData_Str_AtomicAssertFile_fp, 0x266u, kData_Str_AtomicFrameFunction_fp,
                                      kData_Str_AtomicFrameExpression_fp},
                                     kAddr_Common_UpdateAtomicDepth + 0xd8u);
    const uint32_t model = field<uint32_t>(obj, 0x24);
    const uint32_t child = at<uint32_t>(frame + 0x18u); // v1: the frame's frame (positions at +0x18..+0x20)
    const gptr<float> v = local.ptr<float>(0);
    const float x = at<float>(model + 0x70u) + at<float>(child + 0x18u);
    v[0] = x;
    v[1] = at<float>(model + 0x74u) + at<float>(child + 0x1cu);
    const float z0 = at<float>(child + 0x20u), z1 = at<float>(model + 0x78u);
    v[3] = 1.0f;
    v[2] = z1 + z0;
    sceVu0ApplyMatrix(v, gptr<float>(kData_Matrix_2cefe0), v);
    field<float>(obj, 0xc) = v[2];
}

GA2_END_DISC_NS
