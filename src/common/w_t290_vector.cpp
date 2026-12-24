// t290: insertion of repeated 0x11c-byte records into the repalloc vector.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t84.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    constexpr uint32_t stride290 = 0x11cu;
    constexpr uint32_t names290[]{0x2b6948u, 0x2d2e48u, 0x2c8448u, 0x2e0ec8u, 0x2d3ec8u};
    constexpr uint32_t files290[]{0x2dbdf8u, 0x2f8608u, 0x2dd978u, 0x306888u, 0x2f9708u};
    uint64_t sx290(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    uint32_t records290(uint32_t end, uint32_t begin)
    {
        return static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 2) * 0xe327a977u;
    }
    // Assignment of one record, with the same block load/store ordering as the listing.
    void assign290(uint32_t dst, uint32_t src)
    {
        for (uint32_t n = 0; n < 8u; ++n)
        {
            const uint32_t s = src + n * 0x20u, d = dst + n * 0x20u;
            const uint64_t a = load<uint64_t>(s), b = load<uint64_t>(s + 8u);
            const uint64_t c = load<uint64_t>(s + 16u), e = load<uint64_t>(s + 24u);
            store<uint64_t>(d, a); store<uint64_t>(d + 8u, b);
            store<uint64_t>(d + 16u, c); store<uint64_t>(d + 24u, e);
        }
        const uint64_t a = load<uint64_t>(src + 0x100u), b = load<uint64_t>(src + 0x108u);
        const uint64_t c = load<uint64_t>(src + 0x110u);
        const uint32_t e = load<uint32_t>(src + 0x118u);
        store<uint64_t>(dst + 0x100u, a); store<uint64_t>(dst + 0x108u, b);
        store<uint64_t>(dst + 0x110u, c); store<uint32_t>(dst + 0x118u, e);
    }
}

// orig zettai 0x283da8, mugen-1 0x29fb40, mugen-2 0x285868, eigou-1 0x2ac8c0, eigou-2 0x2a0bc0; cluster C06196
// Insert count copies before position, growing the vector when its spare space is insufficient.
void Common_VectorFillInsert11C_C06196(gptr<void> self, uint64_t position, uint64_t count, gptr<const void> value)
{
    ::ga2::GuestFrame frame(0x190u);
    for (uint32_t r = 0; r < 8u; ++r) w114::save(frame, 0x140u + r * 8u, 16u + r);
    w114::save(frame, 0x180u, 30u); w114::save(frame, 0x188u, w114::kRa);
    store<uint32_t>(frame.addr(), static_cast<uint32_t>(count));
    if (!count) return;
    const uint32_t obj = self.addr, pos = static_cast<uint32_t>(position);
    const uint32_t begin = load<uint32_t>(obj + 4u), end = load<uint32_t>(obj + 8u);
    const uint32_t size = records290(end, begin);
    const uint32_t spare = records290(load<uint32_t>(obj + 12u), end);
    const uint32_t n = static_cast<uint32_t>(count);
    if (sx290(spare) < count)
    {
        const uint32_t capacity = size + (sx290(size) < count ? n : size);
        uint32_t block = 0u;
        if (capacity)
            block = C00022(gptr<void>(kData_RepallocHeap_2b6420), sx290(capacity * stride290), 0x10u,
                           gptr<const char>(load<uint32_t>(names290[GA2_DISC])),
                           gptr<const char>(files290[GA2_DISC]), 0x7bu).addr;
        uint32_t cursor = Common_UninitCopy11C_C06198(sx290(begin), position, sx290(block)).addr;
        cursor = static_cast<uint32_t>(Common_UninitCopy11C_C06199(sx290(cursor), count, sx290(value.addr)));
        const uint32_t finish = Common_UninitCopy11C_C06198(position, sx290(end), sx290(cursor)).addr;
        uint32_t current = begin;
        while (current != end)
        {
            uint32_t state = load<uint32_t>(current);
            while (state == 1u || state == 2u || state == 4u)
            {
                Common_StepFileRequest_C00155();
                Common_WaitFileRequests_C00163();
                (void)Sce_ScreamPollCallbacks_C05375();
                ::ga2::abi::spin(8u);
                state = load<uint32_t>(current);
            }
            if (load<uint32_t>(current + 4u))
                (void)Sce_ScreamCommand4_C05390(load<uint32_t>(current + 4u));
            if (load<uint32_t>(current + 0x14u))
            {
                (void)C00062(gptr<void>(load<uint32_t>(current + 0x14u)));
                store<uint32_t>(current + 0x14u, 0u);
            }
            current += stride290;
        }
        if (begin)
            (void)C00024(gptr<void>(kData_RepallocHeap_2b6420), gptr<void>(begin),
                         files290[GA2_DISC], 0x86u);
        store<uint32_t>(obj + 8u, finish);
        store<uint32_t>(obj + 4u, block);
        store<uint32_t>(obj + 12u, block + capacity * stride290);
        return;
    }

    // The original takes a copy before shifting, including when value aliases the vector.
    const uint32_t temporary = frame.addr() + 0x10u;
    assign290(temporary, value.addr);
    const uint32_t after = records290(end, pos);
    if (n < after)
    {
        const uint32_t bytes = n * stride290;
        (void)Common_UninitCopy11C_C06198(sx290(end - bytes), sx290(end), sx290(end));
        store<uint32_t>(obj + 8u, end + bytes);
        uint32_t src = end - bytes, dst = end;
        while (src != pos)
        {
            src -= stride290; dst -= stride290;
            assign290(dst, src);
        }
        Common_FillRecords11C_C06197(position, sx290(pos + bytes), gptr<const void>(temporary));
    }
    else
    {
        const uint32_t extra = (n - after) * stride290;
        (void)Common_UninitCopy11C_C06199(sx290(end), sx290(n - after), sx290(temporary));
        store<uint32_t>(obj + 8u, end + extra);
        (void)Common_UninitCopy11C_C06198(position, sx290(end), sx290(end + extra));
        store<uint32_t>(obj + 8u, load<uint32_t>(obj + 8u) + (end - pos));
        Common_FillRecords11C_C06197(position, sx290(end), gptr<const void>(temporary));
    }
}
GA2_END_DISC_NS
