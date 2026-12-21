// Wave t146, sdk: libmpeg's sceMpegDemuxPssRing (SDK symbol database match, C05282): walks a program stream held in a ring buffer, reading
// pack headers and PES packets and handing each packet to the handler registered for its stream id.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    uint64_t sext(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x00252f78, mugen-1 0x0026cb78, mugen-2 0x00254a28, eigou-1 0x002798f0, eigou-2 0x0026dbe8; cluster C05282
// SDK symbol sceMpegDemuxPssRing. `mpeg` is the libmpeg object: its word +0x40 is the decoder whose word +0x60 is the table of 0x20 byte
// handler records (count: word +0x64): tag +0 (64 bit), mask +8, function +0x10, argument +0x14, gp +0x18; the record with the tag
// 0xbdff000000 is the default handler (the first one with a function). `data` (a1) / `bytes` (a2) is the span to scan in bytes (a2 << 3
// bits are scanned), `ring` / `ringBytes` (a3, t0) the ring it lives in (the reader wraps at ring + ringBytes). The bit reader lives in
// the frame: sp + 0 the bit buffer, +8 the bit position, +0x10 the base, +0x14 the read pointer, +0x18 the valid bits, +0x1c / +0x20 /
// +0x24 the ring start / end / size; sp + 0x30 holds the pack header (Mpeg_ReadPackHeader), sp + 0x48 the PES packet (_PES_packet; its
// stream id << 32 is the top of the first word), sp + 0x80 the six word argument block (kind 6, the packet's position and end addresses
// in the span, the bit position words and the PTS / DTS pair) the handler gets as a1 with its argument as a2 under its own gp (jalr).
// A handler's non-zero result keeps the walk going and makes the result word sp + 0xa8 the bit position >> 3 (the doubleword +8 shifted by
// 29, arithmetic top word); the walk ends when the position passes the span or the next start code is not a PES packet's. Returns that
// word (0 when no handler succeeded). Frame 0x150: s0 +0xb0, s1 +0xc0 .. s7 +0x120, fp +0x130, ra +0x140.
int32_t sceMpegDemuxPssRing(uint64_t mpeg, gptr<void> data, int32_t bytes, gptr<void> ring, int32_t ringBytes)
{
    ::ga2::GuestFrame frame(0x150u);
    w114::save(frame, 0x130, 30u);
    w114::save(frame, 0x120, 23u);
    w114::save(frame, 0x110, 22u);
    w114::save(frame, 0x100, w114::kS5);
    w114::save(frame, 0x0B0, w114::kS0);
    w114::save(frame, 0x140, w114::kRa);
    w114::save(frame, 0x0F0, w114::kS4);
    w114::save(frame, 0x0E0, w114::kS3);
    w114::save(frame, 0x0D0, w114::kS2);
    w114::save(frame, 0x0C0, w114::kS1);
    const uint32_t sp = frame.addr();
    const uint32_t s1 = sp;        // the bit reader
    const uint32_t s2 = sp + 0x30u; // the pack header (s2 + 0x18: the PES packet)
    const int32_t s6 = static_cast<int32_t>(static_cast<uint32_t>(bytes) << 3);
    const uint32_t end = static_cast<uint32_t>(ring.addr + static_cast<uint32_t>(ringBytes));
    const uint32_t s4 = at<uint32_t>(static_cast<uint32_t>(mpeg) + 0x40u);
    const uint32_t table = at<uint32_t>(s4 + 0x60u);
    at<uint32_t>(sp + 0x24u) = static_cast<uint32_t>(ringBytes);
    at<uint32_t>(sp + 0xA4u) = table;
    at<uint32_t>(sp + 0x14u) = data.addr;
    at<uint32_t>(sp + 0x10u) = data.addr;
    at<uint32_t>(sp + 0xA0u) = 0u;
    at<uint64_t>(sp + 0x8u) = 0u;
    at<uint32_t>(sp + 0x1Cu) = ring.addr;
    at<uint32_t>(sp + 0xA8u) = 0u;
    at<uint32_t>(sp + 0x20u) = end;
    at<uint64_t>(sp + 0x0u) = 0u;
    at<uint32_t>(sp + 0xACu) = 0u;
    at<uint32_t>(sp + 0x18u) = 0u;
    // the bit buffer fill: bytes enter from the top while fewer than 0x39 bits are valid
    int32_t bits;
    do
    {
        const uint32_t pointer = at<uint32_t>(sp + 0x14u);
        bits = at<int32_t>(sp + 0x18u);
        const uint64_t byte = at<uint8_t>(pointer);
        at<uint64_t>(sp) = at<uint64_t>(sp) | (byte << (static_cast<uint32_t>(0x38 - bits) & 63u));
        at<uint32_t>(sp + 0x14u) = pointer + 1u;
        if (!(pointer + 1u < end))
            at<uint32_t>(sp + 0x14u) = at<uint32_t>(sp + 0x1Cu);
        at<int32_t>(sp + 0x18u) = bits + 8;
    } while (bits + 8 < 0x39);
    const int32_t count = at<int32_t>(s4 + 0x64u);
    at<uint64_t>(sp + 0x8u) = 0u;
    int32_t s3 = 0;
    uint32_t fp = 0u;     // the default handler function (the register is 64 bit: only its low word is tested and used)
    uint64_t s5 = 1u;     // the last handler result
    uint64_t buf;         // a1: the bit buffer as loaded last
    int32_t pos;          // a0: the bit position word as loaded last
    bool v0;              // slt results carried to a branch
    int32_t scanCount = 0; // a0 / a2 around the handler table search

    // the search for the default handler record
    if (count > 0)
    {
        do
        {
            const uint32_t record = at<uint32_t>(sp + 0xA4u) + (static_cast<uint32_t>(s3) << 5);
            if (at<uint64_t>(record) == 0xBDFF000000ull)
            {
                at<uint32_t>(sp + 0xACu) = at<uint32_t>(record + 0x18u);
                fp = at<uint32_t>(record + 0x10u);
                at<uint32_t>(sp + 0xA0u) = at<uint32_t>(record + 0x14u);
            }
            ++s3;
            if (fp != 0u)
                break;
        } while (s3 < count);
    }
    buf = at<uint64_t>(sp);

    // a handler call: a0 = the libmpeg object, a1 = the argument block, a2 = the record's argument, under the record's gp
    auto callHandler = [&](uint32_t function, uint32_t handlerGp, int32_t argument) -> uint64_t {
        ::ga2::GpScope gp(handlerGp);
        return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(function, mpeg, sext(sp + 0x80u), sext(static_cast<uint32_t>(argument)));
    };
    // the argument block (kind 6, the two span addresses made ring addresses, the packet words)
    auto buildBlock = [&](uint32_t startBitsOffset, uint32_t endBitsOffset) {
        at<uint32_t>(sp + 0x80u) = 6u;
        uint32_t a = at<uint32_t>(s1 + 0x10u) + static_cast<uint32_t>(static_cast<int32_t>(at<uint32_t>(s2 + startBitsOffset)) >> 3);
        if (!(a < at<uint32_t>(s1 + 0x20u)))
            a -= at<uint32_t>(s1 + 0x24u);
        at<uint32_t>(sp + 0x84u) = a;
        uint32_t b = at<uint32_t>(s1 + 0x10u) + static_cast<uint32_t>(static_cast<int32_t>(at<uint32_t>(s2 + endBitsOffset)) >> 3);
        if (!(b < at<uint32_t>(s1 + 0x20u)))
            b -= at<uint32_t>(s1 + 0x24u);
        const uint64_t w28 = at<uint64_t>(s2 + 0x28u);
        const uint32_t w3c = at<uint32_t>(s2 + 0x3Cu);
        at<uint64_t>(sp + 0x90u) = w28;
        at<uint32_t>(sp + 0x88u) = b;
        const uint64_t w30 = at<uint64_t>(s2 + 0x30u);
        at<uint32_t>(sp + 0x8Cu) = w3c;
        at<uint64_t>(sp + 0x98u) = w30;
    };

    if (static_cast<int64_t>(buf) >> 32 != 0x1BA)
        goto L_2530d4;
L_2530c8:
    (void)Mpeg_ReadPackHeader(gptr<void>(s1), gptr<void>(s2));
    buf = at<uint64_t>(s1);
L_2530d4:
    if ((buf >> 40) != 1u)
    {
        pos = at<int32_t>(s1 + 8u);
        goto L_25330c;
    }
    if (static_cast<int64_t>(buf) >> 32 == 0x1BA)
        goto L_253308;
    pos = at<int32_t>(s1 + 8u);
    if (static_cast<int64_t>(buf) >> 32 == 0x1B9)
        goto L_25330c;
    v0 = pos < s6;
L_253100:
    if (!v0)
    {
        v0 = s6 < pos;
        goto L_253310;
    }
    v0 = s6 < pos; // the delay slot of the branch above computes it first on every path
    if (s5 == 0u)
        goto L_253310;
    (void)_PES_packet(sext(s4), sext(s1), sext(s2 + 0x18u));
    pos = at<int32_t>(s1 + 8u);
    v0 = s6 < pos;
    if (v0)
    {
        buf = at<uint64_t>(s1);
        goto L_2532dc;
    }
    {
        // the handler record whose tag equals the packet's first word masked with the record's mask
        scanCount = at<int32_t>(s4 + 0x64u);
        s3 = 0;
        if (scanCount > 0)
        {
            const uint64_t packetWord = at<uint64_t>(s2 + 0x18u);
            int32_t limit = scanCount;
            uint32_t record;
            for (;;)
            {
                record = at<uint32_t>(sp + 0xA4u) + (static_cast<uint32_t>(s3) << 5);
                if (at<uint64_t>(record) == (packetWord & at<uint64_t>(record + 8u)))
                    break;
                ++s3;
                if (!(s3 < limit))
                    goto L_253218;
            }
            buildBlock(0x40u, 0x38u);
            s5 = callHandler(at<uint32_t>(record + 0x10u), at<uint32_t>(record + 0x18u), at<int32_t>(record + 0x14u));
            scanCount = at<int32_t>(s4 + 0x64u);
        }
    }
L_253218:
    if (s3 == scanCount && fp != 0u)
    {
        buildBlock(0x40u, 0x38u);
        s5 = callHandler(fp, at<uint32_t>(sp + 0xACu), at<int32_t>(sp + 0xA0u));
    }
    pos = at<int32_t>(s1 + 8u);
    if (s5 != 0u)
        at<int32_t>(sp + 0xA8u) = static_cast<int32_t>(static_cast<int64_t>(at<uint64_t>(s1 + 8u) << 29) >> 32);
    buf = at<uint64_t>(s1);
L_2532dc:
    if ((buf >> 40) != 1u)
        goto L_25330c;
    if (static_cast<int64_t>(buf) >> 32 == 0x1BA)
        goto L_253308;
    if (static_cast<int64_t>(buf) >> 32 != 0x1B9)
    {
        v0 = pos < s6;
        goto L_253100;
    }
    v0 = s6 < pos;
    goto L_253310;
L_253308:
    pos = at<int32_t>(s1 + 8u);
L_25330c:
    v0 = s6 < pos;
L_253310:
    if (!v0 && static_cast<int64_t>(buf) >> 32 == 0x1BA)
        goto L_2530c8;
    return at<int32_t>(sp + 0xA8u);
}
GA2_END_DISC_NS
