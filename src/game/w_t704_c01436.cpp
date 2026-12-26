#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if !GA2_DISC_IS(ZETTAI)
namespace
{
struct DiscChangeLayout704
{
    uint32_t entry, framework, scene, blend, bgm, sceneOwner, ready, busy, changed, timeout, fileHandle;
    uint32_t stateOffset, selectedOffset, savedOffset, stateLimit;
};
#if GA2_DISC_IS(MUGEN_1)
constexpr DiscChangeLayout704 k704{0x15a470u,0x2f01e4u,0x2f01e8u,0x2d2df4u,0x2d947cu,0x2d2b40u,0x2d9484u,0x2d9490u,0x2d948cu,0x2d9480u,0x2d9488u,0x64u,0x5cu,0u,0x16u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr DiscChangeLayout704 k704{0x156dd8u,0x2d56e4u,0x2d56e8u,0x2b83f4u,0x2bea7cu,0x2b8140u,0x2bea84u,0x2bea90u,0x2bea8cu,0x2bea80u,0x2bea88u,0x4cu,0x44u,0x54u,0x10u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr DiscChangeLayout704 k704{0x15c468u,0x2fe2e4u,0x2fe2e8u,0x2e0e74u,0x2e751cu,0x2e0bc0u,0x2e7524u,0x2e7530u,0x2e752cu,0x2e7520u,0x2e7528u,0x64u,0x5cu,0u,0x16u};
#else
constexpr DiscChangeLayout704 k704{0x15b310u,0u,0u,0x2d3e74u,0x2da524u,0x2d3bc0u,0x2da52cu,0x2da538u,0x2da534u,0x2da528u,0x2da530u,0x64u,0x5cu,0u,0x1bu};
#endif

uint64_t sign704(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
void setState704(uint32_t self,uint32_t state) { store<uint32_t>(self+k704.stateOffset,state); }
bool recognizedDisc704(int32_t type)
{
    return type==5 || (type>-2 && type<1) || (type>15 && type<=20) || (type>=253 && type<256);
}
void command704(uint32_t self,int64_t key) { C01449(gptr<void>(self),0,key); }
void blend704(int32_t mode,uint32_t restart,float time)
{
    Common_SetBlend(gptr<void>(load<uint32_t>(k704.blend)),mode,0x80000000u,restart,time);
}
void sound704(uint32_t self) { Common_InitSoundGlobals_C00957(self+0x6cu); }
void sceneCallback704()
{
    const uint32_t owner=load<uint32_t>(k704.sceneOwner);
    const uint32_t object=load<uint32_t>(owner);
    const uint32_t slot=load<uint32_t>(object+0x34u)+0x28u;
    const int32_t adjust=load<int16_t>(slot);
    const uint32_t function=load<uint32_t>(slot+4u);
    ::ga2::call<void(gptr<void>,uint64_t,gptr<void>)>(function,
        gptr<void>(object+static_cast<uint32_t>(adjust)),0u,gptr<void>(object));
}
}

// orig mugen-1 0x15a470, mugen-2 0x156dd8, eigou-1 0x15c468, eigou-2 0x15b310; cluster C01436
// Per-frame disc-change controller. Disc-local global slots and object offsets follow each native listing.
void CScene_DiscChange_vfn_2(gptr<void> self,float dt)
{
    const uint32_t p=self.addr;
    const uint32_t frameSize=GA2_DISC_IS(EIGOU_2)?0x40u:0x90u;
    ::ga2::GuestFrame frame(frameSize);
    const uint32_t sp=frame.addr();
    w114::save(frame,GA2_DISC_IS(EIGOU_2)?0x00u:0x40u,16u);
    w114::save(frame,GA2_DISC_IS(EIGOU_2)?0x08u:0x48u,17u);
    w114::save(frame,GA2_DISC_IS(EIGOU_2)?0x10u:0x50u,18u);
    w114::save(frame,GA2_DISC_IS(EIGOU_2)?0x18u:0x58u,19u);
    w114::save(frame,GA2_DISC_IS(EIGOU_2)?0x20u:0x60u,20u);
    w114::save(frame,GA2_DISC_IS(EIGOU_2)?0x28u:0x68u,21u);
    if(!GA2_DISC_IS(EIGOU_2)) w114::save(frame,0x70u,22u);
    w114::save(frame,GA2_DISC_IS(EIGOU_2)?0x30u:0x78u,31u);
    store<float>(sp+(GA2_DISC_IS(EIGOU_2)?0x38u:0x80u),::ga2::g_env.ctx->f[20]);
    struct Restore704 { uint32_t at; ~Restore704(){::ga2::g_env.ctx->f[20]=load<float>(at);} } restore{sp+(GA2_DISC_IS(EIGOU_2)?0x38u:0x80u)};
    ::ga2::g_env.ctx->f[20]=dt;

#if GA2_DISC_IS(MUGEN_2)
    uint32_t framework=load<uint32_t>(k704.framework);
    if(framework==0u) { framework=C00059(0xc8u).addr; CFramework_Init_C00296(gptr<void>(framework)); store<uint32_t>(k704.framework,framework); }
    const gptr<void> input=Common_ElementAddr50(gptr<void>(framework),0);
    const int32_t cdStatus=sceCdStatus();
    const int32_t discType=sceCdGetDiskType2();
    if(cdStatus==1) store<uint32_t>(k704.changed,1u);
    else {
        if(load<uint32_t>(k704.changed)!=0u) {
            store<uint32_t>(k704.busy,1u);
            if(load<int32_t>(p+0x44u)>=0) Common_SetBlendDefault(gptr<void>(load<uint32_t>(k704.blend)),2,0u);
        }
        store<uint32_t>(k704.changed,0u);
    }
    if(load<uint32_t>(k704.ready)!=0u && Common_AnyChildVfn10_C00347(input,0x40u)!=0) {
        (void)Common_C00842(5);
        (void)Game_ResetCgSlotState_C01451(self);
        store<uint32_t>(k704.ready,0u);
        setState704(p,load<uint32_t>(p+0x54u));
    }
    const uint32_t state=load<uint32_t>(p+0x4cu);
    switch(state) {
    case 0:
        store<uint32_t>(k704.changed,0u);
        store<uint32_t>(k704.busy,0u);
        store<uint32_t>(k704.ready,0u);
        setState704(p,2u);
        break;
    case 1:
        store<uint32_t>(k704.ready,1u);
        store<uint32_t>(p+0x54u,2u);
        command704(p,0x13);
        if(Common_AnyChildVfn10_C00347(input,0x20u)!=0) {
            (void)Common_C00842(1);
            command704(p,0x1c);
            setState704(p,4u);
            store<uint32_t>(k704.ready,1u);
            store<uint32_t>(p+0x54u,2u);
        }
        break;
    case 2:
        blend704(2,1u,0.01f);
        setState704(p,3u);
        break;
    case 3:
        store<uint32_t>(p+0x44u,Common_RandomNext31()%6u);
        Common_SetBlendDefault(gptr<void>(load<uint32_t>(k704.blend)),1,0u);
        setState704(p,8u);
        store<uint32_t>(k704.changed,0u);
        store<uint32_t>(k704.busy,0u);
        break;
    case 4:
    case 8:
    case 12: {
        const bool first=state==4u, second=state==8u;
        if(!first) store<uint32_t>(k704.ready,0u);
        if(!load<uint32_t>(k704.busy)) break;
        if(!first && load<int32_t>(p+0x44u)>=0) {
            if(!Common_HasWord4(gptr<void>(load<uint32_t>(k704.blend)))) {
                const uint32_t fade=load<uint32_t>(k704.blend);
                store<int32_t>(p+0x44u,-1);
                Common_InitFade(gptr<void>(fade));
            }
            break;
        }
        if(first) store<uint32_t>(k704.ready,0u);
        command704(p,0x16);
        if(cdStatus==1) {
            store<uint32_t>(k704.busy,0u);
            command704(p,first?0x1a:second?0x0d:0x0e);
            break;
        }
        if(cdStatus!=10 && discType!=0) {
            store<uint32_t>(k704.timeout,0u);
            break;
        }
        if(discType==0x14) {
            store<uint32_t>(k704.busy,0u);
            if(first) store<uint32_t>(k704.ready,0u);
            const uint32_t path=p+(first?0x58u:second?0x98u:0xd8u);
            const int32_t handle=AxlMsFileOpen(gptr<const char>(path),1,0u,0u);
            store<int32_t>(k704.fileHandle,handle);
            setState704(p,state+(handle?1u:2u));
            break;
        }
        if(!discType || !recognizedDisc704(discType)) {
            const uint32_t count=load<uint32_t>(k704.timeout)+1u;
            store<uint32_t>(k704.timeout,count);
            if(static_cast<int32_t>(count)<0x79) break;
        }
        if(first) store<uint32_t>(k704.ready,1u);
        store<uint32_t>(k704.busy,0u);
        if(first) store<uint32_t>(p+0x54u,2u);
        setState704(p,state+2u);
        break;
    }
    case 5:
    case 9:
    case 13: {
        const uint32_t status=AxlMsFileGetStatus(load<uint32_t>(k704.fileHandle));
        if(status==2u) setState704(p,state+2u);
        else if(status==0u || status==3u) setState704(p,state+1u);
        break;
    }
    case 6:
        command704(p,0x1d);
        store<uint32_t>(k704.ready,1u);
        store<uint32_t>(p+0x54u,2u);
        setState704(p,4u);
        break;
    case 7: {
        command704(p,0x0c);
        uint32_t scene=load<uint32_t>(k704.scene);
        if(!scene) {
            scene=C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(k704.scene,scene);
        }
        const uint32_t data=load<uint32_t>(scene+0x1cu);
        setState704(p,12u);
        store<uint32_t>(data+4u,0u);
        break;
    }
    case 10: command704(p,0x0a); setState704(p,8u); break;
    case 11:
        (void)Game_ResetCgSlotState_C01451(self);
        if(Game_TestVisibleOfWord8(self)==0u) {
            (void)scePadEnd();
            const uint32_t format=0x2e07d8u;
            const uint32_t launchParam=0x2bea94u;
            (void)Libc_sprintf_C05663(gptr<char>(sp),gptr<const char>(format),sign704(p+0x98u),0,0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            (void)LoadExecPS2(sign704(sp),1,gptr<void>(launchParam));
        }
        break;
    case 14: command704(p,0x0b); setState704(p,12u); break;
    case 15:
        (void)Game_ResetCgSlotState_C01451(self);
        if(Game_TestVisibleOfWord8(self)==0u) sceneCallback704();
        break;
    default: break;
    }
#elif !GA2_DISC_IS(EIGOU_2)
    uint32_t framework=load<uint32_t>(k704.framework);
    if(framework==0u) { framework=C00059(0xc8u).addr; CFramework_Init_C00296(gptr<void>(framework)); store<uint32_t>(k704.framework,framework); }
    const gptr<void> input=Common_ElementAddr50(gptr<void>(framework),0);
    const int32_t cdStatus=sceCdStatus();
    const int32_t discType=sceCdGetDiskType2();
    if(cdStatus==1) store<uint32_t>(k704.changed,1u);
    else {
        if(load<uint32_t>(k704.changed)!=0u) {
            store<uint32_t>(k704.busy,1u);
            const int32_t index=load<int32_t>(p+0x5cu);
            if(index>=0) Common_SetBlendDefault(gptr<void>(load<uint32_t>(k704.blend)),2,0u);
        }
        store<uint32_t>(k704.changed,0u);
    }
    uint32_t state=load<uint32_t>(p+k704.stateOffset);
    if(load<uint32_t>(k704.ready)!=0u && Common_AnyChildVfn10_C00347(input,0x40u)!=0) {
        (void)Common_C00842(5);
        store<uint32_t>(k704.ready,0u);
        state=(state==9u)?7u:0x15u;
        setState704(p,state);
    }
    switch(state) {
    case 0:
        store<uint32_t>(k704.busy,0u); store<uint32_t>(k704.changed,0u); store<uint32_t>(k704.ready,0u);
        command704(p,0); sound704(p); setState704(p,1u); break;
    case 1:
        if(Common_PollMemoryCard_C00951()==1) { (void)Game_ResetCgSlotState_C01451(self); setState704(p,2u); }
        break;
    case 2: {
        store<uint32_t>(k704.ready,0u);
        uint32_t scene=load<uint32_t>(k704.scene);
        if(scene==0u) { scene=C00059(0x20u).addr; Game_InitGalaxyScene_C00986(gptr<void>(scene)); store<uint32_t>(k704.scene,scene); }
        const uint32_t sceneData=load<uint32_t>(scene+0x1cu);
        if(load<uint32_t>(sceneData+4u)==0u) { setState704(p,4u); store<uint32_t>(k704.ready,1u); }
        else setState704(p,5u);
        break;
    }
    case 4:
        command704(p,0x12);
        if(Common_AnyChildVfn10_C00347(input,0x20u)!=0) { (void)Common_C00842(1); command704(p,0x1c); setState704(p,9u); store<uint32_t>(k704.ready,1u); }
        break;
    case 5: blend704(2,1u,0.01f); setState704(p,6u); break;
    case 6:
        store<int32_t>(p+0x5cu,static_cast<int32_t>(Common_RandomNext31()%6u)+6);
        Common_SetBlendDefault(gptr<void>(load<uint32_t>(k704.blend)),1,0u); setState704(p,13u);
        store<uint32_t>(k704.changed,0u); store<uint32_t>(k704.busy,0u); break;
    case 7:
        (void)Game_ResetCgSlotState_C01451(self); blend704(2,1u,0.01f); setState704(p,8u); break;
    case 8:
        store<int32_t>(p+0x5cu,static_cast<int32_t>(Common_RandomNext31()%6u));
        Common_SetBlendDefault(gptr<void>(load<uint32_t>(k704.blend)),1,0u); setState704(p,0x11u);
        store<uint32_t>(k704.changed,0u); store<uint32_t>(k704.busy,0u); break;
    case 12:
        command704(p,0x0c);
        setState704(p,13u);
        state=13u;
        [[fallthrough]];
    case 9:
    case 13:
    case 17: {
        const bool first=state==9u, second=state==13u;
        if(!first) store<uint32_t>(k704.ready,0u);
        if(!load<uint32_t>(k704.busy)) break;
        if(!first && load<int32_t>(p+0x5cu)>=0) {
            if(!Common_HasWord4(gptr<void>(load<uint32_t>(k704.blend)))) {
                const uint32_t fade=load<uint32_t>(k704.blend);
                store<int32_t>(p+0x5cu,-1);
                Common_InitFade(gptr<void>(fade));
            }
            break;
        }
        if(first) store<uint32_t>(k704.ready,0u);
        command704(p,0x16);
        if(cdStatus==1) {
            store<uint32_t>(k704.busy,0u);
            command704(p,first?0x1a:second?0x0e:0x0d);
            break;
        }
        if(cdStatus!=10 && discType!=0) {
            store<uint32_t>(k704.timeout,0u);
            break;
        }
        if(discType==0x14) {
            store<uint32_t>(k704.busy,0u);
            if(first) store<uint32_t>(k704.ready,0u);
            const uint32_t path=p+(first?0xacu:second?0x12cu:0xecu);
            const int32_t handle=AxlMsFileOpen(gptr<const char>(path),1,0u,0u);
            store<int32_t>(k704.fileHandle,handle);
            setState704(p,state+(handle?1u:2u));
            break;
        }
        if(!discType || !recognizedDisc704(discType)) {
            const uint32_t count=load<uint32_t>(k704.timeout)+1u;
            store<uint32_t>(k704.timeout,count);
            if(static_cast<int32_t>(count)<0x79) break;
        }
        if(first) store<uint32_t>(k704.ready,1u);
        store<uint32_t>(k704.busy,0u);
        setState704(p,state+2u);
        break;
    }
    case 10:
    case 14:
    case 18: {
        const uint32_t status=AxlMsFileGetStatus(load<uint32_t>(k704.fileHandle));
        if(status==2u) setState704(p,state+2u);
        else if(status==0u || status==3u) setState704(p,state+1u);
        break;
    }
    case 11:
        command704(p,0x1d);
        store<uint32_t>(k704.ready,1u);
        setState704(p,9u);
        break;
    case 15:
        command704(p,0x0b);
        setState704(p,13u);
        break;
    case 16:
        (void)Game_ResetCgSlotState_C01451(self);
        if(Game_TestVisibleOfWord8(self)==0u) {
            (void)scePadEnd();
            const uint32_t format=GA2_DISC_IS(MUGEN_1)?0x2fb7d8u:0x309b88u;
            const uint32_t launchParam=GA2_DISC_IS(MUGEN_1)?0x2d9494u:0x2e7534u;
            (void)Libc_sprintf_C05663(gptr<char>(sp),gptr<const char>(format),sign704(p+0x12cu),0,0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            (void)LoadExecPS2(sign704(sp),1,gptr<void>(launchParam));
        }
        break;
    case 19: command704(p,0x0au); setState704(p,17u); break;
    case 20:
        (void)Game_ResetCgSlotState_C01451(self);
        if(Game_TestVisibleOfWord8(self)==0u) setState704(p,21u);
        break;
    case 21:
        (void)Game_ResetCgSlotState_C01451(self);
        if(Game_TestVisibleOfWord8(self)==0u) sceneCallback704();
        break;
    default: break;
    }
#else
    const int32_t cdStatus=sceCdStatus();
    const int32_t discType=sceCdGetDiskType2();
    if(cdStatus==1) store<uint32_t>(k704.changed,1u);
    else {
        if(load<uint32_t>(k704.changed)!=0u) {
            store<uint32_t>(k704.busy,1u);
            const int32_t index=load<int32_t>(p+0x5cu);
            if(index>=0) Common_SetBlendDefault(gptr<void>(load<uint32_t>(k704.blend)),2,0u);
        }
        store<uint32_t>(k704.changed,0u);
    }
    uint32_t state=load<uint32_t>(p+k704.stateOffset);
    switch(state) {
    case 0:
        store<uint32_t>(k704.changed,0u);
        store<uint32_t>(k704.busy,0u);
        store<uint32_t>(k704.ready,0u);
        setState704(p,25u);
        break;
    case 25:
        command704(p,1);
        setState704(p,13u);
        store<uint32_t>(k704.ready,0u);
        break;
    case 16:
        command704(p,2);
        state=21u;
        setState704(p,state);
        [[fallthrough]];
    case 13:
    case 21: {
        const bool first=state==13u;
        if(!first) store<uint32_t>(k704.ready,0u);
        if(!load<uint32_t>(k704.busy)) break;
        if(!first && load<int32_t>(p+0x5cu)>=0) {
            if(!Common_HasWord4(gptr<void>(load<uint32_t>(k704.blend)))) {
                const uint32_t fade=load<uint32_t>(k704.blend);
                store<int32_t>(p+0x5cu,-1);
                Common_InitFade(gptr<void>(fade));
            }
            break;
        }
        if(first) store<uint32_t>(k704.ready,0u);
        command704(p,3);
        if(cdStatus==1) {
            store<uint32_t>(k704.busy,0u);
            command704(p,first?4:5);
            break;
        }
        if(cdStatus!=10 && discType!=0) {
            store<uint32_t>(k704.timeout,0u);
            break;
        }
        if(discType==0x14) {
            store<uint32_t>(k704.busy,0u);
            if(first) store<uint32_t>(k704.ready,0u);
            const uint32_t path=p+(first?0xacu:0x12cu);
            const int32_t handle=AxlMsFileOpen(gptr<const char>(path),1,0u,0u);
            store<int32_t>(k704.fileHandle,handle);
            setState704(p,state+(handle?1u:2u));
            break;
        }
        if(!discType || !recognizedDisc704(discType)) {
            const uint32_t count=load<uint32_t>(k704.timeout)+1u;
            store<uint32_t>(k704.timeout,count);
            if(static_cast<int32_t>(count)<0x79) break;
        }
        store<uint32_t>(k704.busy,0u);
        if(first) store<uint32_t>(k704.ready,0u);
        setState704(p,state+2u);
        break;
    }
    case 14:
    case 22: {
        const uint32_t status=AxlMsFileGetStatus(load<uint32_t>(k704.fileHandle));
        if(status==2u) setState704(p,state+2u);
        else if(status==0u || status==3u) setState704(p,state+1u);
        break;
    }
    case 15: command704(p,6); setState704(p,13u); break;
    case 23: command704(p,7); setState704(p,21u); break;
    case 24:
        (void)Game_ResetCgSlotState_C01451(self);
        if(Game_TestVisibleOfWord8(self)==0u) setState704(p,26u);
        break;
    case 26:
        (void)Game_ResetCgSlotState_C01451(self);
        if(Game_TestVisibleOfWord8(self)==0u) sceneCallback704();
        break;
    default: break;
    }
#endif
    Game_AdvanceSmallCgChange_C01437(self);
    Cg_UpdateAll(dt,gptr<void>(load<uint32_t>(k704.bgm)));
}
#endif
GA2_END_DISC_NS
