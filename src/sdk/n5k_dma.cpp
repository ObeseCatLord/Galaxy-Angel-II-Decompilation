// Writes of the IPU DMA channels' control registers with the DMA controller suspended (N5). Both are called by the movie
// decoder's IPU code; the bodies differ only in the channel. Sequence: DIntr, D_ENABLEW = D_ENABLER | 0x10000 (suspend),
// CHCR = value, D_ENABLEW = D_ENABLER & ~0x10000 (resume), EIntr. The original re-enables interrupts unconditionally
// (its DIntr result is not used) and returns EIntr's result. Hardware registers through ga2::load/store.
#include "ga2gen.h"

#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
using ::ga2::load;
using ::ga2::store;

namespace
{
    int32_t writeChcrSuspended(uint32_t chcr, uint32_t value)
    {
        (void)DIntr();
        store<uint32_t>(0x1000f590u, load<uint32_t>(0x1000f520u) | 0x10000u);
        store<uint32_t>(chcr, value);
        store<uint32_t>(0x1000f590u, load<uint32_t>(0x1000f520u) & 0xfffeffffu);
        return EIntr();
    }
}

// orig zettai 0x00246128, mugen-1 0x0025fd28, mugen-2 0x00247bd8, eigou-1 0x0026ca68, eigou-2 0x00260d98; cluster 5077
// D3_CHCR (from IPU, 0x1000b000) = value.
int32_t Dma_WriteFromIpuChcr(uint32_t value)
{
    return writeChcrSuspended(0x1000b000u, value);
}

// orig zettai 0x00246190, mugen-1 0x0025fd90, mugen-2 0x00247c40, eigou-1 0x0026cad0, eigou-2 0x00260e00; cluster 5078
// D4_CHCR (to IPU, 0x1000b400) = value.
int32_t Dma_WriteToIpuChcr(uint32_t value)
{
    return writeChcrSuspended(0x1000b400u, value);
}
GA2_END_DISC_NS
