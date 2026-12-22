// Image upload packets of the Axl library (N6 group P; complete since 2026-12-21, no fast path): a DMA/GIF packet that loads
// an image into the GS (BITBLTBUF, TRXPOS, TRXREG, TRXDIR, then the image data as chunks of up to 0x7fff quadwords
// referenced by DMA ref tags). Both functions count the data in the accumulator slot (Axl_AddToAccumSlot), flip the packet
// buffer and set the buffer base behind the packet (Axl_SetPacketBase). AxlTexMgrAddUploadImagePacket reports bad arguments
// through C05648 (two calls, no break) and returns 0.
#include "ga2gen.h"

#include "ga2/data_addr_wave_fp.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // The upload header at p (cnt tag 5 quadwords, GIF tag A+D with 4 writes, BITBLTBUF 0x50, TRXPOS 0x51, TRXREG 0x52,
    // TRXDIR 0x53); returns the address behind it.
    uint32_t emitUploadHeader(uint32_t p, uint64_t bitbltbuf, uint64_t trxpos, uint64_t trxreg)
    {
        ::ga2::store128(p, _mm_set_epi64x(0x5000000511000000ll, 0x10000005ll));
        p += 0x10u;
        ::ga2::store128(p, _mm_set_epi64x(0xe, 0x1000000000000004ll));
        p += 0x10u;
        ::ga2::store128(p, _mm_set_epi64x(0x50, static_cast<int64_t>(bitbltbuf)));
        p += 0x10u;
        ::ga2::store128(p, _mm_set_epi64x(0x51, static_cast<int64_t>(trxpos)));
        p += 0x10u;
        ::ga2::store128(p, _mm_set_epi64x(0x52, static_cast<int64_t>(trxreg)));
        p += 0x10u;
        ::ga2::store128(p, _mm_set_epi64x(0x53, 0));
        return p + 0x10u;
    }

    // The image data (qwords > 0) as chunks of at most 0x7fff quadwords: a cnt tag of one quadword, the GIF tag (IMAGE, EOP on
    // the last chunk) and a ref tag with the chunk's data address; returns the address behind the packet.
    uint32_t emitImageChunks(uint32_t p, uint32_t qwords, uint32_t data)
    {
        do
        {
            const bool last = !(0x7fffu < qwords);
            const uint32_t chunk = last ? qwords : 0x7fffu;
            ::ga2::store128(p, _mm_set_epi64x(0x5000000100000000ll, 0x10000001ll));
            p += 0x10u;
            const uint64_t gif = static_cast<uint64_t>(chunk) | (last ? 1ull << 15 : 0ull) | (1ull << 59); // NLOOP, EOP, FLG = IMAGE
            ::ga2::store128(p, _mm_set_epi64x(0, static_cast<int64_t>(gif)));
            p += 0x10u;
            const uint64_t ref = (static_cast<uint64_t>(data) << 32) | (chunk | 0x30000000u); // ref tag: qwc, address
            ::ga2::store128(p, _mm_set_epi64x(static_cast<int64_t>(static_cast<uint64_t>(chunk | 0x50000000u) << 32), static_cast<int64_t>(ref)));
            p += 0x10u;
            qwords -= chunk;
            data += chunk << 4;
        } while (qwords != 0u);
        return p;
    }

    uint64_t word(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The two calls of a report: "ERROR: %s: " with the function's name (the second call is the message itself).
    void reportPrefix()
    {
        (void)Libc_printf(gptr<const char>(kData_Str_TexErrorFormat_fp), word(kData_Str_TexUploadName_fp), 0u, 0u, 0u, 0u, 0u,
                          0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    void reportMessage(uint32_t format, uint64_t a1, uint64_t a2)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
} // namespace

// orig zettai 0x002296f0, mugen-1 0x00243148, mugen-2 0x0022b1a0, eigou-1 0x0024fe48, eigou-2 0x002441b8; cluster 4664
// Queues the upload of the image described by the object: +8 the byte size, +0xc width, +0xe height (halfwords), +0x10 the
// destination base pointer (halfword), +0x14 the pixel format and +0x15 the buffer width (bytes), +0x18 the image address.
void Axl_AddImageUploadPacket(gptr<void> image)
{
    const uint32_t o = image.addr;
    const int32_t size = at<int32_t>(o + 8u);
    const uint32_t dataQwords = static_cast<uint32_t>(size) >> 4;
    const uint64_t bitbltbuf = (static_cast<uint64_t>(at<uint16_t>(o + 0x10u)) << 32) | (static_cast<uint64_t>(at<uint8_t>(o + 0x15u)) << 48) |
                               (static_cast<uint64_t>(at<uint8_t>(o + 0x14u)) << 56);
    const uint64_t trxreg = static_cast<uint64_t>(at<uint16_t>(o + 0xcu)) | (static_cast<uint64_t>(at<uint16_t>(o + 0xeu)) << 32);
    const uint32_t data = at<uint32_t>(o + 0x18u);
    Axl_AddToAccumSlot(1, size);
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    uint32_t p = emitUploadHeader(buffer, bitbltbuf, 0, trxreg);
    if (dataQwords != 0u)
        p = emitImageChunks(p, dataQwords, data);
    Axl_SetPacketBase(p);
}

// orig zettai 0x0022bcc8, mugen-1 0x00245720, mugen-2 0x0022d778, eigou-1 0x00252420, eigou-2 0x00246790; cluster 4683
// Queues the upload of the image at `source` (width x height pixels of the format psm & 7) to the GS buffer dbp (buffer width
// dbw, format psm, position dsax, dsay). The byte size is width * height * 4, 3, 2 (formats 0..2), width * height (3),
// ((width + 1) >> 1) * height (4) or 0; it reports an error (C05648) and returns 0 when the width is not a multiple
// of 2 (format 0), 4 (format 2) or 8 (else), when the size is not a multiple of 16 or when dsax is not a multiple of 2 (format
// 3) or 4 (format 4). Result 1 otherwise. Name from the string AxlTexMgrAddUploadImagePacket.
int32_t AxlTexMgrAddUploadImagePacket(uint32_t dbp, uint32_t dbw, uint32_t psm, uint32_t dsax, uint32_t dsay, uint32_t width,
                                      uint32_t height, uint32_t source)
{
    const uint32_t format = psm & 7u;
    const uint32_t alignMask = format == 0u ? 1u : (format == 2u ? 3u : 7u);
    if ((width & alignMask) != 0u)
    {
        reportPrefix();
        // the original copies the 5 x 8 words of format names to its frame and reads the name of (psm & 7, psm >> 3 & 7)
        ::ga2::GuestFrame frame(0x100u);
        for (uint32_t i = 0; i < 0xa0u; i += 8u)
            ::ga2::store<uint64_t>(frame.addr() + i, ::ga2::load<uint64_t>(kData_Tbl_TexFormatNames_fp + i));
        uint32_t name = 0u;
        if ((psm & ~0x3fu) == 0u && format < 5u)
            name = ::ga2::load<uint32_t>(frame.addr() + ((format * 8u + ((psm >> 3) & 7u)) << 2));
        reportMessage(kData_Str_TexWidthMessage_fp, word(name), word(width));
        return 0;
    }
    uint32_t size = 0u;
    switch (format)
    {
    case 0:
        size = (width * height) << 2;
        break;
    case 1:
        size = width * height * 3u;
        break;
    case 2:
        size = (width * height) << 1;
        break;
    case 3:
        size = width * height;
        break;
    case 4:
        size = ((((width + 1u) >> 1) * height) << 1) >> 1;
        break;
    default:
        break;
    }
    if ((size & 0xfu) != 0u)
    {
        reportPrefix();
        reportMessage(kData_Str_TexSizeMessage_fp, word(size), 0u);
        return 0;
    }
    if (format == 3u ? (dsax & 1u) != 0u : (format == 4u && (dsax & 3u) != 0u))
    {
        reportPrefix();
        reportMessage(kData_Str_TexOriginMessage_fp, word(dsax), 0u);
        return 0;
    }
    const uint32_t dataQwords = size >> 4;
    const uint64_t bitbltbuf = (static_cast<uint64_t>(dbp) << 32) | (static_cast<uint64_t>(dbw) << 48) | (static_cast<uint64_t>(psm) << 56);
    const uint64_t trxpos = (static_cast<uint64_t>(dsax) << 32) | (static_cast<uint64_t>(dsay) << 48);
    const uint64_t trxreg = static_cast<uint64_t>(width) | (static_cast<uint64_t>(height) << 32);
    Axl_AddToAccumSlot(1, static_cast<int32_t>(size));
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    uint32_t p = emitUploadHeader(buffer, bitbltbuf, trxpos, trxreg);
    if (dataQwords != 0u)
        p = emitImageChunks(p, dataQwords, source);
    Axl_SetPacketBase(p);
    return 1;
}

GA2_END_DISC_NS
