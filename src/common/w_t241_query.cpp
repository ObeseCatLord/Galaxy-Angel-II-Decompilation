// t241: the checked sibling of Common_RunThreeThunksAndQuery_C05612 (w_t122_query.cpp).
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00264cc8, mugen-1 0x002808d0, mugen-2 0x00266778, eigou-1 0x0028d650, eigou-2 0x00281940; cluster C05611
// Aborts when `present` (a2, whole register) is 0. Calls the three functions first, second and third (a0, a1, t0; no
// arguments are set for them), then tail-calls Common_QueryRecord_C05576(first's result, -1, second's result, a3,
// third's result, t1). Frame 0x30: s0..s4 +0..0x20, ra +0x28; popped before the tail call.
int32_t Common_CheckedRunThunksAndQuery_C05611(uint64_t first, uint64_t second, uint64_t present, uint64_t a3,
                                               uint64_t third, uint64_t t1)
{
    uint64_t object, argument, result;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x28u, w114::kRa);
        if (present == 0u)
            Libc_abort_C05615();
        object = ::ga2::call<uint64_t()>(static_cast<uint32_t>(first));
        argument = ::ga2::call<uint64_t()>(static_cast<uint32_t>(second));
        result = ::ga2::call<uint64_t()>(static_cast<uint32_t>(third));
    }
    return Common_QueryRecord_C05576(gptr<void>(static_cast<uint32_t>(object)), ~0ull, argument, a3, result, t1);
}
GA2_END_DISC_NS
