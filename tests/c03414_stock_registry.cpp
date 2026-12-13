// Private dense dispatch table for the optional generated-stock C03414 proof.
#include "ps2_runtime.h"

namespace {
constexpr uint32_t kBase = 0x00120000u;
constexpr uint32_t kEnd = 0x00240000u;
constexpr uint32_t kSlots = (kEnd - kBase) / sizeof(uint32_t);
}
extern const uint32_t g_ps2RecompiledFunctionTableBase = kBase;
extern const uint32_t g_ps2RecompiledFunctionTableEnd = kEnd;
extern const uint32_t g_ps2RecompiledFunctionTableSlotCount = kSlots;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[kSlots]{};
#include "ga2gen.h"
