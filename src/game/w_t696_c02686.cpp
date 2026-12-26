#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>
#include <initializer_list>
#include <optional>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
namespace {
struct Cfg696 { uint32_t gameSlot, managerOffset, table, markers[10], listOffsets[10], custom[2]; };
#if GA2_DISC_IS(ZETTAI)
constexpr Cfg696 k696{0x2cca6cu,0x458u,0x2cd508u,{0x2e34e8u,0x2e34f0u,0x2e34f8u,0x2e3500u,0x2e3508u,0x2e3510u,0u,0u,0u,0u},{0x60u,0x84u,0xacu,0xd0u,0xf4u,0x118u,0u,0u,0u,0u},{0u,0u}};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Cfg696 k696{0x2e8fbcu,0x460u,0x2e99d0u,{0x3009e8u,0x3009f0u,0x3009f8u,0x300a00u,0x300a08u,0x300a10u,0x300a18u,0x300a20u,0x300a28u,0x300a30u},{0x60u,0x84u,0xacu,0xd8u,0x104u,0x108u,0xd0u,0xd4u,0xfcu,0x100u},{0x1b8680u,0x1b86c0u}};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Cfg696 k696{0x2ce58cu,0x458u,0x2cf028u,{0x2e5188u,0x2e5190u,0x2e5198u,0x2e51a0u,0x2e51a8u,0x2e51b0u,0u,0u,0u,0u},{0x60u,0x84u,0xacu,0xd0u,0xf4u,0x118u,0u,0u,0u,0u},{0u,0u}};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Cfg696 k696{0x2f7070u,0x500u,0x2f7a80u,{0x30ef88u,0x30ef90u,0x30ef98u,0x30efa0u,0x30efa8u,0x30efb0u,0x30efb8u,0x30efc0u,0x30efc8u,0x30efd0u},{0x60u,0x84u,0xacu,0xd8u,0x104u,0x108u,0xd0u,0xd4u,0xfcu,0x100u},{0x1be0e8u,0x1be128u}};
#else
constexpr Cfg696 k696{0x2ea06cu,0x460u,0x2eaa80u,{0x301e18u,0x301e20u,0x301e28u,0x301e30u,0x301e38u,0x301e40u,0x301e48u,0x301e50u,0x301e58u,0x301e60u},{0x60u,0x84u,0xacu,0xd8u,0x104u,0x108u,0xd0u,0xd4u,0xfcu,0x100u},{0x1b9218u,0x1b9258u}};
#endif
uint32_t manager696(){const uint32_t game=load<uint32_t>(k696.gameSlot);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    return Game_GetWord458(gptr<void>(game));
#else
    return load<uint32_t>(game+k696.managerOffset);
#endif
}
void attach696(uint32_t self,uint32_t opened,uint32_t index,uint32_t cell){const uint32_t callback=load<uint32_t>(cell);if(callback==0u)return;const auto part=Cg_FindPart(gptr<void>(manager696()),gptr<void>(opened),static_cast<int32_t>(index));Cg_SetPair(gptr<void>(manager696()),part,callback,self);}
void attachCustom696(uint32_t self,uint32_t opened,uint32_t callback){const auto part=Cg_FindPart(gptr<void>(manager696()),gptr<void>(opened),1);Cg_SetPair(gptr<void>(manager696()),part,callback,self);}

}
// orig zettai 0x1a9ec0, mugen-1 0x1b7db8, mugen-2 0x1ab960, eigou-1 0x1bd820, eigou-2 0x1b8950; cluster C02686
// Open the model, bind callback slots selected by its path marker, and append it to the corresponding list.
void Game_ApplySysModelColorToResourceCache_C02686(gptr<void> self,gptr<const char> path)
{
    std::optional<::ga2::GuestFrame> active(std::in_place,0x50u);
    auto& frame=*active;
    auto append696=[&](uint32_t base,uint32_t value,uint32_t branch){
        const auto field=base+k696.listOffsets[branch];
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const auto list=field;
        if(branch!=5u)active.reset();
#else
        const auto list=branch<4u?field:load<uint32_t>(field);
        if(branch!=9u)active.reset();
#endif
        Game_AppendWordSelectFirst_C01631(gptr<void>(list),value);
    };
    for(unsigned i=0;i<8u;++i)w114::save(frame,8u*i,16u+i);
    w114::save(frame,0x40u,30u);w114::save(frame,0x48u,31u);
    const uint32_t opened=C00546(gptr<void>(manager696()),path,0u,0x17acu).addr;
    const uint32_t table=k696.table;
    if(Libc_strstr(path,gptr<const char>(k696.markers[0])).addr!=0u){for(uint32_t i=0;i<45u;++i){if((i>=12u&&i<=15u)||i==18u||i==19u||i==26u||i==43u||i==44u)continue;attach696(self.addr,opened,i,table+i*4u);}append696(self.addr,opened,0u);return;}
    if(Libc_strstr(path,gptr<const char>(k696.markers[1])).addr!=0u){for(uint32_t i:{12u,13u,14u,15u,31u,32u})attach696(self.addr,opened,i,table+i*4u);append696(self.addr,opened,1u);return;}
    if(Libc_strstr(path,gptr<const char>(k696.markers[2])).addr!=0u){attach696(self.addr,opened,18u,table+0x48u);append696(self.addr,opened,2u);return;}
    if(Libc_strstr(path,gptr<const char>(k696.markers[3])).addr!=0u){attach696(self.addr,opened,19u,table+0x4cu);append696(self.addr,opened,3u);return;}
    if(Libc_strstr(path,gptr<const char>(k696.markers[4])).addr!=0u){attach696(self.addr,opened,26u,table+0x68u);append696(self.addr,opened,4u);return;}
    if(Libc_strstr(path,gptr<const char>(k696.markers[5])).addr!=0u){attach696(self.addr,opened,43u,table+0xacu);attach696(self.addr,opened,44u,table+0xb0u);append696(self.addr,opened,5u);return;}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    if(Libc_strstr(path,gptr<const char>(k696.markers[6])).addr!=0u){append696(self.addr,opened,6u);return;}
    if(Libc_strstr(path,gptr<const char>(k696.markers[7])).addr!=0u){attachCustom696(self.addr,opened,k696.custom[0]);append696(self.addr,opened,7u);return;}
    if(Libc_strstr(path,gptr<const char>(k696.markers[8])).addr!=0u){append696(self.addr,opened,8u);return;}
    if(Libc_strstr(path,gptr<const char>(k696.markers[9])).addr!=0u){attachCustom696(self.addr,opened,k696.custom[1]);append696(self.addr,opened,9u);}
#endif
}
GA2_END_DISC_NS
