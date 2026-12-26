#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t kErrorFormat[5] = {0x2ee500u, 0x30bca0u, 0x2f01a0u, 0x31a510u, 0x30d130u};
constexpr uint32_t kDiagnosticAborted[5] = {0x2ee540u, 0x30bce0u, 0x2f01e0u, 0x31a550u, 0x30d170u};

uint64_t sx(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}
uint64_t rawReg(unsigned reg)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg)));
}
}

// orig zettai 0x24e4e0, mugen-1 0x2680e0, mugen-2 0x24ff90, eigou-1 0x274e58, eigou-2 0x269150; cluster C05243
// SDK symbol _getpic. The frame is 0x50; _decodeOrSkip is called with the listing's three integer arguments.
int32_t _getpic(gptr<void> mpeg)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x10u, 17u);
    w114::save(frame, 0x20u, 18u);
    w114::save(frame, 0x30u, 19u);
    w114::save(frame, 0x40u, 31u);

    const uint32_t mp = mpeg.addr;
    const uint32_t dec = load<uint32_t>(mp + 0x40u);
    const uint32_t flags = load<uint32_t>(dec + 0xecu);
    if ((flags & 0x3fu) != 0u) {
        store<uint32_t>(dec, 0u);
        (void)_sceMpegError1(sx(dec), sx(kErrorFormat[GA2_DISC]), sx(flags), rawReg(7u), rawReg(8u), rawReg(9u),
                             rawReg(10u), rawReg(11u));
        return -1;
    }
    if (load<uint32_t>(dec + 0x878u) != 0u) {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kDiagnosticAborted[GA2_DISC]), rawReg(5u),
                                                   sx(flags), rawReg(7u), rawReg(8u), rawReg(9u), rawReg(10u), rawReg(11u));
        return -1;
    }

    store<uint32_t>(dec + 0x834u, 0u);
    int32_t previous = 0;
    uint32_t pictureType = 1u;
    for (;;) {
        if (previous != -1) {
            pictureType = static_cast<uint32_t>(_sceMpegNextHeader(gptr<void>(dec)));
            if (static_cast<int32_t>(pictureType) < 0)
                return -1;
            if (pictureType != 0u && load<uint32_t>(dec + 0x184u) != load<uint32_t>(dec + 0xe8u) &&
                load<uint32_t>(dec + 0x858u) != 0u)
                continue;
        }

        if (pictureType < 5u) {
            if (pictureType == 0u) {
                (void)_sceMpegFlush(mpeg);
                store<uint32_t>(dec, 1u);
            } else {
                uint32_t first = 0u;
                if (pictureType == 1u) {
                    store<uint32_t>(dec + 0xbcu, 0u);
                    store<uint32_t>(dec + 0xb8u, 0u);
                    store<uint32_t>(dec + 0xb4u, 0u);
                    previous = _decodeOrSkip(mpeg, 0,
                        static_cast<int32_t>(load<uint32_t>(dec + 0xa8u)));
                    store<uint32_t>(dec + 0xb4u, load<uint32_t>(dec + 0xb4u) + 1u);
                    first = load<uint32_t>(dec + 0xb8u);
                } else {
                    first = load<uint32_t>(dec + 0xb8u);
                }
                if (pictureType <= 2u) {
                    previous = _decodeOrSkip(mpeg, static_cast<int32_t>(first),
                        static_cast<int32_t>(load<uint32_t>(dec + 0xacu)));
                    store<uint32_t>(dec + 0xb8u, load<uint32_t>(dec + 0xb8u) + 1u);
                }
                if (pictureType <= 3u) {
                    previous = _decodeOrSkip(mpeg, static_cast<int32_t>(load<uint32_t>(dec + 0xbcu)),
                        static_cast<int32_t>(load<uint32_t>(dec + 0xb0u)));
                    store<uint32_t>(dec + 0xbcu, load<uint32_t>(dec + 0xbcu) + 1u);
                }
            }
        } else if (load<uint32_t>(dec + 0x878u) != 0u) {
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kDiagnosticAborted[GA2_DISC]), rawReg(5u),
                                                       sx(flags), rawReg(7u), rawReg(8u), rawReg(9u), rawReg(10u), rawReg(11u));
            return -1;
        }

        if (load<uint32_t>(dec + 0x878u) != 0u)
            continue;
        if (load<uint32_t>(dec + 0x834u) != 0u)
            return 1;
        if (load<uint32_t>(dec) != 0u)
            return 1;
    }
}
GA2_END_DISC_NS
