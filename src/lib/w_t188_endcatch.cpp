// Wave t188, lib: the end of a C++ catch handler of libgcc's exception runtime (descriptive name).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;

namespace
{
    uint64_t sx188c(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x263e70, mugen-1 0x27fa78, mugen-2 0x265920, eigou-1 0x28c7f8, eigou-2 0x280ae8; cluster C05594
// `info` is the exception record: +0xc and +0x28 (the thrown object and its payload), +0x10 the destructor, +0x14 a flag,
// +0x18 the next caught record, +0x20 the doubleword handler count. Counts one handler down. While handlers remain (or the
// record is flagged) the record stays on the caught list, moved behind the unflagged records that follow it; at zero it
// leaves the list and is destroyed and freed. The record is compared with the list as a whole register.
void Libc_EndCatch_C05594(uint64_t info)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t globals = Libc_GetEhInfo_C05520();
    const uint32_t record = static_cast<uint32_t>(info);
    const uint64_t count = at<uint64_t>(record + 0x20u);
    uint32_t node = at<uint32_t>(globals);
    const uint64_t left = count - 1u;
    const bool isHead = info == sx188c(node);
    at<uint64_t>(record + 0x20u) = left;
    if (isHead && at<uint32_t>(record + 0x14u) == 0u)
        return;
    if (left != 0u)
    {
        if (info != sx188c(node))
            return;
        const uint32_t next = at<uint32_t>(record + 0x18u);
        if (next == 0u)
            return;
        if (at<uint32_t>(next + 0x14u) != 0u)
            return;
        uint32_t link = next + 0x18u;
        for (;;)
        {
            const uint32_t after = at<uint32_t>(link);
            if (after == 0u || at<uint32_t>(after + 0x14u) != 0u)
                break;
            link = after + 0x18u;
        }
        at<uint32_t>(globals) = next;
        at<uint32_t>(record + 0x18u) = at<uint32_t>(link);
        at<uint32_t>(link) = record;
        return;
    }
    uint32_t link = globals;
    while (node != 0u && sx188c(node) != info)
    {
        link = node + 0x18u;
        node = at<uint32_t>(link);
    }
    if (node == 0u)
    {
        Libc_StdTerminate_C05586(); // does not return (a fatal stop when the handler does)
        return;
    }
    const uint32_t following = at<uint32_t>(record + 0x18u);
    const uint32_t destructor = at<uint32_t>(record + 0x10u);
    at<uint32_t>(link) = following;
    if (destructor != 0u)
        ::ga2::call<void(uint64_t, uint64_t)>(destructor, sx188c(at<uint32_t>(record + 0x28u)), uint64_t{2});
    if (Common_QueryThroughTable_C05610(sx188c(at<uint32_t>(record + 0xcu))) == 0u)
        __eh_free(sx188c(at<uint32_t>(record + 0x28u)));
    __eh_free(info);
}
GA2_END_DISC_NS
