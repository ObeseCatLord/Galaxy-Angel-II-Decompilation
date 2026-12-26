// orig zettai 0x182a10, mugen-2 0x1844b0; cluster C06905
// Open and append the indexed panel, hide its list, then center the selected rectangle vertically.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t3.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
constexpr uint32_t kAfterGet[5] = {0x00182a4cu, 0u, 0x001844ecu, 0u, 0u};
constexpr uint32_t kAfterOpen[5] = {0x00182a60u, 0u, 0x00184500u, 0u, 0u};
constexpr uint32_t kAfterAppend[5] = {0x00182a6cu, 0u, 0x0018450cu, 0u, 0u};
constexpr uint32_t kAfterHide[5] = {0x00182a78u, 0u, 0x00184518u, 0u, 0u};
constexpr uint32_t kAfterGetAgain[5] = {0x00182a80u, 0u, 0x00184520u, 0u, 0u};
constexpr uint32_t kAfterRect[5] = {0x00182aa4u, 0u, 0x00184544u, 0u, 0u};
void setRa(uint64_t ra) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], ra); }
}
#if GA2_FAMILY_IS(A)
void C06905(gptr<void> self, gptr<const char> path, uint32_t index)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10u, w114::kS0); w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2); w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS4); w114::save(frame, 0x38u, w114::kRa);
    const uint64_t callerRa = w114::reg(w114::kRa);
    const uint32_t game = load<uint32_t>(kData_GamePtr_2cca6c);
    setRa(kAfterGet[GA2_DISC]);
    const uint32_t manager = Game_GetWord458(gptr<void>(game));
    const uint32_t cgList = self.addr + 0x8a8u;
    setRa(kAfterOpen[GA2_DISC]);
    const gptr<void> resource = C00546(gptr<void>(manager), path, 0u, index + 0x0eu);
    setRa(kAfterAppend[GA2_DISC]);
    Game_AppendWordSelectFirst_C01631(gptr<void>(cgList), resource.addr);
    setRa(kAfterHide[GA2_DISC]);
    Game_SetCgListVisibleW458(gptr<void>(cgList), 0);
    const uint32_t gameAgain = load<uint32_t>(kData_GamePtr_2cca6c);
    setRa(kAfterGetAgain[GA2_DISC]);
    const uint32_t managerAgain = Game_GetWord458(gptr<void>(gameAgain));
    const uint32_t selection = self.addr + 0x818u;
    const uint32_t items = load<uint32_t>(selection + 4u);
    const uint32_t selected = load<uint32_t>(items + (load<uint32_t>(selection + 0x10u) << 2));
    setRa(kAfterRect[GA2_DISC]);
    (void)Cg_GetRect(gptr<void>(managerAgain), gptr<void>(selected), gptr<float>(frame.addr()));
    const float half = ::ga2::floatFromBits(0x3f000000u);
    const float bottom = load<float>(frame.addr() + 0x0cu);
    const float top = load<float>(frame.addr() + 4u);
    store<float>(self.addr + 0x8c0u, (bottom - top) * half);
    setRa(callerRa);
}
#endif
GA2_END_DISC_NS
