// orig zettai 0x17c8b8, mugen-1 0x1875e8, mugen-2 0x17e358, eigou-1 0x18b530, eigou-2 0x188108; cluster C02104
// Dispatch the indexed lucky-crest callback with its signed adjustment, then run the old-crest update.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
constexpr uint32_t dispatchBase548[5]={0x2cd1d8u,0x2e9760u,0x2cecf8u,0x2f7810u,0x2ea810u};
constexpr uint32_t indexOffset548=GA2_DISC_IS(EIGOU_1)?0xba0u:(GA2_FAMILY_IS(A)?0x9b0u:0xaa0u);
constexpr uint32_t baseReturn548[5]={0x17c954u,0x187684u,0x17e3f4u,0x18b5ccu,0x1881a4u};
struct RestoreF20548 { uint32_t at; ~RestoreF20548(){::ga2::g_env.ctx->f[20]=load<float>(at);} };
uint32_t addSigned548(uint32_t base,int32_t offset){return base+static_cast<uint32_t>(offset);}
}

void CUnitOCLucky_vfn_2(::ga2::gptr<void> self,float dt)
{
    auto *ctx=::ga2::g_env.ctx;
    const uint64_t savedRa=w114::reg(31u);
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kRa);
    ::ga2::store<float>(frame.addr()+0x10u,ctx->f[20]);
    RestoreF20548 restore{frame.addr()+0x10u};
    ctx->f[20]=dt;

    const uint32_t object=self.addr;
    if(load<uint32_t>(object+0x160u)!=0u) {
        const uint32_t state=load<uint32_t>(object+indexOffset548);
        const uint32_t record=dispatchBase548[GA2_DISC]+state*8u;
        const int32_t outer=static_cast<int32_t>(load<int16_t>(record));
        const int32_t slotIndex=static_cast<int32_t>(load<int16_t>(record+2u));
        uint32_t function=0u;
        int32_t adjustment=outer;
        if(slotIndex<0) function=load<uint32_t>(record+4u);
        else {
            const int32_t subOffset=static_cast<int32_t>(load<int16_t>(record+4u));
            const uint32_t subobject=addSigned548(object,subOffset);
            const uint32_t vtable=load<uint32_t>(subobject);
            const uint64_t target=load<uint64_t>(vtable+static_cast<uint32_t>(slotIndex)*8u-8u);
            function=static_cast<uint32_t>(target>>32u);
            adjustment+=static_cast<int32_t>(static_cast<int16_t>(target&0xffffu));
        }
        ctx->f[12]=dt;
        ::ga2::call<void(gptr<void>)>(function,gptr<void>(addSigned548(object,adjustment)));
    }
    ctx->f[12]=ctx->f[20];
    ::ga2::abi::setScalarReg(ctx->r[31],baseReturn548[GA2_DISC]);
    CUnitOldCrest_vfn_2(self,dt);
    ::ga2::abi::setScalarReg(ctx->r[31],savedRa);
}
GA2_END_DISC_NS
#endif
