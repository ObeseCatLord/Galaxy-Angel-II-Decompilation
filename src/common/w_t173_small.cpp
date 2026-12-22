// t173: small wrappers: a tail forward to the ring span splitter and the fixed pool of 0xc0 / 0xe0 byte blocks.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t173.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00246d78, mugen-1 0x00260978, mugen-2 0x00248828, eigou-1 0x0026d6b8, eigou-2 0x002619e8; cluster C05098
// A frame is opened and closed (ra saved and reloaded) and the function leaves with a plain `j` to C05082: all five
// arguments and the caller's sp and ra reach it unchanged. Descriptive name.
int32_t Game_GetRingSpansForward_C05098(gptr<void> self, gptr<uint32_t> first, gptr<uint32_t> firstSize, gptr<uint32_t> second,
                                        gptr<uint32_t> secondSize)
{
    return Game_GetRingSpans_C05082(self, first, firstSize, second, secondSize);
}

// orig zettai 0x00132968, mugen-1 0x00133300, mugen-2 0x00133028, eigou-1 0x00133460, eigou-2 0x00133300; cluster C00920
// Returns the block `p` to the fixed pool that C00917 initialises. Descriptive name.
void Common_FreeScreamPoolBlock_C00920(gptr<void> p)
{
    AxlFixedMemPool_Free(gptr<void>(kData_Pool_Scream_t173), p);
}

// orig zettai 0x00132898, mugen-1 0x00133230, mugen-2 0x00132f58, eigou-1 0x00133390, eigou-2 0x00133230; cluster C00917
// Takes the pool's memory from the default heap (C00061), stores its address and initialises the fixed pool over it:
// 0x18000 bytes in 0xc0 byte blocks on zettai and mugen-2, 0x1c000 bytes in 0xe0 byte blocks on the other discs.
// Descriptive name.
void Common_InitScreamPool_C00917()
{
#if GA2_FAMILY_IS(A)
    constexpr int32_t kBytes = 0x18000, kBlock = 0xc0;
#else
    constexpr int32_t kBytes = 0x1c000, kBlock = 0xe0;
#endif
    const gptr<void> memory = C00061(static_cast<uint64_t>(kBytes));
    at<uint32_t>(kData_Word_PoolMemory_t173) = memory.addr;
    AxlFixedMemPool_Init(gptr<void>(kData_Pool_Scream_t173), memory.addr, kBytes, kBlock);
}
GA2_END_DISC_NS
