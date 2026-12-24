#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t117.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t titleGalaxySlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
#if !GA2_DISC_IS(ZETTAI)
uint32_t titleGalaxy409()
{
    const uint32_t slot=titleGalaxySlots[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return scene;
}
#endif
}
// orig zettai 0x13c558, mugen-1 0x13d648, mugen-2 0x13bdb8, eigou-1 0x13d2c8, eigou-2 0x13cff8; cluster C01018
// Select the title scene's next visible part or its fade transition.
void CScene_Title_vfn_4(gptr<void> self)
{
    enum class Tail { none, restart, notify, blend, initialize } tail=Tail::none;
    {
#if GA2_DISC_IS(ZETTAI)
        ::ga2::GuestFrame frame(0x10);
        w114::save(frame,0,16); w114::save(frame,8,31);
#elif GA2_DISC_IS(MUGEN_2)
        ::ga2::GuestFrame frame(0x30);
        for(unsigned i=0;i<5;++i) w114::save(frame,8*i,16+i);
        w114::save(frame,0x28,31);
#else
        ::ga2::GuestFrame frame(0x20);
        w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
#endif
        const uint32_t p=self.addr;
        store<uint32_t>(p+8,1);
#if GA2_DISC_IS(ZETTAI)
        if(!load<uint32_t>(p+0x68)) tail=Tail::restart;
        else { Common_InitFade(gptr<void>(load<uint32_t>(kData_Fade_C01021))); C01012(self); }
#elif GA2_DISC_IS(MUGEN_2)
        const uint32_t mode=load<uint32_t>(p+0x68);
        if(mode==1) tail=Tail::notify;
        else if(mode) { Common_InitFade(gptr<void>(load<uint32_t>(kData_Fade_C01021))); C01012(self); }
        else {
            const uint32_t scene=titleGalaxy409(), data=load<uint32_t>(scene+0x1c);
            if(load<uint32_t>(data+4) && !load<uint32_t>(0x2beacc)) {
                store<uint32_t>(p+0x68,1);
                const uint32_t root=load<uint32_t>(kData_Object_C01021), child=load<uint32_t>(root);
                const uint32_t entry=load<uint32_t>(child+0x34)+0x20;
                const uint32_t adjusted=child+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
                ::ga2::call<void(gptr<void>,uint32_t,uint32_t,gptr<void>)>(load<uint32_t>(entry+4),gptr<void>(adjusted),0xc,0,gptr<void>(child));
            } else {
                const uint32_t again=titleGalaxy409();
                tail=load<uint32_t>(load<uint32_t>(again+0x1c)) ? Tail::initialize : Tail::restart;
            }
        }
#else
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t modeOffset=0x88;
#else
        constexpr uint32_t modeOffset=0xa0;
#endif
        const uint32_t mode=load<uint32_t>(p+modeOffset);
#if GA2_DISC_IS(EIGOU_2)
        if(mode==7) tail=Tail::restart;
        else
#endif
        if(mode) { Common_InitFade(gptr<void>(load<uint32_t>(kData_Fade_C01021))); C01012(self); }
        else {
            const uint32_t scene=titleGalaxy409();
            if(load<uint32_t>(load<uint32_t>(scene+0x1c))) tail=Tail::initialize;
#if GA2_DISC_IS(EIGOU_2)
            else if(!load<uint32_t>(0x2da59c)) { store<uint32_t>(p+modeOffset,7); tail=Tail::blend; }
#endif
            else tail=Tail::restart;
        }
#endif
    }
    if(tail==Tail::initialize) C01012(self);
    else if(tail==Tail::restart) Game_RestartVisiblePart_C01022(self);
    else if(tail==Tail::notify) (void)Game_ResetFadeAndNotify_C01021(self);
    else if(tail==Tail::blend) Common_SetBlendDefault(gptr<void>(load<uint32_t>(kData_Fade_C01021)),2,0);
}
GA2_END_DISC_NS
