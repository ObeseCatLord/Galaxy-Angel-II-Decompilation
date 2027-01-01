// Wave 83: scene resource records and model display creation.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "game/w_t35_vu.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t scene352[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t game352[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
uint32_t sceneObject352() {
    const uint32_t slot=scene352[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return load<uint32_t>(scene+0x1c);
}
}
#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x143770; cluster C01116
// Load a scene's index records, resolve their texture names and retain the
// cursor used by the resource loader in the owning scene.
void C01116(gptr<void> self,uint64_t section)
{
    ::ga2::GuestFrame frame(0xe0);
    for(unsigned i=0;i<8;++i) w114::save(frame,0x90+8*i,16+i);
    w114::save(frame,0xd0,30); w114::save(frame,0xd8,31);
    const uint32_t sp=frame.addr(), r=sp+0x10;
    const gptr<::ga2::types::CIdxRead> reader(r);
    (void)C00225(gptr<uint32_t>(sp),gptr<const char>(0x3083f8),gptr<void>(0),1,0);
    CIdxRead_CIdxRead(gptr<void>(r));
    (void)C00234(gptr<void>(r),gptr<const char>(self.addr+8),1);
    (void)Libc_sprintf_C05663(gptr<char>(sp+0x30),gptr<const char>(0x308558),section,
        0,0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(sp+0x30));
    uint32_t count=0;
    while(CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(count),gptr<const char>(0)).addr) ++count;
    const uint32_t previous=load<uint32_t>(self.addr+0x34);
    if(previous) (void)C00062(gptr<void>(previous));
    store<uint32_t>(self.addr+0x34,0);
    store<uint32_t>(self.addr+0x28,count);
    if(count) store<uint32_t>(self.addr+0x34,C00061(count*0x150u).addr);
    for(uint32_t i=0;i<count;++i) {
        const int32_t words=CIdxRead_GetIntsFromIdx(reader,static_cast<int32_t>(i),gptr<int32_t>(sp+0x50),10);
        const uint32_t row=load<uint32_t>(self.addr+0x34)+i*0x150u;
        const int16_t keys=static_cast<int16_t>(words-1);
        store<int16_t>(row+4,keys);
        for(int32_t j=0;j<keys;++j) store<uint32_t>(row+8+4u*j,load<uint32_t>(sp+0x54+4u*j));
        store<uint32_t>(row+0x14c,0);
        store<uint32_t>(row,load<uint32_t>(sp+0x50));
    }
    CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(0x308598));
    const auto defaultFormat=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(0x3083b8),gptr<const char>(0));
    (void)Libc_strcpy(gptr<char>(self.addr+0x38),defaultFormat);
    for(uint32_t i=0;i<count;++i) {
        const uint32_t row=load<uint32_t>(self.addr+0x34)+i*0x150u;
        if(load<uint32_t>(row)==1) continue;
        const int32_t keys=load<int16_t>(row+4);
        for(int32_t j=0;j<keys;++j) {
            const auto name=CIdxRead_GetStrPtrFromIdx(reader,load<int32_t>(row+8+4u*j),gptr<const char>(0));
            const uint32_t dst=row+0x2c+0x20u*j;
            (void)Libc_memset(gptr<void>(dst),0,0x20);
            (void)Libc_strncpy(gptr<char>(dst),name,0x1f);
        }
    }
    CIdxRead_CloseSection(reader);
    store<uint32_t>(sp+0x60,load<uint32_t>(self.addr+0x58));
    for(unsigned pass=0;pass<2;++pass) {
        (void)CIdxRead_OpenSection(reader,gptr<const char>(pass?0x3085c0:0x308560));
        const auto format=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(0x3083b8),gptr<const char>(0));
        for(uint32_t i=0;i<count;++i) {
            const uint32_t row=load<uint32_t>(self.addr+0x34)+i*0x150u;
            if((load<uint32_t>(row)==1)!=(pass!=0)) continue;
            const auto path=CIdxRead_GetStrPtrFromIdx(reader,load<int32_t>(row+8),gptr<const char>(0));
            const bool hasPath=path.addr && load<uint8_t>(path.addr);
            const auto node=C01114(hasPath?path:gptr<const char>(0x3085a0),
                hasPath?format:gptr<const char>(0x3085b8),gptr<uint32_t>(sp+0x60));
            store<uint32_t>(row+0x14c,node.addr);
        }
        CIdxRead_CloseSection(reader);
    }
    C01117(self);
    CIdxRead_Delete_C00251(gptr<void>(r),2);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp),2);
}
#endif

// orig zettai 0x19f1c8, mugen-1 0x1acf28, mugen-2 0x1a0c68, eigou-1 0x1b29a8, eigou-2 0x1adab0; cluster C02530
// Create a cached model collision display and attach it to its owner.
gptr<void> C02530(gptr<void> owner,uint64_t displayOwner,uint64_t texture,uint32_t arg,uint64_t key)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t gate=0x8b40;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t gate=0x9d89;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t gate=0x8b48;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t gate=0xae9c;
#else
    constexpr uint32_t gate=0x9d8d;
#endif
    ::ga2::GuestFrame frame(GA2_FAMILY_IS(A)?0x50:0x40);
    for(unsigned i=0;i<(GA2_FAMILY_IS(A)?8u:7u);++i) w114::save(frame,8*i,16+i);
    w114::save(frame,GA2_FAMILY_IS(A)?0x40:0x38,31);
    Game_InitListNodesBySelector188_C02538(owner);
    const bool sceneEnabled=load<uint8_t>(sceneObject352()+gate)!=0;
    const uint32_t game=load<uint32_t>(game352[GA2_DISC]);
    const uint32_t mode=load<uint32_t>(game+(GA2_DISC_IS(EIGOU_1)?0x4f0:GA2_FAMILY_IS(A)?0x448:0x450));
    bool visible=true;
    if(mode<2) visible=sceneEnabled;
    else if(mode==2) {
        const int32_t index=load<int32_t>(game+(GA2_DISC_IS(EIGOU_1)?0x5fc:GA2_FAMILY_IS(A)?0x544:0x554));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        const uint32_t entry=Game_GetTableWord178(gptr<void>(game),index);
#else
        const uint32_t entry=Game_GetTableWord174(gptr<void>(game),index);
#endif
        const uint32_t stored=key?load<uint32_t>(entry+(GA2_FAMILY_IS(A)?0x16c:0x170)):0;
        const uint64_t signedStored=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(stored)));
        visible=key!=0 && sceneEnabled && key!=signedStored;
    } else if(mode<=5) visible=false;
    const auto display=C02546(static_cast<uint32_t>(displayOwner),texture,visible?1u:0u,arg,static_cast<uint32_t>(key));
    (void)Common_MoveHandleNodeToList_C00092(owner,load<uint32_t>(display.addr+0x30));
    if(load<uint32_t>(owner.addr+0x188)) {
        Game_InitSceneState4(display);
        const uint32_t table=load<uint32_t>(display.addr+8);
        ::ga2::call<void(gptr<void>,float)>(load<uint32_t>(table+0x14),
            gptr<void>(display.addr+static_cast<int32_t>(load<int16_t>(table+0x10))),0.f);
    }
    return display;
}


namespace {
constexpr uint32_t resourceSlot352[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t eventSlot352[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t handlesSlot352[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
uint32_t resource352() {
    const uint32_t slot=resourceSlot352[GA2_DISC];
    uint32_t db=load<uint32_t>(slot);
    if(!db) {
        db=C00059(0x154).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(slot,db);
    }
    return db;
}
uint32_t eventHandle352() {
    const uint32_t hs=handlesSlot352[GA2_DISC], es=eventSlot352[GA2_DISC];
    uint32_t handles=load<uint32_t>(hs);
    if(!handles) {
        handles=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handles));
        store<uint32_t>(hs,handles);
    }
    uint32_t event=load<uint32_t>(es);
    if(!event) {
        event=C00059(GA2_DISC_IS(EIGOU_1)?0x138:GA2_FAMILY_IS(A)?0xf8:0x100).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(es,event);
    }
    return HandleTable_GetValue(gptr<void>(handles),Game_GetTableWord14(gptr<void>(event),1));
}
}

// orig zettai 0x1d4c08, mugen-1 0x1ece38, mugen-2 0x1d66a8, eigou-1 0x1f6ee8, eigou-2 0x1eda18; cluster C03376
// Change the displayed resource and configure the transition's direction and duration.
void C03376(float duration,float angle,gptr<void> self,int64_t index,uint64_t mode,int64_t levels)
{
    ::ga2::GuestFrame frame(0x50);
    for(unsigned i=0;i<7;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x38,31);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x40,ctx->f[20]);
    store<float>(frame.addr()+0x48,ctx->f[21]);
    struct Restore {
        uint32_t sp; R5900Context *ctx;
        ~Restore() { ctx->f[20]=load<float>(sp+0x40); ctx->f[21]=load<float>(sp+0x48); }
    } restore{frame.addr(),ctx};
    if(duration<=0.f) duration=0.5f;
    const uint32_t db=resource352();
    const int32_t flag=Game_FindPairValue(Game_GetPairAddr12C(gptr<void>(db),0),static_cast<int32_t>(index),-1);
    if(flag>=0) {
        // The call delay slot advances to the embedded flag map on later discs.
        // Both setters add their own eight-byte header before indexing the bits.
        constexpr uint32_t mapOffset = GA2_DISC_IS(ZETTAI) ? 0u : GA2_DISC_IS(EIGOU_2) ? 12u : 8u;
        const auto flags = gptr<void>(sceneObject352() + mapOffset);
#if GA2_FAMILY_IS(A)
        Game_SetSceneSaveFlag_C06788(flags,static_cast<uint32_t>(flag),1);
#else
        (void)Game_SetBitInMap8(flags,static_cast<uint32_t>(flag),1);
#endif
    }
    C03375(self,static_cast<int32_t>(index),mode);
    const uint32_t p=self.addr;
    store<uint32_t>(p+0xa4,static_cast<uint32_t>(mode));
    if(mode==0) {
        Game_RetirePanelSlots_C03461(gptr<void>(eventHandle352()),0);
        const int32_t slot=(static_cast<int32_t>(load<uint32_t>(p+0x9c))+1)%2;
        (void)Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0x4c)),
            gptr<void>(load<uint32_t>(p+0x50+4u*slot)));
        store<uint32_t>(p+0x50+4u*slot,0);
        store<uint32_t>(p+0xa4,GA2_DISC_IS(EIGOU_1) ? 7u : 6u);
        Game_UpdateInterfaceCg_C03371(self);
        return;
    }
    if(mode==1 || mode==5 || (mode>=2 && mode<=4)) {
        if(mode>=2 && mode<=4) {
            if(mode==2) angle=0.f;
            if(mode==3) angle=::ga2::floatFromBits(0x40490fda);
            store<uint32_t>(p+0xa4,4);
            const float direction=Axl_WrapAngle(angle);
            store<uint32_t>(p+0xc4,0);
            store<float>(p+0xc0,duration);
            store<float>(p+0xb0,direction);
            const int32_t bands=levels<0?0:levels>12?12:static_cast<int32_t>(levels);
            store<int32_t>(p+0xac,bands);
            const float halfPi=Libc_Atan2fWrapper_C05484(240.f,320.f);
            const float pi=::ga2::floatFromBits(0x40490fda), half=::ga2::floatFromBits(0x3fc90fda);
            float folded;
            if(direction>=0.f && direction<half) folded=direction-halfPi;
            else if(direction>=half && direction<=pi) folded=(pi-halfPi)-direction;
            else if(direction>=-half && direction<0.f) folded=-direction-halfPi;
            else folded=(pi-halfPi)+direction;
            const float wave=Axl_Cos(folded)*400.f;
            store<float>(p+0xbc,400.f);
            store<float>(p+0xb4,-wave);
            store<float>(p+0xb8,wave+128.f);
        } else {
            store<float>(p+0xc0,duration);
            store<uint32_t>(p+0xc4,0);
        }
        Game_SetBit0OfWord48(self,1);
        const int32_t slot=(static_cast<int32_t>(load<uint32_t>(p+0x9c))+1)%2;
        (void)Common_ReinsertSortedNodeIfAny(gptr<void>(load<uint32_t>(p+0x4c)),
            gptr<void>(load<uint32_t>(p+0x50+4u*slot)),100,0);
        Game_PromoteWaitingPanels_C03422(gptr<void>(eventHandle352()));
    }
    Game_UpdateInterfaceCg_C03371(self);
}



#if GA2_FAMILY_IS(A)
// orig zettai 0x174650, mugen-2 0x1760f0; cluster C06864
// Advance the unit's collision response, notify its child and update the
// target or reset the response when the target is no longer active.
void CUnitCrestPC_vfn_8(float dt,gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x20,ctx->f[20]);
    store<float>(frame.addr()+0x28,ctx->f[21]);
    struct Restore {
        uint32_t sp; R5900Context *ctx;
        ~Restore() { ctx->f[20]=load<float>(sp+0x20); ctx->f[21]=load<float>(sp+0x28); }
    } restore{frame.addr(),ctx};
    ctx->f[21]=dt;
    const uint32_t p=self.addr;
    const auto word=[&](uint32_t off) { return load<uint32_t>(p+off); };
    const auto signedWord=[&](uint32_t off) { return load<int32_t>(p+off); };
    const auto real=[&](uint32_t off) { return load<float>(p+off); };
    const auto mode=[&]() { return Game_GetWord448(gptr<void>(load<uint32_t>(game352[GA2_DISC]))); };
    const auto childCall=[&](uint32_t slot,uint32_t value) {
        const uint32_t child=word(0x624), table=load<uint32_t>(child);
        (void)::ga2::call<uint32_t(gptr<void>,uint32_t)>(load<uint32_t>(table+slot+4),
            gptr<void>(child+static_cast<int32_t>(load<int16_t>(table+slot))),value);
    };
    const uint32_t target=word(0x2fc);
    const bool active=target && load<uint32_t>(target+0x364) &&
        (word(0xaac) || load<int32_t>(target+0x1d0)>0) && signedWord(0x1dc)>0;
    if(active) {
        const float radius=Game_GetFloatByRange168(gptr<void>(target));
        namespace vu=::ga2::vu0;
        const auto origin=vu::lqc2(p+0x180);
        const auto other=vu::lqc2(target+0x180);
        const auto delta=vu::sub<vu::XYZ>(other,origin,other);
        const auto squared=t35vu::squaredLength(delta,delta);
        vu::set(4,origin);
        vu::set(5,squared);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(squared)));
        const float distance=vu::q()-radius*load<float>(target+0x7f0);
        ctx->f[20]=distance;
        if(!word(0x99c) && signedWord(0x5ec)<6 && word(0x1f0) &&
            word(0x1e8)==word(0x1e4)) {
            const uint32_t m=mode();
            if(m==0 || m==3) store<uint32_t>(p+0x2f4,3);
        }
        if(word(0x970)==0 && distance<=real(0x34c)) {
            store<uint32_t>(p+0x970,1);
            childCall(0x28,1);
            const int32_t divisor=signedWord(0x1cc);
            if(!divisor) __builtin_trap();
            const int32_t percent=static_cast<int32_t>(static_cast<uint32_t>(signedWord(0x1d0))*100u)/divisor;
            Game_ClaimCurrentSceneRecord_C06848(self,percent<31?16:15);
            (void)Game_CreateVoiceObject_C01866(gptr<void>(27),p+0x180,self);
        }
        if(word(0x970)==1) {
            const uint32_t child=word(0x624), table=load<uint32_t>(child);
            const uint32_t pending=::ga2::call<uint32_t(gptr<void>)>(load<uint32_t>(table+0x3c),
                gptr<void>(child+static_cast<int32_t>(load<int16_t>(table+0x38))));
            if(!pending) {
                store<uint32_t>(p+0x970,2);
                childCall(0x28,2);
                Game_QueueTreesOfKind9D_C01878(p);
            }
        }
        if(word(0x970)==2 && real(0x34c)*2.5f<distance) {
            store<uint32_t>(p+0x970,3);
            childCall(0x28,3);
            (void)Game_CreateVoiceObject_C01866(gptr<void>(27),p+0x180,self);
        }
        if(signedWord(0x1dc)!=0 && word(0x970)==2) {
            const uint32_t m=mode();
            if(m==0 || m==3) {
                uint32_t cursor=word(0x340);
                while(load<uint32_t>(load<uint32_t>(cursor))!=3) {
                    const uint32_t object=load<uint32_t>(cursor);
                    Game_AdvanceCollisionEffect_C06844(dt,distance,gptr<void>(object),self);
                    cursor+=4;
                }
            }
        }
        const int32_t state=signedWord(0x5ec);
        if(state==9) {
            const uint32_t m=mode();
            if(m==2 || m==5) {
                Game_UpdateOrbitAroundTarget_C01978(self,dt);
                return;
            }
        }
        if(state!=8) {
            const bool approach=word(0x970)==2 && static_cast<int32_t>(mode())>0 &&
                static_cast<int32_t>(mode())<3;
            const bool engage=approach && ((state==0 && distance>1000.f) || state>=6);
            if(!engage || !word(0xacc)) {
                if(engage) store<uint32_t>(p+0x5ec,6);
                else if(!approach && state>=6) store<uint32_t>(p+0x5ec,0);
                store<uint32_t>(p+0x9c0,0);
                store<uint32_t>(p+0x9bc,0);
            }
            store<uint32_t>(p+0xacc,engage?1u:0u);
            if(!engage) {
                store<uint32_t>(p+0xaac,0);
                store<uint32_t>(p+0xad0,0);
            }
        }
        Game_UnitPathUpdate_C01977(self,dt,distance);
        return;
    }
    const uint32_t gameMode=mode();
    if(word(0xad0) || gameMode==5) {
        if(gameMode==2) {
            Game_SetWordMember_C01697(gptr<void>(load<uint32_t>(game352[GA2_DISC])),1);
        } else if(gameMode!=5 && word(0xad0)) {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t managerSlot=0x2b6640;
#else
            constexpr uint32_t managerSlot=0x2b8140;
#endif
            const uint32_t parent=load<uint32_t>(load<uint32_t>(managerSlot)+0xc);
            Game_StepTimedRamp_C02633(dt,gptr<void>(load<uint32_t>(parent+4)),0);
            const uint32_t child=word(0x624), table=load<uint32_t>(child);
            const uint32_t result=::ga2::call<uint32_t(gptr<void>)>(load<uint32_t>(table+0x6c),
                gptr<void>(child+static_cast<int32_t>(load<int16_t>(table+0x68))));
            if(load<float>(result)==1.f) {
                store<uint32_t>(p+0xaac,0); store<uint32_t>(p+0xad0,0);
            }
        }
        return;
    }
    if(word(0x99c)) {
        store<uint32_t>(p+0x2f4,4);
        store<uint32_t>(p+0x2fc,word(0x300));
        store<uint32_t>(p+0x304,0);
        store<uint32_t>(p+0x5ec,0);
    } else {
        store<uint32_t>(p+0x2f4,0); store<uint32_t>(p+0x2f8,0);
        store<uint32_t>(p+0x2fc,p);
        if(word(0x1f4)) Game_RandomizeFloatPair(self);
    }
    if(word(0x5ec)!=9) store<uint32_t>(p+0x5ec,0);
    store<uint32_t>(p+0x1fc,0);
}
#endif

GA2_END_DISC_NS
