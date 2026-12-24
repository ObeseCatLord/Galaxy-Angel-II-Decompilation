// t317: scene release, game over, variable menu and the two Slg model steps.
#include "ga2gen.h"
#include "ga2/field.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t206.h"
#include "common/w_t114_frame.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t framework317[] = {0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t bgm317[] = {0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
    constexpr uint32_t root317[] = {0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    uint64_t sx317(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    gptr<void> framework()
    {
        const uint32_t slot=framework317[GA2_DISC];
        uint32_t p=load<uint32_t>(slot);
        if (!p) { p=C00059(0xc8u).addr; CFramework_Init_C00296(gptr<void>(p)); store<uint32_t>(slot,p); }
        return gptr<void>(p);
    }
    void saveFloat317(const ::ga2::GuestFrame &f,uint32_t off,unsigned reg)
    {
        uint32_t bits;
        std::memcpy(&bits,&::ga2::g_env.ctx->f[reg],4);
        store<uint32_t>(f.addr()+off,bits);
    }
    struct SavedFloat317
    {
        uint32_t bits; unsigned reg;
        SavedFloat317(const ::ga2::GuestFrame &f,uint32_t off,unsigned r):reg(r)
        { std::memcpy(&bits,&::ga2::g_env.ctx->f[r],4); store<uint32_t>(f.addr()+off,bits); }
        ~SavedFloat317() { std::memcpy(&::ga2::g_env.ctx->f[reg],&bits,4); }
    };
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x16bc28, mugen-2 0x16d6c8; cluster C06830
// Advance the selected model command, queueing the next command when finished.
void Game_StepSlgModel_C06830(float dt,gptr<void> self)
{
    ::ga2::GuestFrame f(0x40);
    w114::save(f,8,17); w114::save(f,0x10,18);
    SavedFloat317 f21(f,0x38,21); w114::save(f,0,16);
    w114::save(f,0x18,19); w114::save(f,0x20,20); w114::save(f,0x28,31);
    SavedFloat317 f20(f,0x30,20);
    ::ga2::g_env.ctx->f[21]=dt;
    const uint32_t p=self.addr;
    if (load<uint32_t>(p+0x3c)&2u) return;
    const uint32_t sys=load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t state=Game_GetWord448(gptr<void>(sys));
    if (load<uint32_t>(p+0x78)!=state || load<uint32_t>(p+0x64)!=0 ||
        load<int32_t>(p+0x70)<1) {
        Game_QueueVibrationTableEntry_C06832(static_cast<int64_t>(sx317(p))); return;
    }
    auto entry=[&] {
        const uint32_t row=load<uint32_t>(load<uint32_t>(kData_Ptr_SlgModelTable_t206)+16u*load<uint32_t>(p+0x60)+4u);
        return row+20u*load<uint32_t>(p+0x6c);
    };
    const float limit=load<float>(entry()+4);
    ::ga2::g_env.ctx->f[20]=limit;
    if (load<uint32_t>(p+0x74)) {
        auto manager=[] {
            constexpr uint32_t slots[]={0x2d3d80,0,0x2d5880,0,0};
            uint32_t q=load<uint32_t>(slots[GA2_DISC]);
            if (!q) { q=C00059(0x1cu).addr; Common_InitObjectWithTable18(gptr<void>(q)); store<uint32_t>(slots[GA2_DISC],q); }
            return gptr<void>(q);
        };
        Common_SetMovieCommand0_C06692(manager(),limit,static_cast<int64_t>(sx317(load<uint32_t>(entry()+0xc))));
        Common_SetMovieCommand1_C06693(manager(),limit,sx317(load<uint32_t>(entry()+0x10)));
        store<uint32_t>(p+0x74,0);
    }
    float time=load<float>(p+0x68);
    if (limit<=time) {
        const uint32_t index=load<uint32_t>(p+0x6c)+1u;
        store<uint32_t>(p+0x6c,index);
        if (static_cast<int32_t>(index)>=load<int32_t>(p+0x70)) {
            Game_QueueVibrationTableEntry_C06832(static_cast<int64_t>(sx317(p))); return;
        }
        store<uint32_t>(p+0x68,0); store<uint32_t>(p+0x74,1); time=0.f;
    }
    store<float>(p+0x68,time+dt);
}

// orig zettai 0x1bed30, mugen-2 0x1c07d0; cluster C07169
// Step the CG-controlled model and drop its queue when its time expires.
void Game_StepSlgModelCg_C07169(float dt,gptr<void> self)
{
    ::ga2::GuestFrame f(0x40);
    w114::save(f,8,17); w114::save(f,0x18,19); SavedFloat317 saved(f,0x38,20);
    w114::save(f,0,16); w114::save(f,0x10,18); w114::save(f,0x20,20);
    w114::save(f,0x28,21); w114::save(f,0x30,31);
    ::ga2::g_env.ctx->f[20]=dt;
    const uint32_t p=self.addr;
    if (load<uint32_t>(p+0x78)) return;
    const uint32_t sys=load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t state=Game_GetWord448(gptr<void>(sys));
    (void)Cg_SetVisible(gptr<void>(Game_GetWord458(gptr<void>(sys))),gptr<void>(load<uint32_t>(p+0x60)),state==5u?1:0);
    (void)Cg_SetTime(load<float>(p+0x64),gptr<void>(Game_GetWord458(gptr<void>(sys))),gptr<void>(load<uint32_t>(p+0x60)));
    const auto elem=Common_ElementAddr50(framework(),0);
    float time=load<float>(p+0x64);
    if (time!=0.f) {
        const int32_t index=Game_GetIndexIfWord71C(gptr<void>(sys),0x1c);
        if (Common_DispatchKeyToObjects_C00361(elem,index))
            Game_DropQueueAndSetBankSource_C02959(gptr<void>(load<uint32_t>(sys+0x7c4)));
        time=load<float>(p+0x64);
    }
    time+=dt; store<float>(p+0x64,time);
    if (load<float>(p+0x68)<=time ||
        (load<uint32_t>(p+0x6c) && !load<uint32_t>(load<uint32_t>(p+0x6c)+0x364)))
        Game_DropQueueAndSetBankSource_C02959(gptr<void>(load<uint32_t>(sys+0x7c4)));
}
#endif

// orig zettai 0x14dc98, mugen-1 0x1511e8, mugen-2 0x14e500, eigou-1 0x152b00, eigou-2 0x151e00; cluster C01310
// Step the game over CG and BGM state.
void CScene_GameOver_vfn_2(gptr<void> self,float dt)
{
    ::ga2::GuestFrame f(0x30);
    w114::save(f,8,17); SavedFloat317 saved(f,0x20,20);
    w114::save(f,0,16); w114::save(f,0x10,18); w114::save(f,0x18,31);
    ::ga2::g_env.ctx->f[20]=dt;
    const uint32_t p=self.addr;
    const int32_t state=load<int32_t>(p+8);
    if (!state) return;
    const auto elem=Common_ElementAddr50(framework(),0);
    if (state==2) {
        if (Common_DispatchKeyToObjects_C00361(elem,5) || Common_DispatchKeyToObjects_C00361(elem,6)) {
            (void)Cg_Start(1.f,gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x1c)),1);
            store<uint32_t>(p+8,3);
#if GA2_DISC_IS(ZETTAI)
            Game_FadeOutBgm_C06709(gptr<void>(load<uint32_t>(bgm317[GA2_DISC])),0.5f);
#else
            Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(bgm317[GA2_DISC])),0.5f);
#endif
        }
    } else if (state<3) {
        if (state==1 && Cg_TestFlag4(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x14)))) {
            (void)Cg_Start(0.f,gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x18)),1);
            store<uint32_t>(p+8,2);
        }
    } else if (state==3) {
        if (!Cg_TestFlagBySelector(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x1c)),1)) {
            const auto bgm=gptr<void>(load<uint32_t>(bgm317[GA2_DISC]));
#if GA2_DISC_IS(ZETTAI)
            const uint32_t playing=Common_GetNotSignBit7840_C06707(bgm);
#else
            const uint32_t playing=Common_WordTailNonNegative(bgm);
#endif
            if (!playing) store<uint32_t>(p+8,4);
        }
    } else if (state==4) {
        const uint32_t root=load<uint32_t>(load<uint32_t>(root317[GA2_DISC]));
        const uint32_t table=load<uint32_t>(root+0x34);
        const int32_t adjust=load<int16_t>(table+0x10);
        ::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(table+0x14),
            gptr<void>(root+static_cast<uint32_t>(adjust)),1u,0u);
        store<uint32_t>(p+8,0);
    }
    Cg_UpdateAll(dt,gptr<void>(load<uint32_t>(p+0xc)));
}

// orig zettai 0x146038, mugen-1 0x148db0, mugen-2 0x1468a0, eigou-1 0x149e48, eigou-2 0x1498a0; cluster C01153
// Release Omake handles and panel, then restore the scene table.
uint64_t CScene_Omake_vfn_7(gptr<void> self,uint64_t flags)
{
    {
        ::ga2::GuestFrame f(0x50);
        w114::save(f,0x20,20); w114::save(f,8,17); w114::save(f,0x18,19);
        w114::save(f,0x28,21); w114::save(f,0x30,22); w114::save(f,0x38,23);
        w114::save(f,0,16); w114::save(f,0x10,18); w114::save(f,0x40,31);
        constexpr uint32_t omake[]={0x2d4738,0x2f0d88,0x2d6238,0x2fef18,0x2f1e48};
        constexpr uint32_t base[]={0x2d3c68,0x2f0268,0x2d5768,0x2fe368,0x2f1328};
        constexpr uint32_t sentinel[]={0x7eb3a0,0x508ee8,0x7ed020,0x517768,0x50a368};
        const uint32_t p=self.addr,slot=kData_Ptr_RaHandleTables_t186;
        store<uint32_t>(p+4,omake[GA2_DISC]);
        auto tables=[&] {
            uint32_t q=load<uint32_t>(slot);
            if (!q) { q=C00059(0x144cu).addr; Common_InitRaHandleTables_C00077(gptr<void>(q)); store<uint32_t>(slot,q); }
            return q;
        };
        for (uint32_t off=8;off<=0xc;off+=4) {
            if (load<uint32_t>(p+off)!=load<uint32_t>(sentinel[GA2_DISC])) {
                const uint32_t q=tables();
                (void)Common_QueueHandleObjectNode_C00098(gptr<void>(q),load<uint32_t>(p+off));
                store<uint32_t>(p+off,load<uint32_t>(sentinel[GA2_DISC]));
            }
        }
        Common_DrainPendingList_C00085(gptr<void>(tables()));
        const uint32_t panel=load<uint32_t>(p+0x10);
        if (panel) { (void)Game_DestroyOmakePanel_C01149(gptr<void>(panel),3u); store<uint32_t>(p+0x10,0); }
        (void)Common_ReleaseFontTexture_C00287();
        (void)Common_ExchangeWord1C(framework(),load<uint32_t>(p+0x14));
        store<uint32_t>(p+4,base[GA2_DISC]);
    }
    if (flags&1u) return C00060(self);
    return 0;
}

// orig zettai 0x1ffc38, mugen-1 0x2192d8, mugen-2 0x2016e0, eigou-1 0x225ed8, eigou-2 0x21a348; cluster C04088
// Process the variable menu cursor and its two actions.
void AdvMode_CVarMenu_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame f(0x30);
    w114::save(f,8,17); w114::save(f,0,16); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,31);
    const uint32_t p=self.addr;
    if (!load<uint32_t>(p+0x48)) return;
    const auto elem=Common_ElementAddr50(framework(),1);
    const int32_t count=static_cast<int32_t>(load<uint32_t>(p+0x5c)-load<uint32_t>(p+0x58))>>5;
    if (Common_AnyChildSlot30_C00351(elem,0x1000u)) {
        const int32_t cur=load<int32_t>(p+0x50);
        store<uint32_t>(p+0x50,cur<1?static_cast<uint32_t>(count)-1u:static_cast<uint32_t>(cur)-1u);
        ShortB3_C04098(self);
    } else if (Common_AnyChildSlot30_C00351(elem,0x4000u)) {
        const int32_t cur=load<int32_t>(p+0x50);
        store<uint32_t>(p+0x50,static_cast<int32_t>(static_cast<uint32_t>(count)-1u)<=cur?0u:static_cast<uint32_t>(cur)+1u);
        ShortB3_C04098(self);
    }
    if (Common_AnyChildSlot30_C00351(elem,0x2000u)) ShortB3_C04089(self,1);
    else if (Common_AnyChildSlot30_C00351(elem,0x8000u)) ShortB3_C04089(self,-1);
    if (Common_AnyChildVfn10_C00347(elem,0x40u)) {
        const auto first=Common_ElementAddr50(framework(),0);
        store<uint32_t>(first.addr+0x40,0);
        const uint32_t table=load<uint32_t>(p+8);
        const int32_t adjust=load<int16_t>(table+0x28);
        ::ga2::call<uint64_t(gptr<void>)>(load<uint32_t>(table+0x2c),gptr<void>(p+static_cast<uint32_t>(adjust)));
    }
}
GA2_END_DISC_NS
