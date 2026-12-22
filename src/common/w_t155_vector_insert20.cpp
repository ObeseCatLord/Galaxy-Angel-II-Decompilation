// Wave t155, common: fill-insert of a vector of 20 byte elements (the sibling of C07270; mugen-1, eigou-1, eigou-2).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t155.h"
#include "ga2/field.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    constexpr uint32_t kInverse5 = 0xCCCCCCCDu; // words / 5, exact for multiples (mult with 0xcccccccd)
    uint64_t sextWord(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    // sra 2 of a byte difference, then the exact division by 5
    uint32_t elements(uint32_t bytes) { return static_cast<uint32_t>(static_cast<int32_t>(bytes) >> 2) * kInverse5; }
}

// orig mugen-1 0x002a0f00, eigou-1 0x002adc80, eigou-2 0x002a1f80; cluster C06225
// Descriptive name (source file string common/repalloc.h). The shape of Common_VectorFillInsert16_C07270 with 20 byte
// elements: self +4 begin, +8 end, +0xc capacity end; count is a whole register. With capacity: the element is copied to
// sp + 0x10, then either the last count elements move past the end (C06228), the rest shift up backwards and the gap is
// filled (C06227), or count - after copies are appended (C06229), the tail moves behind them and the old slots are filled.
// Otherwise a block of size + max(size, count) elements (C00022, none for 0) takes the head, the copies (from value itself,
// C06229) and the tail, the old block is released (C00024) when not null. The C06229 result (the advanced destination) is
// computed here. The destroy loop before the release has no effect (not reproduced). Frame 0x90: n +0, element +0x10,
// pointer +0x30, size +0x34, s0 +0x40 .. s7 +0x78, ra +0x80.
void Common_VectorFillInsert20_C06225(gptr<void> self, gptr<void> pos, uint64_t count, gptr<const void> value)
{
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x50, w114::kS2);
    w114::save(frame, 0x58, w114::kS3);
    w114::save(frame, 0x78, 23u);
    w114::save(frame, 0x40, w114::kS0);
    w114::save(frame, 0x48, w114::kS1);
    w114::save(frame, 0x60, w114::kS4);
    w114::save(frame, 0x68, w114::kS5);
    w114::save(frame, 0x70, 22u);
    w114::save(frame, 0x80, w114::kRa);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, static_cast<uint32_t>(count));
    if (count == 0u)
        return;
    const uint32_t base = self.addr;
    const uint32_t capacity = load<uint32_t>(base + 0xCu);
    const uint32_t finish0 = load<uint32_t>(base + 8u);
    const uint32_t at = pos.addr;
    const uint32_t buffer = sp + 0x10u;
    if (!(sextWord(elements(capacity - finish0)) < count))
    {
        const int32_t afterWords = static_cast<int32_t>(finish0 - at) >> 2;
        const uint64_t low = load<uint64_t>(value.addr);
        const uint64_t high = load<uint64_t>(value.addr + 8u);
        const uint32_t tail = load<uint32_t>(value.addr + 16u);
        store<uint64_t>(buffer, low);
        store<uint64_t>(buffer + 8u, high);
        store<uint32_t>(buffer + 16u, tail);
        const uint32_t after = static_cast<uint32_t>(afterWords) * kInverse5;
        const uint32_t n = load<uint32_t>(sp);
        if (n < after)
        {
            store<uint32_t>(sp + 0x30u, finish0);
            (void)Game_UninitCopy14_C06228(sextWord(finish0 - n * 20u), sextWord(finish0), sextWord(finish0));
            const uint32_t end = load<uint32_t>(base + 8u);
            const uint32_t n2 = load<uint32_t>(sp);
            uint32_t destination = finish0;
            uint32_t source = finish0 - n2 * 20u;
            int32_t remaining = static_cast<int32_t>(elements(source - at));
            store<uint32_t>(base + 8u, end + n2 * 20u);
            while (remaining > 0)
            {
                destination -= 20u;
                source -= 20u;
                const uint64_t lo = load<uint64_t>(source);
                const uint64_t hi = load<uint64_t>(source + 8u);
                const uint32_t last = load<uint32_t>(source + 16u);
                store<uint64_t>(destination, lo);
                store<uint64_t>(destination + 8u, hi);
                store<uint32_t>(destination + 16u, last);
                --remaining;
            }
            const uint32_t n3 = load<uint32_t>(sp);
            Common_C06227(gptr<void>(at), gptr<void>(at + n3 * 20u), gptr<const void>(buffer));
        }
        else
        {
            const uint32_t extra = n - after;
            store<uint32_t>(sp + 0x30u, finish0);
            Game_Copy20Count_C06229(gptr<void>(finish0), static_cast<int32_t>(extra), gptr<const void>(buffer));
            const uint32_t n2 = load<uint32_t>(sp);
            const uint32_t end = load<uint32_t>(base + 8u) + (n2 - after) * 20u;
            store<uint32_t>(base + 8u, end);
            store<uint32_t>(sp + 0x30u, end);
            (void)Game_UninitCopy14_C06228(sextWord(at), sextWord(finish0), sextWord(end));
            store<uint32_t>(base + 8u, load<uint32_t>(base + 8u) + (static_cast<uint32_t>(afterWords) << 2));
            Common_C06227(gptr<void>(at), gptr<void>(finish0), gptr<const void>(buffer));
        }
        return;
    }

    const uint32_t begin0 = load<uint32_t>(base + 4u);
    const uint32_t size = elements(finish0 - begin0);
    store<uint32_t>(sp + 0x34u, size);
    const uint32_t larger = load<uint32_t>(sextWord(size) < count ? sp : sp + 0x34u);
    const uint32_t length = size + larger;
    uint32_t block = 0u;
    uint32_t bytes = 0u;
    uint32_t begin = begin0;
    if (length != 0u)
    {
        bytes = length * 20u;
        block = C00022(gptr<void>(kData_Heap_C06225_t155), sextWord(bytes), 0x10u,
                       gptr<const char>(load<uint32_t>(kData_Ptr_C06225_Name_t155)),
                       gptr<const char>(kData_Str_C06225_File_t155), 0x7Bu)
                    .addr;
        begin = load<uint32_t>(base + 4u);
    }
    store<uint32_t>(sp + 0x30u, block);
    const uint32_t afterHead = Game_UninitCopy14_C06228(sextWord(begin), sextWord(at), sextWord(block)).addr;
    const uint32_t n = load<uint32_t>(sp);
    store<uint32_t>(sp + 0x30u, afterHead);
    Game_Copy20Count_C06229(gptr<void>(afterHead), static_cast<int32_t>(n), value);
    const uint32_t afterCopies = afterHead + n * 20u;
    const uint32_t finish1 = load<uint32_t>(base + 8u);
    store<uint32_t>(sp + 0x30u, afterCopies);
    const uint32_t newFinish = Game_UninitCopy14_C06228(sextWord(at), sextWord(finish1), sextWord(afterCopies)).addr;
    const uint32_t old = load<uint32_t>(base + 4u);
    store<uint32_t>(sp + 0x30u, old);
    if (old != 0u)
        (void)C00024(gptr<void>(kData_Heap_C06225_t155), gptr<void>(old), sextWord(kData_Str_C06225_File_t155), 0x86u);
    store<uint32_t>(base + 8u, newFinish);
    store<uint32_t>(base + 4u, block);
    store<uint32_t>(base + 0xCu, block + bytes);
}

GA2_END_DISC_NS
#endif
