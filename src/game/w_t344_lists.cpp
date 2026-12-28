// Scene list transitions and their input actions for the CG and model lists.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
gptr<void> ptr344(uint32_t p) { return gptr<void>(p); }
#if GA2_FAMILY_IS(A)
constexpr uint32_t system344[]={0x2cca6c,0,0x2ce58c,0,0};
constexpr uint32_t framework344[]={0x2d3be4,0,0x2d56e4,0,0};
constexpr uint32_t active344=0x364, count344=0x1d0, state344=0x168;
#else
constexpr uint32_t system344[]={0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t framework344[]={0,0x2f01e4,0,0x2fe2e4,0x2f12a4};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t active344=0x3ec, count344=0x208, state344=0x178, manager344=0x500;
#else
constexpr uint32_t active344=0x3bc, count344=0x204, state344=0x170, manager344=0x460;
#endif
#endif
struct SavedTime344 {
    unsigned offset;
    explicit SavedTime344(uint32_t p):offset(p) {
        store<float>(p,::ga2::g_env.ctx->f[20]);
    }
    ~SavedTime344() { ::ga2::g_env.ctx->f[20]=load<float>(offset); }
};
uint32_t systemPtr344() { return load<uint32_t>(system344[GA2_DISC]); }
uint32_t frameworkPtr344() {
    const uint32_t slot=framework344[GA2_DISC];
    uint32_t p=load<uint32_t>(slot);
    if(!p) {
        p=C00059(0xc8u).addr;
        CFramework_Init_C00296(ptr344(p));
        store<uint32_t>(slot,p);
    }
    return p;
}
void show344(uint32_t list,int32_t visible) {
#if GA2_FAMILY_IS(A)
    Game_SetCgListVisibleW458(ptr344(list),visible);
#else
    Game_SetCgListVisible(ptr344(list),visible);
#endif
}
void voice344(uint32_t sound) {
#if GA2_FAMILY_IS(A)
    Game_UpdateModelVoice_C06833(ptr344(sound),0u);
#else
    Game_UpdateVoiceReference_C01873(ptr344(sound),0u);
#endif
}
bool ready344(uint32_t record) {
    return record && load<uint32_t>(record+active344) &&
        load<int32_t>(record+count344)>0;
}
void select344(uint32_t list,uint32_t record) {
#if GA2_FAMILY_IS(A)
    const uint32_t value=static_cast<uint32_t>(Game_RangeBaseOfWord168(ptr344(record)));
    const bool first=value==0 || value==0x3c || value==0x32;
#else
    const bool first=Game_IsWord16COneOrConst(ptr344(record))==0;
#endif
    Game_SelectCgListEntry(ptr344(list),first?1:0);
    store<uint32_t>(list+0x44,first?2:5);
}
void time344(uint32_t s,uint32_t sys) {
#if GA2_FAMILY_IS(A)
    const uint32_t manager=Game_GetWord458(ptr344(sys));
#else
    const uint32_t manager=load<uint32_t>(sys+manager344);
#endif
    const uint32_t list=load<uint32_t>(s+4);
    const uint32_t entry=load<uint32_t>(list+4u*load<uint32_t>(s+0x10));
    (void)Cg_SetTime(load<float>(s+0x38),ptr344(manager),ptr344(entry));
}
bool key344(uint32_t elem,uint32_t sys,int32_t key) {
    return Common_AnyChildVfn20ByIndex_C00363(ptr344(elem),
        Game_GetIndexIfWord71C(ptr344(sys),key))!=0;
}
void input344(uint32_t s,uint32_t sys,uint32_t record) {
    const uint32_t elem=Common_ElementAddr50(ptr344(frameworkPtr344()),0).addr;
    if(key344(elem,sys,2) || key344(elem,sys,1)) {
        const bool next=key344(elem,sys,2);
        const int32_t n=load<int32_t>(s+0x44);
        const int32_t index=load<int32_t>(s+0x3c);
        voice344(0x36);
        const int32_t dividend=next?index+1:index+n-1;
        store<uint32_t>(s+0x3c,static_cast<uint32_t>(n?dividend%n:0));
        return;
    }
    if(key344(elem,sys,3)) {
        const uint32_t action=load<uint32_t>(s+0x3c);
        if(action>=5) { store<uint32_t>(s+0x3c,action-5); return; }
        constexpr uint32_t scenes[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
        auto scene=[&] {
            const uint32_t slot=scenes[GA2_DISC];
            uint32_t p=load<uint32_t>(slot);
            if(!p) {
                p=C00059(0x20u).addr;
                Game_InitGalaxyScene_C00986(ptr344(p));
                store<uint32_t>(slot,p);
            }
            return load<uint32_t>(p+0x1c);
        };
        if(action==1 && load<uint32_t>(record+state344)==3) {
            const uint32_t old=Game_GetSceneSaveLoadGlobalWord();
            Game_StoreGlobalWord_C01969(old==0,0);
            voice344(0x36);
            if(old) {
                const uint32_t p=scene();
                const uint32_t value=Game_GetSceneSaveLoadGlobalWord();
                Game_SetSceneByteFlagForSlot(ptr344(p),value,1);
            }
            return;
        }
#if GA2_FAMILY_IS(A)
        constexpr uint32_t offsets[]={0x1f4,0x990,0x1f8,0x1f0,0x998};
        #if GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t base=0x13c;
#else
        constexpr uint32_t base=0x134;
#endif
#else
        constexpr uint32_t offsets[]={0x228,0xa70,0x224,0x22c,0xa78};
        constexpr uint32_t base=0x1804;
#endif
        const uint32_t field=record+offsets[action];
        uint32_t value=load<uint32_t>(field);
        if(action==1 || action==4) {
            value+=5;
            if(static_cast<int32_t>(value)>=0x60) return;
        } else value=!value;
        store<uint32_t>(field,value);
        voice344(0x36);
        if(!value) return;
        const uint32_t p=scene();
        const int64_t index=static_cast<int32_t>(load<uint32_t>(record+state344));
#if GA2_FAMILY_IS(A)
        if(action==1) Game_SetRecordFlag2(ptr344(p+base),index,value);
        else if(action==2) Game_SetRecordFlag4(ptr344(p+base),index,value);
        else if(action==3) Game_SetRecordFlag8(ptr344(p+base),index,value);
        else Game_SetByteStride3Mapped(ptr344(p+base),index,static_cast<uint8_t>(value));
#else
        if(action==1) Game_SetRecordFlag2_C01587(ptr344(p+base),index,value);
        else if(action==2) Game_SetRecordFlag4_C01588(ptr344(p+base),index,value);
        else if(action==3) Game_SetRecordFlag8_C01589(ptr344(p+base),index,value);
        else Game_SetByteStride3At9345(ptr344(p+base),index,static_cast<uint8_t>(value));
#endif
        return;
    }
    if(key344(elem,sys,4)) {
        const uint32_t old=Game_GetSceneSaveLoadGlobalWord();
        Game_StoreGlobalWord_C01969(old==0,0);
        voice344(0x36);
        if(old) {
            constexpr uint32_t scenes[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
            const uint32_t slot=scenes[GA2_DISC];
            uint32_t p=load<uint32_t>(slot);
            if(!p) {
                p=C00059(0x20u).addr;
                Game_InitGalaxyScene_C00986(ptr344(p));
                store<uint32_t>(slot,p);
            }
            const uint32_t data=load<uint32_t>(p+0x1c);
            const uint32_t value=Game_GetSceneSaveLoadGlobalWord();
#if GA2_FAMILY_IS(A)
            #if GA2_DISC_IS(MUGEN_2)
            Game_StoreByteInTripleTable_C06795(ptr344(data+0x13c),value,1);
#else
            Game_StoreByteInTripleTable_C06795(ptr344(data+0x134),value,1);
#endif
#else
            Game_StoreByteInTripleTable_C01592(ptr344(data+0x1804),value,1);
#endif
            Game_StoreGlobalWord_C01969(value,0);
        }
    }
}
// The two list controllers share the transition fields at +0x60.
void transition344(float dt,uint32_t self) {
    const uint32_t s=self+0x60u, sys=systemPtr344();
    switch(load<uint32_t>(s+0x34)) {
    case 1: store<uint32_t>(s+0x34,0); store<uint32_t>(s+0x2c,1); break;
    case 2: store<uint32_t>(s+0x2c,0); store<uint32_t>(s+0x34,0); break;
    case 3:
        if(load<uint32_t>(s+0x30)==5) store<uint32_t>(s+0x2c,3);
        break;
    case 4:
        if(load<uint32_t>(s+0x30)==2) store<uint32_t>(s+0x2c,4);
        break;
    default: break;
    }
    uint32_t mode=load<uint32_t>(s+0x2c);
    if(mode==1 || mode==2 || (mode==4 && load<uint32_t>(s+0x30)==2)) {
#if GA2_FAMILY_IS(A)
        constexpr uint32_t holder=0x514;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t holder=0x5c4;
#else
        constexpr uint32_t holder=0x524;
#endif
        const uint32_t h=load<uint32_t>(sys+holder);
        const int32_t kind=load<int32_t>(h+8);
        store<uint32_t>(s+0x40,load<uint32_t>(h+(kind>0 && kind<3?0x2cu:0x28u)));
    }
    uint32_t record=load<uint32_t>(s+0x40);
    const bool entering=load<uint32_t>(s+0x30)!=mode;
    switch(mode) {
    case 0:
    case 1:
        if(entering) {
            show344(s,0);
            store<uint32_t>(s+0x30,load<uint32_t>(s+0x2c));
        }
        if(mode==1 && record && ready344(record)) store<uint32_t>(s+0x2c,2);
        break;
    case 2:
        if(ready344(record)) select344(s,record);
        show344(s,1);
        if(entering) {
            store<uint32_t>(s+0x38,0);
            time344(s,sys);
            store<uint32_t>(s+0x3c,0);
            store<uint32_t>(s+0x30,load<uint32_t>(s+0x2c));
        }
        if(!ready344(record)) {
            show344(s,0);
            store<uint32_t>(s+0x2c,1);
        }
        break;
    case 3:
    case 4:
        if(entering) {
            show344(s,1);
            store<float>(s+0x38,mode==3?0.25f:0.f);
            store<uint32_t>(s+0x30,load<uint32_t>(s+0x2c));
            voice344(mode==3?0x35:0x34);
        }
        if(!ready344(record)) { store<uint32_t>(s+0x2c,1); break; }
        if(mode==4) select344(s,record);
        {
            const float t=load<float>(s+0x38)+dt;
            store<float>(s+0x38,t);
            const float limit=mode==3?0.5f:0.25f;
            if(limit<=t) {
                store<float>(s+0x38,mode==3?0.f:limit);
                store<uint32_t>(s+0x2c,mode==3?2:5);
                if(mode==3) store<uint32_t>(s+0x34,0);
            }
            time344(s,sys);
        }
        break;
#if !GA2_FAMILY_IS(A)
    case 5:
        if(entering) {
            show344(s,1);
            store<uint32_t>(s+0x3c,0);
            store<uint32_t>(s+0x30,load<uint32_t>(s+0x2c));
            store<float>(s+0x38,0.25f);
        }
        if(!ready344(record)) store<uint32_t>(s+0x2c,1);
        break;
#endif
    default: break;
    }

    record=load<uint32_t>(s+0x40);
    if(!record) { show344(s,0); return; }
#if !GA2_FAMILY_IS(A)
    // Finishing mode 4 schedules mode 5 for the next update.
    if(mode!=5) return;
#endif
    if(load<uint32_t>(s+0x2c)!=5) return;
    input344(s,sys,record);
#if !GA2_FAMILY_IS(A)
    // The input branches rejoin the indexed animation update at 0x19918c.
    time344(s,systemPtr344());
#endif
}
}
#if GA2_FAMILY_IS(A)
// orig zettai 0x18ad10, mugen-2 0x18c7b0; cluster C06941
// Advance the model list transition and process its input.
void C06941(float dt,gptr<void> self) {
    ::ga2::GuestFrame f(0x50);
    w114::save(f,0x10,16);
    w114::save(f,0x18,17);
    w114::save(f,0x20,18);
    w114::save(f,0x28,19);
    w114::save(f,0x30,20);
    w114::save(f,0x38,21);
    w114::save(f,0x40,31);
    SavedTime344 time(f.addr()+0x48);
    ::ga2::g_env.ctx->f[20]=dt;
    transition344(dt,self.addr);
}
#else
// orig mugen-1 0x1982c8, eigou-1 0x19d9e8, eigou-2 0x198e38; cluster C02310
// Advance the CG list transition and process its input.
void C02310(float dt,gptr<void> self) {
    ::ga2::GuestFrame f(0x40);
    w114::save(f,0x0,16);
    w114::save(f,0x8,17);
    w114::save(f,0x10,18);
    w114::save(f,0x18,19);
    w114::save(f,0x20,20);
    w114::save(f,0x28,21);
    w114::save(f,0x30,31);
    SavedTime344 time(f.addr()+0x38);
    ::ga2::g_env.ctx->f[20]=dt;
    transition344(dt,self.addr);
}
#endif
GA2_END_DISC_NS
