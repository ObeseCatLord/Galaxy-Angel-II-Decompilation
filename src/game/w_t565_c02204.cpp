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
constexpr uint32_t kEntry565 = 0x194350u;
constexpr uint32_t kGameGlobal565 = 0x002f7070u;
constexpr uint32_t kManagerOffset565 = 0x500u;
constexpr uint32_t kCgListOffset565 = 0x9bcu;
#elif GA2_DISC_IS(EIGOU_2)
constexpr uint32_t kEntry565 = 0x18f850u;
constexpr uint32_t kGameGlobal565 = 0x002ea06cu;
constexpr uint32_t kManagerOffset565 = 0x460u;
constexpr uint32_t kCgListOffset565 = 0x8b4u;
#else
constexpr uint32_t kEntry565 = 0x18ecf0u;
constexpr uint32_t kGameGlobal565 = 0x002e8fbcu;
constexpr uint32_t kManagerOffset565 = 0x460u;
constexpr uint32_t kCgListOffset565 = 0x8b4u;
#endif
constexpr uint32_t kKeyBias565 = 0xcu;
}

// orig mugen-1 0x18ecf0, eigou-1 0x194350, eigou-2 0x18f850; cluster C02204
// Open the selected resource, append it to its CG list, and clear the list visibility flag.
void Game_AddOpenGObjToCgList_C02204(gptr<void> self, gptr<const char> path, uint32_t key)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t game = load<uint32_t>(kGameGlobal565);
    const uint32_t list = load<uint32_t>(game + kManagerOffset565);
    const uint32_t listObject = self.addr + kCgListOffset565;
    const auto opened = C00546(gptr<void>(list), path, 0u, key + kKeyBias565);
    Game_AppendWordSelectFirst_C01631(gptr<void>(listObject), opened.addr);
    Game_SetCgListVisible(gptr<void>(listObject), 0);
}
GA2_END_DISC_NS
#endif
