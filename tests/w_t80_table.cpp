// A sparse function table for the ga2d_tests binary (it links no generated program), so that natives which call guest
// code through the function table (ga2::abi::calloutGuestFrame) can be tested: the t80 diagnostic printer tests register
// the callees they need and clear them again. Defined once, from the first disc's compile of the test sources.
#include "ps2_runtime.h"

#if GA2_DISC == 0
extern const uint32_t g_ps2RecompiledFunctionTableBase = 0x00100000u;
extern const uint32_t g_ps2RecompiledFunctionTableEnd = 0x002c0000u;
extern const uint32_t g_ps2RecompiledFunctionTableSlotCount = 0x70000u;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[0x70000]{};
#endif
