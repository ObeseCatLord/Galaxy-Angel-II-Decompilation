// Wave t100, common: two thin wrappers (C00845, C00769). Names are descriptive (no symbols); the callee names come from the
// earlier waves and the SDK bindings.
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
}

// orig zettai 0x0012fb58, mugen-1 0x001303d0, mugen-2 0x00130218, eigou-1 0x00130530, eigou-2 0x001303d0; cluster C00845
// descriptive name: Common_InitPools(0, 0xffff) (the destruction half of the static initialiser pair, as Common_GlobalCtor_InitPools
// runs it with 1); the arguments are the daddu zero and the ori of the delay slot.
void Common_GlobalDtor_InitPools_C00845()
{
    Common_InitPools(0, 0xFFFF);
}

// orig zettai 0x0012c558, mugen-1 0x0012cdd0, mugen-2 0x0012cc18, eigou-1 0x0012cf30, eigou-2 0x0012cdd0; cluster C00769
// descriptive name: a tail-call style wrapper of sceVu0CameraMatrix (libvu0): the listing never touches a0..a3 before the jal, so
// the four pointers pass through unchanged and nothing is returned.
void Common_Vu0CameraMatrix_C00769(gptr<float> out, gptr<float> p, gptr<float> zd, gptr<float> yd)
{
    sceVu0CameraMatrix(out, p, zd, yd);
}
GA2_END_DISC_NS
