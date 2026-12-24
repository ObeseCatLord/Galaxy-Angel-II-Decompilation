#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t117.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t frameworkSlots409[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t galaxySlots409[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t stageWords409[]{0,0x9d9c,0,0xaeb0,0x9da0};
uint32_t framework409()
{
    const uint32_t slot=frameworkSlots409[GA2_DISC];
    uint32_t framework=load<uint32_t>(slot);
    if(!framework) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(slot,framework);
    }
    return framework;
}
uint32_t galaxy409()
{
    const uint32_t slot=galaxySlots409[GA2_DISC];
    uint32_t galaxy=load<uint32_t>(slot);
    if(!galaxy) {
        galaxy=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(galaxy));
        store<uint32_t>(slot,galaxy);
    }
    return galaxy;
}
uint64_t sx409(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}
// orig zettai 0x155a70, mugen-1 0x159998, mugen-2 0x156368, eigou-1 0x15b960, eigou-2 0x15a808; cluster C01418
// Advance the loading scene's resource stages and update its CG list.
void CScene_SlgNowLoading_vfn_2(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x20,ctx->f[20]);
    struct Restore { uint32_t sp; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(sp+0x20); } } restore{frame.addr()};
    ctx->f[20]=dt;
    const uint32_t p=self.addr;
    const auto part=Common_ElementAddr50(gptr<void>(framework409()),0);
    const uint32_t phase=load<uint32_t>(p+0x28);
    if(phase==0) {
        Common_SetBlend(gptr<void>(load<uint32_t>(kData_Fade_C01021)),1,0x80000000u,1,::ga2::floatFromBits(0x3e4cccccu));
        store<uint32_t>(p+0x28,1);
    }
    if(phase==0 || phase==1) {
        C01246(sx409(load<uint32_t>(p+0x30)),sx409(load<uint32_t>(p+0x34)));
        store<uint32_t>(p+0x28,2);
    } else if(phase==2) {
        if(C01237(sx409(load<uint32_t>(p+0x30)),sx409(load<uint32_t>(p+0x34)),load<int32_t>(p+0x38))) store<uint32_t>(p+0x28,3);
    } else if(phase==3) {
        Game_LoadTextureSection_C01249(sx409(load<uint32_t>(p+0x30)),sx409(load<uint32_t>(p+0x34)));
        store<uint32_t>(p+0x28,4);
    } else if(phase==4) {
        if(C01238(sx409(load<uint32_t>(p+0x30)),sx409(load<uint32_t>(p+0x34)))) store<uint32_t>(p+0x28,5);
    } else if(phase==5) {
        Game_LoadInitSection_C01243(sx409(load<uint32_t>(p+0x30)),sx409(load<uint32_t>(p+0x34)));
        store<uint32_t>(p+0x24,1); store<uint32_t>(p+0x28,6);
    } else if(phase==6) {
        if(Game_NamedTableHasWord24OfGlobalWord()) {
            store<uint32_t>(p+0x24,0);
#if !GA2_FAMILY_IS(A)
            const uint32_t scene=galaxy409();
            const uint32_t data=load<uint32_t>(scene+0x1c);
            if(load<uint32_t>(data+stageWords409[GA2_DISC])==3) store<uint32_t>(p+0x28,8);
            else
#endif
            { (void)Common_C00842(6); store<uint32_t>(p+0x28,7); }
        }
    } else if(phase==7) {
        if(Common_DispatchKeyToObjects_C00361(part,5)) { (void)Common_C00842(1); store<uint32_t>(p+0x28,8); }
    } else if(phase==8) {
        Common_SetBlend(gptr<void>(load<uint32_t>(kData_Fade_C01021)),2,0x80000000u,1,::ga2::floatFromBits(0x3e4cccccu));
        store<uint32_t>(p+0x28,9);
    } else if(phase==9) {
        if(!Common_HasWord4(gptr<void>(load<uint32_t>(kData_Fade_C01021)))) {
            const uint32_t root=load<uint32_t>(kData_Object_C01021);
            const uint32_t child=load<uint32_t>(root), entry=load<uint32_t>(child+0x34)+0x18;
            const uint32_t adjusted=child+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
            ::ga2::call<void(gptr<void>,uint32_t,uint32_t,uint32_t)>(load<uint32_t>(entry+4),gptr<void>(adjusted),3,0,0);
        }
    }
    Cg_UpdateAll(dt,gptr<void>(load<uint32_t>(p+8)));
}
GA2_END_DISC_NS
