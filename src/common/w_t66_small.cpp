// t66, common: a heap block carve (memmgr family), the pixel getter and setter of an image object (formats 0, 1, 0x13, 0xfe, 0xff)
// and a fill of a range of 0x11c byte records with copies of one record.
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

    // lw: the word of a 64 bit register (sign extended)
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // ldl/ldr and sdl/sdr pairs (and the aligned ld/sd of the other path): an 8-byte load and store (little endian).
    uint64_t load64(uint32_t addr)
    {
        uint64_t v;
        std::memcpy(&v, &at<uint8_t>(addr), 8);
        return v;
    }
    void store64(uint32_t addr, uint64_t v) { std::memcpy(&at<uint8_t>(addr), &v, 8); }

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

// orig zettai 0x100d50, mugen-1 0x100db0, mugen-2 0x100dd8, eigou-1 0x100db0, eigou-2 0x100db0; cluster C00010
// descriptive name (gap range start_to_memmgr, the heap object of C00012/C00013): carves a new free block of `size` bytes rounded up
// to 16 out of the heap object. The heap's size word (+4) must be above `size` (a whole register, unsigned compare with the
// sign extended word); the first block lies after the header word (+8, low 24 bits) and the last block ends at +0xc. The block
// starts at first + 0x10 + rounded; when the room between it and the end (+0x10) is below rounded + 0x20 the result is 0. Otherwise
// the new block gets its offset (relative to the heap) at +0, 3 at +8 and the remaining length at +0xc, the heap's +0xc becomes
// the offset, +4 becomes size, a header of 0x10 bytes is copied from the heap to the block named by the +8 word (when that word
// is non-zero) and the old tail word receives the block's +0xc. Returns the new block.
gptr<void> Common_HeapCarveBlock_C00010(gptr<void> heap, uint64_t size)
{
    const uint32_t self = heap.addr;
    const uint32_t rounded = ((static_cast<uint32_t>(size) + 0xFu) >> 4) << 4;
    const uint64_t limit = widen(field<uint32_t>(heap, 4));
    if (!(size < limit))
        return gptr<void>(0u);
    const uint32_t needed = rounded + 0x20u;
    const uint32_t first = field<uint32_t>(heap, 8) & 0x00FFFFF0u;
    const uint32_t endOffset = field<uint32_t>(heap, 0xC);
    const uint32_t tail = self + endOffset + 0x10u;
    const uint32_t start = self + first + 0x10u;
    const uint32_t block = start + rounded;
    const uint32_t room = tail - start;
    const uint32_t offset = block - self - 0x10u;
    // sltu on the sign extended words orders them as the 32 bit unsigned values
    if (room < needed)
        return gptr<void>(0u);
    field<uint32_t>(gptr<void>(block), 0) = offset;
    const uint32_t oldEnd = field<uint32_t>(heap, 0xC);
    field<uint32_t>(gptr<void>(block), 8) = 3u;
    field<uint32_t>(gptr<void>(block), 0xC) = oldEnd - offset - 0x10u;
    field<uint32_t>(heap, 0xC) = offset;
    const uint32_t headerWord = field<uint32_t>(heap, 8) & 0x00FFFFF0u;
    const uint32_t header = headerWord == 0u ? 0u : self + headerWord;
    field<uint32_t>(heap, 4) = static_cast<uint32_t>(size);
    if (header != 0u)
    {
        const uint64_t lo = load64(self);
        const uint64_t hi = load64(self + 8u);
        store64(header, lo);
        store64(header + 8u, hi);
    }
    field<uint32_t>(gptr<void>(tail), 0) = field<uint32_t>(gptr<void>(block), 0xC);
    return gptr<void>(block);
}

// orig zettai 0x139af0, mugen-1 0x13a668, mugen-2 0x13a318, eigou-1 0x13a7c8, eigou-2 0x13b380; cluster C00982
// descriptive name (neighbour of Common_ColourStats_C00978): reads the pixel (x, y) of an image object: +0 the data pointer, +4 the
// format, +8 the width, +0xc the height. x and y are whole registers compared signed with the sign extended words; an
// out of range pixel gives 0x80000000 for the formats 0 and 1 (unsigned format below 2) and 0 otherwise. In range the index is
// the low word of width * y + x: formats 0 and 0xfe read the word at index * 4, format 1 the three bytes at index * 3 (low
// byte first) with bit 31 set, formats 0x13 and 0xff the byte at index, any other format gives 0.
uint32_t Common_GetImagePixel_C00982(gptr<void> image, int64_t x, int64_t y)
{
    const int64_t width = static_cast<int32_t>(field<uint32_t>(image, 8));
    bool inRange = false;
    if (x < width)
    {
        const int64_t height = static_cast<int32_t>(field<uint32_t>(image, 0xC));
        if (y < height && !(x < 0) && y >= 0)
            inRange = true;
    }
    if (!inRange)
    {
        const uint32_t format = field<uint32_t>(image, 4);
        return format < 2u ? 0x80000000u : 0u;
    }
    const uint32_t index = static_cast<uint32_t>(static_cast<uint32_t>(width) * static_cast<uint32_t>(y)) + static_cast<uint32_t>(x);
    const int32_t format = static_cast<int32_t>(field<uint32_t>(image, 4));
    if (format == 0x13)
        return field<uint8_t>(gptr<void>(field<uint32_t>(image, 0) + index), 0);
    if (format < 0x14)
    {
        if (format == 0)
            return field<uint32_t>(gptr<void>(index * 4u + field<uint32_t>(image, 0)), 0);
        if (format == 1)
        {
            const uint32_t at3 = field<uint32_t>(image, 0) + index * 3u;
            const uint32_t b1 = field<uint8_t>(gptr<void>(at3), 1);
            const uint32_t b2 = field<uint8_t>(gptr<void>(at3), 2);
            const uint32_t b0 = field<uint8_t>(gptr<void>(at3), 0);
            return (b0 | (b1 << 8) | (b2 << 16)) | 0x80000000u;
        }
        return 0u;
    }
    if (format == 0xFE)
        return field<uint32_t>(gptr<void>(index * 4u + field<uint32_t>(image, 0)), 0);
    if (format == 0xFF)
        return field<uint8_t>(gptr<void>(field<uint32_t>(image, 0) + index), 0);
    return 0u;
}

// orig zettai 0x139be8, mugen-1 0x13a760, mugen-2 0x13a410, eigou-1 0x13a8c0, eigou-2 0x13b478; cluster C00983
// descriptive name (the setter beside Common_GetImagePixel_C00982): writes the pixel (x, y) of the image object (same layout and
// range tests; x and y are whole registers). Formats 0 and 0xfe store the word at index * 4, format 1 the low three bytes of
// value at index * 3 (the data pointer is read again for every byte), format 0x13 the low byte, format 0xff the low nibble
// of value as a byte; any other format and every out of range pixel write nothing.
void Common_SetImagePixel_C00983(gptr<void> image, int64_t x, int64_t y, uint32_t value)
{
    if (x < 0)
        return;
    const int64_t width = static_cast<int32_t>(field<uint32_t>(image, 8));
    if (!(x < width))
        return;
    if (y < 0)
        return;
    const int64_t height = static_cast<int32_t>(field<uint32_t>(image, 0xC));
    if (!(y < height))
        return;
    const uint32_t index = static_cast<uint32_t>(width) * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
    const int32_t format = static_cast<int32_t>(field<uint32_t>(image, 4));
    if (format == 0x13)
    {
        field<uint8_t>(gptr<void>(field<uint32_t>(image, 0) + index), 0) = static_cast<uint8_t>(value);
        return;
    }
    if (format < 0x14)
    {
        if (format == 0)
        {
            field<uint32_t>(gptr<void>(index * 4u + field<uint32_t>(image, 0)), 0) = value;
            return;
        }
        if (format != 1)
            return;
        const uint32_t offset = index * 3u;
        field<uint8_t>(gptr<void>(field<uint32_t>(image, 0) + offset), 0) = static_cast<uint8_t>(value);
        field<uint8_t>(gptr<void>(field<uint32_t>(image, 0) + offset), 1) = static_cast<uint8_t>(value >> 8);
        field<uint8_t>(gptr<void>(field<uint32_t>(image, 0) + offset), 2) = static_cast<uint8_t>(value >> 16);
        return;
    }
    if (format == 0xFE)
    {
        field<uint32_t>(gptr<void>(index * 4u + field<uint32_t>(image, 0)), 0) = value;
        return;
    }
    if (format != 0xFF)
        return;
    field<uint8_t>(gptr<void>(field<uint32_t>(image, 0) + index), 0) = static_cast<uint8_t>(value & 0xFu);
}

// orig zettai 0x284370, mugen-1 0x2a0108, mugen-2 0x285e30, eigou-1 0x2ace88, eigou-2 0x2a1188; cluster C06197
// descriptive name (sibling of Common_UninitCopy11C_C06198 and of the record fill C06630): fills the 0x11c byte records from first
// up to last (whole registers: beq/bne, the cursor steps by 0x11c after the first one) with copies of the record at `record`
// (the source is read again for every copy): eight blocks of four 8-byte pieces (each block loaded in full before it is stored),
// then three 8-byte pieces and the word at +0x18 of the tail (all loaded before the stores; the word is stored after the
// cursor step). The original has an aligned (ld/sd) and an unaligned (ldl/ldr, sdl/sdr) path with the same effect.
void Common_FillRecords11C_C06197(uint64_t first, uint64_t last, gptr<const void> record)
{
    uint64_t dst = first;
    while (dst != last)
    {
        const uint32_t s = record.addr;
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
        dst = widen(static_cast<uint32_t>(dst) + 0x11cu);
        field<uint32_t>(gptr<void>(d), 0x118) = t3;
    }
}
GA2_END_DISC_NS
