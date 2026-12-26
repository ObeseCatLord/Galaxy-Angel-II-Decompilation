#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
namespace {
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kGameGlobal = 0x002f7070u, kManagerOffset = 0x500u;
#else
constexpr uint32_t kGameGlobal = GA2_DISC_IS(MUGEN_1) ? 0x002e8fbcu : 0x002ea06cu;
constexpr uint32_t kManagerOffset = 0x460u;
#endif
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kTargetOffset = 0x974u, kGeometryOffset = 0x988u;
#elif GA2_DISC_IS(EIGOU_2)
constexpr uint32_t kTargetOffset = 0x86cu, kGeometryOffset = 0x880u;
#else
constexpr uint32_t kTargetOffset = 0x86cu, kGeometryOffset = 0x880u;
#endif
constexpr uint32_t kKeyBias = 0xcu;
}

// orig mugen-1 0x18e448, eigou-1 0x193a58, eigou-2 0x18efa8; cluster C02191
void Game_OpenCgListSetHalfRect_C02191(gptr<void> self, gptr<const char> path, uint32_t key) {
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x10u,w114::kS0); w114::save(frame,0x18u,w114::kS1);
    w114::save(frame,0x20u,w114::kS2); w114::save(frame,0x28u,w114::kS3); w114::save(frame,0x30u,w114::kRa);
    const uint32_t game=load<uint32_t>(kGameGlobal);
    const uint32_t manager=load<uint32_t>(game+kManagerOffset);
    const gptr<void> listObject(self.addr+kTargetOffset);
    const auto opened=C00546(gptr<void>(manager),path,0u,key+kKeyBias);
    Game_AppendWordSelectFirst_C01631(listObject,opened.addr);
    Game_SetCgListVisible(listObject,0);
    (void)Cg_GetRect(gptr<void>(manager),opened,gptr<float>(frame.addr()));
    const float left=load<float>(frame.addr()), top=load<float>(frame.addr()+4u);
    const float right=load<float>(frame.addr()+8u), bottom=load<float>(frame.addr()+12u);
    const float halfWidth=(right-left)*0.5f;
    const float halfHeight=(bottom-top)*0.5f;
    ::ga2::store<float>(self.addr+kGeometryOffset,halfWidth);
    ::ga2::store<float>(self.addr+kGeometryOffset+4u,halfHeight);
}
GA2_END_DISC_NS
#endif
