// Static-initialisation stubs of the common library (wave t17): each one is GCC's per-file constructor function that calls
// the file's __static_initialization_and_destruction_0 with (initialize_p = 1, priority = 0xffff) (see the note at
// Common_ClearWordOnEvent1FFFF_4e67c8, src/common/w_t14_small.cpp). Names are descriptive.
#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x00106ab8, mugen-1 0x00106b18, mugen-2 0x00106b40, eigou-1 0x00106b18, eigou-2 0x00106b18; cluster C00126
// Calls Common_ClearWordOnEvent1FFFF_4e67c8(1, 0xffff).
void Common_GlobalCtor_ClearWord4e67c8()
{
    Common_ClearWordOnEvent1FFFF_4e67c8(1, 0xffff);
}

// orig zettai 0x00107568, mugen-1 0x001075c8, mugen-2 0x001075f0, eigou-1 0x001075c8, eigou-2 0x001075c8; cluster C00142
// Calls Common_ClearWordOnEvent1FFFF_4e67d0(1, 0xffff).
void Common_GlobalCtor_ClearWord4e67d0()
{
    Common_ClearWordOnEvent1FFFF_4e67d0(1, 0xffff);
}

// orig zettai 0x00113470, mugen-1 0x00113520, mugen-2 0x001134f0, eigou-1 0x00113520, eigou-2 0x00113520; cluster C00312
// Calls Common_ClearWordPairsOnEvent1FFFF(1, 0xffff).
void Common_GlobalCtor_ClearWordPairs()
{
    Common_ClearWordPairsOnEvent1FFFF(1, 0xffff);
}

// orig zettai 0x00113bb8, mugen-1 0x00113c68, mugen-2 0x00113c38, eigou-1 0x00113c68, eigou-2 0x00113c68; cluster C00319
// Calls Common_ClearWordOnEvent1FFFF_7e92c0(1, 0xffff).
void Common_GlobalCtor_ClearWord7e92c0()
{
    Common_ClearWordOnEvent1FFFF_7e92c0(1, 0xffff);
}

// orig zettai 0x0012ced0, mugen-1 0x0012d748, mugen-2 0x0012d590, eigou-1 0x0012d8a8, eigou-2 0x0012d748; cluster C00783
// Calls Common_InitIdentityMatrixOnEvent1FFFF(1, 0xffff).
void Common_GlobalCtor_IdentityMatrix()
{
    Common_InitIdentityMatrixOnEvent1FFFF(1, 0xffff);
}

// orig zettai 0x0012fb38, mugen-1 0x001303b0, mugen-2 0x001301f8, eigou-1 0x00130510, eigou-2 0x001303b0; cluster C00844
// Calls Common_InitPools(1, 0xffff).
void Common_GlobalCtor_InitPools()
{
    Common_InitPools(1, 0xffff);
}

// orig zettai 0x00132b00, mugen-1 0x00133498, mugen-2 0x001331c0, eigou-1 0x001335f8, eigou-2 0x00133498; cluster C00924
// Calls Common_EmptyFn862 (the callee takes no arguments; the original sets a0 = 1, a1 = 0xffff before the call).
void Common_GlobalCtor_EmptyFn862()
{
    Common_EmptyFn862();
}
GA2_END_DISC_NS
