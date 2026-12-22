// t198: three small libmpeg routines on the IPU: the 32-bit flush, the byte boundary flush and the macroblock address
// increment decoder. flushByteBoundary and _sceMpegMbAddressIncrement are SDK symbol database matches.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x002582b0, mugen-1 0x00271eb0, mugen-2 0x00259d60, eigou-1 0x0027ec30, eigou-2 0x00272f20; cluster C05330
// Descriptive name: a tail jump to C05328 with 32 as the command.
int32_t Sce_MpegFlush32Bits_C05330(gptr<void> dec)
{
    return Sce_MpegFlushBuffer_C05328(dec, 0x20u);
}

// orig zettai 0x002582b8, mugen-1 0x00271eb8, mugen-2 0x00259d68, eigou-1 0x0027ec38, eigou-2 0x00272f28; cluster C05331
// flushByteBoundary: waits for the IPU, then flushes the bits up to the next byte of the stream (IPU_BP). On a byte
// boundary nothing is sent and v0 is the address of IPU_BP, as the original leaves it. Frame 0x20: s0 +0, ra +0x10.
int32_t flushByteBoundary(gptr<void> dec)
{
    uint32_t bits = 0u;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x10, w114::kRa);
        (void)_waitIpuIdle(dec);
        bits = (0u - (::ga2::load<uint32_t>(0x10002020u) & 7u)) & 7u;
    }
    if (bits == 0u)
        return 0x10002020;
    return Sce_MpegFlushBuffer_C05328(dec, bits);
}

// orig zettai 0x00255978, mugen-1 0x0026f578, mugen-2 0x00257428, eigou-1 0x0027c2f8, eigou-2 0x002705e8; cluster C05300
// _sceMpegMbAddressIncrement: decodes macroblock_address_increment with the IPU's VDEC (command 0x30000000), adding up
// the escape codes (0x23: 33 and go on) and skipping the stuffing code (0x22). An invalid code (0) is either the
// stuffing before a start code (flag word +0x858 set and the next 11 bits are 15: flush and go on) or an error, which
// returns 1. +0x848 keeps IPU_TOP, +0x84c the bits it holds, +0x12c whether the code was 0. Frame 0x70.
int32_t _sceMpegMbAddressIncrement(gptr<void> dec)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x50, w114::kS5);
    w114::save(frame, 0x40, w114::kS4);
    w114::save(frame, 0x30, w114::kS3);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x60, w114::kRa);
    w114::save(frame, 0x00, w114::kS0);
    uint32_t sum = 0u;
    for (;;)
    {
        (void)Sce_WaitIpuIdle_C05306(dec);
        ::ga2::store<uint32_t>(0x10002000u, 0x30000000u);
        field<uint32_t>(dec, 0x82c) = 0x30000000u;
        field<uint32_t>(dec, 0x828) = 0u;
        const uint32_t word = static_cast<uint32_t>(_sceMpegWaitIpuIdle64(dec));
        const uint32_t pointer = ::ga2::load<uint32_t>(0x10002020u);
        const uint64_t top = ::ga2::load<uint64_t>(0x10002030u);
        field<uint32_t>(dec, 0x848) = static_cast<uint32_t>(top);
        if (static_cast<int64_t>(top) < 0)
            field<uint32_t>(dec, 0x84c) = (0x20u - (pointer & 0x1fu)) & 0x1fu;
        else
            field<uint32_t>(dec, 0x84c) = 0x20u;
        const int32_t code = static_cast<int16_t>(static_cast<uint16_t>(word));
        field<uint32_t>(dec, 0x12c) = word == 0u ? 1u : 0u;
        if (code == 0x22)
        {
            ::ga2::abi::spin();
            continue;
        }
        if (static_cast<uint32_t>(code) < 0x23u)
        {
            if (code == 0)
            {
                const uint32_t next = _sceMpegPeepBit_C05304(dec, 0xb);
                if (field<uint32_t>(dec, 0x858) != 0u && next == 0xfu)
                {
                    (void)Sce_MpegFlushBufThunk_C05307(dec, 0xbu);
                    ::ga2::abi::spin();
                    continue;
                }
                (void)_sceMpegError1(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(dec.addr))),
                                     kData_Str_MbIncrement_t198, 0u, 0u, 0u, 0u, 0u, 0u);
                field<uint32_t>(dec, 0x12c) = 1u;
                return 1;
            }
        }
        else if (code == 0x23)
        {
            sum += 0x21u;
            ::ga2::abi::spin();
            continue;
        }
        return static_cast<int32_t>(sum + static_cast<uint32_t>(code));
    }
}
GA2_END_DISC_NS
