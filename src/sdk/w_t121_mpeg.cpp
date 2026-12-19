// Wave t121, sdk: _sceMpegError1 (C05289), the printf-style front end of the libmpeg error path.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x253720, mugen-1 0x26d320, mugen-2 0x2551d0, eigou-1 0x27a098, eigou-2 0x26e390; cluster C05289
// SDK symbol _sceMpegError1 (SDK symbol database match). Formats (format, arg2, arg4..arg7) with sceSnprintf into a 0x100 byte
// buffer at the bottom of a 0x120 byte frame (s0 = mpeg at +0x100, ra at +0x110): sceSnprintf(buffer, 0x100, a1, a2, t0..t3)
// (a3 is overwritten by the a2 move and never used), then _sceMpegError(mpeg, buffer, a2..t3 as the formatter left them). The
// whole register mpeg is kept in s0. v0 is _sceMpegError's.
uint64_t _sceMpegError1(uint64_t mpeg, uint64_t format, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6,
                        uint64_t arg7)
{
    (void)arg3;
    ::ga2::GuestFrame frame(0x120u);
    ::ga2::store<uint64_t>(frame.addr() + 0x100u, mpeg);
    ::ga2::store<uint64_t>(frame.addr() + 0x110u, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(31))));
    (void)sceSnprintf(::ga2::gptr<char>(frame.addr()), 0x100u, format, arg2, arg4, arg5, arg6, arg7);
    const auto reg = [](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); };
    // a2, a3, t0..t3 as the formatter returned them (the jal passes them on untouched)
    return _sceMpegError(mpeg, frame.addr(), reg(6u), reg(7u), reg(8u), reg(9u), reg(10u), reg(11u));
}

GA2_END_DISC_NS
