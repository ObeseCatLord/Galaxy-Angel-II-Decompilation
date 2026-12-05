// Axl multistream queue sizing helper (N6, group F, ordinary native).
#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x0023d1f0, mugen-1 0x00256c70, mugen-2 0x0023eca0, eigou-1 0x00263970, eigou-2 0x00257ce0; cluster 4918
// Bytes of a queue storage: with the alignment a = (align ? align : 4), ((size + a - 1) / a + (a + 11) / a) * a * count
// (unsigned 32-bit divisions, 32-bit product, result sign-extended). Descriptive name. The original's divide trap
// (`break 0, 7`) tests the divisor a, which is never zero (zero is replaced by 4): unreachable. The original also leaves
// LO1/HI1 (DIVU1) and LO/HI as a side effect; no caller reads them.
int32_t Axl_QueueStorageBytes(uint32_t size, uint32_t count, uint32_t align)
{
    const uint32_t a = align != 0u ? align : 4u;
    const uint32_t q = (size + a - 1u) / a + (a + 0xbu) / a;
    return static_cast<int32_t>(q * a * count);
}

GA2_END_DISC_NS
