// Axl library graphics packet builders (N4, group A): EE DMA tags, GIF tags and A+D quadwords, the GS context register
// block, the VIF batch packets of the vertex records and the image upload packets.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    // The original's float to unsigned conversion: values from 2^31 up go through (value - 2^31) with the top bit set.
    inline uint32_t u32FromFloat(float f)
    {
        if (2147483648.0f <= f)
            return static_cast<uint32_t>(::ga2::cvtWS(f - 2147483648.0f)) | 0x80000000u;
        return static_cast<uint32_t>(::ga2::cvtWS(f));
    }

    // Clamp used twice by the context set-up: min(max(v, 0), hi) written as the original's compare chain.
    inline float clampSetup(float v, float hi)
    {
        float r;
        if (!(v < hi))
        {
            r = hi;
            if (v < r)
                r = v;
        }
        else
        {
            r = 0.0f;
            if (!(v < r))
            {
                r = hi;
                if (v < r)
                    r = v;
            }
        }
        return r;
    }
}

// orig zettai 0x002452e0, mugen-1 0x0025eee0, mugen-2 0x00246d90, eigou-1 0x0026bbf8, eigou-2 0x0025ff50; cluster 5056
// Packs an EE DMA tag: QWC = qwc (low word, as given), PCE = pce << 26, ID = id << 28, IRQ = irq << 31, ADDR = addr & ~15
// (upper word), SPR = bit 0 of spr << 63. (Field names from the EE DMA tag layout; the original just shifts and ors.)
void Dma_PackTag(gptr<uint64_t> tag, uint32_t spr, uint32_t addr, uint32_t irq, uint32_t id, uint32_t pce, uint32_t qwc)
{
    const uint64_t qwcPart = static_cast<uint64_t>(qwc);
    const uint64_t idPart = (static_cast<uint64_t>(id) << 32) >> 4;
    const uint64_t irqPart = (static_cast<uint64_t>(irq) << 32) >> 1;
    const uint64_t pcePart = (static_cast<uint64_t>(pce) << 32) >> 6;
    const uint64_t sprPart = static_cast<uint64_t>(spr) << 63;
    const uint64_t addrPart = static_cast<uint64_t>(addr & 0xfffffff0u) << 32;
    ::ga2::store<uint64_t>(tag.addr, ((sprPart | qwcPart) | (idPart | irqPart)) | (addrPart | pcePart));
}

// orig zettai 0x00245330, mugen-1 0x0025ef30, mugen-2 0x00246de0, eigou-1 0x0026bc48, eigou-2 0x0025ffa0; cluster 5057
// Packs a GIF tag into four words: word 0 = eop << 15 | nloop, word 1 = pre << 14 | nreg << 28 | flg << 26 | prim << 15,
// words 2 and 3 = the 64-bit register descriptor (low word first).
void Gif_PackTag(gptr<uint32_t> tag, uint64_t regs, uint32_t nreg, uint32_t flg, uint32_t prim, uint32_t pre, uint32_t eop, uint32_t nloop)
{
    const uint32_t w0 = (eop << 15) | nloop;
    const uint32_t w1 = ((pre << 14) | (nreg << 28)) | ((flg << 26) | (prim << 15));
    ::ga2::store<uint32_t>(tag.addr + 0u, w0);
    ::ga2::store<uint32_t>(tag.addr + 12u, static_cast<uint32_t>(regs >> 32));
    ::ga2::store<uint32_t>(tag.addr + 4u, w1);
    ::ga2::store<uint32_t>(tag.addr + 8u, static_cast<uint32_t>(regs));
}

// orig zettai 0x00245380, mugen-1 0x0025ef80, mugen-2 0x00246e30, eigou-1 0x0026bc98, eigou-2 0x0025fff0; cluster 5058
// A GIF A+D quadword: 64-bit data in words 0-1, the register address in word 2, 0 in word 3.
void Gif_PackAdQuad(gptr<uint32_t> quad, uint32_t reg, uint64_t data)
{
    ::ga2::store<uint32_t>(quad.addr + 8u, reg);
    ::ga2::store<uint32_t>(quad.addr + 4u, static_cast<uint32_t>(data >> 32));
    ::ga2::store<uint32_t>(quad.addr + 0u, static_cast<uint32_t>(data));
    ::ga2::store<uint32_t>(quad.addr + 12u, 0u);
}

// orig zettai 0x002461f8, mugen-1 0x0025fdf8, mugen-2 0x00247ca8, eigou-1 0x0026cb38, eigou-2 0x00260e68; cluster 5079
// Packs a 64-bit word: addr in the high word, id << 28 (as a 64-bit shifted value) and qwc in the low word.
void Dma_PackTagAddrIdQwc(gptr<uint64_t> tag, uint32_t addr, uint32_t id, uint32_t qwc)
{
    const uint64_t hi = static_cast<uint64_t>(addr) << 32;
    const uint64_t mid = (static_cast<uint64_t>(id) << 32) >> 4;
    const uint64_t lo = static_cast<uint64_t>(qwc);
    ::ga2::store<uint64_t>(tag.addr, (hi | mid) | lo);
}

// orig zettai 0x00226178, mugen-1 0x0023fbd0, mugen-2 0x00227c28, eigou-1 0x0024c8d0, eigou-2 0x00240c40; cluster 4628
// Fills the GS register entries of context ctx (0 or 1; nothing otherwise) in the table of 16-byte (data, address)
// entries, 0x50 bytes per context: FRAME_n (+0x00: fbp, width / 64 rounded up, fbPsm, address 0x4c + n), ZBUF_n (+0x10: zbp,
// zPsm, ZMSK cleared, 0x4e + n), XYOFFSET_n (+0x20: x * 16 and y * 16 of 2048 minus the offsets clamped to [0, 4095.9],
// 0x18 + n), SCISSOR_n (+0x30: (width - 1) << 16 | (height - 1) << 48, 0x40 + n), TEST_n (+0x40: ZTE on, ZTST greater
// or equal, the rest off, 0x47 + n) and the shared DTHE (+0xa0, bit 0 set for the 16-bit formats 2 and 0xa, address 0x45)
// and DIMX (+0xb0, 0x44) entries.
void Axl_SetupGsContextRegisters(gptr<void> table, uint32_t ctx, uint32_t fbp, uint32_t width, uint32_t height, uint32_t fbPsm, uint32_t zbp, uint32_t zPsm, float xOffset, float yOffset)
{
    if (ctx >= 2u)
        return;
    const uint32_t e0 = table.addr + ctx * 0x50u;

    // FRAME_n
    uint64_t frame = ::ga2::load<uint64_t>(e0);
    frame = (frame & 0xfffffffffffffe00ull) | (static_cast<uint64_t>(fbp) & 0x1ffull);
    frame &= 0xffffffffffc0ffffull;
    frame |= (static_cast<uint64_t>((width + 0x3fu) >> 6) & 0x3full) << 16;
    frame &= 0xffffffffc0ffffffull;
    frame |= (static_cast<uint64_t>(fbPsm) & 0x3full) << 24;
    ::ga2::store<uint64_t>(e0 + 8u, ctx + 0x4cu);
    ::ga2::store<uint64_t>(e0, frame);
    ::ga2::store<uint32_t>(e0 + 4u, 0u);

    // ZBUF_n
    const uint32_t e1 = e0 + 0x10u;
    uint64_t zbuf = ::ga2::load<uint64_t>(e1);
    zbuf = (zbuf & 0xfffffffffffffe00ull) | (static_cast<uint64_t>(zbp) & 0x1ffull);
    zbuf &= 0xfffffffff0ffffffull;
    zbuf |= (static_cast<uint64_t>(zPsm) & 0xfull) << 24;
    zbuf &= 0xfffffffeffffffffull;
    ::ga2::store<uint64_t>(e1 + 8u, ctx + 0x4eu);
    ::ga2::store<uint64_t>(e1, zbuf);

    // TEST_n
    const uint32_t e4 = e0 + 0x40u;
    uint64_t test = ::ga2::load<uint64_t>(e4);
    test &= 0xfffffffffffffffeull;
    test &= 0xfffffffffffffff1ull;
    test &= 0xfffffffffffff00full;
    test &= 0xffffffffffffcfffull;
    test &= 0xffffffffffffbfffull;
    test &= 0xffffffffffff7fffull;
    test |= 0x10000ull;
    test &= 0xfffffffffff9ffffull;
    test |= 0x40000ull;
    ::ga2::store<uint64_t>(e4 + 8u, ctx + 0x47u);
    ::ga2::store<uint64_t>(e4, test);

    // XYOFFSET_n
    const float hi = ::ga2::floatFromBits(0x457fff00u);
    const float fx = 2048.0f - xOffset;
    const float fy = 2048.0f - yOffset;
    const float cx = clampSetup(fx, hi);
    const int32_t x = ::ga2::cvtWS(cx * 16.0f);
    const float cy = clampSetup(fy, hi);
    const int32_t y = ::ga2::cvtWS(cy * 16.0f);
    const uint64_t xy = static_cast<uint64_t>(static_cast<uint32_t>(x)) | (static_cast<uint64_t>(static_cast<uint32_t>(y)) << 32);
    const uint64_t scissor = (static_cast<uint64_t>(width - 1u) << 16) | (static_cast<uint64_t>(height - 1u) << 48);
    ::ga2::store<uint64_t>(e0 + 0x28u, ctx + 0x18u);
    ::ga2::store<uint64_t>(e0 + 0x20u, xy);
    ::ga2::store<uint64_t>(e0 + 0x38u, ctx + 0x40u);
    ::ga2::store<uint64_t>(e0 + 0x30u, scissor);
    ::ga2::store<uint64_t>(table.addr + 0xa8u, 0x45u);

    // DTHE: dither on for the 16-bit frame formats
    uint64_t dthe = ::ga2::load<uint64_t>(table.addr + 0xa0u);
    if (fbPsm == 2u || fbPsm == 0xau)
        dthe |= 1ull;
    else
        dthe &= 0xfffffffffffffffeull;
    ::ga2::store<uint64_t>(table.addr + 0xa0u, dthe);

    // DIMX
    ::ga2::store<uint64_t>(table.addr + 0xb0u, 0x6071243571603524ull);
    ::ga2::store<uint64_t>(table.addr + 0xb8u, 0x44u);
}

// orig zettai 0x0023d4a0, mugen-1 0x00256f20, mugen-2 0x0023ef50, eigou-1 0x00263c20, eigou-2 0x00257f90; cluster 4923
// Appends VIF packets for the vertex records of src (+4: a word copied into the header, +8: the array of 0x70-byte
// records, +0xc: the record count) at the write cursor stored in *cursorVar, in batches of at most 63 records. Per batch:
//   STCYCL 0x01000404 and UNPACK 0x6c018000, the header words, then the first 16 bytes of every record;
//   UNPACK 0x6d008002 | n << 16 and two words per record (floats +0x14 +0x10 and +0x1c +0x18 times 4096 as unsigned
//   16-bit pairs);
//   UNPACK 0x64008003 | n << 16 with the words +0x30 +0x34 of every record;
//   UNPACK 0x6e00c004 | n << 16 with one word per record (bytes from the floats +0x20 +0x24 +0x28 +0x2c);
//   STCYCL again and 0x14000000 (MSCAL; 0x17000000, MSCNT, once flag has been set after the first batch).
// flag: 0 for the first batch (the original then sets it to 1 for the following ones).
void Axl_BuildVifBatchPacket(gptr<uint32_t> cursorVar, gptr<void> src, uint32_t flag)
{
    const uint32_t cv = cursorVar.addr;
    uint32_t remaining = ::ga2::load<uint32_t>(src.addr + 0xcu);
    uint32_t batch = 0u;
    if (remaining == 0u)
        return;
    const uint32_t stcycl = 0x01000404u;
    for (;;)
    {
        uint32_t cur = ::ga2::load<uint32_t>(cv);
        ::ga2::store<uint32_t>(cur, stcycl);
        cur += 4u;
        ::ga2::store<uint32_t>(cur, 0x6c018000u);
        uint32_t n = 0x3fu;
        if (remaining < 0x40u)
            n = remaining;
        const uint32_t headerWord = ::ga2::load<uint32_t>(src.addr + 4u);
        const uint32_t shiftedN = n << 16;
        const uint32_t unpackA = (0x6c000000u | 0x8001u) | shiftedN;
        const uint32_t selector = (batch & 1u) << 5;
        const uint32_t out = cur + 0x1cu;
        const uint32_t codeB = 0x01000000u | 0x104u;
        const uint32_t t4 = batch << 6;
        ::ga2::store<uint32_t>(cur + 4u, headerWord);
        uint32_t blockBase = t4 - batch;
        ::ga2::store<uint32_t>(cur + 8u, selector);
        ::ga2::store<uint32_t>(cur + 0x14u, codeB);
        ::ga2::store<uint32_t>(cur + 0x18u, unpackA);
        ::ga2::store<uint32_t>(cur + 0xcu, batch);
        ::ga2::store<uint32_t>(cur + 0x10u, n);
        ::ga2::store<uint32_t>(cv, out);
        uint32_t t1 = 0u;
        if (n != 0u)
        {
            const uint32_t base = ::ga2::load<uint32_t>(src.addr + 8u);
            uint32_t e = ((blockBase * 7u) << 4) + base;
            uint32_t dst = out;
            do
            {
                const uint32_t w0 = ::ga2::load<uint32_t>(e + 0u);
                t1 = t1 + 1u;
                ::ga2::store<uint32_t>(dst, w0);
                dst += 4u;
                const uint32_t p = dst;
                const uint32_t w1 = ::ga2::load<uint32_t>(e + 4u);
                dst = p + 0xcu;
                ::ga2::store<uint32_t>(p, w1);
                const uint32_t w2 = ::ga2::load<uint32_t>(e + 8u);
                ::ga2::store<uint32_t>(p + 4u, w2);
                const uint32_t w3 = ::ga2::load<uint32_t>(e + 0xcu);
                e += 0x70u;
                ::ga2::store<uint32_t>(p + 8u, w3);
            } while (t1 < n);
            ::ga2::store<uint32_t>(cv, dst);
        }

        uint32_t c = ::ga2::load<uint32_t>(cv);
        const uint32_t unpackB = (0x8002u | shiftedN) | 0x6d000000u;
        blockBase = t4 - batch;
        t1 = 0u;
        ::ga2::store<uint32_t>(c, unpackB);
        c += 4u;
        ::ga2::store<uint32_t>(cv, c);
        if (n != 0u)
        {
            const uint32_t base = ::ga2::load<uint32_t>(src.addr + 8u);
            uint32_t e = ((blockBase * 7u) << 4) + base;
            do
            {
                const uint32_t hiA = u32FromFloat(::ga2::load<float>(e + 0x14u) * 4096.0f);
                uint32_t w = ::ga2::load<uint32_t>(cv);
                const uint32_t hiShifted = hiA << 16;
                const uint32_t loA = u32FromFloat(::ga2::load<float>(e + 0x10u) * 4096.0f);
                const uint32_t hiB = u32FromFloat(::ga2::load<float>(e + 0x1cu) * 4096.0f);
                ::ga2::store<uint32_t>(w, hiShifted | (loA & 0xffffu));
                w += 4u;
                const uint32_t next = w + 4u;
                ::ga2::store<uint32_t>(cv, w);
                const uint32_t hiBShifted = hiB << 16;
                const uint32_t loB = u32FromFloat(::ga2::load<float>(e + 0x18u) * 4096.0f);
                e += 0x70u;
                t1 = t1 + 1u;
                ::ga2::store<uint32_t>(cv, next);
                ::ga2::store<uint32_t>(w, hiBShifted | (loB & 0xffffu));
            } while (t1 < n);
        }

        uint32_t d = ::ga2::load<uint32_t>(cv);
        const uint32_t unpackC = (0x64008003u) | shiftedN;
        blockBase = t4 - batch;
        ::ga2::store<uint32_t>(d, unpackC);
        d += 4u;
        ::ga2::store<uint32_t>(cv, d);
        t1 = 0u;
        if (n != 0u)
        {
            const uint32_t base = ::ga2::load<uint32_t>(src.addr + 8u);
            uint32_t e = ((blockBase * 7u) << 4) + base;
            do
            {
                const uint32_t w0 = ::ga2::load<uint32_t>(e + 0x30u);
                t1 = t1 + 1u;
                ::ga2::store<uint32_t>(d, w0);
                d += 4u;
                const uint32_t w1 = ::ga2::load<uint32_t>(e + 0x34u);
                e += 0x70u;
                ::ga2::store<uint32_t>(d, w1);
                d += 4u;
            } while (t1 < n);
            ::ga2::store<uint32_t>(cv, d);
        }

        d = ::ga2::load<uint32_t>(cv);
        const uint32_t unpackD = ((4u | 0xc000u) | shiftedN) | 0x6e000000u;
        blockBase = t4 - batch;
        ::ga2::store<uint32_t>(d, unpackD);
        d += 4u;
        ::ga2::store<uint32_t>(cv, d);
        t1 = 0u;
        if (n != 0u)
        {
            const uint32_t base = ::ga2::load<uint32_t>(src.addr + 8u);
            uint32_t e = ((blockBase * 7u) << 4) + base;
            do
            {
                const uint32_t c3 = u32FromFloat(::ga2::load<float>(e + 0x2cu));
                uint32_t w = ::ga2::load<uint32_t>(cv);
                const uint32_t b3 = c3 << 24;
                const uint32_t c0 = u32FromFloat(::ga2::load<float>(e + 0x20u));
                const uint32_t a3 = b3 | (c0 & 0xffu);
                const uint32_t c1 = u32FromFloat(::ga2::load<float>(e + 0x24u));
                const uint32_t b2 = (c1 & 0xffu) << 8;
                const uint32_t c2 = u32FromFloat(::ga2::load<float>(e + 0x28u));
                e += 0x70u;
                const uint32_t b1 = (c2 & 0xffu) << 16;
                t1 = t1 + 1u;
                const uint32_t word = a3 | (b2 | b1);
                ::ga2::store<uint32_t>(w, word);
                w += 4u;
                ::ga2::store<uint32_t>(cv, w);
            } while (t1 < n);
        }

        d = ::ga2::load<uint32_t>(cv);
        ::ga2::store<uint32_t>(d, stcycl);
        d += 4u;
        ::ga2::store<uint32_t>(cv, d);
        if (flag != 0u)
        {
            ::ga2::store<uint32_t>(d, 0x17000000u);
            ::ga2::store<uint32_t>(cv, d + 4u);
        }
        else
        {
            ::ga2::store<uint32_t>(d, 0x14000000u);
            flag = 1u;
            ::ga2::store<uint32_t>(cv, d + 4u);
        }
        remaining = remaining - n;
        batch = batch + 1u;
        if (remaining == 0u)
            break;
    }
}

// orig zettai 0x00244fb8, mugen-1 0x0025ebb8, mugen-2 0x00246a68, eigou-1 0x0026b8d0, eigou-2 0x0025fc28; cluster 5055
// Writes the DMA/GIF packets that upload a grid of 16x16 tiles (cols16 / 16 by rows16 / 16) to the GS at the uncached
// address dst: a header (DMA CNT of 3 quadwords: GIF tag, A+D 0x50 BITBLTBUF with dbp and the width in 64-pixel units
// from the clip state, A+D 0x52 TRXREG 16 x 16), then per tile inside the clip rectangle (state block +0x1cc +0x1d0 +0x1d4
// +0x1d8, in 16 units): DMA CNT of 4 quadwords (GIF tag, A+D 0x51 TRXPOS, A+D 0x53 TRXDIR 0, GIF tag IMAGE of 64
// quadwords with EOP as computed) and a DMA REF tag of 64 quadwords at srcAddr; srcAddr advances by stride per tile (also
// for skipped tiles). The packet list ends with a DMA END tag (id 7).
void Gs_EmitImageUploadPackets(uint32_t dst, uint32_t dbp, uint32_t srcAddr, int32_t stride, int32_t x0, int32_t y0, int32_t rows16, int32_t cols16)
{
    const uint32_t st = kData_BlitState_2cfa28;
    const int32_t s7 = cols16 >> 4;
    const int32_t rows = rows16 >> 4;
    uint32_t s2 = (dst & 0x0fffffffu) | 0x20000000u;
    uint32_t a0 = s2;
    s2 += 0x10u;
    const int32_t left = ::ga2::load<int32_t>(st + 0x1d0u);
    int32_t s0 = ::ga2::load<int32_t>(st + 0x1ccu);
    const int32_t top = ::ga2::load<int32_t>(st + 0x1d8u);
    int32_t s3 = x0 - left;
    s0 = s0 - left;
    const int32_t localY = y0 - top;
    s0 = s0 + 0x3f;
    const uint32_t widthUnits = static_cast<uint32_t>(s0) >> 6;
    Dma_PackTag(gptr<uint64_t>(a0), 0u, 0u, 0u, 1u, 0u, 3u);
    const uint64_t dbpPart = static_cast<uint64_t>(dbp) << 32;
    const uint64_t widthPart = static_cast<uint64_t>(widthUnits) << 48;
    a0 = s2;
    s2 += 0x10u;
    Gif_PackTag(gptr<uint32_t>(a0), 0xeull, 1u, 0u, 0u, 0u, 0u, 2u);
    a0 = s2;
    uint32_t s1 = 0u;
    s2 += 0x10u;
    Gif_PackAdQuad(gptr<uint32_t>(a0), 0x50u, widthPart | dbpPart);
    a0 = s2;
    Gif_PackAdQuad(gptr<uint32_t>(a0), 0x52u, (static_cast<uint64_t>(0x10u) << 32) | 0x10u);
    s2 += 0x10u;
    if (rows > 0)
    {
        int32_t fp = s3;
        uint32_t src = srcAddr;
        for (;;)
        {
            s0 = 0;
            if (s7 > 0)
            {
                const uint64_t xPos = static_cast<uint64_t>(static_cast<uint32_t>(fp)) << 32;
                s3 = localY;
                do
                {
                    bool skip = false;
                    if (s1 < (::ga2::load<uint32_t>(st + 0x1d0u) >> 4))
                        skip = true;
                    const uint32_t bottom = ::ga2::load<uint32_t>(st + 0x1ccu) >> 4;
                    if (!skip && bottom < s1)
                        skip = true;
                    if (!skip && static_cast<uint32_t>(s0) < (::ga2::load<uint32_t>(st + 0x1d8u) >> 4))
                        skip = true;
                    const uint32_t right = ::ga2::load<uint32_t>(st + 0x1d4u) >> 4;
                    if (!skip && right < static_cast<uint32_t>(s0))
                        skip = true;
                    if (skip)
                    {
                        s0 = s0 + 1;
                    }
                    else
                    {
                        uint32_t eop = 0u;
                        bool eopDone = false;
                        if (s0 == s7 - 1)
                        {
                            if (static_cast<int32_t>(s1) == rows - 1)
                            {
                                eop = 1u;
                                eopDone = true;
                            }
                        }
                        if (!eopDone)
                        {
                            uint32_t v1 = 0u;
                            if (s0 == static_cast<int32_t>(right) - 1)
                                v1 = (s1 == bottom) ? 1u : 0u;
                            if (v1 != 1u)
                                eop = 1u;
                        }
                        a0 = s2;
                        s2 += 0x10u;
                        Dma_PackTag(gptr<uint64_t>(a0), 0u, 0u, 0u, 1u, 0u, 4u);
                        a0 = s2;
                        s2 += 0x10u;
                        Gif_PackTag(gptr<uint32_t>(a0), 0xeull, 1u, 0u, 0u, 0u, 0u, 2u);
                        const uint64_t trxpos = (static_cast<uint64_t>(static_cast<uint32_t>(s3)) << 48) | xPos;
                        a0 = s2;
                        Gif_PackAdQuad(gptr<uint32_t>(a0), 0x51u, trxpos);
                        s2 += 0x10u;
                        a0 = s2;
                        s2 += 0x10u;
                        Gif_PackAdQuad(gptr<uint32_t>(a0), 0x53u, 0ull);
                        a0 = s2;
                        s2 += 0x10u;
                        Gif_PackTag(gptr<uint32_t>(a0), 0ull, 0u, 2u, 0u, 0u, eop, 0x40u);
                        a0 = s2;
                        Dma_PackTag(gptr<uint64_t>(a0), 0u, src & 0x0fffffffu, 0u, 3u, 0u, 0x40u);
                        s2 += 0x10u;
                        s0 = s0 + 1;
                    }
                    s3 = s3 + 0x10;
                    src = src + static_cast<uint32_t>(stride);
                } while (s0 < s7);
            }
            s1 = s1 + 1u;
            if (!(static_cast<int32_t>(s1) < rows))
                break;
            fp = fp + 0x10;
        }
    }
    a0 = s2;
    Dma_PackTag(gptr<uint64_t>(a0), 0u, 0u, 0u, 7u, 0u, 0u);
}
GA2_END_DISC_NS
