// Wave t138, sdk: libmpeg's _PES_packet (C05281), the PES packet header parser over the bit reader.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t138.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t sext(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // The registers t0/t1 as the original's refill loops leave them (they are arguments 5 and 6 of the _sceMpegError call).
    struct Tracked
    {
        uint64_t t0 = 0, t1 = 0;
    };

    // The libmpeg bit reader (a1 of the original, kept in a3): +0 the bit buffer (top aligned), +8 the bit position, +0x10 the
    // stream base, +0x14 the read pointer, +0x18 the number of valid bits in the buffer, +0x1c / +0x20 / +0x24 the ring start,
    // end and size. Names are by use only (the layout is not documented elsewhere).
    struct Reader
    {
        gptr<void> r;
        uint64_t &buf() const { return field<uint64_t>(r, 0u); }
        uint64_t &pos() const { return field<uint64_t>(r, 8u); }
        int32_t &bits() const { return field<int32_t>(r, 0x18u); }

        // do { buf |= *ptr++ << (0x38 - bits); wrap at the ring end; bits += 8 } while (bits < 0x39)
        void refill(Tracked &t) const
        {
            const uint32_t end = field<uint32_t>(r, 0x20u);
            int32_t last;
            do
            {
                const uint32_t p = field<uint32_t>(r, 0x14u);
                last = bits();
                const uint64_t byte = field<uint8_t>(gptr<void>(p), 0u);
                buf() |= byte << (static_cast<uint32_t>(0x38 - last) & 63u);
                field<uint32_t>(r, 0x14u) = p + 1u;
                if (!(p + 1u < end))
                    field<uint32_t>(r, 0x14u) = field<uint32_t>(r, 0x1cu);
                bits() = last + 8;
            } while (bits() < 0x39);
            t.t0 = sext(static_cast<uint32_t>(last));
            t.t1 = sext(end);
        }
        // Consumes n bits (the shift count is taken modulo 64 like dsllv) and refills below 0x39 valid bits.
        void skip(uint32_t n, Tracked &t) const
        {
            const uint64_t v = buf();
            buf() = v << (n & 63u);
            bits() = static_cast<int32_t>(static_cast<uint32_t>(bits()) - n);
            pos() += n;
            if (bits() < 0x39)
                refill(t);
        }
        // The top n bits (1..32) before they are consumed; earlyT0 puts them in t0 before the refill runs (the original's
        // register allocation does that for the stream id and the PTS / DTS middle bits).
        uint64_t take(uint32_t n, Tracked &t, bool earlyT0 = false) const
        {
            const uint64_t v = buf();
            const uint64_t value = v >> (64u - n);
            if (earlyT0)
                t.t0 = value;
            skip(n, t);
            return value;
        }
        // Repositions to the bit position `target`: buffer emptied, read pointer = base + (target >> 3) (wrapped once at the ring
        // end by the ring size), then refilled.
        void seek(uint64_t target, Tracked &t) const
        {
            const uint32_t end = field<uint32_t>(r, 0x20u);
            const int32_t byteOffset = static_cast<int32_t>(static_cast<int64_t>(target << 29) >> 32);
            const uint32_t ptr = field<uint32_t>(r, 0x10u) + static_cast<uint32_t>(byteOffset);
            buf() = 0u;
            bits() = 0;
            pos() = target;
            field<uint32_t>(r, 0x14u) = ptr;
            if (!(ptr < end))
                field<uint32_t>(r, 0x14u) = ptr - field<uint32_t>(r, 0x24u);
            if (bits() < 0x39)
                refill(t);
        }
    };

    // The skip of `count` bytes the original does with sll 3 (32-bit) and a doubleword add to the position.
    uint64_t advanced(uint64_t pos, uint32_t count) { return pos + sext(count << 3); }
}

// orig zettai 0x002511d0, mugen-1 0x0026add0, mugen-2 0x00252c80, eigou-1 0x00277b48, eigou-2 0x0026be40; cluster C05281
// SDK symbol _PES_packet (SDK symbol database match). `mpeg` is the libmpeg object (only passed on), `reader` the bit reader
// (see Reader), `out` the parsed packet: +0 the stream id << 32 (ORed with the first 32 payload bits for ids 0xbf and 0xbd),
// +8 packet length, +0xc scrambling control, +0x10 PTS and +0x18 DTS (33 bits, -1 when absent), +0x20 low word of the payload bit
// position, +0x24 payload size (length - header data length - 3), +0x28 the bit position at the start. The packet start code
// prefix is skipped unchecked. Stream ids 0xbc, 0xbe, 0xbf, 0xf0, 0xf1, 0xff, 0xf2, 0xf8 have no PES header: the rest of the
// packet is skipped (0xbf keeps its first 32 bits in out+0). Otherwise the MPEG-2 header flags are read (the two marker bits are not
// checked), the optional ESCR / ES rate / DSM trick / copy info / CRC fields are skipped by the 16-byte table (kData_Tab: bits per
// 4-bit flag nibble, copied to the frame first), and of the PES extension the private data (16 bytes), the sequence counter and
// P-STD fields and the extension field are skipped; pack_header_field_flag set reports an error through _sceMpegError and returns
// 0. The stuffing after the header (header data length minus the bytes consumed) is skipped, then the payload is skipped (for id
// 0xbd after its first 32 bits). Returns 1 otherwise. Frame 0x60: the 16-byte table at +0, s0..s3 at +0x10.. and ra at +0x50.
int32_t _PES_packet(uint64_t mpeg, uint64_t readerArg, uint64_t outArg)
{
    ::ga2::GuestFrame frame(0x60u);
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x20u, gpr(17u));
    ::ga2::store<uint64_t>(frame.addr() + 0x30u, gpr(18u));
    ::ga2::store<uint64_t>(frame.addr() + 0x40u, gpr(19u));
    ::ga2::store<uint64_t>(frame.addr() + 0x50u, gpr(31u));
    const Reader br{gptr<void>(static_cast<uint32_t>(readerArg))};
    const gptr<void> out(static_cast<uint32_t>(outArg));
    Tracked t;
    field<uint32_t>(out, 0x28u) = static_cast<uint32_t>(br.pos());
    for (uint32_t i = 0u; i < 16u; ++i)
        ::ga2::store<uint8_t>(frame.addr() + i, field<uint8_t>(gptr<void>(kData_Tab_2ee680_t138), i));

    br.skip(24u, t); // start code prefix
    const uint64_t streamId = br.take(8u, t, true);
    const uint64_t idWord = streamId << 32;
    const uint64_t length = br.take(16u, t);
    field<uint64_t>(out, 0u) = idWord;
    field<uint32_t>(out, 8u) = static_cast<uint32_t>(length);
    field<uint64_t>(out, 0x10u) = ~0ull;
    field<uint64_t>(out, 0x18u) = ~0ull;
    const uint64_t id = field<uint64_t>(out, 0u);
    t.t1 = id;

    if (id == 0xbc00000000ull || id == 0xbe00000000ull || id == 0xbf00000000ull || id == 0xf000000000ull || id == 0xf100000000ull ||
        id == 0xff00000000ull || id == 0xf200000000ull || id == 0xf800000000ull)
    {
        if (id == 0xbf00000000ull)
        {
            const uint64_t first = br.buf();
            br.skip(32u, t);
            field<uint64_t>(out, 0u) = field<uint64_t>(out, 0u) | static_cast<uint32_t>(first >> 32);
            const int32_t rest = static_cast<int32_t>(static_cast<uint32_t>(field<int32_t>(out, 8u)) - 4u);
            if (rest != 0)
                br.seek(advanced(br.pos(), static_cast<uint32_t>(rest)), t);
            return 1;
        }
        // 0xbe is the padding stream; the others (0xbc 0xf0 0xf1 0xff 0xf2 0xf8) are skipped the same way
        const int32_t count = field<int32_t>(out, 8u);
        if (count != 0)
            br.seek(advanced(br.pos(), static_cast<uint32_t>(count)), t);
        return 1;
    }

    br.skip(2u, t); // '10'
    field<uint32_t>(out, 0xcu) = static_cast<uint32_t>(br.take(2u, t)); // PES_scrambling_control
    br.skip(4u, t);                                                     // priority, alignment, copyright, original
    const uint64_t ptsDtsFlags = br.take(2u, t);
    const uint64_t escrFlag = br.take(1u, t);
    const uint64_t skipFlags = br.take(4u, t); // ES rate, DSM trick mode, additional copy info, CRC
    const uint64_t extensionFlag = br.take(1u, t);
    const uint64_t headerLength = br.take(8u, t);
    const uint64_t headerEnd = sext(static_cast<uint32_t>(br.pos())); // t8: the position after the header data length byte
    uint64_t resume = headerEnd;                                      // t6

    if ((ptsDtsFlags & 2u) != 0u)
    {
        for (unsigned which = 0u; which < 2u; ++which)
        {
            if (which == 1u && ptsDtsFlags != 3u)
                break;
            br.skip(4u, t);
            t.t0 = br.pos();
            const uint64_t high = br.take(3u, t);
            br.skip(1u, t);
            const uint64_t middle = br.take(15u, t, true);
            br.skip(1u, t);
            const uint64_t low = br.take(15u, t);
            br.skip(1u, t);
            const uint32_t word = static_cast<uint32_t>(high << 30) | static_cast<uint32_t>(middle << 15) | static_cast<uint32_t>(low);
            field<uint64_t>(out, 0x10u + 8u * which) = ((high >> 2) << 32) | word;
        }
    }
    if (escrFlag == 1u)
        br.skip(48u, t);
    if (skipFlags != 0u)
        br.skip(::ga2::load<uint8_t>(frame.addr() + static_cast<uint32_t>(skipFlags)), t);

    if (extensionFlag == 1u)
    {
        const uint64_t privateData = br.take(1u, t);
        const uint64_t packHeader = br.take(1u, t);
        const uint64_t sequenceCounter = br.take(1u, t);
        const uint64_t pstdBuffer = br.take(1u, t);
        br.skip(3u, t);
        const uint64_t extension2 = br.take(1u, t);
        uint64_t t2 = br.pos() - 1u;
        if (privateData == 1u)
        {
            br.skip(48u, t);
            br.skip(48u, t);
            t2 = br.pos();
            br.skip(32u, t);
        }
        if (packHeader == 1u)
        {
            // a0 = mpeg, a1 = the string, a2 = out, a3 = reader, t0..t3 as the original holds them
            (void)_sceMpegError(mpeg, kData_Str_2ee690_t138, outArg, readerArg, t.t0, t.t1, t2, privateData);
            return 0;
        }
        resume = headerEnd;
        if (sequenceCounter == 1u)
            br.skip(16u, t);
        if (pstdBuffer == 1u)
            br.skip(16u, t);
        if (extension2 == 1u)
        {
            br.skip(1u, t);
            const uint64_t fieldLength = br.take(7u, t);
            for (uint32_t i = 0u; fieldLength != 0u;)
            {
                br.skip(8u, t);
                if (!(++i < static_cast<uint32_t>(fieldLength)))
                    break;
            }
        }
    }

    // the stuffing: header data length minus the bytes consumed since the header data length byte
    const int64_t consumedBits = static_cast<int64_t>(br.pos() - resume);
    const int32_t consumed = static_cast<int32_t>(static_cast<int64_t>(static_cast<uint64_t>(consumedBits) << 29) >> 32);
    const uint32_t stuffing = static_cast<uint32_t>(headerLength) - static_cast<uint32_t>(consumed);
    if (stuffing != 0u)
        br.seek(advanced(br.pos(), stuffing), t);

    const uint32_t packetLength = field<uint32_t>(out, 8u);
    const uint32_t afterHeader = packetLength - static_cast<uint32_t>(headerLength);
    uint32_t remaining = afterHeader - 3u;
    field<uint32_t>(out, 0x24u) = remaining;
    field<uint32_t>(out, 0x20u) = static_cast<uint32_t>(br.pos());
    if (field<uint64_t>(out, 0u) == 0xbd00000000ull) // private stream 1: its first 32 bits are kept
    {
        const uint64_t first = br.buf();
        br.skip(32u, t);
        field<uint64_t>(out, 0u) = field<uint64_t>(out, 0u) | static_cast<uint32_t>(first >> 32);
        remaining = afterHeader - 7u;
    }
    if (remaining != 0u)
        br.seek(advanced(br.pos(), remaining), t);
    return 1;
}

GA2_END_DISC_NS
