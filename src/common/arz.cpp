// The "ARZ" compressed block decoder (LZSS with every stored byte XOR 0x72) and its raw variant.
//
// A block starts with a four byte tag: "ARZ" or " 3;" (the same letters XOR 0x72 is "RAI"), then one character that
// names the method ('0'-'9', 'a'-'f'; 0 = stored bytes, 1 = LZSS), then the decoded size as a little-endian u32, then
// the payload. The payload bytes are all XOR 0x72, including the LZSS flag bytes. LZSS: 4096 byte ring, writes start at
// 0xfee, flag byte read LSB first, 1 = literal byte, 0 = two bytes b0, b1 -> offset b0 | (b1 & 0xf0) << 4, length
// (b1 & 0xf) + 3.
#include "ga2gen.h"

#include "ga2/libc_host.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    // The tag test and method digit, inlined three times in the original (C00199 twice, C00202 once): -1 when the
    // tag is not "ARZ" / " 3;" or the method character is not a digit or a-f.
    int32_t arzMethod(gptr<const char> p, int32_t length)
    {
        int32_t method = -1;
        if (3 < length && (((p[0] == 'A' && p[1] == 'R') && p[2] == 'Z') || ((p[0] == ' ' && p[1] == '3') && p[2] == ';')))
        {
            const uint8_t c = static_cast<uint8_t>(p[3]);
            if (static_cast<uint8_t>(c - 0x30) < 10)
                method = c - 0x30;
            else if (static_cast<uint8_t>(c + 0x9f) < 6)
                method = static_cast<uint8_t>(p[3]) - 0x57;
            else
                method = -1;
        }
        return method;
    }
}

// orig zettai 0x0010cb78, mugen-1 0x0010cbe0, mugen-2 0x0010cbf8, eigou-1 0x0010cbe0, eigou-2 0x0010cbe0; cluster 204
// Method 0: the payload (everything after the 8 byte header) XOR 0x72. The first parameter (the decoded size taken
// from the header) is not used. No capacity check: the caller has compared the size already (C00199).
int32_t Arz_CopyStored(uint32_t unk_a0, gptr<uint8_t> dst, gptr<int32_t> size, gptr<const char> src, int32_t srcSize)
{
    (void)unk_a0;
    int32_t i = 8;
    if (8 < srcSize)
    {
        do
        {
            const uint8_t b = static_cast<uint8_t>(src[i]);
            i = i + 1;
            dst[0] = b ^ 0x72;
            dst = dst + 1;
        } while (i < srcSize);
    }
    size[0] = srcSize + -8;
    return 1;
}

// orig zettai 0x0010bd80, mugen-1 0x0010bde8, mugen-2 0x0010be00, eigou-1 0x0010bde8, eigou-2 0x0010bde8; cluster 199
// Decodes the block at src (srcSize bytes) into dst. size points at the capacity of dst in bytes on entry (a capacity
// below 1 is replaced by -1, which no block fits) and at the number of bytes written on return. Returns 1 when the
// whole block was decoded, 0 for a bad block or one that does not fit.
//
// The original is a plain, unchecked decoder: it stops on the length of the source, not on the decoded size in the
// header, and the capacity test of a match (n + 2) is one short of its copy (n + 3), so a match may write one byte
// past the capacity. Both are kept. The first 0x1000 output bytes are decoded through the ring; after that a match
// copies from the output itself (the ring is still written, and no longer read).
int32_t Arz_Decompress(gptr<uint8_t> dst, gptr<int32_t> size, gptr<const char> src, int32_t srcSize)
{
    // The original keeps the ring in its stack frame and zeroes its first 0xfee bytes; the 18 bytes above are never
    // zeroed there, and only a block whose first match reaches ahead of the write position can read them (DV-001).
    uint8_t ring[0x1000] = {};

    if (size[0] < 1)
        size[0] = -1;
    uint32_t decodedSize = 0xffffffffu;
    if (7 < srcSize)
    {
        int32_t method = arzMethod(src, srcSize);
        decodedSize = 0xffffffffu;
        if (-1 < method)
        {
            decodedSize = static_cast<uint32_t>(static_cast<uint8_t>(src[4])) |
                          static_cast<uint32_t>(static_cast<uint8_t>(src[7])) << 0x18 |
                          static_cast<uint32_t>(static_cast<uint8_t>(src[6])) << 0x10 |
                          static_cast<uint32_t>(static_cast<uint8_t>(src[5])) << 8;
        }
    }
    if (decodedSize == 0xffffffffu || size[0] < static_cast<int32_t>(decodedSize))
        return 0;
    // the wrapper's syscall sees a0 = 0 (set in the call's delay slot), a1 = the last register the size decode used
    // (byte 7 of the block << 24, sign-extended), a2 = src, a3 = srcSize
    host::FlushCache(0, static_cast<int32_t>(static_cast<uint32_t>(static_cast<uint8_t>(src[7])) << 24),
                     static_cast<int32_t>(src.addr), srcSize);
    const int32_t method = arzMethod(src, srcSize);
    if (method == 0)
        return Arz_CopyStored(decodedSize, dst, size, src, srcSize);
    if (method != 1)
        return 0;

    int32_t pos = 8;           // read position in src
    int32_t out = 0;           // bytes written
    uint32_t ringPos = 0xfee;  // ring write position
    if (8 < srcSize)
    {
        uint32_t flags = 0;
        // first phase: until 0x1000 bytes are out, matches are read from the ring
        for (;;)
        {
            uint32_t cur = flags;
            if ((flags & 0x100) == 0)
            {
                const uint8_t fb = static_cast<uint8_t>(src[pos]);
                pos = pos + 1;
                cur = fb ^ 0x72;
                flags = cur | 0xff00;
            }
            if ((cur & 1) == 0)
            {
                const uint8_t b0 = static_cast<uint8_t>(src[pos]);
                const uint8_t b1 = static_cast<uint8_t>(src[pos + 1]);
                pos = pos + 2;
                const int32_t n2 = ((b1 ^ 0x72) & 0xf) + 2;
                if (size[0] < out + n2)
                    return 0;
                int32_t k = 0;
                do
                {
                    const uint32_t at = static_cast<uint32_t>((b0 ^ 0x72) | (((b1 ^ 0x72) & 0xf0) << 4)) + static_cast<uint32_t>(k);
                    k = k + 1;
                    const uint8_t v = ring[at & 0xfff];
                    ring[ringPos] = v;
                    ringPos = ringPos + 1 & 0xfff;
                    dst[out] = v;
                    out = out + 1;
                } while (k <= n2);
            }
            else
            {
                const uint8_t lit = static_cast<uint8_t>(src[pos]);
                pos = pos + 1;
                if (size[0] <= out)
                    return 0;
                ring[ringPos] = lit ^ 0x72;
                ringPos = ringPos + 1 & 0xfff;
                dst[out] = lit ^ 0x72;
                out = out + 1;
            }
            if (0xfff < out || srcSize <= pos)
                break;
            flags = flags >> 1;
        }
        if (srcSize <= pos)
        {
            size[0] = out;
            return 1;
        }
        // second phase: matches copy from the output
        do
        {
            flags = flags >> 1;
            uint32_t cur = flags;
            if ((flags & 0x100) == 0)
            {
                const uint8_t fb = static_cast<uint8_t>(src[pos]);
                pos = pos + 1;
                cur = fb ^ 0x72;
                flags = cur | 0xff00;
            }
            if ((cur & 1) == 0)
            {
                const uint8_t b0 = static_cast<uint8_t>(src[pos]);
                const uint8_t b1 = static_cast<uint8_t>(src[pos + 1]);
                pos = pos + 2;
                const uint32_t n = static_cast<uint32_t>((b1 ^ 0x72) & 0xf);
                if (size[0] < static_cast<int32_t>(static_cast<uint32_t>(out) + n + 2))
                    return 0;
                const int32_t offset = (b0 ^ 0x72) | (((b1 ^ 0x72) & 0xf0) << 4);
                gptr<uint8_t> from(dst.addr + static_cast<uint32_t>(out) +
                                   static_cast<uint32_t>(((offset - out) + 0x12 & 0xfff) + -0x1000));
                int32_t count = static_cast<int32_t>(n + 3);
                do
                {
                    const uint8_t v = from[0];
                    from = from + 1;
                    count = count + -1;
                    ring[ringPos] = v;
                    ringPos = ringPos + 1 & 0xfff;
                    dst[out] = v;
                    out = out + 1;
                } while (count != 0);
            }
            else
            {
                const uint8_t lit = static_cast<uint8_t>(src[pos]);
                pos = pos + 1;
                if (size[0] <= out)
                    return 0;
                ring[ringPos] = lit ^ 0x72;
                ringPos = ringPos + 1 & 0xfff;
                dst[out] = lit ^ 0x72;
                out = out + 1;
            }
        } while (pos < srcSize);
    }
    size[0] = out;
    return 1;
}
GA2_END_DISC_NS
