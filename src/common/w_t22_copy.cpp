// An element copy loop of the common area (wave t22): std uninitialized_copy of records of 0x11c bytes (the shape of the
// scream-to-end template instantiations: the null check of placement new, 32-byte blocks and a 0x1c byte tail). The area
// is the one the file tag of the clustering gives (gap/common).
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // ldl/ldr and sdl/sdr pairs (and the aligned ld/sd of the other path): an 8-byte load and store (little endian).
    uint64_t load64(uint32_t addr)
    {
        uint64_t v;
        std::memcpy(&v, &at<uint8_t>(addr), 8);
        return v;
    }
    void store64(uint32_t addr, uint64_t v)
    {
        std::memcpy(&at<uint8_t>(addr), &v, 8);
    }

    // The registers hold 32-bit values sign-extended after addiu/addu: the cursor after one step.
    uint64_t stepped(uint64_t reg, uint32_t stride)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(reg) + stride)));
    }

    // One block of the record: four 8-byte pieces, all loaded before the first store.
    void copyBlock32(uint32_t src, uint32_t dst)
    {
        const uint64_t w0 = load64(src + 0x00u);
        const uint64_t w1 = load64(src + 0x08u);
        const uint64_t w2 = load64(src + 0x10u);
        const uint64_t w3 = load64(src + 0x18u);
        store64(dst + 0x00u, w0);
        store64(dst + 0x08u, w1);
        store64(dst + 0x10u, w2);
        store64(dst + 0x18u, w3);
    }
}

// orig zettai 0x00284470, mugen-1 0x002a0208, mugen-2 0x00285f30, eigou-1 0x002acf88, eigou-2 0x002a1288; cluster C06198
// uninitialized_copy of records of 0x11c bytes [first, last) to dest: a record whose destination is 0 is skipped (both
// cursors still advance); a record is eight 32-byte blocks (four 8-byte loads, then four stores) and a tail of three
// 8-byte pieces and the word at +0x18 (all loaded before the stores). The original has an aligned (ld/sd) and an unaligned
// (ldl/ldr, sdl/sdr) path with the same effect. first, last and dest are whole registers (beq, beqz); returns the
// destination cursor (the register a2, sign-extended after the first step).
gptr<void> Common_UninitCopy11C_C06198(uint64_t first, uint64_t last, uint64_t dest)
{
    uint64_t src = first;
    uint64_t dst = dest;
    while (src != last)
    {
        if (dst != 0u)
        {
            const uint32_t s = static_cast<uint32_t>(src);
            const uint32_t d = static_cast<uint32_t>(dst);
            for (uint32_t b = 0; b != 8u; ++b)
                copyBlock32(s + b * 0x20u, d + b * 0x20u);
            const uint64_t t0 = load64(s + 0x100u);
            const uint64_t t1 = load64(s + 0x108u);
            const uint64_t t2 = load64(s + 0x110u);
            const uint32_t t3 = field<uint32_t>(gptr<void>(s), 0x118);
            store64(d + 0x100u, t0);
            store64(d + 0x108u, t1);
            store64(d + 0x110u, t2);
            field<uint32_t>(gptr<void>(d), 0x118) = t3;
        }
        src = stepped(src, 0x11cu);
        dst = stepped(dst, 0x11cu);
    }
    return gptr<void>(static_cast<uint32_t>(dst));
}
GA2_END_DISC_NS
