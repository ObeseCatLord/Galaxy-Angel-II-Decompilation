// t171: a fixed memory pool made from and returned to an allocator object (+0 context, +4 allocate, +8 free).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00237108, mugen-1 0x00250b68, mugen-2 0x00238bb8, eigou-1 0x0025d868, eigou-2 0x00251bd8; cluster C04823
// Descriptive name (axl_mempool.c, allocation name "AxlFixedMemPool"): asks the allocator for count * size bytes
// (alignment 0x10, line 0x61), initialises the pool over them (block size `size`) and keeps the allocator at pool +0x14.
void Axl_FixedMemPoolCreate(gptr<void> pool, gptr<void> allocator, int32_t size, int32_t count)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    const int32_t bytes = static_cast<int32_t>(static_cast<uint32_t>(size) * static_cast<uint32_t>(count));
    const uint32_t context = at<uint32_t>(allocator.addr);
    const uint32_t function = at<uint32_t>(allocator.addr + 4u);
    const uint32_t memory = ::ga2::call<uint32_t(uint32_t, int32_t, int32_t, uint32_t, uint32_t, int32_t)>(
        function, context, bytes, 0x10, kData_Str_PoolName_t171, kData_Str_PoolFile_t171, 0x61);
    AxlFixedMemPool_Init(pool, memory, bytes, size);
    at<uint32_t>(pool.addr + 0x14u) = allocator.addr;
}

// orig zettai 0x00237190, mugen-1 0x00250bf0, mugen-2 0x00238c40, eigou-1 0x0025d8f0, eigou-2 0x00251c60; cluster C04824
// Descriptive name (axl_mempool.c): gives the pool's memory (+0) back to its allocator (+0x14, function +8, line 0x70)
// when both are set, then clears the pool.
void Axl_FixedMemPoolDestroy(gptr<void> pool)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kRa);
        const uint32_t memory = at<uint32_t>(pool.addr);
        if (memory != 0u)
        {
            const uint32_t allocator = at<uint32_t>(pool.addr + 0x14u);
            if (allocator != 0u)
            {
                const uint32_t context = at<uint32_t>(allocator);
                const uint32_t function = at<uint32_t>(allocator + 8u);
                ::ga2::call<void(uint32_t, uint32_t, uint32_t, int32_t)>(function, context, memory, kData_Str_PoolFile_t171, 0x70);
            }
        }
    }
    AxlFixedMemPool_Init(pool, 0u, 0, 0); // tail jump: the frame is gone
}

GA2_END_DISC_NS
