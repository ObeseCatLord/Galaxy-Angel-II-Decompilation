// Wave t120, lib: C05512, the once-only guard in front of the static constructor runner Libc_RunStaticConstructors_C05511
// (w_t114_lib.cpp). No symbol names it, so the name is descriptive. Every number that differs between the discs is taken from
// that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t120.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;

// orig zettai 0x0025fcd0, mugen-1 0x0027b838, mugen-2 0x00261780, eigou-1 0x002885b8, eigou-2 0x0027c8a8; cluster C05512
// descriptive name: the word kData_Flag_82fb18_t120 is tested; when it is 0 it is set to 1 and Libc_RunStaticConstructors_C05511
// runs as the original's tail jump (the frame is already gone; its result is returned). A set flag does nothing and leaves the
// `lui v0` constant of the listing in v0 (0x830000 on zettai and mugen-2, 0x550000 on mugen-1 and eigou-2, 0x560000 on eigou-1),
// which is returned.
int32_t Libc_RunStaticConstructorsOnce_C05512()
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr int32_t kLeftover = 0x550000;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kLeftover = 0x560000;
#else
    constexpr int32_t kLeftover = 0x830000;
#endif
    if (at<uint32_t>(kData_Flag_82fb18_t120) != 0u)
        return kLeftover;
    at<uint32_t>(kData_Flag_82fb18_t120) = 1u;
    return Libc_RunStaticConstructors_C05511();
}

GA2_END_DISC_NS
