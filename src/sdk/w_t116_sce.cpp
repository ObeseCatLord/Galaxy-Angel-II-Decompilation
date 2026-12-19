// Wave t116, sdk: _sceMpegError (C05288), the libmpeg error path that dispatches to the callback table or prints the message.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x002536c8, mugen-1 0x0026d2c8, mugen-2 0x00255178, eigou-1 0x0027a040, eigou-2 0x0026e338; cluster C05288
// SDK symbol _sceMpegError (SDK symbol database match). `mpeg` is the libmpeg object: when its word +0x868 (the callback owner,
// tested first) and the whole register `mpeg` and its word +0xc are all nonzero, the owner is passed to
// _sceMpegDispatchMpegCallback(owner, &event) with the two words of the 0x20-byte frame set to {0, low word of `message`}
// (the callback sees event number 0); otherwise the message goes to Sce_PrintMpegError_C05285 (a0 = message = the original's a1;
// a2..t3 are passed on untouched). v0 is the callee's whole result. Frame 0x20 with ra at +0x10.
uint64_t _sceMpegError(uint64_t mpeg, uint64_t message, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6,
                       uint64_t arg7)
{
    using ::ga2::field;
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(31))));
    const gptr<void> object(static_cast<uint32_t>(mpeg));
    const uint32_t owner = field<uint32_t>(object, 0x868u);
    if (owner == 0u || mpeg == 0u || field<uint32_t>(object, 0xcu) == 0u)
        return static_cast<uint64_t>(Sce_PrintMpegError_C05285(message, message, arg2, arg3, arg4, arg5, arg6, arg7));
    ::ga2::store<uint32_t>(frame.addr() + 4u, static_cast<uint32_t>(message));
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    return _sceMpegDispatchMpegCallback(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(owner))),
                                        gptr<int32_t>(frame.addr()));
}

GA2_END_DISC_NS
