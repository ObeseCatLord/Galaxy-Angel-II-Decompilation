// t99, sdk: the sceCdChgSys error stub (C05220) and the DelayThread alarm handler (C05828).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t99.h"
#include "ga2/ee.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x0024d1c8, mugen-1 0x00266dc8, mugen-2 0x0024ec78, eigou-1 0x00273b40, eigou-2 0x00267e38; cluster C05220
// The program's string "sceCdChgSys: Illegal_function_call" (kData_Str_2ee2b8_t99, no conversions, so the registers the original
// leaves in a1..t3 are never read; the arguments are zero here) is printed through Libc_PrintBufferedDiagnostic_C05848 and 2 is
// returned; the first argument register is overwritten by the string address, so there is no parameter. Descriptive name from the string.
int32_t Sce_cdChgSysIllegalCall_C05220()
{
    (void)Libc_PrintBufferedDiagnostic_C05848(::ga2::gptr<const char>(kData_Str_2ee2b8_t99), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    return 2;
}

// orig zettai 0x002709d8, mugen-1 0x0028c5d8, mugen-2 0x00272498, eigou-1 0x00299358, eigou-2 0x0028d658; cluster C05828
// _DelayThreadHandler (SDK symbol database): an interrupt handler that signals the semaphore whose id is the fourth argument
// register (a3, a whole register) with iSignalSema, then SYNC and EI, and returns 0 (the first three arguments are unused).
int32_t _DelayThreadHandler(uint64_t unused0, uint64_t unused1, uint64_t unused2, uint64_t id)
{
    (void)unused0;
    (void)unused1;
    (void)unused2;
    (void)iSignalSema(id);
    ::ga2::cop0::sync();
    ::ga2::cop0::ei();
    return 0;
}
GA2_END_DISC_NS
