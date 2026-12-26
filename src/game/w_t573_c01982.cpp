// orig mugen-1 0x181250, eigou-1 0x185130, eigou-2 0x181d70; cluster C01982
// Append resource key 0x17ae to the Cg list, place its entries, and clear list visibility.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t3.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kGameSlot573 = 0x002e8fbcu;
constexpr uint32_t kListOffset573 = 0xce4u;
constexpr uint32_t kManagerOffset573 = 0x460u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kGameSlot573 = 0x002f7070u;
constexpr uint32_t kListOffset573 = 0xde4u;
constexpr uint32_t kManagerOffset573 = 0x500u;
#else
constexpr uint32_t kGameSlot573 = 0x002ea06cu;
constexpr uint32_t kListOffset573 = 0xce4u;
constexpr uint32_t kManagerOffset573 = 0x460u;
#endif
}

void C01982(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t list = self.addr + kListOffset573;
    const uint32_t game = load<uint32_t>(kGameSlot573);
    const uint32_t manager = load<uint32_t>(game + kManagerOffset573);
    const uint32_t value = C00546(gptr<void>(manager), path, 0u, 0x17aeu).addr;
    Game_AppendWordSelectFirst_C01631(gptr<void>(list), value);
    Game_SetCgListPositions(gptr<void>(list), ::ga2::floatFromBits(0x440e0000u), ::ga2::floatFromBits(0x42b00000u));
    Game_SetCgListVisible(gptr<void>(list), 0);
}
GA2_END_DISC_NS
#endif
