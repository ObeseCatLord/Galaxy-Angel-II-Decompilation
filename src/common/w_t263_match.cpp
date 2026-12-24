#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x264b88, mugen-1 0x280790, mugen-2 0x266638, eigou-1 0x28d510, eigou-2 0x281800; cluster C05609
// Return the output word from the type match when the match succeeds.
int32_t Common_MatchExceptionValue_C05609(uint64_t a0, uint64_t a1, uint64_t a2)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    const int32_t matched = Common_TypeMatch_C05608(a0, a1, a2, ::ga2::gptr<void>(frame.addr()));
    if (matched != 0)
        return ::ga2::load<int32_t>(frame.addr());
    return matched;
}

GA2_END_DISC_NS
