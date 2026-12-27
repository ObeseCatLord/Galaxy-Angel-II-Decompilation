#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load;
namespace {
struct Config662 { uint32_t gameSlot, managerOffset, callbackTable; uint32_t needle[4], key100; };
#if GA2_DISC_IS(ZETTAI)
constexpr Config662 k662{0x2cca6cu,0x458u,0x2cd468u,{0x2e3388u,0x2e3390u,0x2e3398u,0x2e33a0u},0x1a6a18u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Config662 k662{0x2e8fbcu,0x460u,0x2e9950u,{0x3008b8u,0x3008c0u,0x3008c8u,0x3008d0u},0x1b4368u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Config662 k662{0x2ce58cu,0x458u,0x2cef88u,{0x2e5028u,0x2e5030u,0x2e5038u,0x2e5040u},0x1a84b8u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Config662 k662{0x2f7070u,0x500u,0x2f7a00u,{0x30ee58u,0x30ee60u,0x30ee68u,0x30ee70u},0x1b9e20u};
#else
constexpr Config662 k662{0x2ea06cu,0x460u,0x2eaa00u,{0x301ce8u,0x301cf0u,0x301cf8u,0x301d00u},0x1b4f00u};
#endif
inline void setRa662(uint64_t ra){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],ra);}
uint32_t manager662(){const uint32_t game=load<uint32_t>(k662.gameSlot);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    return Game_GetWord458(gptr<void>(game));
#else
    return load<uint32_t>(game+k662.managerOffset);
#endif
}
void configureRange662(uint32_t self,uint32_t object,uint32_t first,uint32_t end,uint32_t callback){
    for(uint32_t i=first;i<end;++i){const auto part=Cg_FindPart(gptr<void>(manager662()),gptr<void>(object),static_cast<int32_t>(i));Cg_SetPair(gptr<void>(manager662()),part,callback,self);}
}
void save662(const ::ga2::GuestFrame &f){
    for(unsigned i=0;i<8u;++i)w114::save(f,8u*i,16u+i);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    w114::save(f,0x40u,30u);w114::save(f,0x48u,31u);
#else
    w114::save(f,0x40u,31u);
#endif
}
}
// orig zettai 0x1a6510, mugen-1 0x1b3ea8, mugen-2 0x1a7fb0, eigou-1 0x1b9960, eigou-2 0x1b4a40; cluster C02647
// Open the model and bind its configured Cg parts according to the path marker, then append it to the matching list.
void Game_ApplySysModelColorToResourceCache_C02647(gptr<void> self,gptr<const char> path,gptr<const char> texturePath)
{
    const uint64_t callerRa=w114::reg(w114::kRa);
    uint32_t appendOffset=0u,object=0u;
    bool tailAppend=false;
    {
        ::ga2::GuestFrame frame(0x50u);save662(frame);
        const uint32_t manager=manager662();
        object=C00546(gptr<void>(manager),path,0u,0x17acu).addr;
        if(Libc_strstr(path,gptr<const char>(k662.needle[0])).addr!=0u){
            for(uint32_t i=0;i<15u;++i){const uint32_t callback=load<uint32_t>(k662.callbackTable+i*4u);if(callback!=0u){const auto part=Cg_FindPart(gptr<void>(manager662()),gptr<void>(object),static_cast<int32_t>(i));Cg_SetPair(gptr<void>(manager662()),part,callback,self.addr);}}
            appendOffset=0x60u;tailAppend=true;
        }else if(Libc_strstr(path,gptr<const char>(k662.needle[1])).addr!=0u){
            const auto part=Cg_FindPart(gptr<void>(manager662()),gptr<void>(object),100);Cg_SetPair(gptr<void>(manager662()),part,k662.key100,self.addr);
            setRa662(GA2_DISC==0?0x1a6684u:GA2_DISC==1?0x1b3fecu:GA2_DISC==2?0x1a8124u:GA2_DISC==3?0x1b9aa4u:0x1b4b84u);
            Game_AppendWordSelectFirst_C01631(gptr<void>(self.addr+0xf0u),object);
            if(texturePath.addr!=0u){const uint32_t old=load<uint32_t>(self.addr+0x124u);if(old!=0u)(void)Axl_ReleaseTexture_C04692(gptr<void>(old));::ga2::store<uint32_t>(self.addr+0x124u,C00191(texturePath,0u).addr);}
            setRa662(callerRa);
            return;
        }else if(Libc_strstr(path,gptr<const char>(k662.needle[2])).addr!=0u){
            configureRange662(self.addr,object,15u,GA2_FAMILY_IS(A)?20u:22u,kAddr_Game_DrawTargetRangeMarker_C02643);
            appendOffset=0x84u;tailAppend=true;
        }else if(Libc_strstr(path,gptr<const char>(k662.needle[3])).addr!=0u){
            configureRange662(self.addr,object,15u,GA2_FAMILY_IS(A)?20u:22u,kAddr_Game_DrawTargetRangeMarker_C02643);
            appendOffset=0xa8u;tailAppend=true;
        }else{
            configureRange662(self.addr,object,60u,62u,kAddr_Game_DrawSpriteWhenGaugeFull_C02641);
            appendOffset=0xccu;tailAppend=true;
        }
    }
    if(tailAppend){setRa662(callerRa);Game_AppendWordSelectFirst_C01631(gptr<void>(self.addr+appendOffset),object);}
}
GA2_END_DISC_NS
