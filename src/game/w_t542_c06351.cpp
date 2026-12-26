#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
constexpr uint32_t kModelColOffsets542[] = {0x430u, 0x438u, 0x430u, 0x4d8u, 0x438u};
}

// orig zettai 0x289cd8, mugen-1 0x2a5f38, mugen-2 0x28b7e8, eigou-1 0x2b3cc8, eigou-2 0x2a6fb8; cluster C06351
// Return the model collision object for the disc-specific embedded resource map.
gptr<void> Game_GetEmbeddedModelCol_C06351(gptr<void> self, gptr<const char> path)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00u, w114::kRa);
    }
    return Game_GetModelColByKey_C06369(gptr<void>(self.addr + kModelColOffsets542[GA2_DISC]), path);
}
GA2_END_DISC_NS
