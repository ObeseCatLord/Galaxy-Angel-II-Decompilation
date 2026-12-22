// The exit stub at the start of the program (t185).
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x100248, mugen-1 0x100248, mugen-2 0x100248, eigou-1 0x100248, eigou-2 0x100248; cluster C00002
// `j Exit`: ends the program with the status in a0. (The code at +8, where a returning thread root arrives, is the
// syscall ExitThread and is not part of this function.)
void Sce_ExitStub_C00002(uint64_t status)
{
    Sce_Exit_C05982(status);
}
GA2_END_DISC_NS
