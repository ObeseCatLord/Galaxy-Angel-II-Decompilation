#pragma once
#include "w_t178_support.h"

GA2_BEGIN_DISC_NS
void Libc_EmitDiagnosticMemoryEntry();
namespace tests {
struct MpegDiagnostics752 : t178::Diagnostics
{
    explicit MpegDiagnostics752(PS2Runtime &rt) : t178::Diagnostics(rt)
    {
        // sceSnprintf uses all three entries of the formatter's memory emitter.
        for (uint32_t offset : {0u, 0x14u, 0x4cu}) {
            const uint32_t pc = kAddr_Libc_DiagnosticFormatter_C05841 + 0xd18u + offset;
            saved.emplace_back(pc, rt.hasFunction(pc) ? rt.lookupFunction(pc) : PS2Runtime::RecompiledFunction{});
            GA2T_CHECK(rt.registerFunction(pc, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
        }
    }
};
}
GA2_END_DISC_NS
