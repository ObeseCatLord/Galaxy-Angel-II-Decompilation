// A packet record filler (N6, group F, ordinary native: its divide trap is unreachable). The records may live in the
// scratchpad, so every access goes through ga2::load/store.
#include "ga2gen.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x002278a8, mugen-1 0x00241300, mugen-2 0x00229358, eigou-1 0x0024e000, eigou-2 0x00242370; cluster 4645
// Fills n = (w >> 6) records of 0x50 bytes at `rec`, w being the word +0x18 of the descriptor `desc` (n = 0: nothing; the
// result is n * 5, the quadwords of the records... descriptive). Descriptor words: +8 (r8), +0xc (rc), +0x18 (w), the
// halfword +0x1c (h). Record i (the layout is the original's; no field names are known): +0 = (q0 << 4) | ((rc - 1) << 34)
// | ((q1 - 1) << 14) | 10 with q0 = (i * (r8 << 6)) / w and q1 = ((i + 1) * (r8 << 6)) / w (unsigned 32-bit divisions); +8 = 8;
// +0x10 = ((old & ~0x3fff) | ((q0 * 16 + 8) & 0x3fff)) & 0xffffffffc000ffff | 0x80000; +0x18 = 3; +0x20 = i << 10 (16 bits);
// +0x22 = 0; +0x24 = 0; +0x28 = 5; +0x30 = ((old & ~0x3fff) | ((q1 * 16 + 8) & 0x3fff)) & 0xffffffffc000ffff |
// (((rc * 16 + 8) & 0x3fff) << 16); +0x38 = 3; +0x40 = (i + 1) << 10 (16 bits); +0x42 = h << 4 (16 bits); +0x44 = 0; +0x48 = 5.
// Descriptive name. The original's divide trap (w == 0) cannot be reached: the loop runs only when w >> 6 is nonzero.
// The stores and the two reloads of the records follow the original's order.
int32_t Axl_FillStripRecords(gptr<void> rec, gptr<void> desc)
{
    const uint32_t w = load<uint32_t>(desc.addr + 0x18u);
    const uint32_t n = w >> 6;
    if (n == 0u)
        return 0;
    const uint32_t rc = load<uint32_t>(desc.addr + 0xcu);
    const uint32_t r8 = load<uint32_t>(desc.addr + 0x8u);
    const uint32_t h = load<uint16_t>(desc.addr + 0x1cu);
    const uint64_t k3fff = 0x3fffu;
    const uint64_t rcTerm = static_cast<uint64_t>(static_cast<uint32_t>(rc * 16u + 8u)) & k3fff;
    const uint64_t s3 = rcTerm << 16;
    const uint64_t s5 = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(rc - 1u)) << 34);
    const uint32_t step = r8 << 6;
    const uint32_t s4 = h << 4;
    const uint64_t s1 = 0xffffffffffffc000ull;
    const uint64_t s0 = 0xffffffffc000ffffull;
    const uint64_t s6 = 0x80000ull;
    uint32_t t3 = 0, t2 = step;
    uint32_t t7 = 0x400;
    uint32_t base = rec.addr;
    for (uint32_t i = 0; i < n;)
    {
        const uint32_t q0 = t3 / w;
        t3 += step;
        store<uint64_t>(base + 0x8u, 8u);
        const uint32_t a2 = i << 10;
        ++i;
        const uint32_t q1 = t2 / w;
        t2 += step;
        const uint64_t w0 = (static_cast<uint64_t>(q0) << 4) | s5 | (static_cast<uint64_t>(q1 - 1u) << 14) | 10u;
        store<uint64_t>(base + 0x0u, w0);
        uint64_t v = load<uint64_t>(base + 0x10u);
        store<uint64_t>(base + 0x18u, 3u);
        v = (((v & s1) | (static_cast<uint64_t>(q0 * 16u + 8u) & k3fff)) & s0) | s6;
        store<uint64_t>(base + 0x10u, v);
        uint64_t u = load<uint64_t>(base + 0x30u);
        store<uint16_t>(base + 0x40u, static_cast<uint16_t>(t7));
        t7 += 0x400;
        u = (((u & s1) | (static_cast<uint64_t>(q1 * 16u + 8u) & k3fff)) & s0) | s3;
        store<uint16_t>(base + 0x20u, static_cast<uint16_t>(a2));
        store<uint64_t>(base + 0x38u, 3u);
        store<uint16_t>(base + 0x22u, 0);
        store<uint32_t>(base + 0x24u, 0);
        store<uint64_t>(base + 0x30u, u);
        store<uint64_t>(base + 0x28u, 5u);
        store<uint16_t>(base + 0x42u, static_cast<uint16_t>(s4));
        store<uint32_t>(base + 0x44u, 0);
        store<uint64_t>(base + 0x48u, 5u);
        base += 0x50u;
    }
    return static_cast<int32_t>(n * 5u);
}

GA2_END_DISC_NS
