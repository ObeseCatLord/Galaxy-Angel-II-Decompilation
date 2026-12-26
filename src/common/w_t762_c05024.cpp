// orig zettai 0x244058, mugen-1 0x25dc58, mugen-2 0x245b08, eigou-1 0x26a960, eigou-2 0x25ecc8; cluster C05024
// Requests the next MPEG picture using the disc's global request fields and reports whether the output-ready word is set.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
struct PictureRequest05024
{
    uint32_t mpeg;
    uint32_t state;
};

#if GA2_DISC_IS(ZETTAI)
constexpr PictureRequest05024 kRequest05024{0x2cfa30u, 0x2cfa28u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr PictureRequest05024 kRequest05024{0x2ec030u, 0x2ec028u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr PictureRequest05024 kRequest05024{0x2d1530u, 0x2d1528u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr PictureRequest05024 kRequest05024{0x2fa130u, 0x2fa128u};
#else
constexpr PictureRequest05024 kRequest05024{0x2ed0f0u, 0x2ed0e8u};
#endif
}

// SDK C05250: sceMpegGetPicture(mpeg, pictureFlags, pictureArg).
int32_t sceMpegGetPicture(gptr<void> mpeg, uint32_t pictureFlags, uint32_t pictureArg);

// The listing's first shift feeds the low-word multiply; the jal delay slot shifts that product again.
int32_t C05024()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t state = kRequest05024.state;
    const uint32_t high = load<uint32_t>(state + 0x1c4u) >> 4u;
    const uint32_t factor = load<uint32_t>(state + 0x1c8u);
    const uint32_t pictureArg = static_cast<uint32_t>(high * factor) >> 4u;
    const int32_t status = sceMpegGetPicture(gptr<void>(kRequest05024.mpeg),
                                             load<uint32_t>(state + (GA2_DISC_IS(EIGOU_1) ? 0x5cu : 0x58u)), pictureArg);

    // bgezl loads +0x1b0 only for a nonnegative status; the negative branch's delay slot writes zero.
    if (status < 0)
        return 0;
    return load<uint32_t>(state + 0x1b0u) != 0u ? 1 : 0;
}

GA2_END_DISC_NS
