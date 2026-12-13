// Dense guest dispatch table for the standalone generated SetT2 stock proof.
#include "ps2_runtime.h"

extern const uint32_t g_ps2RecompiledFunctionTableBase = 0x00100000u;
extern const uint32_t g_ps2RecompiledFunctionTableEnd = 0x00300000u;
extern const uint32_t g_ps2RecompiledFunctionTableSlotCount = 0x80000u;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[0x80000]{};
