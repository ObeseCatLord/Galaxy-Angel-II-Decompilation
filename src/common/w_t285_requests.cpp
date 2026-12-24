// File-cache request cancellation and list removal.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    constexpr uint32_t fileTags285[] = {0x2dbcd8u, 0x2f84e8u, 0x2dd858u, 0x306768u, 0x2f95e8u};
    uint64_t sx285(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }

    // The callback may change the flags and links, so read them again after it returns.
    void remove285(uint32_t heap, uint32_t request)
    {
        store<uint32_t>(request + 0x90u, load<uint32_t>(request + 0x90u) | 8u);
        const uint32_t callback = load<uint32_t>(request + 0xa0u);
        if (callback != 0u)
            ::ga2::call<void(uint64_t, uint64_t, uint32_t, uint64_t, uint64_t)>(
                callback, sx285(load<uint32_t>(request + 0x9cu)), sx285(request), 2u,
                sx285(load<uint32_t>(request + 0xa4u)), sx285(load<uint32_t>(request + 0xa8u)));
        if ((load<uint32_t>(request + 0x90u) & 1u) != 0u)
            (void)Common_CancelFileRequest_C00154(static_cast<int32_t>(load<uint32_t>(request + 0x98u)));
        const uint32_t next = load<uint32_t>(request + 0x88u);
        const uint32_t prev = load<uint32_t>(request + 0x8cu);
        store<uint32_t>(prev, next);
        store<uint32_t>(next + 4u, prev);
        (void)C00024(gptr<void>(heap), gptr<void>(request), fileTags285[GA2_DISC], 0x105u);
        store<uint32_t>(heap + 0x80u, load<uint32_t>(heap + 0x80u) - 1u);
    }
}

// orig zettai 0x129ee8, mugen-1 0x12a760, mugen-2 0x12a5a8, eigou-1 0x12a8c0, eigou-2 0x12a760; cluster C00729
// Remove requests from the front until the list is empty.
void C00729(gptr<void> heap)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 5u; ++i) w114::save(frame, 8u*i, w114::kS0 + i);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t head = heap.addr + 0x78u;
    for (uint32_t node = load<uint32_t>(head); node != head; node = load<uint32_t>(head))
        remove285(heap.addr, node - 0x88u);
}

// orig zettai 0x129fd0, mugen-1 0x12a848, mugen-2 0x12a690, eigou-1 0x12a9a8, eigou-2 0x12a848; cluster C00730
// Remove one request from the cache list.
void C00730(gptr<void> heap, gptr<void> request)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    remove285(heap.addr, request.addr);
}
GA2_END_DISC_NS
