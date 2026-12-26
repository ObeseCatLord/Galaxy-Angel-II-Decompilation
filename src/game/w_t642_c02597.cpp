#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;using ::ga2::load;using ::ga2::store;
namespace {constexpr uint32_t kGameSlot642[5]={0x002cca6cu,0x002e8fbcu,0x002ce58cu,0x002f7070u,0x002ea06cu};constexpr uint32_t kOpenRa642[5][5]={{0x001a36c0u,0x001a36e8u,0x001a3710u,0x001a3738u,0x001a3760u},{0x001b1120u,0x001b1144u,0x001b1168u,0x001b118cu,0x001b11b0u},{0x001a5160u,0x001a5188u,0x001a51b0u,0x001a51d8u,0x001a5200u},{0x001b6be8u,0x001b6c0cu,0x001b6c30u,0x001b6c54u,0x001b6c78u},{0x001b1cb8u,0x001b1cdcu,0x001b1d00u,0x001b1d24u,0x001b1d48u}};constexpr uint32_t kAppendRa642[5][5]={{0x001a36ccu,0x001a36f4u,0x001a371cu,0x001a3744u,0x001a3770u},{0x001b112cu,0x001b1150u,0x001b1174u,0x001b1198u,0x001b11c0u},{0x001a516cu,0x001a5194u,0x001a51bcu,0x001a51e4u,0x001a5210u},{0x001b6bf4u,0x001b6c18u,0x001b6c3cu,0x001b6c60u,0x001b6c88u},{0x001b1cc4u,0x001b1ce8u,0x001b1d0cu,0x001b1d30u,0x001b1d58u}};constexpr uint32_t kRectRa642[5]={0x001a3788u,0x001b11d4u,0x001a5228u,0x001b6c9cu,0x001b1d6cu};inline void setRa642(uint64_t v){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],v);} }
// orig zettai 0x1a3658, mugen-1 0x1b10c8, mugen-2 0x1a50f8, eigou-1 0x1b6b90, eigou-2 0x1b1c60; cluster C02597
// Opens five requested resources, appends each to the object list, then stores half of the final resource's rectangle.
void C02597(gptr<void> self,gptr<const char> p0,gptr<const char> p1,gptr<const char> p2)
{
#if (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
    ::ga2::GuestFrame frame(0x60u);w114::save(frame,0x10u,w114::kS0);w114::save(frame,0x18u,w114::kS1);w114::save(frame,0x20u,w114::kS2);w114::save(frame,0x28u,w114::kS3);w114::save(frame,0x30u,w114::kS4);w114::save(frame,0x38u,w114::kS5);w114::save(frame,0x40u,22u);w114::save(frame,0x48u,23u);w114::save(frame,0x50u,w114::kRa);
#else
    ::ga2::GuestFrame frame(0x50u);w114::save(frame,0x10u,w114::kS0);w114::save(frame,0x18u,w114::kS1);w114::save(frame,0x20u,w114::kS2);w114::save(frame,0x28u,w114::kS3);w114::save(frame,0x30u,w114::kS4);w114::save(frame,0x38u,w114::kS5);w114::save(frame,0x40u,22u);w114::save(frame,0x48u,w114::kRa);
#endif
    const uint32_t sp=static_cast<uint32_t>(w114::reg(29u));const uint64_t callerRa=w114::reg(w114::kRa);const uint32_t t0=static_cast<uint32_t>(w114::reg(8u)),t1=static_cast<uint32_t>(w114::reg(9u));const gptr<const char> paths[5]={p0,p1,p2,gptr<const char>(t0),gptr<const char>(t1)};const uint32_t holderSlot=kGameSlot642[GA2_DISC];uint32_t opened=0u;
    for(unsigned i=0;i<5u;++i){const uint32_t holder=load<uint32_t>(holderSlot);uint32_t manager=0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        setRa642(GA2_DISC==0u?0x001a36acu:0x001a514cu);manager=Game_GetWord458(gptr<void>(holder));
#else
        constexpr uint32_t managerOff[5]={0x458u,0x460u,0x458u,0x500u,0x460u};manager=load<uint32_t>(holder+managerOff[GA2_DISC]);
#endif
        setRa642(kOpenRa642[GA2_DISC][i]);const uint32_t object=C00546(gptr<void>(manager),paths[i],0u,0x1797u).addr;setRa642(kAppendRa642[GA2_DISC][i]);Game_AppendWordSelectFirst_C01631(gptr<void>(self.addr+0x60u),object);opened=object;}
    const uint32_t holder=load<uint32_t>(holderSlot);uint32_t manager=0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    setRa642(GA2_DISC==0u?0x001a3778u:0x001a5218u);manager=Game_GetWord458(gptr<void>(holder));
#else
    constexpr uint32_t managerOff[5]={0x458u,0x460u,0x458u,0x500u,0x460u};manager=load<uint32_t>(holder+managerOff[GA2_DISC]);
#endif
    setRa642(kRectRa642[GA2_DISC]);(void)Cg_GetRect(gptr<void>(manager),gptr<void>(opened),gptr<float>(sp));
const float half=::ga2::floatFromBits(0x3f000000u);const float width=(load<float>(sp+8u)-load<float>(sp))*half;const float height=(load<float>(sp+0xcu)-load<float>(sp+4u))*half;store<float>(self.addr+0x74u,width);store<float>(self.addr+0x78u,height);setRa642(callerRa);
}
GA2_END_DISC_NS
