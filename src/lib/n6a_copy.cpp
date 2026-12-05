// A range copy of 0x38 byte elements (N6, group A).
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // ldl/ldr (sdl/sdr) pair: one unaligned little-endian doubleword
    inline uint64_t ld64(uint32_t address)
    {
        uint64_t v;
        std::memcpy(&v, &at<uint8_t>(address), 8);
        return v;
    }
    inline void st64(uint32_t address, uint64_t v)
    {
        std::memcpy(&at<uint8_t>(address), &v, 8);
    }
} // namespace

// orig zettai 0x0028de70, mugen-1 0x002aa100, mugen-2 0x0028f980, eigou-1 0x002b80c0, eigou-2 0x002ab180; cluster 6428
// Copies the elements [first, last) of 0x38 bytes (seven doublewords, unaligned allowed: four then three) to `dst`, element
// by element, and returns the destination after the last one. Unlike a plain null check, the destination pointer is tested
// for 0 at every element, so a null `dst` skips the first element's copy and then copies the next ones to 0x38, 0x70 ...
// (the original does the same).
gptr<void> Common_CopyRange38(gptr<void> first, gptr<void> last, gptr<void> dst)
{
    uint32_t a0 = first.addr;
    uint32_t v0 = dst.addr;
    if (a0 == last.addr)
        return gptr<void>(v0);
    do
    {
        if (v0 != 0u)
        {
            const uint64_t d0 = ld64(a0 + 0x00u);
            const uint64_t d1 = ld64(a0 + 0x08u);
            const uint64_t d2 = ld64(a0 + 0x10u);
            const uint64_t d3 = ld64(a0 + 0x18u);
            st64(v0 + 0x00u, d0);
            st64(v0 + 0x08u, d1);
            st64(v0 + 0x10u, d2);
            st64(v0 + 0x18u, d3);
            const uint64_t d4 = ld64(a0 + 0x20u);
            const uint64_t d5 = ld64(a0 + 0x28u);
            const uint64_t d6 = ld64(a0 + 0x30u);
            st64(v0 + 0x20u, d4);
            st64(v0 + 0x28u, d5);
            st64(v0 + 0x30u, d6);
        }
        a0 += 0x38u;
        v0 += 0x38u;
    } while (a0 != last.addr);
    return gptr<void>(v0);
}
GA2_END_DISC_NS
