// t138: art-free tests of _PES_packet (C05281) on synthetic MPEG program stream packets. The expected values come from the PES
// syntax as the listing reads it (field widths and order), not from the native: a packet is assembled byte by byte from a
// specification, put into a ring buffer (optionally wrapping inside the packet), and the parsed output block, the reader state
// (position, buffer, valid bits, read pointer) and the returned value are compared with what the specification implies. Every
// case runs as a guest entry through the call-in thunk and as a C++ call.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t138.h"
#include "w_t115_support.h"

#include <cstdio>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kMpeg = 0x00900000u, kOwner = 0x00901000u, kTable = 0x00902000u, kReader = 0x00903000u, kOut = 0x00903100u;
        constexpr uint32_t kRing = 0x00920000u;
        constexpr uint32_t kFill = 0xdeadbeefu;
        // bits skipped per ES-rate / DSM / copy info / CRC flag nibble (the 16 bytes of the program's table)
        constexpr uint8_t kNibbleBits[16] = {0x00, 0x10, 0x08, 0x18, 0x08, 0x18, 0x10, 0x20, 0x18, 0x28, 0x20, 0x30, 0x20, 0x30, 0x28, 0x38};

        struct Spec
        {
            uint32_t id = 0xe0u;
            uint32_t scr = 0u;
            uint32_t ptsFlags = 0u; // 0, 1 (nothing follows), 2 (PTS) or 3 (PTS and DTS)
            uint64_t pts = 0u, dts = 0u;
            bool escr = false;
            uint32_t nibble = 0u; // ES rate (8), DSM trick (4), additional copy info (2), CRC (1)
            bool ext = false, privateData = false, packHeader = false, sequence = false, pstd = false, ext2 = false;
            uint32_t ext2Len = 0u;
            uint32_t stuffing = 0u;
            uint32_t payload = 20u;
            uint32_t specialLength = 0u; // the length field of ids without a header
        };

        struct Packet
        {
            std::vector<uint8_t> bytes; // from the start code prefix
            uint32_t length = 0u;       // the length field
            uint32_t headerBytes = 0u;  // bytes after the header data length byte up to the payload (the header data length)
            uint32_t optionalToExtension = 0u; // optional header bytes consumed when the extension flag byte has been read
        };

        uint8_t pseudo(uint32_t i) { return static_cast<uint8_t>((i * 37u + 11u) ^ (i >> 3) ^ 0x5au); }

        void putTimestamp(std::vector<uint8_t> &v, uint32_t prefix, uint64_t t)
        {
            v.push_back(static_cast<uint8_t>((prefix << 4) | (((t >> 30) & 7u) << 1) | 1u));
            v.push_back(static_cast<uint8_t>((t >> 22) & 0xffu));
            v.push_back(static_cast<uint8_t>((((t >> 15) & 0x7fu) << 1) | 1u));
            v.push_back(static_cast<uint8_t>((t >> 7) & 0xffu));
            v.push_back(static_cast<uint8_t>(((t & 0x7fu) << 1) | 1u));
        }

        Packet build(const Spec &s)
        {
            Packet p;
            auto &b = p.bytes;
            b = {0x00, 0x00, 0x01, static_cast<uint8_t>(s.id)};
            const bool special = s.id == 0xbcu || s.id == 0xbeu || s.id == 0xbfu || s.id == 0xf0u || s.id == 0xf1u || s.id == 0xffu ||
                                 s.id == 0xf2u || s.id == 0xf8u;
            if (special)
            {
                p.length = s.specialLength;
                b.push_back(static_cast<uint8_t>(p.length >> 8));
                b.push_back(static_cast<uint8_t>(p.length));
                for (uint32_t i = 0; i < p.length; ++i)
                    b.push_back(pseudo(0x100u + i));
                return p;
            }
            std::vector<uint8_t> opt;
            if ((s.ptsFlags & 2u) != 0u)
                putTimestamp(opt, s.ptsFlags == 3u ? 3u : 2u, s.pts);
            if (s.ptsFlags == 3u)
                putTimestamp(opt, 1u, s.dts);
            if (s.escr)
                for (uint32_t i = 0; i < 6u; ++i)
                    opt.push_back(pseudo(0x200u + i));
            const uint32_t sizes[4] = {2u, 1u, 1u, 3u}; // CRC, copy info, DSM trick, ES rate (bit 0..3)
            for (uint32_t bit = 4u; bit-- > 0u;)
                if ((s.nibble >> bit) & 1u)
                    for (uint32_t i = 0; i < sizes[bit]; ++i)
                        opt.push_back(pseudo(0x300u + bit * 8u + i));
            if (s.ext)
            {
                opt.push_back(static_cast<uint8_t>((s.privateData << 7) | (s.packHeader << 6) | (s.sequence << 5) | (s.pstd << 4) | 0x0eu |
                                                   (s.ext2 ? 1u : 0u)));
                if (s.privateData)
                    for (uint32_t i = 0; i < 16u; ++i)
                        opt.push_back(pseudo(0x400u + i));
                p.optionalToExtension = static_cast<uint32_t>(opt.size());
                if (s.packHeader)
                    opt.push_back(0x77u);
                if (s.sequence)
                    for (uint32_t i = 0; i < 2u; ++i)
                        opt.push_back(pseudo(0x500u + i));
                if (s.pstd)
                    for (uint32_t i = 0; i < 2u; ++i)
                        opt.push_back(pseudo(0x600u + i));
                if (s.ext2)
                {
                    opt.push_back(static_cast<uint8_t>(0x80u | s.ext2Len));
                    for (uint32_t i = 0; i < s.ext2Len; ++i)
                        opt.push_back(pseudo(0x700u + i));
                }
            }
            for (uint32_t i = 0; i < s.stuffing; ++i)
                opt.push_back(0xffu);
            p.headerBytes = static_cast<uint32_t>(opt.size());
            p.length = 3u + p.headerBytes + s.payload;
            b.push_back(static_cast<uint8_t>(p.length >> 8));
            b.push_back(static_cast<uint8_t>(p.length));
            b.push_back(static_cast<uint8_t>(0x80u | (s.scr << 4) | 0x0au)); // '10', scrambling, priority 0, alignment 1, copyright 0, original 1
            b.push_back(static_cast<uint8_t>((s.ptsFlags << 6) | (s.escr ? 0x20u : 0u) | (s.nibble << 1) | (s.ext ? 1u : 0u)));
            b.push_back(static_cast<uint8_t>(p.headerBytes));
            b.insert(b.end(), opt.begin(), opt.end());
            for (uint32_t i = 0; i < s.payload; ++i)
                b.push_back(pseudo(0x800u + i));
            return p;
        }

        // The stream as the reader sees it: logical byte j (0 = the reader's base) lives at ring offset (shift + j) % size.
        struct Ring
        {
            std::vector<uint8_t> logical;
            uint32_t size = 0u, shift = 0u;
            uint32_t phys(uint32_t j) const { return kRing + (shift + j) % size; }
        };

        void setupOwner()
        {
            put32(kMpeg + 0x868u, kOwner);
            put32(kMpeg + 0xcu, 1u);
            put32(kOwner + 0x40u, kTable);
            for (uint32_t event = 0u; event < 4u; ++event)
            {
                put32(kTable + event * 12u + 0xcu, stubAddress(event));
                put32(kTable + event * 12u + 0x10u, 0x1000u + event);
                put32(kTable + event * 12u + 0x14u, 0u);
            }
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
        uint64_t beWord(const Ring &ring, uint32_t byteIndex, unsigned count)
        {
            uint64_t v = 0;
            for (unsigned i = 0; i < count; ++i)
                v = (v << 8) | ring.logical[byteIndex + i];
            return v;
        }

        // One run: the packet at byte `prefix` of the stream, the ring wrapping `wrap` bytes before the end of the buffer.
        void runCase(Env &env, const Spec &s, uint32_t prefix, bool wrap, bool guest, uint64_t upper)
        {
            const Packet pkt = build(s);
            Ring ring;
            std::vector<uint8_t> stream(prefix, 0x5au);
            for (uint32_t i = 0; i < prefix; ++i)
                stream[i] = static_cast<uint8_t>(0xc3u + i);
            stream.insert(stream.end(), pkt.bytes.begin(), pkt.bytes.end());
            const uint32_t used = static_cast<uint32_t>(stream.size());
            ring.size = used + 32u;
            ring.shift = wrap ? ring.size - 20u : 0u;
            ring.logical.assign(ring.size, 0xa5u);
            for (uint32_t i = 0; i < used; ++i)
                ring.logical[i] = stream[i];

            stubs().seen.clear();
            env.prepare();
            setupOwner();
            for (uint32_t i = 0; i < 16u; ++i)
                *mem(kData_Tab_2ee680_t138 + i) = kNibbleBits[i];
            for (uint32_t j = 0; j < ring.size; ++j)
                *mem(ring.phys(j)) = ring.logical[j];
            for (uint32_t i = 0; i < 0x40u; i += 4u)
                put32(kOut + i, kFill);
            // reader: position = the packet's byte, a full buffer, pointer behind it
            const uint32_t phys8 = ring.phys(prefix + 8u);
            put64(kReader, beWord(ring, prefix, 8u));
            put64(kReader + 8u, 8ull * prefix);
            put32(kReader + 0x10u, ring.phys(0u));
            put32(kReader + 0x14u, phys8);
            put32(kReader + 0x18u, 64u);
            put32(kReader + 0x1cu, kRing);
            put32(kReader + 0x20u, kRing + ring.size);
            put32(kReader + 0x24u, ring.size);

            const bool special = s.id == 0xbcu || s.id == 0xbeu || s.id == 0xbfu || s.id == 0xf0u || s.id == 0xf1u || s.id == 0xffu ||
                                 s.id == 0xf2u || s.id == 0xf8u;
            const bool error = !special && s.ext && s.packHeader;
            const uint64_t start = 8ull * prefix;
            // expected positions
            const uint32_t headerStart = prefix + 6u;
            uint64_t expectPos = start + 8ull * (6u + pkt.length);
            if (error) // up to and including the extension flag byte and the private data
                expectPos = start + 8ull * (9u + pkt.optionalToExtension);
            // the single-byte-aligned positions of this test keep the buffer full
            const uint64_t readerArg = upper | kReader, outArg = (upper >> 8) | kOut, mpegArg = upper | kMpeg;
            stubs().peekAddress = 0u;
            const int32_t got = static_cast<int32_t>(invoke<&_PES_packet>(env, guest, kAddr__PES_packet, mpegArg, readerArg, outArg));
            GA2T_CHECK(got == (error ? 0 : 1));
            GA2T_CHECK(env.preserved() && entered(env, guest));
            // the frame: table at +0, s0..s3 and ra
            for (uint32_t i = 0; i < 16u; ++i)
                GA2T_CHECK(*mem(kStack - 0x60u + i) == kNibbleBits[i]);
            GA2T_CHECK(get64(kStack - 0x60u + 0x10u) == pattern(16) && get64(kStack - 0x60u + 0x20u) == pattern(17) &&
                       get64(kStack - 0x60u + 0x30u) == pattern(18) && get64(kStack - 0x60u + 0x40u) == pattern(19) &&
                       get64(kStack - 0x60u + 0x50u) == kReturn);
            // the output block
            uint64_t expectId = static_cast<uint64_t>(s.id) << 32;
            if (special && s.id == 0xbfu)
                expectId |= beWord(ring, headerStart, 4u);
            const uint32_t payloadAt = headerStart + 3u + pkt.headerBytes;
            if (!special && s.id == 0xbdu && !error)
                expectId |= beWord(ring, payloadAt, 4u);
            GA2T_CHECK(get64(kOut) == expectId);
            GA2T_CHECK(get32(kOut + 8u) == pkt.length);
            GA2T_CHECK(get32(kOut + 0x28u) == static_cast<uint32_t>(start));
            if (special)
            {
                GA2T_CHECK(get64(kOut + 0x10u) == ~0ull && get64(kOut + 0x18u) == ~0ull);
                GA2T_CHECK(get32(kOut + 0xcu) == kFill && get32(kOut + 0x20u) == kFill && get32(kOut + 0x24u) == kFill);
            }
            else
            {
                GA2T_CHECK(get32(kOut + 0xcu) == s.scr);
                GA2T_CHECK(get64(kOut + 0x10u) == ((s.ptsFlags & 2u) ? (s.pts & 0x1ffffffffull) : ~0ull));
                GA2T_CHECK(get64(kOut + 0x18u) == (s.ptsFlags == 3u ? (s.dts & 0x1ffffffffull) : ~0ull));
                if (error)
                    GA2T_CHECK(get32(kOut + 0x20u) == kFill && get32(kOut + 0x24u) == kFill);
                else
                {
                    GA2T_CHECK(get32(kOut + 0x20u) == static_cast<uint32_t>(8ull * payloadAt));
                    GA2T_CHECK(get32(kOut + 0x24u) == pkt.length - pkt.headerBytes - 3u);
                }
            }
            // the reader: position, a full buffer of the following stream bytes, the pointer behind them, ring fields untouched
            GA2T_CHECK(get64(kReader + 8u) == expectPos);
            GA2T_CHECK(expectPos % 8u == 0u);
            const uint32_t byteAt = static_cast<uint32_t>(expectPos / 8u);
            GA2T_CHECK(get32(kReader + 0x18u) == 64u);
            GA2T_CHECK(get64(kReader) == beWord(ring, byteAt, 8u));
            GA2T_CHECK(get32(kReader + 0x14u) == ring.phys(byteAt + 8u));
            GA2T_CHECK(get32(kReader + 0x10u) == ring.phys(0u) && get32(kReader + 0x1cu) == kRing &&
                       get32(kReader + 0x20u) == kRing + ring.size && get32(kReader + 0x24u) == ring.size);
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == (error ? 1u : 0u));
            if (error && seen.size() == 1u)
            {
                GA2T_CHECK(seen[0].stub == 0u && seen[0].a0 == kOwner);
                GA2T_CHECK(get32(seen[0].a1) == 0u && get32(seen[0].a1 + 4u) == kData_Str_2ee690_t138);
            }
        }

        std::vector<Spec> specs()
        {
            std::vector<Spec> v;
            Spec base;
            v.push_back(base);
            for (uint32_t id : {0xc0u, 0xe0u, 0xbdu, 0xe7u})
                for (uint32_t scr : {0u, 1u, 2u, 3u})
                {
                    Spec s = base;
                    s.id = id;
                    s.scr = scr;
                    s.payload = 5u + scr * 7u;
                    v.push_back(s);
                }
            for (uint64_t pts : {0ull, 1ull, 0x1ffffffffull, 0x123456789ull, 0x80000000ull, 0x40000000ull, 0x100000000ull, 0x7fff8000ull})
                for (uint32_t flags : {2u, 3u})
                {
                    Spec s = base;
                    s.ptsFlags = flags;
                    s.pts = pts;
                    s.dts = pts ^ 0x155555555ull;
                    s.payload = 9u;
                    v.push_back(s);
                }
            {
                Spec s = base;
                s.ptsFlags = 1u; // the forbidden code: neither time stamp is read
                v.push_back(s);
            }
            for (uint32_t escr = 0u; escr < 2u; ++escr)
                for (uint32_t nibble = 0u; nibble < 16u; ++nibble)
                {
                    Spec s = base;
                    s.escr = escr != 0u;
                    s.nibble = nibble;
                    s.ptsFlags = nibble % 4u;
                    s.pts = 0x155aa55aaull + nibble;
                    s.dts = 0x0aa55aa55ull + nibble;
                    s.payload = nibble;
                    v.push_back(s);
                }
            for (uint32_t stuffing : {1u, 2u, 7u, 16u})
            {
                Spec s = base;
                s.stuffing = stuffing;
                s.ptsFlags = 2u;
                s.pts = 77u;
                s.payload = stuffing;
                v.push_back(s);
            }
            // the PES extension: every flag alone, then combined, with and without stuffing
            for (uint32_t mask = 0u; mask < 32u; ++mask)
            {
                Spec s = base;
                s.ext = true;
                s.privateData = (mask & 1u) != 0u;
                s.sequence = (mask & 2u) != 0u;
                s.pstd = (mask & 4u) != 0u;
                s.ext2 = (mask & 8u) != 0u;
                s.ext2Len = (mask & 16u) ? 5u : 0u;
                s.stuffing = mask % 3u;
                s.payload = 3u + mask;
                v.push_back(s);
            }
            for (uint32_t len : {1u, 2u, 127u})
            {
                Spec s = base;
                s.ext = true;
                s.ext2 = true;
                s.ext2Len = len;
                s.ptsFlags = 3u;
                s.pts = 0x1u;
                s.dts = 0x2u;
                s.escr = true;
                s.nibble = 0xfu;
                s.privateData = true;
                s.sequence = true;
                s.pstd = true;
                s.payload = 300u;
                v.push_back(s);
            }
            {
                Spec s = base;
                s.ext = true; // the flag byte alone
                v.push_back(s);
            }
            // pack_header_field_flag: the error path, alone and after other fields
            for (uint32_t mask = 0u; mask < 8u; ++mask)
            {
                Spec s = base;
                s.ext = true;
                s.packHeader = true;
                s.privateData = (mask & 1u) != 0u;
                s.sequence = (mask & 2u) != 0u;
                s.ptsFlags = (mask & 4u) ? 3u : 0u;
                s.pts = 12345u;
                s.dts = 54321u;
                v.push_back(s);
            }
            // private stream 1: the first 32 payload bits are kept; payloads shorter than that seek backwards
            for (uint32_t payload : {0u, 1u, 3u, 4u, 5u, 40u})
            {
                Spec s = base;
                s.id = 0xbdu;
                s.payload = payload;
                s.ptsFlags = 2u;
                s.pts = 0xabcdefu;
                v.push_back(s);
            }
            // streams without a PES header
            for (uint32_t id : {0xbcu, 0xbeu, 0xbfu, 0xf0u, 0xf1u, 0xffu, 0xf2u, 0xf8u})
                for (uint32_t length : {0u, 1u, 3u, 4u, 5u, 37u, 200u})
                {
                    Spec s = base;
                    s.id = id;
                    s.specialLength = length;
                    v.push_back(s);
                }
            return v;
        }
    }

    // C05281: every header path of the parser, at several positions of the stream, with and without a wrapping ring.
    int runW138PesPacket()
    {
        const int before = counters().failures;
        const std::vector<Spec> all = specs();
        Env env; // one world for every case (prepare() resets the registers)
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return counters().failures - before;
        std::fprintf(stderr, "[t138] runW138PesPacket %s: %zu specs\n", GA2_DISC_NAME, all.size());
        const uint32_t prefixes[4] = {0u, 3u, 9u, 20u};
        for (size_t i = 0; i < all.size(); ++i)
            for (uint32_t variant = 0u; variant < 4u; ++variant)
                for (const bool guest : {true, false})
                {
                    if (guest && variant != 0u && variant != 3u)
                        continue;
                    // alternate the register images: plain addresses, or with upper bits set in the pointer arguments
                    const uint64_t upper = (variant & 2u) ? 0x5a5a000000000000ull : 0ull;
                    runCase(env, all[i], prefixes[(i + variant) % 4u], (variant & 1u) != 0u, guest, upper);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW138PesPacket);
}
GA2_END_DISC_NS
