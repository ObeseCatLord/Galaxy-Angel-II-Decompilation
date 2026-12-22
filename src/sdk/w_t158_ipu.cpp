// Wave t158, sdk: _sendDataToIPU, the source-chain DMA from memory to the IPU.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0024e318, mugen-1 0x00267f18, mugen-2 0x0024fdc8, eigou-1 0x00274c90, eigou-2 0x00268f88; cluster C05241
// SDK symbol database match: _sendDataToIPU. Builds DMA tags (16 bytes apart, at work + 0x118f rounded down to 16) of at
// most 0xfff40 bytes each (REF tags, the last one REFE), flushes the cache and starts channel 4 (IPU to) on the chain with
// interrupts disabled. v0 is EIntr's result when interrupts were enabled, else 0.
int32_t _sendDataToIPU(uint32_t work, uint32_t address, int64_t size)
{
    using ::ga2::store;
    const auto sx = [](uint32_t value) { return static_cast<int64_t>(static_cast<int32_t>(value)); };
    bool wasEnabled;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x10, w114::kRa);
        const uint32_t tags = (work + 0x118fu) & 0xfffffff0u;
        uint32_t tag = tags;
        uint32_t source = address;
        for (int64_t remaining = size; remaining > 0;)
        {
            const int64_t chunk = 0xfff40 < remaining ? 0xfff40 : remaining;
            const int64_t low = sx(static_cast<uint32_t>(chunk) + 0xfu);
            const int64_t high = sx(static_cast<uint32_t>(chunk) + 0x1eu);
            remaining = sx(static_cast<uint32_t>(remaining) - static_cast<uint32_t>(chunk));
            const int32_t rounded = static_cast<int32_t>(-1 < low ? low : high);
            const uint64_t id = remaining != 0 ? 3u : 0u;
            const uint64_t qwc = static_cast<uint32_t>(rounded >> 4);
            const uint64_t word = (static_cast<uint64_t>(source & 0x0fffffffu) << 32) | (id << 28) | qwc;
            store<uint64_t>(tag, word);
            source += static_cast<uint32_t>(chunk);
            tag += 0x10u;
        }
        FlushCache(0u);
        wasEnabled = DIntr() != 0;
        store<uint32_t>(0x1000b430u, tags & 0x0fffffffu);
        store<uint32_t>(0x1000b420u, 0u);
        store<uint32_t>(0x1000b400u, 0x105u);
    }
    return wasEnabled ? EIntr() : 0;
}

GA2_END_DISC_NS
