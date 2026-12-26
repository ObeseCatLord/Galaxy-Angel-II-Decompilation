#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry566 = 0x1943a8u;
constexpr uint32_t kGameGlobal566 = 0x002f7070u;
constexpr uint32_t kManagerOffset566 = 0x500u;
constexpr uint32_t kCgListOffset566 = 0x9e0u;
#elif GA2_DISC_IS(EIGOU_2)
constexpr uint32_t kEntry566 = 0x18f8a8u;
constexpr uint32_t kGameGlobal566 = 0x002ea06cu;
constexpr uint32_t kManagerOffset566 = 0x460u;
constexpr uint32_t kCgListOffset566 = 0x8d8u;
#else
constexpr uint32_t kEntry566 = 0x18ed48u;
constexpr uint32_t kGameGlobal566 = 0x002e8fbcu;
constexpr uint32_t kManagerOffset566 = 0x460u;
constexpr uint32_t kCgListOffset566 = 0x8d8u;
#endif
constexpr uint32_t kKeyBias566 = 0xcu;
}

// orig mugen-1 0x18ed48, eigou-1 0x1943a8, eigou-2 0x18f8a8; cluster C02205
// Open the selected resource, append it to its CG list, and clear the list visibility flag.
void Game_AddOpenGObjToCgList_C02205(gptr<void> self, gptr<const char> path, uint32_t key)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t game = load<uint32_t>(kGameGlobal566);
    const uint32_t list = load<uint32_t>(game + kManagerOffset566);
    const uint32_t listObject = self.addr + kCgListOffset566;
    const auto opened = C00546(gptr<void>(list), path, 0u, key + kKeyBias566);
    Game_AppendWordSelectFirst_C01631(gptr<void>(listObject), opened.addr);
    Game_SetCgListVisible(gptr<void>(listObject), 0);
}
GA2_END_DISC_NS
#endif
