// t179: sceGsExecStoreImage (C05125) and the common library's interrupt driven copy of it (C00937): GS local memory to
// EE memory through the VIF1 FIFO. Every device access keeps the listing's order and width; the time-out counter of the
// poll loops is one counter shared by all loops of a call.
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t179.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ps2_runtime_macros.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::load;
    using ::ga2::load128;
    using ::ga2::store;
    using ::ga2::store128;

    constexpr uint32_t kVif1Chcr179 = 0x10009000u, kVif1Madr179 = 0x10009010u, kVif1Qwc179 = 0x10009020u,
                       kVif1Stat179 = 0x10003C00u, kVif1Fbrst179 = 0x10003C10u, kVif1Fifo179 = 0x10005000u,
                       kGifCtrl179 = 0x10003000u, kGsCsr179 = 0x12001000u, kGsBusdir179 = 0x12001040u;
    constexpr uint32_t kFqc179 = 0x1F000000u, kTimeout179 = 0x1000000u;

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kGsHandler179 = 0x00134018u, kDmaHandler179 = 0x00134058u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kGsHandler179 = 0x00134a70u, kDmaHandler179 = 0x00134ab0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kGsHandler179 = 0x001346d8u, kDmaHandler179 = 0x00134718u;
#else // EIGOU_1
    constexpr uint32_t kGsHandler179 = 0x00134bd0u, kDmaHandler179 = 0x00134c10u;
#endif

    inline uint64_t sext179(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // the four argument registers as the listing has them; the system calls below are made with these values
    struct Regs179
    {
        uint64_t a0, a1, a2, a3;
        void publish() const
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            ::ga2::abi::setIntReg(ctx, 0u, a0);
            ::ga2::abi::setIntReg(ctx, 1u, a1);
            ::ga2::abi::setIntReg(ctx, 2u, a2);
            ::ga2::abi::setIntReg(ctx, 3u, a3);
        }
    };

    // the transfer's size, from BITBLTBUF.SPSM (+0x20 bits 24..29) and TRXREG (+0x40) of the request
    struct Plan179
    {
        uint32_t psm, width, height;
        uint32_t jump;     // offset in the function of the jump table target (C05125 leaves it in a0)
        bool valid;        // a transfer format
        uint32_t total;    // bytes
        uint32_t quads;    // quadwords moved by DMA (a multiple of 8)
        uint32_t rest;     // quadwords read from the FIFO into place
        uint32_t tail;     // bytes of the last, partial quadword
        uint32_t rows;     // height, rounded up when there is a tail
        uint32_t drain;    // quadwords read and discarded
    };

    Plan179 plan179(uint32_t image)
    {
        const uint64_t trxreg = load<uint64_t>(image + 0x40u);
        const uint64_t bitbltbuf = load<uint64_t>(image + 0x20u);
        Plan179 p{};
        p.width = static_cast<uint32_t>(trxreg) & 0xFFFu;
        p.height = static_cast<uint32_t>(trxreg >> 32u) & 0xFFFu;
        p.psm = static_cast<uint32_t>(bitbltbuf >> 24u) & 0x3Fu;
        const uint32_t pixels = p.width * p.height;
        uint32_t round = 0u;
        switch (p.psm)
        {
        case 0x00: case 0x30: p.total = pixels * 4u; round = 3u; p.jump = 156u; break;
        case 0x01: case 0x31: p.total = pixels * 3u; round = 0xFu; p.jump = 212u; break;
        case 0x02: case 0x0A: case 0x32: case 0x3A: p.total = pixels * 2u; round = 7u; p.jump = 292u; break;
        case 0x13: case 0x1B: p.total = pixels; round = 7u; p.jump = 348u; break;
        case 0x14: case 0x24: case 0x2C: p.total = pixels >> 1u; round = 7u; p.jump = 400u; break;
        default: p.jump = 476u; return p;
        }
        p.valid = true;
        const bool four = p.jump == 400u;
        const uint32_t whole = four ? pixels >> 5u : p.total >> 4u;
        p.quads = whole & ~7u;
        p.rest = whole & 7u;
        p.tail = p.total & 0xFu;
        p.rows = p.height;
        if (p.tail == 0u)
            return p;
        uint32_t padded = 0u;
        if (p.jump == 156u)
        {
            p.rows = (p.height + round) & 0x1FFCu;
            padded = (p.width * p.rows) >> 2u;
        }
        else if (p.jump == 212u)
        {
            p.rows = (p.height + round) & 0x1FF0u;
            padded = (p.width * p.rows * 3u) >> 4u;
        }
        else
        {
            p.rows = (p.height + round) & ~round;
            padded = (p.width * p.rows) >> (p.jump == 292u ? 3u : p.jump == 348u ? 4u : 5u);
        }
        p.drain = padded - p.quads - p.rest - 1u;
        return p;
    }

    inline uint32_t dmaAddress179(uint32_t address)
    {
        if ((address & 0x70000000u) == 0x70000000u)
            return (address & 0x0FFFFFFFu) | 0x80000000u;
        return address & 0x0FFFFFFFu;
    }

    void print179(uint32_t format)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(::ga2::gptr<const char>(format), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    // waits while VIF1 is busy; false after the shared counter passes the limit
    bool waitChcr179(uint32_t &spins)
    {
        uint32_t chcr = load<uint32_t>(kVif1Chcr179);
        while ((chcr & 0x100u) != 0u)
        {
            if (kTimeout179 < spins++)
                return false;
            ::ga2::abi::spin();
            chcr = load<uint32_t>(kVif1Chcr179);
        }
        return true;
    }

    // waits for data in the VIF1 FIFO; `waited` is set when the first read found none (the loop loads its constants)
    bool waitFqc179(uint32_t &spins, bool &waited)
    {
        waited = false;
        uint32_t stat = load<uint32_t>(kVif1Stat179);
        if ((stat & kFqc179) != 0u)
            return true;
        waited = true;
        do
        {
            if (kTimeout179 < spins++)
                return false;
            ::ga2::abi::spin();
            stat = load<uint32_t>(kVif1Stat179);
        } while ((stat & kFqc179) == 0u);
        return true;
    }

    void copyTail179(uint32_t to, uint32_t from, uint32_t count)
    {
        for (uint32_t i = 0u; i < count; ++i)
            store<uint8_t>(to + i, load<uint8_t>(from + i));
    }

    void resetAfterTimeout179()
    {
        store<uint64_t>(kGsCsr179, 0x100u);
        store<uint64_t>(kGsBusdir179, 0u);
        store<uint32_t>(kGifCtrl179, 1u);
        store<uint32_t>(kVif1Fbrst179, 1u);
    }
}

// orig zettai 0x2483d0, mugen-1 0x261fd0, mugen-2 0x249e80, eigou-1 0x26ed48, eigou-2 0x263040; cluster C05125
// sceGsExecStoreImage (SDK symbol database match). `image` is the store image packet (BITBLTBUF at +0x20, TRXREG at +0x40).
int32_t sceGsExecStoreImage(uint32_t image, uint32_t dest)
{
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t buffer = frame.addr();
    uint32_t spins = 0u;
    Regs179 r{};
    r.a2 = static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[6])); // untouched for an unknown format
    const Plan179 p = plan179(image);
    r.a3 = p.height;
    if (p.psm >= 0x3Bu)
    {
        r.a0 = p.psm;
        r.a1 = 0u;
    }
    else
    {
        r.a0 = sext179(kAddr_sceGsExecStoreImage + p.jump);
        r.a1 = 0u;
        if (p.valid)
        {
            if (p.jump == 156u)
                r.a0 = p.width * p.height;
            else if (p.jump == 212u)
                r.a0 = p.total >> 4u;
            r.a1 = p.rows;
            r.a2 = p.total;
        }
    }
    if (p.tail != 0u)
    {
        r.a0 = 0x20000000u;
        r.a1 = static_cast<uint64_t>(p.rows) << 32u;
        // TRXREG again, with the height that makes whole quadwords, through the uncached mirror
        store<uint64_t>((image + 0x40u) | 0x20000000u, static_cast<uint64_t>(p.width) | r.a1);
    }

    if ((load<uint32_t>(kVif1Chcr179) & 0x100u) != 0u)
    {
        r.a0 = kTimeout179;
        do
        {
            if (kTimeout179 < spins++)
            {
                print179(kData_Str_StoreImageDma1_t179);
                return -1;
            }
            ::ga2::abi::spin();
        } while ((load<uint32_t>(kVif1Chcr179) & 0x100u) != 0u);
    }

    r.publish();
    const uint64_t imr = GsGetIMR();
    r.a0 = imr | 0x200u;
    r.publish();
    const uint64_t previous = GsPutIMR(r.a0);
    store<uint64_t>(kGsCsr179, 2u);
    store<uint32_t>(kVif1Qwc179, 7u);
    r.a1 = 0x70000000u;
    r.a0 = (image & 0x70000000u) == 0x70000000u ? sext179(0x80000000u) : 7u;
    store<uint32_t>(kVif1Madr179, dmaAddress179(image));
    r.a0 = 0x101u;
    store<uint32_t>(kVif1Chcr179, 0x101u);
    if (!waitChcr179(spins))
    {
        print179(kData_Str_StoreImageDma1_t179);
        return -1;
    }
    while ((load<uint64_t>(kGsCsr179) & 2u) == 0u)
    {
        if (kTimeout179 < spins++)
        {
            print179(kData_Str_StoreImageGs_t179);
            store128(kVif1Fifo179, load128(kData_Quad_StoreImageFifo_t179));
            return -1;
        }
        ::ga2::abi::spin();
    }
    store<uint32_t>(kVif1Stat179, 0x800000u); // FDR: VIF1 receives
    store<uint64_t>(kGsBusdir179, 1u);

    if (p.quads != 0u)
    {
        store<uint32_t>(kVif1Qwc179, p.quads);
        store<uint32_t>(kVif1Madr179, dmaAddress179(dest));
        store<uint32_t>(kVif1Chcr179, 0x100u);
        if (!waitChcr179(spins))
        {
            print179(kData_Str_StoreImageDma2_t179);
            resetAfterTimeout179();
            return -1;
        }
    }
    const auto fifoFailed = [] {
        print179(kData_Str_StoreImageVif_t179);
        resetAfterTimeout179();
        return -1;
    };
    r.a1 = 0u;
    bool waited = false;
    if (p.rest != 0u)
    {
        uint32_t to = dest + (p.quads << 4u);
        for (uint32_t i = 0u; i < p.rest; ++i, to += 16u)
        {
            if (!waitFqc179(spins, waited))
                return fifoFailed();
            if (waited)
                r.a3 = kTimeout179;
            store128(to, load128(kVif1Fifo179));
        }
        r.a1 = p.rest;
        r.a2 = sext179(dest + ((p.quads + p.rest) << 4u));
    }
    if (p.tail != 0u)
    {
        if (!waitFqc179(spins, waited))
            return fifoFailed();
        store128(buffer, load128(kVif1Fifo179));
        const uint32_t to = dest + ((p.quads + p.rest) << 4u);
        copyTail179(to, buffer, p.tail);
        r.a0 = load<uint8_t>(buffer + p.tail - 1u); // the last byte the copy loop read
        r.a1 = p.tail;
        r.a2 = p.quads + p.rest;
        if (static_cast<int32_t>(p.drain) > 0)
        {
            r.a1 = 0u;
            for (int32_t i = 0; i < static_cast<int32_t>(p.drain); ++i)
            {
                if (!waitFqc179(spins, waited))
                    return fifoFailed();
                if (waited)
                    r.a2 = kTimeout179;
                store128(buffer, load128(kVif1Fifo179));
            }
            r.a1 = p.drain;
        }
        else
            r.a1 = 0u;
    }
    store<uint32_t>(kVif1Stat179, 0u);
    store<uint64_t>(kGsBusdir179, 0u);
    r.a0 = previous;
    r.publish();
    (void)GsPutIMR(previous);
    const __m128i quad = load128(kData_Quad_StoreImageFifo_t179);
    store<uint64_t>(kGsCsr179, 2u);
    store128(kVif1Fifo179, quad);
    return 0;
}

// orig zettai 0x133998, mugen-1 0x1343f0, mugen-2 0x134058, eigou-1 0x134550, eigou-2 0x1343f0; cluster C00937
// The same transfer, sleeping until the GS finish (handler C00939) and VIF1 DMA (C00940) interrupts wake the thread.
// Descriptive name.
int32_t GsExecStoreImageSleeping_C00937(uint32_t image, uint32_t dest)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t buffer = frame.addr(), savedImr = frame.addr() + 0x10u;
    uint32_t spins = 0u;
    const Plan179 p = plan179(image);
    Regs179 r{0u, 0u, 0u, p.height};
    if (p.tail != 0u)
    {
        const uint64_t trxreg = load<uint64_t>(image + 0x40u);
        store<uint64_t>((image + 0x40u) | 0x20000000u, (trxreg & 0xFFFu) | (static_cast<uint64_t>(p.rows) << 32u));
    }
    if (!waitChcr179(spins))
    {
        print179(kData_Str_StoreImageIntrDma_t179);
        return -1;
    }

    r.a0 = 0u;
    r.a1 = kGsHandler179;
    r.a2 = 0u;
    r.publish();
    const int32_t gsId = AddIntcHandler(0u, kGsHandler179, 0u);
    r.publish();
    const uint64_t imr = Sce_GetGsImr_C05127();
    r.a0 = imr & ~uint64_t{0x200u};
    r.publish();
    store<uint64_t>(savedImr, Sce_SwapGsImr_C05126(r.a0));

    store<uint64_t>(kGsCsr179, 2u);
    store<uint32_t>(kData_Word_StoreImageFlag_t179, 1u);
    store<uint32_t>(kVif1Qwc179, 7u);
    r = {(image & 0x70000000u) == 0x70000000u ? sext179(0x80000000u) : 7u, image & 0x70000000u, 1u, 2u};
    store<uint32_t>(kVif1Madr179, dmaAddress179(image));
    store<uint32_t>(kVif1Chcr179, 0x101u);
    r.publish();
    (void)SleepThread();
    r.a0 = 0u;
    r.a1 = sext179(static_cast<uint32_t>(gsId));
    r.publish();
    (void)RemoveIntcHandler(0u, r.a1);

    store<uint32_t>(kVif1Stat179, 0x800000u);
    store<uint64_t>(kGsBusdir179, 1u);
    r.a0 = 1u;
    r.a1 = kDmaHandler179;
    r.a2 = 0u;
    r.publish();
    const int32_t dmaId = AddDmacHandler(1u, kDmaHandler179, 0u);
    if (p.quads != 0u)
    {
        store<uint32_t>(kData_Word_StoreImageFlag_t179, 2u);
        store<uint32_t>(kVif1Qwc179, p.quads);
        store<uint32_t>(kVif1Madr179, dmaAddress179(dest));
        store<uint32_t>(kVif1Chcr179, 0x100u);
        r.a0 = (dest & 0x70000000u) == 0x70000000u ? sext179(0x80000000u) : sext179(dest & 0x70000000u);
        r.a1 = sext179(kData_Word_StoreImageFlag_t179);
        r.a2 = 0x70000000u;
        r.publish();
        (void)SleepThread();
    }
    r.a0 = 1u;
    r.a1 = sext179(static_cast<uint32_t>(dmaId));
    r.publish();
    (void)RemoveDmacHandler(1u, r.a1);

    const auto fifoFailed = [] {
        print179(kData_Str_StoreImageIntrVif_t179);
        resetAfterTimeout179();
        return -1;
    };
    r.a2 = 0u;
    bool waited = false;
    if (p.rest != 0u)
    {
        uint32_t to = dest + (p.quads << 4u);
        for (uint32_t i = 0u; i < p.rest; ++i, to += 16u)
        {
            if (!waitFqc179(spins, waited))
                return fifoFailed();
            if (waited)
            {
                r.a0 = kFqc179;
                r.a3 = kTimeout179;
            }
            store128(to, load128(kVif1Fifo179));
        }
        r.a1 = sext179(dest + ((p.quads + p.rest) << 4u));
        r.a2 = p.rest;
    }
    if (p.tail != 0u)
    {
        r.a0 = kFqc179;
        if (!waitFqc179(spins, waited))
            return fifoFailed();
        if (waited)
            r.a1 = kTimeout179;
        store128(buffer, load128(kVif1Fifo179));
        const uint32_t to = dest + ((p.quads + p.rest) << 4u);
        copyTail179(to, buffer, p.tail);
        r.a0 = sext179(to + p.tail - 1u);
        r.a1 = sext179(to);
        r.a2 = 0u;
        if (static_cast<int32_t>(p.drain) > 0)
        {
            r.a3 = kVif1Fifo179;
            for (int32_t i = 0; i < static_cast<int32_t>(p.drain); ++i)
            {
                if (!waitFqc179(spins, waited))
                    return fifoFailed();
                if (waited)
                {
                    r.a0 = kFqc179;
                    r.a1 = kTimeout179;
                }
                store128(buffer, load128(kVif1Fifo179));
            }
            r.a2 = p.drain;
        }
    }
    store<uint32_t>(kVif1Stat179, 0u);
    r.a0 = load<uint64_t>(savedImr);
    store<uint64_t>(kGsBusdir179, 0u);
    r.publish();
    (void)Sce_SwapGsImr_C05126(r.a0);
    const __m128i quad = load128(kData_Quad_StoreImageIntrFifo_t179);
    store<uint64_t>(kGsCsr179, 2u);
    store128(kVif1Fifo179, quad);
    return 0;
}

GA2_END_DISC_NS
