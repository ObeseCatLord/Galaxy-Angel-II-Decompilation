#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t1.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
namespace { constexpr uint32_t kGlobal639[5]={0x002cca6cu,0u,0x002ce58cu,0u,0u}; inline void setRa639(uint64_t v){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],v);} }
// orig zettai 0x1bcdb8, mugen-2 0x1be858; cluster C07152
// Opens the indexed model resource, stores it in the selected slot, and connects each present part to the owner.
void C07152(gptr<void> self,gptr<const char> path,int32_t index)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x00u,w114::kS0);w114::save(frame,0x08u,w114::kS1);w114::save(frame,0x10u,w114::kS2);w114::save(frame,0x18u,w114::kS3);w114::save(frame,0x20u,w114::kS4);w114::save(frame,0x28u,w114::kS5);w114::save(frame,0x30u,w114::kRa);
    const uint64_t callerRa=w114::reg(w114::kRa);
    const uint32_t holder=load<uint32_t>(kGlobal639[GA2_DISC]);
    setRa639(GA2_DISC==0u?0x001bce08u:0x001be8a4u);
    const uint32_t manager=Game_GetWord458(gptr<void>(holder));
    setRa639(GA2_DISC==0u?0x001bce1cu:0x001be8bcu);
    const uint32_t opened=C00546(gptr<void>(manager),path,0u,0x17deu).addr;
    ::ga2::store<uint32_t>(self.addr+0x10u+static_cast<uint32_t>(index)*4u,opened);
    for(int32_t i=0;i<16;++i){
        const uint32_t currentHolder=load<uint32_t>(kGlobal639[GA2_DISC]);
        setRa639(GA2_DISC==0u?0x001bce2cu:0x001be8ccu);
        const uint32_t currentManager=Game_GetWord458(gptr<void>(currentHolder));
        setRa639(GA2_DISC==0u?0x001bce40u:0x001be8e0u);
        const auto part=Cg_FindPart(gptr<void>(currentManager),gptr<void>(opened),i);
        if(part){
            const uint32_t pairHolder=load<uint32_t>(kGlobal639[GA2_DISC]);
            setRa639(GA2_DISC==0u?0x001bce54u:0x001be8f4u);
            const uint32_t pairManager=Game_GetWord458(gptr<void>(pairHolder));
            setRa639(GA2_DISC==0u?0x001bce68u:0x001be908u);
            Cg_SetPair(gptr<void>(pairManager),part,GA2_DISC==0u?0x001bcbf0u:0x001be690u,self.addr);
        }
    }
    setRa639(callerRa);
#endif
}
GA2_END_DISC_NS
