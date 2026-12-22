// Wave t169, sdk: the functions that drive DMA controller registers. setD3_CHCR, setD4_CHCR, sceDmaPause are SDK symbol
// database matches. Every register access of the listing, in its order and width.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t169.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    constexpr uint32_t kDEnableR169 = 0x1000f520u;
    constexpr uint32_t kDEnableW169 = 0x1000f590u;

    // D_ENABLEW = D_ENABLER | 0x10000 (suspend), CHCR = value, D_ENABLEW = D_ENABLER & ~0x10000, interrupts off around it;
    // EIntr only when DIntr returned non-zero.
    int32_t writeChcr169(uint32_t chcr, uint32_t value)
    {
        const int32_t wasEnabled = DIntr();
        store<uint32_t>(kDEnableW169, load<uint32_t>(kDEnableR169) | 0x10000u);
        store<uint32_t>(chcr, value);
        store<uint32_t>(kDEnableW169, load<uint32_t>(kDEnableR169) & 0xfffeffffu);
        if (wasEnabled != 0)
            return EIntr();
        return wasEnabled;
    }
}

// orig zettai 0x00258528, mugen-1 0x00272128, mugen-2 0x00259fd8, eigou-1 0x0027eea8, eigou-2 0x00273198; cluster C05335
// setD3_CHCR(value) (SDK symbol match): D3_CHCR (from IPU, 0x1000b000) = value with the DMA controller suspended.
int32_t setD3_CHCR(uint32_t value)
{
    return writeChcr169(0x1000b000u, value);
}

// orig zettai 0x002585a0, mugen-1 0x002721a0, mugen-2 0x0025a050, eigou-1 0x0027ef20, eigou-2 0x00273210; cluster C05336
// setD4_CHCR(value) (SDK symbol match; a second copy of C05340 in the IPU library): D4_CHCR (to IPU, 0x1000b400) = value.
int32_t setD4_CHCR_C05336(uint32_t value)
{
    return writeChcr169(0x1000b400u, value);
}

// orig zettai 0x00249258, mugen-1 0x00262e58, mugen-2 0x0024ad08, eigou-1 0x0026fbd0, eigou-2 0x00263ec8; cluster C05143
// sceDmaPause(channel) (SDK symbol match): `channel` is the address of a D_CHCR register. With interrupts off and the DMA
// controller suspended (only when D_ENABLER bit 16 is clear), clears its STR bit, then puts D_ENABLEW back to the value
// D_ENABLER had. D_CTRL is read and not used. Returns the CHCR value as it was. (The listing's last five words are another
// leaf that nothing in this function reaches.)
int32_t sceDmaPause(gptr<uint32_t> channel)
{
    const int32_t wasEnabled = DIntr();
    const uint32_t enabler = load<uint32_t>(kDEnableR169);
    if ((enabler & 0x10000u) == 0u)
        store<uint32_t>(kDEnableW169, enabler | 0x10000u);
    (void)load<uint32_t>(0x1000e000u);
    const uint32_t old = load<uint32_t>(channel.addr);
    store<uint32_t>(channel.addr, old & 0xfffffeffu);
    store<uint32_t>(kDEnableW169, enabler);
    if (wasEnabled != 0)
        (void)EIntr();
    return static_cast<int32_t>(old);
}

// orig zettai 0x00248c40, mugen-1 0x00262840, mugen-2 0x0024a6f0, eigou-1 0x0026f5b8, eigou-2 0x002638b0; cluster C05133
// sceDmaReset(mode) (SDK symbol match): for each of the ten channels whose flag word is non-zero, zeroes SADR, CHCR, TADR,
// MADR, ASR1 and ASR0 (offsets 0x80, 0, 0x30, 0x10, 0x50, 0x40 of the base in the channel table); clears D_STAT (writes
// 0xff1f, then the mask bits it reads back); sets up a zeroed sceDmaEnv on the stack and passes it to sceDmaPutEnv; with
// mode 1 (the whole 64 bits) sets D_CTRL.DMAE. Returns the DMAE bit D_CTRL had on entry. Frame 0x50: env at +0.
int32_t sceDmaReset(int64_t mode)
{
    const int32_t wasEnabled = static_cast<int32_t>(load<uint32_t>(0x1000e000u) & 1u);
    for (uint32_t i = 0u; i < 10u; ++i)
    {
        if (load<uint32_t>(kData_Obj_DmaResetFlags_t169 + 4u * i) == 0u)
            continue;
        const uint32_t base = load<uint32_t>(kData_Obj_DmaChannelTable_t169 + 4u * i);
        store<uint32_t>(base + 0x80u, 0u);
        store<uint32_t>(base, 0u);
        store<uint32_t>(base + 0x30u, 0u);
        store<uint32_t>(base + 0x10u, 0u);
        store<uint32_t>(base + 0x50u, 0u);
        store<uint32_t>(base + 0x40u, 0u);
    }
    store<uint32_t>(0x1000e010u, 0xff1fu);
    const uint32_t status = load<uint32_t>(0x1000e010u);
    store<uint32_t>(0x1000e010u, status & 0xff1f0000u);
    {
        ::ga2::GuestFrame frame(0x50u);
        memclr(gptr<void>(frame.addr()), 0x14);
        (void)sceDmaPutEnv(gptr<void>(frame.addr()));
    }
    if (mode == 1)
        store<uint32_t>(0x1000e000u, load<uint32_t>(0x1000e000u) | 1u);
    return wasEnabled;
}

// orig zettai 0x00250538, mugen-1 0x0026a138, mugen-2 0x00251fe8, eigou-1 0x00276eb0, eigou-2 0x0026b1a8; cluster C05276
// _ch3dmaCSC(cause, work) (SDK symbol match): the from-IPU DMA handler of the colour conversion. work: +0 interrupts taken,
// +4 done, +8 blocks left, +0xc destination, +0x10 interrupts expected. Acknowledges D_STAT channel 3 and counts. While the
// channel still has work (D3_QWC or CHCR.STR) nothing else happens but +4 = 1 (also the flag's value when QWC is non-zero).
// Otherwise the next part starts: 0x3ff blocks (0xffc0 qwords) while more than the last interrupt remains, the rest for
// the last one. Ends with sync, ei; returns 0.
int32_t _ch3dmaCSC(int32_t cause, gptr<void> work)
{
    (void)cause;
    store<uint32_t>(0x1000e010u, 8u);
    const uint32_t taken = field<uint32_t>(work, 0x0u) + 1u;
    field<uint32_t>(work, 0x0u) = taken;
    if (load<uint32_t>(0x1000b020u) != 0u || (load<uint32_t>(0x1000b000u) & 0x100u) != 0u)
    {
        field<uint32_t>(work, 0x4u) = 1u;
    }
    else
    {
        const int32_t last = static_cast<int32_t>(field<uint32_t>(work, 0x10u) - 1u);
        const int32_t now = field<int32_t>(work, 0x0u);
        if (now < last)
        {
            store<uint32_t>(0x1000b010u, field<uint32_t>(work, 0xcu));
            store<uint32_t>(0x1000b020u, 0xffc0u);
            store<uint32_t>(0x1000b000u, 0x100u);
            store<uint32_t>(0x10002000u, 0x700003ffu);
            field<uint32_t>(work, 0xcu) = (field<uint32_t>(work, 0xcu) + 0x000ffc00u) & 0x0fffffffu;
        }
        else if (field<int32_t>(work, 0x0u) == last)
        {
            const uint32_t count = field<uint32_t>(work, 0x0u);
            const uint32_t left = field<uint32_t>(work, 0x8u);
            const uint32_t destination = field<uint32_t>(work, 0xcu);
            field<uint32_t>(work, 0x8u) = left - ((count << 10) - count);
            store<uint32_t>(0x1000b010u, destination);
            store<uint32_t>(0x1000b020u, field<uint32_t>(work, 0x8u) << 6);
            store<uint32_t>(0x1000b000u, 0x100u);
            store<uint32_t>(0x10002000u, field<uint32_t>(work, 0x8u) | 0x70000000u);
        }
    }
    ::ga2::cop0::sync();
    ::ga2::cop0::ei();
    return 0;
}

// orig zettai 0x0024f3e0, mugen-1 0x00268fe0, mugen-2 0x00250e90, eigou-1 0x00275d58, eigou-2 0x0026a050; cluster C05269
// _cpr8(dec, request) (SDK symbol match): copies the picture's planes through the scratchpad by DMA. request: +0 source,
// +0xc rows, +0x10 columns. dec: +0xec destination, +0xf4 a second width, +0xf8 the plane step, +0x184 the format. Format 3
// or a zero +0xf4 gives one pass of rows blocks of columns * 0x180 bytes (the destination stride by +0xf4 >> 4 when set);
// otherwise two passes of (columns >> 1) * 0x180 bytes with destination stride (+0xf4 >> 4) * 0xc0. Each block goes to the
// scratchpad (channel 9, D9_CHCR = 0x101) and back to the destination (channel 8, 0x100); both starts run with interrupts
// off and are waited for (D9_CHCR.STR, D8_CHCR.STR, then D8_QWC). Frame 0xb0: dec +0, passes +4, destination +8.
// v0 is left holding dec +0xf8.
int32_t _cpr8(gptr<void> dec, gptr<void> request)
{
    constexpr uint32_t kD8Chcr = 0x1000d000u, kD8Madr = 0x1000d010u, kD8Qwc = 0x1000d020u, kD8Sadr = 0x1000d080u;
    constexpr uint32_t kD9Chcr = 0x1000d400u, kD9Madr = 0x1000d410u, kD9Qwc = 0x1000d420u, kD9Sadr = 0x1000d480u;

    ::ga2::GuestFrame frame(0xb0u);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, dec.addr);
    uint32_t source = field<uint32_t>(request, 0x0u) & 0x0fffffffu;
    const uint32_t destination = field<uint32_t>(dec, 0xecu) & 0x0fffffffu;
    const int32_t format = field<int32_t>(dec, 0x184u);
    store<uint32_t>(sp + 8u, destination);

    const auto times = [](int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a) * static_cast<uint32_t>(b)); };
    const int32_t width = field<int32_t>(dec, 0xf4u);
    int32_t blockBytes, stride;
    if (format != 3 && width != 0)
    {
        const int32_t columns = field<int32_t>(request, 0x10u);
        stride = times(width >> 4, 0xc0);
        blockBytes = times(columns >> 1, 0x180);
        store<uint32_t>(sp + 4u, 2u);
    }
    else
    {
        const int32_t columns = field<int32_t>(request, 0x10u);
        blockBytes = times(columns, 0x180);
        stride = width != 0 ? times(width >> 4, 0x180) : blockBytes;
        store<uint32_t>(sp + 4u, 1u);
    }
    const uint32_t qwc = static_cast<uint32_t>(blockBytes >> 4);

    int32_t rows = field<int32_t>(request, 0xcu);
    int32_t step = 0;
    int32_t pass = 0;
    do // the pass count is 1 or 2
    {
        uint32_t to = load<uint32_t>(sp + 8u);
        int32_t row = 0;
        if (rows > 0)
        {
            do
            {
                int32_t wasEnabled = DIntr();
                store<uint32_t>(kD9Sadr, 0u);
                store<uint32_t>(kD9Madr, source);
                store<uint32_t>(kD9Qwc, qwc);
                store<uint32_t>(kD9Chcr, 0x101u);
                if (wasEnabled != 0)
                    (void)EIntr();
                const uint32_t nextSource = source + static_cast<uint32_t>(blockBytes);
                ++row;
                const uint32_t nextTo = to + static_cast<uint32_t>(stride);
                while ((load<uint32_t>(kD9Chcr) & 0x100u) != 0u)
                    ::ga2::abi::spin(8u);

                wasEnabled = DIntr();
                store<uint32_t>(kD8Sadr, 0u);
                store<uint32_t>(kD8Madr, to);
                store<uint32_t>(kD8Qwc, qwc);
                store<uint32_t>(kD8Chcr, 0x100u);
                if (wasEnabled != 0)
                    (void)EIntr();
                rows = field<int32_t>(request, 0xcu);
                while ((load<uint32_t>(kD8Chcr) & 0x100u) != 0u)
                    ::ga2::abi::spin(8u);
                while (load<uint32_t>(kD8Qwc) != 0u)
                    ::ga2::abi::spin(8u);

                to = nextTo;
                source = nextSource;
            } while (row < rows);
        }
        ++pass;
        step = field<int32_t>(gptr<void>(load<uint32_t>(sp)), 0xf8u);
        store<uint32_t>(sp + 8u, load<uint32_t>(sp + 8u) + static_cast<uint32_t>(times(step, 0xc0)));
    } while (pass < load<int32_t>(sp + 4u));
    return step;
}
GA2_END_DISC_NS
