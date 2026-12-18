#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/w_t80_diag_print.h"
#include "ps2_runtime.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x272250, mugen-1 0x28de50, mugen-2 0x273d10, eigou-1 0x29abd0, eigou-2 0x28eed0; cluster C05849
// Save the diagnostic arguments (the parameters, not the registers) in the guest variadic area and run the formatter with
// interrupts masked; shared body in ga2/w_t80_diag_print.h.
int64_t Libc_PrintDiagnostic_C05849(::ga2::gptr<const char> format, uint64_t arg1, uint64_t arg2, uint64_t arg3,
                                    uint64_t arg4, uint64_t arg5, uint64_t arg6, uint64_t arg7)
{
    const uint64_t args[7]{arg1, arg2, arg3, arg4, arg5, arg6, arg7};
    return ::ga2::t80::printDiagnostic(
        {kAddr_Libc_PrintDiagnostic_C05849, kAddr_Libc_EmitDiagnosticChar_C05843, kAddr_DIntr,
         kAddr_Libc_DiagnosticFormatter_C05841, kAddr_EIntr, &DIntr, &EIntr},
        format.addr, args);
}

GA2_END_DISC_NS
