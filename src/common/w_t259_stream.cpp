#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"
#include <cstdint>
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
// orig zettai 0x21a7f8, mugen-1 0x234028, mugen-2 0x21c2a8, eigou-1 0x240d28, eigou-2 0x235098; cluster C04446
// Advance the first multistream record and release the list entry for states 6 and 7.
void Axl_PollMsRequest_C04446()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    const gptr<void> pool(kData_Ptr_LoadPool_t216);
    const uint32_t first = Axl_GetFirstListElementAddr(pool);
    if (first != 0u && Axl_MsStepRequest_C04426(gptr<void>(first)) - 6u < 2u)
        Common_C04922(pool);
}

// orig zettai 0x21a860, mugen-1 0x234090, mugen-2 0x21c310, eigou-1 0x240d90, eigou-2 0x235100; cluster C04448
// Read and make a request immediately, or queue the two paths and ranges in a pool record.
int32_t Axl_MsRequestRange_C04448(gptr<void> self, gptr<const char> path, uint64_t offset, uint64_t count,
                                  gptr<const char> source, uint64_t count2, uint64_t offset2, uint64_t deferred)
{
    ::ga2::GuestFrame frame(0x60u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x10u + 8u * i, 16u + i);
    w114::save(frame, 0x50u, w114::kRa);
    if (deferred == 0u)
    {
        if (Axl_MsReadRequest_C04427(self, path, offset, count) == 0)
        {
            store<uint32_t>(self.addr + 0x9cu, 3u);
            return 0;
        }
        if (Axl_MsMakeRequest_C04428(self, source, static_cast<uint32_t>(count2), offset2) == 0)
        {
            store<uint32_t>(self.addr + 0x9cu, 3u);
            return 0;
        }
        store<uint32_t>(self.addr + 0x9cu, 2u);
        return 1;
    }
    if (Libc_strlen(path) >= 0x80u || Libc_strlen(source) >= 0x80u)
        return 0;
    const uint32_t record = Axl_TakeRingRecordRetag_C04920(gptr<void>(kData_Ptr_LoadPool_t216),
                                                         gptr<uint32_t>(frame.addr())).addr;
    if (record == 0u)
        return 0;
    const uint32_t tag = load<uint32_t>(kData_Word_LoadTag_t216);
    store<uint32_t>(record, 1u);
    store<uint32_t>(record + 8u, tag);
    store<uint32_t>(self.addr + 0x9cu, 1u);
    store<uint32_t>(record + 0x10u, self.addr);
    store<uint32_t>(record + 0x94u, static_cast<uint32_t>(offset));
    store<uint32_t>(record + 0x98u, static_cast<uint32_t>(count));
    store<uint32_t>(record + 0x11cu, static_cast<uint32_t>(count2));
    store<uint32_t>(record + 0x120u, static_cast<uint32_t>(offset2));
    store<uint32_t>(record + 4u, 0u);
    store<uint32_t>(record + 0xcu, 0u);
    (void)Libc_strcpy(gptr<char>(record + 0x14u), path);
    (void)Libc_strcpy(gptr<char>(record + 0x9cu), source);
    return 1;
}

GA2_END_DISC_NS
