// Wave t123, sdk: libmpeg's _sceMpegErrorBdec (C05287, the IPU/DMA reset after a bitstream decode error) and _skipMB0 (C05308,
// the skipped macroblock handler of the decoder state).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t123.h"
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
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x00253600, mugen-1 0x0026d200, mugen-2 0x002550b0, eigou-1 0x00279f78, eigou-2 0x0026e270; cluster C05287
// SDK symbol _sceMpegErrorBdec (SDK symbol database match). `mpeg` is the libmpeg object. It reports an error string through
// _sceMpegError (a1 replaced by the string, a0 and a2..t3 passed on untouched), then tells the callback owner (word +0x868, read
// anew for each call, sign-extended) about the events 2 and 3 through _sceMpegDispatchMpegCallback with the event word at the
// frame's +0 (IPU_CTRL = 0x40000000 written between the two), and stops IPU-from DMA channel 3: with interrupts disabled (DIntr)
// D_ENABLE is set with bit 16 (suspend), D3_CHCR = 0, bit 16 cleared again, EIntr when DIntr said they were enabled, D3_QWC = 0.
// v0 is whatever the last store leaves: void. Frame 0x40: event word +0, s0 +0x20, ra +0x30.
void _sceMpegErrorBdec(uint64_t mpeg, uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6,
                       uint64_t arg7)
{
    (void)arg1; // a1 is replaced by the message below
    ::ga2::GuestFrame frame(0x40u);
    ::ga2::store<uint64_t>(frame.addr() + 0x20u, gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x30u, gpr(31u));
    const gptr<void> object(static_cast<uint32_t>(mpeg));
    (void)_sceMpegError(mpeg, kData_Str_2ee6c0_t123, arg2, arg3, arg4, arg5, arg6, arg7);
    ::ga2::store<uint32_t>(frame.addr(), 2u);
    (void)_sceMpegDispatchMpegCallback(widen(field<uint32_t>(object, 0x868u)), gptr<int32_t>(frame.addr()));
    ::ga2::store<uint32_t>(0x10002010u, 0x40000000u); // IPU_CTRL
    ::ga2::store<uint32_t>(frame.addr(), 3u);
    (void)_sceMpegDispatchMpegCallback(widen(field<uint32_t>(object, 0x868u)), gptr<int32_t>(frame.addr()));
    const int32_t wasEnabled = DIntr();
    ::ga2::store<uint32_t>(0x1000f590u, ::ga2::load<uint32_t>(0x1000f520u) | 0x10000u);
    ::ga2::store<uint32_t>(0x1000b000u, 0u);
    ::ga2::store<uint32_t>(0x1000f590u, ::ga2::load<uint32_t>(0x1000f520u) & 0xfffeffffu);
    if (wasEnabled != 0)
        (void)EIntr();
    ::ga2::store<uint32_t>(0x1000b020u, 0u);
}

// orig zettai 0x00256028, mugen-1 0x0026fc28, mugen-2 0x00257ad8, eigou-1 0x0027c9a8, eigou-2 0x00270c98; cluster C05308
// SDK symbol _skipMB0 (SDK symbol database match). `dec` is the decoder: the word +0x6dc of its current picture slot
// (slot index +0x820, 0x140 bytes per slot) and +0x1c0 are set to 1. The word +0x160 == 2 clears four words of `out0` (+0, +4, +0x10,
// +0x14); the word +0x184 == 3 stores 2 to *out1, otherwise 1 to *out1 and (+0x184 == 2, read again after that store) to *out2[0]
// and *out2[1]. When +0x160 (read again) is 1, _sceMpegError(dec, string, a2, a3, 2, 1, t2, t3) runs, t2 being the low word of
// slot index * 0x140 (sign-extended) the way the original leaves it; the result is then 0, else 1. Finally bit 0 of *flags is
// cleared. Frame 0x20: s0 +0, ra +0x10. Parameters: a0 dec, a1 out0, a2 out1, a3 out2, t0 flags, t1/t2 unused (overwritten), t3 passed on.
int32_t _skipMB0(uint64_t dec, gptr<uint32_t> out0, uint64_t out1, uint64_t out2, gptr<uint32_t> flags, uint64_t arg5, uint64_t arg6,
                 uint64_t arg7)
{
    (void)arg5;
    (void)arg6;
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(31u));
    const gptr<void> d(static_cast<uint32_t>(dec));
    const uint32_t slot = static_cast<uint32_t>(field<int32_t>(d, 0x820u)) * 0x140u;
    const uint32_t t2 = slot;
    field<uint32_t>(gptr<void>(slot + d.addr), 0x6DCu) = 1u;
    field<uint32_t>(d, 0x1C0u) = 1u;
    int32_t result = 1; // t1
    if (field<int32_t>(d, 0x160u) == 2)
    {
        field<uint32_t>(out0, 0u) = 0u;
        field<uint32_t>(out0, 0x14u) = 0u;
        field<uint32_t>(out0, 0x10u) = 0u;
        field<uint32_t>(out0, 4u) = 0u;
    }
    if (field<int32_t>(d, 0x184u) == 3)
    {
        field<uint32_t>(gptr<void>(static_cast<uint32_t>(out1)), 0u) = 2u;
    }
    else
    {
        field<uint32_t>(gptr<void>(static_cast<uint32_t>(out1)), 0u) = 1u;
        const uint32_t equalTwo = field<int32_t>(d, 0x184u) == 2 ? 1u : 0u;
        field<uint32_t>(gptr<void>(static_cast<uint32_t>(out2)), 0u) = equalTwo;
        field<uint32_t>(gptr<void>(static_cast<uint32_t>(out2)), 4u) = equalTwo;
    }
    if (field<int32_t>(d, 0x160u) == 1)
    {
        (void)_sceMpegError(dec, kData_Str_2ee7d0_t123, out1, out2, 2u, 1u, widen(t2), arg7);
        result = 0;
    }
    field<uint32_t>(flags, 0u) = field<uint32_t>(flags, 0u) & 0xfffffffeu;
    return result;
}

GA2_END_DISC_NS
