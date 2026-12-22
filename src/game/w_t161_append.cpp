// Wave t161, game: C02077, an append to a vector of 0x14 byte records (0x18 on mugen-1, eigou-1 and eigou-2) inside a game
// object. Descriptive name.
#include "ga2gen.h"

#include "common/heap_words.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0017b010, mugen-1 0x00185d20, mugen-2 0x0017cab0, eigou-1 0x00189c40, eigou-2 0x00186840; cluster C02077
// Builds the record {value, 0, 0, stale word, 0 (, 0)} at the frame base (the word +0xc is never written) and appends it to the
// vector at self +0x9b0 (+8 end, +0xc capacity end): through Game_RecordVectorInsertAux_C06454 when full; else copied to the end
// (when the end is not zero) and the end, read again after the copy, advanced. Frame 0x30: record +0, ra +0x20.
void Game_AppendRecord_C02077(::ga2::gptr<void> self, uint32_t value)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kVector = 0xaa0u, kRecord = 0x18u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kVector = 0xba0u, kRecord = 0x18u;
#else
    constexpr uint32_t kVector = 0x9b0u, kRecord = 0x14u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t record = frame.addr();
    const uint32_t vector = self.addr + kVector;
    w114::save(frame, 0x20, w114::kRa);
    store<uint32_t>(record, value);
    const uint32_t end = load<uint32_t>(vector + 8u);
    const uint32_t capacity = load<uint32_t>(vector + 0xcu);
    store<uint32_t>(record + 8u, 0u);
    store<uint32_t>(record + 0x10u, 0u);
    store<uint32_t>(record + 4u, 0u);
    if (kRecord == 0x18u)
        store<uint32_t>(record + 0x14u, 0u);
    if (end == capacity)
    {
        Game_RecordVectorInsertAux_C06454(gptr<void>(vector), gptr<void>(end), gptr<const void>(record));
        return;
    }
    uint32_t last = end;
    if (end != 0u)
    {
        const uint64_t first = ::ga2::loadHeapWord(record);
        const uint64_t second = ::ga2::loadHeapWord(record + 8u);
        if (kRecord == 0x18u)
        {
            const uint64_t third = ::ga2::loadHeapWord(record + 0x10u);
            ::ga2::storeHeapWord(end, first);
            ::ga2::storeHeapWord(end + 8u, second);
            ::ga2::storeHeapWord(end + 0x10u, third);
        }
        else
        {
            const uint32_t third = load<uint32_t>(record + 0x10u);
            ::ga2::storeHeapWord(end, first);
            ::ga2::storeHeapWord(end + 8u, second);
            store<uint32_t>(end + 0x10u, third);
        }
        last = load<uint32_t>(vector + 8u);
    }
    store<uint32_t>(vector + 8u, last + kRecord);
}

GA2_END_DISC_NS
