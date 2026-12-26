// orig zettai 0x1bf550, mugen-2 0x1c0ff0; cluster C07170
// Open resource key 0x17d4 from the current image manager and store it at the indexed word slot.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t1.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
}

void C07170(gptr<void> slots, gptr<const char> path, uint32_t index)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t game = load<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t manager = Game_GetWord458(gptr<void>(game));
    const uint32_t item = C00546(gptr<void>(manager), path, 0u, 0x17d4u).addr;
    store<uint32_t>(slots.addr + (index << 2u), item);
}
GA2_END_DISC_NS
#endif
