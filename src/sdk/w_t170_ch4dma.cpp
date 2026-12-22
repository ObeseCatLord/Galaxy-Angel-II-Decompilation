#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x250680, mugen-1 0x26a280, mugen-2 0x252130, eigou-1 0x276ff8, eigou-2 0x26b2f0; cluster C05277
// _ch4dma (SDK symbol database): the handler that feeds DMA channel 4 (to the IPU) in blocks of at most 0xffff
// quadwords. state[0] is the quadword count left, state[1] the memory address. Returns 1 when nothing was left.
int32_t Sce_Ch4dma_C05277(uint32_t channel, gptr<uint32_t> state)
{
    (void)channel; // a0 is not read
    const uint32_t s = state.addr;
    ::ga2::store<uint32_t>(0x1000e010u, 0x10u); // D_STAT: acknowledge channel 4
    const uint32_t left = ::ga2::at<uint32_t>(s);
    if (left == 0u)
    {
        ::ga2::cop0::ei();
        return 1;
    }
    if (left <= 0xffffu)
    {
        const uint32_t madr = ::ga2::at<uint32_t>(s + 4u);
        ::ga2::store<uint32_t>(0x1000b410u, madr);
        const uint32_t count = ::ga2::at<uint32_t>(s);
        ::ga2::store<uint32_t>(0x1000b420u, count);
        ::ga2::store<uint32_t>(0x1000b400u, 0x101u);
        ::ga2::at<uint32_t>(s) = 0u;
    }
    else
    {
        const uint32_t madr = ::ga2::at<uint32_t>(s + 4u);
        ::ga2::store<uint32_t>(0x1000b410u, madr);
        ::ga2::store<uint32_t>(0x1000b420u, 0xffffu);
        ::ga2::store<uint32_t>(0x1000b400u, 0x101u);
        const uint32_t next = (::ga2::at<uint32_t>(s + 4u) + 0xffff0u) & 0x0fffffffu;
        const uint32_t rest = ::ga2::at<uint32_t>(s) - 0xffffu;
        ::ga2::at<uint32_t>(s) = rest;
        ::ga2::at<uint32_t>(s + 4u) = next;
    }
    ::ga2::cop0::ei();
    return 0;
}

GA2_END_DISC_NS
