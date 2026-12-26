// orig zettai 0x1831e8, mugen-2 0x184c88; cluster C06912
// Open and append the indexed panel, hide its list, and store half the Cg rectangle dimensions.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t3.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t kAfterGet[5]={0x00183224u, 0u, 0x00184cc4u, 0u, 0u};
constexpr uint32_t kAfterOpen[5]={0x00183238u, 0u, 0x00184cd8u, 0u, 0u};
constexpr uint32_t kAfterAppend[5]={0x00183248u, 0u, 0x00184ce8u, 0u, 0u};
constexpr uint32_t kAfterHide[5]={0x00183254u, 0u, 0x00184cf4u, 0u, 0u};
constexpr uint32_t kAfterGetAgain[5]={0x0018325cu, 0u, 0x00184cfcu, 0u, 0u};
constexpr uint32_t kAfterRect[5]={0x0018326cu, 0u, 0x00184d0cu, 0u, 0u};
void setRa(uint64_t ra) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], ra); }
}
#if GA2_FAMILY_IS(A)
void C06912(gptr<void> self, gptr<const char> path, uint32_t index)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x10u,w114::kS0); w114::save(frame,0x18u,w114::kS1);
    w114::save(frame,0x20u,w114::kS2); w114::save(frame,0x28u,w114::kS3);
    w114::save(frame,0x30u,w114::kS4); w114::save(frame,0x38u,w114::kRa);
    const uint64_t callerRa=w114::reg(w114::kRa);
    const uint32_t game=load<uint32_t>(kData_GamePtr_2cca6c);
    setRa(kAfterGet[GA2_DISC]);
    const uint32_t manager=Game_GetWord458(gptr<void>(game));
    const uint32_t list=self.addr+0x860u;
    setRa(kAfterOpen[GA2_DISC]);
    const gptr<void> resource=C00546(gptr<void>(manager),path,0u,index+0xdu);
    setRa(kAfterAppend[GA2_DISC]);
    Game_AppendWordSelectFirst_C01631(gptr<void>(list),resource.addr);
    setRa(kAfterHide[GA2_DISC]);
    Game_SetCgListVisibleW458(gptr<void>(list),0);
    const uint32_t gameAgain=load<uint32_t>(kData_GamePtr_2cca6c);
    setRa(kAfterGetAgain[GA2_DISC]);
    const uint32_t managerAgain=Game_GetWord458(gptr<void>(gameAgain));
    setRa(kAfterRect[GA2_DISC]);
    (void)Cg_GetRect(gptr<void>(managerAgain),resource,gptr<float>(frame.addr()));
    const float half=::ga2::floatFromBits(0x3f000000u);
    const float x0=load<float>(frame.addr());
    const float y0=load<float>(frame.addr()+4u);
    const float x1=load<float>(frame.addr()+8u);
    const float y1=load<float>(frame.addr()+0xcu);
    store<float>(self.addr+0x874u,(x1-x0)*half);
    store<float>(self.addr+0x878u,(y1-y0)*half);
    setRa(callerRa);
}
#endif
GA2_END_DISC_NS
