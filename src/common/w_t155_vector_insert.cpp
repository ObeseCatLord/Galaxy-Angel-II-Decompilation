// Wave t155, common: fill-insert of a vector of 16 byte elements (the SGI STL _M_fill_insert shape; zettai and mugen-2).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t155.h"
#include "ga2/field.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sext(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x00285168, mugen-2 0x00286c28; cluster C07270
// Descriptive name (source file string common/repalloc.h: the allocator of the vector). self: +4 begin, +8 end, +0xc capacity
// end. Inserts `count` copies of the 16 byte element at value before pos; count is a whole register (64-bit tests), its low
// word is stored at sp + 0 and used for the arithmetic. With enough capacity the element is copied to sp + 0x10 first and
// either the last count elements are moved past the end (C07272), the rest shifted up (backwards, 16 bytes at a time) and
// the gap filled (C07271), or, when at most count elements follow pos, count - after copies are appended (C07273), the tail
// is moved behind them (C07272) and the old tail slots filled (C07271). Otherwise a block of size + max(size, count)
// elements is allocated (C00022, none for 0), the head, the copies (from value itself) and the tail are built in it, the
// old block is released (C00024) when not null, and begin / end / capacity end are written. The C07272 and C07273 results
// (the advanced destination) are computed here (their natives return nothing). The destroy loop between them and the
// release has no effect (it spins when end - begin is not a multiple of 16; not reproduced). Frame 0x70: s0 +0x30 ..
// s5 +0x58, ra +0x60.
void Common_VectorFillInsert16_C07270(gptr<void> self, gptr<void> pos, uint64_t count, gptr<const void> value)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x38, w114::kS1);
    w114::save(frame, 0x48, w114::kS3);
    w114::save(frame, 0x58, w114::kS5);
    w114::save(frame, 0x30, w114::kS0);
    w114::save(frame, 0x40, w114::kS2);
    w114::save(frame, 0x50, w114::kS4);
    w114::save(frame, 0x60, w114::kRa);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, static_cast<uint32_t>(count));
    if (count == 0u)
        return;
    const uint32_t base = self.addr;
    const uint32_t finish0 = load<uint32_t>(base + 8u);
    const uint32_t capacity = load<uint32_t>(base + 0xCu);
    const uint32_t at = pos.addr;
    const uint32_t buffer = sp + 0x10u;
    if (!(sext(static_cast<uint32_t>(static_cast<int32_t>(capacity - finish0) >> 4)) < count))
    {
        const uint64_t low = load<uint64_t>(value.addr);
        const uint64_t high = load<uint64_t>(value.addr + 8u);
        store<uint64_t>(buffer, low);
        store<uint64_t>(buffer + 8u, high);
        const int32_t after = static_cast<int32_t>(finish0 - at) >> 4;
        const uint32_t n = load<uint32_t>(sp);
        if (n < static_cast<uint32_t>(after))
        {
            const uint32_t from = finish0 - (n << 4);
            store<uint32_t>(sp + 0x20u, finish0);
            Common_C07272(gptr<const void>(from), gptr<const void>(finish0), gptr<void>(finish0));
            const uint32_t end = load<uint32_t>(base + 8u);
            const uint32_t n2 = load<uint32_t>(sp);
            uint32_t destination = finish0;
            uint32_t source = finish0 - (n2 << 4);
            int32_t remaining = static_cast<int32_t>(source - at) >> 4;
            store<uint32_t>(base + 8u, end + (n2 << 4));
            while (remaining > 0)
            {
                destination -= 16u;
                source -= 16u;
                const uint64_t lo = load<uint64_t>(source);
                const uint64_t hi = load<uint64_t>(source + 8u);
                store<uint64_t>(destination, lo);
                store<uint64_t>(destination + 8u, hi);
                --remaining;
            }
            const uint32_t n3 = load<uint32_t>(sp);
            Game_Copy16Until_C07271(gptr<void>(at), gptr<void>(at + (n3 << 4)), gptr<const void>(buffer));
        }
        else
        {
            const uint32_t extra = n - static_cast<uint32_t>(after);
            store<uint32_t>(sp + 0x20u, finish0);
            Game_Copy16Count_C07273(gptr<void>(finish0), static_cast<int32_t>(extra), gptr<const void>(buffer));
            const uint32_t n2 = load<uint32_t>(sp);
            const uint32_t end = load<uint32_t>(base + 8u) + ((n2 - static_cast<uint32_t>(after)) << 4);
            store<uint32_t>(base + 8u, end);
            store<uint32_t>(sp + 0x20u, end);
            Common_C07272(gptr<const void>(at), gptr<const void>(finish0), gptr<void>(end));
            store<uint32_t>(base + 8u, load<uint32_t>(base + 8u) + (static_cast<uint32_t>(after) << 4));
            Game_Copy16Until_C07271(gptr<void>(at), gptr<void>(finish0), gptr<const void>(buffer));
        }
        return;
    }

    const uint32_t begin0 = load<uint32_t>(base + 4u);
    const uint32_t size = static_cast<uint32_t>(static_cast<int32_t>(finish0 - begin0) >> 4);
    store<uint32_t>(sp + 0x24u, size);
    const uint32_t larger = load<uint32_t>(sext(size) < count ? sp : sp + 0x24u);
    const uint32_t length = size + larger;
    uint32_t block = 0u;
    uint32_t bytes = 0u;
    uint32_t begin = begin0;
    if (length != 0u)
    {
        bytes = length << 4;
        block = C00022(gptr<void>(kData_Heap_C07270_t155), sext(bytes), 0x10u,
                       gptr<const char>(load<uint32_t>(kData_Ptr_C07270_Name_t155)),
                       gptr<const char>(kData_Str_C07270_File_t155), 0x7Bu)
                    .addr;
        begin = load<uint32_t>(base + 4u);
    }
    store<uint32_t>(sp + 0x20u, block);
    Common_C07272(gptr<const void>(begin), gptr<const void>(at), gptr<void>(block));
    const uint32_t afterHead = block + (at - begin);
    const uint32_t n = load<uint32_t>(sp);
    store<uint32_t>(sp + 0x20u, afterHead);
    Game_Copy16Count_C07273(gptr<void>(afterHead), static_cast<int32_t>(n), value);
    const uint32_t afterCopies = afterHead + (n << 4);
    const uint32_t finish1 = load<uint32_t>(base + 8u);
    store<uint32_t>(sp + 0x20u, afterCopies);
    Common_C07272(gptr<const void>(at), gptr<const void>(finish1), gptr<void>(afterCopies));
    const uint32_t newFinish = afterCopies + (finish1 - at);
    const uint32_t old = load<uint32_t>(base + 4u);
    store<uint32_t>(sp + 0x20u, old);
    if (old != 0u)
        (void)C00024(gptr<void>(kData_Heap_C07270_t155), gptr<void>(old), sext(kData_Str_C07270_File_t155), 0x86u);
    store<uint32_t>(base + 8u, newFinish);
    store<uint32_t>(base + 0xCu, block + bytes);
    store<uint32_t>(base + 4u, block);
}

GA2_END_DISC_NS
#endif
