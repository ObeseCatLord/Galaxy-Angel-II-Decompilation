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
constexpr uint32_t kEntry564 = 0x1942f8u;
constexpr uint32_t kGameGlobal564 = 0x002f7070u;
constexpr uint32_t kManagerOffset564 = 0x500u;
constexpr uint32_t kCgListOffset564 = 0x998u;
#elif GA2_DISC_IS(EIGOU_2)
constexpr uint32_t kEntry564 = 0x18f7f8u;
constexpr uint32_t kGameGlobal564 = 0x002ea06cu;
constexpr uint32_t kManagerOffset564 = 0x460u;
constexpr uint32_t kCgListOffset564 = 0x890u;
#else
constexpr uint32_t kEntry564 = 0x18ec98u;
constexpr uint32_t kGameGlobal564 = 0x002e8fbcu;
constexpr uint32_t kManagerOffset564 = 0x460u;
constexpr uint32_t kCgListOffset564 = 0x890u;
#endif
constexpr uint32_t kKeyBias564 = 0xcu;
}

// orig mugen-1 0x18ec98, eigou-1 0x1942f8, eigou-2 0x18f7f8; cluster C02203
// Open the selected resource, append it to its CG list, and clear the list visibility flag.
void Game_AddOpenGObjToCgList_C02203(gptr<void> self, gptr<const char> path, uint32_t key)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t game = load<uint32_t>(kGameGlobal564);
    const uint32_t list = load<uint32_t>(game + kManagerOffset564);
    const uint32_t listObject = self.addr + kCgListOffset564;
    const auto opened = C00546(gptr<void>(list), path, 0u, key + kKeyBias564);
    Game_AppendWordSelectFirst_C01631(gptr<void>(listObject), opened.addr);
    Game_SetCgListVisible(gptr<void>(listObject), 0);
}
GA2_END_DISC_NS
#endif
