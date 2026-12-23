// Wave t177, sdk: the initialisation routines sceMpegInit, InitTimer and sceGsResetGraph (names from the SDK symbol
// database match).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t177.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // lw / addiu results are sign-extended into a 64-bit argument register
    uint64_t sx177(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x0024ec88, mugen-1 0x00268888, mugen-2 0x00250738, eigou-1 0x00275600, eigou-2 0x002698f8; cluster C05247
// sceMpegInit: with interrupts off, suspends the DMA controller, clears STR of the two IPU channels and resumes it; then
// zeroes both QWC registers and initialises the IPU. Returns 1.
int32_t sceMpegInit()
{
    constexpr uint32_t kEnableRead = 0x1000f520u, kEnableWrite = 0x1000f590u;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const int32_t wasEnabled = DIntr();
    store<uint32_t>(kEnableWrite, load<uint32_t>(kEnableRead) | 0x10000u);
    store<uint32_t>(0x1000b000u, load<uint32_t>(0x1000b000u) & 0xfffffeffu);
    store<uint32_t>(0x1000b400u, load<uint32_t>(0x1000b400u) & 0xfffffeffu);
    store<uint32_t>(kEnableWrite, load<uint32_t>(kEnableRead) & 0xfffeffffu);
    if (wasEnabled != 0)
        (void)EIntr();
    store<uint32_t>(0x1000b020u, 0u);
    store<uint32_t>(0x1000b420u, 0u);
    (void)sceIpuInit();
    return 1;
}

// orig zettai 0x00279638, mugen-1 0x00295238, mugen-2 0x0027b0f8, eigou-1 0x002a1fb8, eigou-2 0x002962b8; cluster C05993
// InitTimer: refuses (0x80008001) when a handler id is already stored (state +8 not negative). Clears the state's doubleword
// and +0x10, clears the 8 KiB node block (state +0x14) and links its 128 nodes of 64 bytes, runs C06023, installs the
// Timer 2 interrupt handler (C06000); a negative id returns 0x80009021. Then with interrupts off sets T2_MODE from its old
// value without bits 0..1, or'ed with `mode` and 0x300; when bit 7 (counting) is clear also zeroes COUNT, sets COMP to
// 0xffff and adds 0xc80. Enables the interrupt. Returns 0.
int32_t InitTimer(uint64_t mode)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler = 0x00279bd8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler = 0x002957d8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kHandler = 0x0027b698u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler = 0x002a2558u;
#else
    constexpr uint32_t kHandler = 0x00296858u;
#endif
    constexpr uint32_t kT2Mode = 0x10001010u;
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x40, w114::kS4);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x50, w114::kRa);
    w114::save(frame, 0x30, w114::kS3);
    w114::save(frame, 0x00, w114::kS0);
    const gptr<void> state(kData_TimerState_t177);
    if (field<int32_t>(state, 0x8u) >= 0)
        return static_cast<int32_t>(0x80008001u);
    const uint32_t nodes = kData_TimerNodes_t177;
    field<uint64_t>(state, 0x0u) = 0u;
    field<uint32_t>(state, 0x10u) = 0u;
    (void)Libc_memset(gptr<void>(nodes), 0, 0x2000u);
    field<uint32_t>(state, 0x14u) = nodes;
    for (uint32_t n = 128u; n != 0u; --n)
        store<uint32_t>(nodes + (n - 1u) * 64u, nodes + n * 64u);
    store<uint32_t>(nodes + 0x1fc0u, 0u);
    (void)Sce_InitNodeList64();
    const int32_t id = AddIntcHandler2(11u, sx177(kHandler), 0u, 0u);
    if (id < 0)
        return static_cast<int32_t>(0x80009021u);
    field<int32_t>(state, 0x8u) = id;
    const int32_t wasEnabled = DIntr();
    const uint64_t old = sx177(load<uint32_t>(kT2Mode));
    uint64_t value = (old & 0xfffffffffffffffcull) | mode | 0x300u;
    if ((value & 0x80u) == 0u)
    {
        value |= 0xc80u;
        Sce_SetTimer2Count_C05990(0u);
        Sce_SetTimer2Compare_C05992(0xffffu);
    }
    // SetT2 behind it returns through ErrorEPC, where the return address stays: the original's is the one of this call.
    auto &ra = ::ga2::g_env.ctx->r[31];
    const __m128i savedRa = ra;
    ::ga2::abi::setScalarReg(ra, kAddr_InitTimer + 0x118u);
    Sce_SetTimer2Mode_C05991(value);
    ra = savedRa;
    (void)EnableIntc(11u);
    if (wasEnabled != 0)
        (void)EIntr();
    return 0;
}

// orig zettai 0x00247c60, mugen-1 0x00261860, mugen-2 0x00249710, eigou-1 0x0026e5d8, eigou-2 0x002628d0; cluster C05119
// sceGsResetGraph (the arguments are used as signed 16-bit values). Mode 0: resets the GS (CSR = 0x200), records
// interlace / video mode / field mode and the GS revision in the SDK's parameter block (C05120), masks all GS interrupts,
// removes a stored vertical-blank handler (block +8 id present, +0xc its id), and tail-jumps to SetGsCrt. Mode 5: the same
// record and SetGsCrt without the reset. Mode 1: flushes (CSR = 0x100) and returns 0x12001000. Negative modes return 1,
// every other mode 5 (the values left in v0).
int32_t sceGsResetGraph(int32_t mode, int32_t interlace, int32_t video, int32_t fieldMode)
{
    constexpr uint32_t kCsr = 0x12001000u;
    const int32_t m = static_cast<int16_t>(mode);
    const int32_t inter = static_cast<int16_t>(interlace);
    const int32_t omode = static_cast<int16_t>(video);
    const int32_t ffmd = static_cast<int16_t>(fieldMode);
    uint64_t a0 = 0u, a1 = 0u, a2 = 0u;
    {
        ::ga2::GuestFrame frame(0x50u);
        w114::save(frame, 0x30, w114::kS3);
        w114::save(frame, 0x20, w114::kS2);
        w114::save(frame, 0x10, w114::kS1);
        w114::save(frame, 0x40, w114::kRa);
        w114::save(frame, 0x00, w114::kS0);
        if (m == 1)
        {
            store<uint64_t>(kCsr, 0x100u);
            return static_cast<int32_t>(kCsr);
        }
        if (m != 0 && m != 5)
            return m < 0 ? 1 : 5;
        const gptr<void> parameters = Game_AddressConstant_C05120();
        if (m == 0)
        {
            store<uint64_t>(kCsr, 0x200u);
            field<uint16_t>(parameters, 0x0u) = static_cast<uint16_t>(inter);
            const uint64_t csr = load<uint64_t>(kCsr);
            field<uint16_t>(parameters, 0x2u) = static_cast<uint16_t>(omode);
            field<uint16_t>(parameters, 0x6u) = static_cast<uint16_t>((csr >> 16u) & 0xffu);
            (void)GsPutIMR(0xff00u);
            const uint32_t installed = field<uint32_t>(parameters, 0x8u);
            field<uint16_t>(parameters, 0x4u) = static_cast<uint16_t>(ffmd != 0 ? 1u : 0u);
            if (installed != 0u)
            {
                (void)DisableIntc(2u);
                (void)RemoveIntcHandler(2u, sx177(field<uint32_t>(parameters, 0xcu)));
                field<uint32_t>(parameters, 0xcu) = 0u;
                field<uint32_t>(parameters, 0x8u) = 0u;
            }
        }
        else
        {
            const uint64_t csr = load<uint64_t>(kCsr);
            field<uint16_t>(parameters, 0x4u) = static_cast<uint16_t>(ffmd != 0 ? 1u : 0u);
            field<uint16_t>(parameters, 0x0u) = static_cast<uint16_t>(inter);
            field<uint16_t>(parameters, 0x2u) = static_cast<uint16_t>(omode);
            field<uint16_t>(parameters, 0x6u) = static_cast<uint16_t>((csr >> 16u) & 0xffu);
        }
        a0 = static_cast<uint64_t>(inter & 1);
        a1 = static_cast<uint64_t>(omode & 0xff);
        a2 = static_cast<uint64_t>(ffmd & 1);
    }
    // the frame is gone: a tail jump
    return SetGsCrt(a0, a1, a2);
}
GA2_END_DISC_NS
