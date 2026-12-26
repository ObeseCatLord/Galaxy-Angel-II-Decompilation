#include "ga2gen.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t1.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;using ::ga2::load;using ::ga2::store;using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t kOwnerSlot641[5]={0x002b6640u,0x002d2b40u,0x002b8140u,0x002e0bc0u,0x002d3bc0u};
constexpr uint32_t kSection641[5]={0x002e0158u,0x002fd448u,0x002e1df8u,0x0030ba78u,0x002fe878u};
constexpr uint32_t kKeys641[5][4]={{0x002e0160u,0x002e0168u,0x002e0170u,0x002e0178u},{0x002fd450u,0x002fd458u,0x002fd460u,0x002fd468u},{0x002e1e00u,0x002e1e08u,0x002e1e10u,0x002e1e18u},{0x0030ba80u,0x0030ba88u,0x0030ba90u,0x0030ba98u},{0x002fe880u,0x002fe888u,0x002fe890u,0x002fe898u}};
constexpr uint32_t kOpenSectionRa641[5]={0x001674a8u,0x00171e40u,0x00168f48u,0x00175b10u,0x00171e40u};
constexpr uint32_t kFloatRa641[5][4]={{0x001674c4u,0x001674e8u,0x001674fcu,0x00167518u},{0x00171e5cu,0x00171e80u,0x00171e94u,0x00171eb0u},{0x00168f64u,0x00168f88u,0x00168f9cu,0x00168fb8u},{0x00175b2cu,0x00175b50u,0x00175b64u,0x00175b80u},{0x00171e5cu,0x00171e80u,0x00171e94u,0x00171eb0u}};
inline void setRa641(uint64_t value){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],value);}
}
// orig zettai 0x167428, mugen-1 0x171dc0, mugen-2 0x168ec8, eigou-1 0x175a90, eigou-2 0x1728e0; cluster C01774
// Replaces the model resource, reads its indexed dimensions, and stores the squared measurements and element count.
void C01774(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x40u);w114::save(frame,0x20u,w114::kS0);w114::save(frame,0x28u,w114::kS1);w114::save(frame,0x30u,w114::kRa);
    const uint64_t callerRa=w114::reg(w114::kRa);const float callerF20=::ga2::g_env.ctx->f[20];store<float>(frame.addr()+0x38u,callerF20);
    const uint32_t prior=load<uint32_t>(self.addr+4u);
    if(prior){const uint32_t vtable=load<uint32_t>(load<uint32_t>(self.addr)+0x18u);const int16_t delta=load<int16_t>(load<uint32_t>(self.addr)+0x18u);const uint32_t release=load<uint32_t>(load<uint32_t>(self.addr)+0x1cu);setRa641(GA2_DISC==0u?0x00167464u:GA2_DISC==2u?0x00168f04u:GA2_DISC==3u?0x00175ac4u:0x00171dfcu);(void)vtable;::ga2::call<void(gptr<void>)>(release,gptr<void>(self.addr+static_cast<uint32_t>(delta)));}
    const uint32_t root=load<uint32_t>(kOwnerSlot641[GA2_DISC]);const uint32_t owner=load<uint32_t>(root+4u);setRa641(GA2_DISC==0u?0x00117478u:GA2_DISC==2u?0x001178a8u:GA2_DISC==3u?0x00117a00u:0x00117900u);const uint32_t model=C00419(gptr<void>(owner),path,0u).addr;store<uint32_t>(self.addr+4u,model);
    const uint32_t sp=static_cast<uint32_t>(w114::reg(29u));setRa641(GA2_DISC==0u?0x00167488u:GA2_DISC==2u?0x00168f28u:GA2_DISC==3u?0x00175ae8u:0x00171e20u);CIdxRead_CIdxRead(gptr<void>(sp));setRa641(GA2_DISC==0u?0x00167498u:GA2_DISC==2u?0x00168f38u:GA2_DISC==3u?0x00175af8u:0x00171e30u);(void)C00234(gptr<void>(sp),path,0u);
    setRa641(kOpenSectionRa641[GA2_DISC]);const int32_t opened=CIdxRead_OpenSection(gptr<CIdxRead>(sp),gptr<const char>(kSection641[GA2_DISC]));
    if(opened){::ga2::g_env.ctx->f[20]=::ga2::floatFromBits(0u);for(unsigned i=0;i<4u;++i){setRa641(kFloatRa641[GA2_DISC][i]);const float value=CIdxRead_GetFloatFromKey_C00267(gptr<CIdxRead>(sp),gptr<const char>(kKeys641[GA2_DISC][i]),::ga2::floatFromBits(0u));if(i==0u&&value==0.0f)break;store<float>(self.addr+8u+i*4u,value*value);}}
    const uint32_t array=load<uint32_t>(model+0x44u);const uint32_t end=load<uint32_t>(model+0x48u);const int32_t count=static_cast<int32_t>(end-array)>>2;const int32_t grouped=count/5;store<uint32_t>(self.addr+0x18u,static_cast<uint32_t>(grouped));setRa641(GA2_DISC==0u?0x00167560u:GA2_DISC==2u?0x00169000u:GA2_DISC==3u?0x00175bc8u:0x00171ef8u);CIdxRead_Delete_C00251(gptr<void>(sp),2u);::ga2::g_env.ctx->f[20]=callerF20;setRa641(callerRa);
}
GA2_END_DISC_NS
