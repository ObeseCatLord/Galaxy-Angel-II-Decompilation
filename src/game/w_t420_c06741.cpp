#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t216.h"

GA2_BEGIN_DISC_NS
#if !GA2_DISC_IS(EIGOU_1)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t banks420[]{0x2d3be4,0x2f01e4,0x2d56e4,0,0x2f12a4};
#if GA2_DISC_IS(MUGEN_2)
constexpr uint32_t menu=0x78, selector=0x88, songIndex=0x8c, count=0x90, playing=0x94, songs=0x98;
#elif GA2_FAMILY_IS(B)
constexpr uint32_t menu=0x7c, selector=0x8c, songIndex=0x90, count=0x94, playing=0x9c, songs=0xa0;
#else
constexpr uint32_t menu=0x7c, selector=0x8c, songIndex=0x90, count=0x94, playing=0x98, songs=0x9c;
#endif
uint32_t bgm420() { return load<uint32_t>(kData_Ptr_BgmMgr_t216); }
uint32_t bgmStatus420()
{
#if GA2_DISC_IS(ZETTAI)
    return Common_GetWord7844(gptr<void>(bgm420()));
#else
    return Common_GetTailWord4(gptr<void>(bgm420()));
#endif
}
void stopBgm420(float fade)
{
#if GA2_DISC_IS(ZETTAI)
    Game_FadeOutBgm_C06709(gptr<void>(bgm420()),fade);
#else
    Common_BgmMgrStop_C00705(gptr<void>(bgm420()),fade);
#endif
}
uint32_t bank420()
{
    uint32_t bank=load<uint32_t>(banks420[GA2_DISC]);
    if(!bank) {
        bank=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(bank));
        store<uint32_t>(banks420[GA2_DISC],bank);
    }
    return bank;
}
int32_t remainder420(int32_t dividend,int32_t divisor,uint32_t backwards)
{
    if(!divisor) {
#if GA2_FAMILY_IS(A)
        const uint32_t at=backwards?0x1d0u:0x208u;
#else
        const uint32_t at=backwards?0x20cu:0x26cu;
#endif
        auto setDivideResult=[&] {
            auto *ctx=::ga2::g_env.ctx;
            ctx->hi=static_cast<uint64_t>(static_cast<int64_t>(dividend));
            ctx->lo=dividend<0?1u:UINT64_MAX;
        };
#if GA2_FAMILY_IS(A)
        if(!backwards) setDivideResult(); // This listing divides before its zero-divisor break.
#endif
        trap::breakAt(kAddr_COmakeBgmPlayer_vfn_2+at,kAddr_COmakeBgmPlayer_vfn_2+at-4);
        setDivideResult();
        return dividend;
    }
    const int32_t remainder=divisor==-1?0:dividend%divisor;
    auto *ctx=::ga2::g_env.ctx;
    ctx->hi=static_cast<uint64_t>(static_cast<int64_t>(remainder));
    ctx->lo=static_cast<uint64_t>(static_cast<int64_t>(trap::divLo(dividend,divisor)));
    return remainder;
}
int32_t track420(uint32_t self)
{
    const uint32_t index=load<uint32_t>(self+songIndex);
    return load<int32_t>(load<uint32_t>(self+songs)+index*68u);
}
void switchTrack420(uint32_t self)
{
    (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(bgm420()),track420(self),1,0.5f,0.f);
#if GA2_FAMILY_IS(B)
    Common_SetTailVolumeBoth_C00701(gptr<void>(bgm420()),load<int32_t>(self+0x98),0.f);
#endif
}
void updateIcons420(uint32_t self)
{
    if(load<uint32_t>(self+playing)) {
        store<uint32_t>(self+menu+8,0); store<uint32_t>(self+menu+4,3);
    } else {
        store<uint32_t>(self+menu+4,0); store<uint32_t>(self+menu+8,2);
    }
    (void)Game_ReplaceFourReferences_C06754(gptr<void>(self));
}
void selectAction420(uint32_t self)
{
#if GA2_FAMILY_IS(B)
    const uint32_t sceneSlot=banks420[GA2_DISC]+4;
    uint32_t scene=load<uint32_t>(sceneSlot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot,scene);
    }
    const uint32_t catalog=load<uint32_t>(scene+0x1c)+(GA2_DISC_IS(MUGEN_1)?8u:12u);
#endif
    const int32_t action=load<int32_t>(self+selector);
    if(action==0 || action==3) {
        const uint32_t backwards=action==0;
#if GA2_FAMILY_IS(B)
        uint32_t attempts=0;
        while(attempts!=load<uint32_t>(self+count)) {
            const int32_t n=load<int32_t>(self+count);
            const uint32_t old=load<uint32_t>(self+songIndex);
            const int32_t dividend=static_cast<int32_t>(backwards?old+static_cast<uint32_t>(n)-1u:old+1u);
            const int32_t next=remainder420(dividend,n,backwards);
            store<int32_t>(self+songIndex,next);
            if(Game_C01578(gptr<void>(catalog),track420(self))) break;
            ++attempts;
        }
#else
        const int32_t n=load<int32_t>(self+count);
        const uint32_t old=load<uint32_t>(self+songIndex);
        const int32_t dividend=static_cast<int32_t>(backwards?old+static_cast<uint32_t>(n)-1u:old+1u);
        store<int32_t>(self+songIndex,remainder420(dividend,n,backwards));
#endif
        if(load<uint32_t>(self+playing)) {
            if(bgmStatus420()) stopBgm420(0.f);
            switchTrack420(self);
        }
    } else if(action==1) {
        if(load<uint32_t>(self+playing)) {
            if(bgmStatus420()) Common_QueueSoundPair66_C00707(gptr<void>(bgm420()));
            else Common_QueueSoundPair65_C00706(gptr<void>(bgm420()));
        } else {
            switchTrack420(self);
            store<uint32_t>(self+playing,1);
        }
    } else if(action==2) {
        if(load<uint32_t>(self+playing)) {
            const float fade=bgmStatus420()?0.f:0.5f;
            stopBgm420(fade);
            store<uint32_t>(self+playing,0);
        }
    }
    updateIcons420(self);
}
void input420(uint32_t s,uint32_t child)
{
    auto dispatch=[&](int32_t key) { return Common_DispatchKeyToObjects_C00361(gptr<void>(child),key); };
    int32_t step=0;
    if(dispatch(4)) step=1;
    else if(dispatch(3)) step=-1;
    else if(dispatch(1)) {
        (void)Common_C00842(0);
        Game_StoreThreeWords_C01224(gptr<void>(load<uint32_t>(s)),3,GA2_DISC_IS(EIGOU_2)?3:4,0);
        (void)Game_ReplaceFourReferences_C06754(gptr<void>(s));
    }
    if(step) {
        uint32_t index=load<uint32_t>(s+selector)+static_cast<uint32_t>(step);
        while(index<4 && load<uint32_t>(s+menu+4*index)==2) index+=static_cast<uint32_t>(step);
        if(index<4) {
            store<uint32_t>(s+selector,index);
            (void)Game_ReplaceFourReferences_C06754(gptr<void>(s));
            (void)Common_C00842(0);
        }
    }
    if(dispatch(5)) { selectAction420(s); return; }
    if(!Game_CallSelectedEntryThunk_C06758(gptr<void>(load<uint32_t>(s)))) return;
    if(dispatch(6)) {
#if GA2_DISC_IS(EIGOU_2)
        Game_StoreThreeWords_C01224(gptr<void>(load<uint32_t>(s)),2,3,0);
#else
        const uint32_t parent=load<uint32_t>(s);
        if(!load<uint32_t>(parent+0x10)) (void)Game_CallSlotObjectMethod_C01225(gptr<void>(parent),6,3,0);
        Game_StoreThreeWords_C01224(gptr<void>(load<uint32_t>(s)),2,4,0);
#endif
        (void)Common_C00842(5); return;
    }
    for(uint32_t mask : {8u,4u,2u,1u}) {
        if(!Common_AnyChildVfn10_C00347(gptr<void>(child),mask)) continue;
        const int32_t index=Game_GetIndexedWordOrFallback_C06759(gptr<void>(load<uint32_t>(s)));
        const uint64_t signedIndex=static_cast<uint64_t>(static_cast<int64_t>(index));
        const uint64_t direction=(mask==8 || mask==2)?1u:UINT64_MAX;
        (void)Game_CallSlotObjectMethod_C01225(gptr<void>(load<uint32_t>(s)),mask>=4?9:8,signedIndex,direction);
        break;
    }
}
uint32_t visibility420(uint32_t s)
{
    auto manager=[&] { return gptr<void>(load<uint32_t>(s+4)); };
    auto obj=[&](uint32_t off) { return gptr<void>(load<uint32_t>(s+off)); };
    if(!Cg_TestFlag4(manager(),obj(0x14))) return 0;
    if(load<uint32_t>(s+playing) && !bgmStatus420()) {
        if(!Cg_TestVisible(manager(),obj(0x1c))) (void)Cg_Start(0.f,manager(),obj(0x1c),1);
        return Cg_TestVisible(manager(),obj(0x18))!=0;
    }
    if(Cg_TestVisible(manager(),obj(0x1c))) (void)Cg_Start(0.f,manager(),obj(0x1c),2);
    if(!Cg_TestVisible(manager(),obj(0x18))) {
        (void)Cg_SetVisible(manager(),obj(0x18),1);
        const float duration=Cg_GetDuration(manager(),obj(0x18));
        (void)Cg_SetTime(duration,manager(),obj(0x18));
    }
    return 0;
}
}

// orig zettai 0x143120, mugen-1 0x1454f0, mugen-2 0x143a38, eigou-2 0x146038; cluster C06741
// Update the COmakeBgmPlayer menu and its display objects.
// UNVERIFIED: input callbacks, playback, divide traps, and tail-call effects need integrated comparisons.
void COmakeBgmPlayer_vfn_2(gptr<void> self)
{
    uint32_t hide=0, manager=0, object=0;
    {
#if GA2_FAMILY_IS(A)
        ::ga2::GuestFrame frame(0x20);
#else
        ::ga2::GuestFrame frame(0x30);
#endif
        w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
#if GA2_FAMILY_IS(B)
        const uint32_t saveF=frame.addr()+0x20;
        store<float>(saveF,::ga2::g_env.ctx->f[20]);
        struct Restore { uint32_t p; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(p); } } restore{saveF};
#endif
        const uint32_t s=self.addr;
        if(load<uint32_t>(s+8)) {
            const uint32_t child=Common_ElementAddr50(gptr<void>(bank420()),0).addr;
            if(Cg_TestFlag4(gptr<void>(load<uint32_t>(s+4)),gptr<void>(load<uint32_t>(s+0x14)))) input420(s,child);
        }
        hide=visibility420(s);
        if(hide) { manager=load<uint32_t>(s+4); object=load<uint32_t>(s+0x18); }
    }
    if(hide) (void)Cg_SetVisible(gptr<void>(manager),gptr<void>(object),0);
}
#endif
GA2_END_DISC_NS
