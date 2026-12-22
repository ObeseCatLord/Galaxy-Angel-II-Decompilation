// t187: C++ exception run time: allocation of the exception handling context.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x0025fd88, mugen-1 0x0027b8f0, mugen-2 0x00261838, eigou-1 0x00288670, eigou-2 0x0027c960; cluster C05517
// Allocates a zeroed 0xf0 byte exception handling context whose word +4 points at its own +0xe0; calls the terminate
// handler when the heap has none (it does not return). Frame 0x10.
gptr<void> Libc_NewEhContext_C05517()
{
    ::ga2::GuestFrame frame(0x10u);
    const gptr<void> block = Libc_Malloc(0xf0u);
    if (block.addr == 0u)
        Libc_CallTerminateHandler_C05515();
    (void)Libc_memset(block, 0, 0xf0u);
    field<uint32_t>(block, 0x4) = block.addr + 0xe0u;
    return block;
}
GA2_END_DISC_NS
