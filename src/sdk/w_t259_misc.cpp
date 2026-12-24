#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
// orig zettai 0x244d10, mugen-1 0x25e910, mugen-2 0x2467c0, eigou-1 0x26b628, eigou-2 0x25f980; cluster C05051
// Call the stored function with 1 and 0 if present; return 1.
int32_t Common_CallbackStart_C05051()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t slot = 0x2cfa18u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t slot = 0x2ec018u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t slot = 0x2d1518u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t slot = 0x2fa118u;
#else
    constexpr uint32_t slot = 0x2ed0d8u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t callback = load<uint32_t>(slot);
    if (callback != 0u)
        ::ga2::call<void(uint32_t, uint32_t)>(callback, 1u, 0u);
    return 1;
}

GA2_END_DISC_NS
