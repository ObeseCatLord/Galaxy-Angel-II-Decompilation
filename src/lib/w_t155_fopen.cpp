// Wave t155, lib: the fopen wrapper over _fopen_r (C05625).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t155.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x002659c0, mugen-1 0x002815c8, mugen-2 0x00267470, eigou-1 0x0028e348, eigou-2 0x00282638; cluster C05626
// fopen (newlib shape: the tail call of _fopen_r, C05625, with the word at _impure_ptr as the reentrant structure): the path
// and mode move to a1 / a2 and the callee's result is returned. The frame only holds ra and is popped before the jump.
gptr<void> Libc_fopen_C05626(gptr<const char> path, gptr<const char> mode)
{
    return Libc_fopen_r_C05625(gptr<void>(::ga2::load<uint32_t>(kData_Ptr_C05626_Impure_t155)), path, mode);
}

GA2_END_DISC_NS
