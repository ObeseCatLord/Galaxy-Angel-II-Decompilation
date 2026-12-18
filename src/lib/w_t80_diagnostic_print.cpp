#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/w_t80_diag_print.h"
#include "ps2_runtime.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x2721d0, mugen-1 0x28ddd0, mugen-2 0x273c90, eigou-1 0x29ab50, eigou-2 0x28ee50; cluster C05848
// printf-style diagnostic through the Deci2 line buffer (output callback C05842): spills a1..t3 as the variadic area of a
// 0xc0 byte frame, then runs the formatter (C05841) with interrupts masked (DIntr before, EIntr after if they were on).
// The formatter takes its inputs from the guest registers and pc, so it is entered through the guest-frame call-out.
// Returns what the last callee left in v0 (EIntr's result when it ran, else the formatter's).
int64_t Libc_PrintBufferedDiagnostic_C05848(::ga2::gptr<const char> format, uint64_t arg1, uint64_t arg2, uint64_t arg3,
                                            uint64_t arg4, uint64_t arg5, uint64_t arg6, uint64_t arg7)
{
    const uint64_t args[7]{arg1, arg2, arg3, arg4, arg5, arg6, arg7};
    return ::ga2::t80::printDiagnostic(
        {kAddr_Libc_PrintBufferedDiagnostic_C05848, kAddr_Libc_EmitBufferedDiagnosticChar_C05842, kAddr_DIntr,
         kAddr_Libc_DiagnosticFormatter_C05841, kAddr_EIntr, &DIntr, &EIntr},
        format.addr, args);
}

GA2_END_DISC_NS
