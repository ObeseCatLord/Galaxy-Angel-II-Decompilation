#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
constexpr uint32_t gameSlot=0x2f7070, handleSlot=0x2e0a40, emptyHandle=0x517b70, frameworkSlot=0x2fe2e4;
uint64_t sx410(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
uint32_t game410() { return load<uint32_t>(gameSlot); }
uint32_t unit410(int32_t index) { return Game_GetTableWord174(gptr<void>(game410()),index); }
uint32_t selected410()
{
    const uint32_t game=game410();
    const int32_t index=load<int32_t>(game+0x5fc);
    return index>0 ? Game_GetTableWord174(gptr<void>(game),index) : 0;
}
uint32_t target410() { return Game_FindRecordByWord170(gptr<void>(game410()),0x3d); }
uint32_t handles410()
{
    uint32_t table=load<uint32_t>(handleSlot);
    if(!table) { table=C00059(0x144c).addr; Common_InitRaHandleTables_C00077(gptr<void>(table)); store<uint32_t>(handleSlot,table); }
    return table;
}
void release410(uint32_t slot)
{
    const uint32_t table=handles410();
    Common_QueueTreeOfHandle_C00102(sx410(table),load<uint32_t>(slot));
    store<uint32_t>(slot,load<uint32_t>(emptyHandle));
}
void releaseEffects410(uint32_t object,uint32_t stackWord)
{
    for(uint32_t i=0;i<4;++i) for(uint32_t j=0;j<3;++j) {
        const uint32_t slot=object+0xb0+12*i+4*j;
        release410(slot); store<uint32_t>(stackWord+4*j,load<uint32_t>(slot));
    }
}
void advance410(gptr<void> stream)
{
    const uint32_t offset=Common_GetTableWord(gptr<uint32_t>(stream.addr),0);
    Common_SeekStream(gptr<uint32_t>(stream.addr),static_cast<int32_t>(offset));
}
uint32_t sprite410(int32_t index,uint32_t matrix,uint32_t word,uint32_t tag,float z)
{
    return Game_NewIndexedCloneSprite_C02404(index,sx410(matrix),word,tag,0.f,0.f,z).addr;
}
void identity410(uint32_t matrix)
{
    t35vu::makeIdentity(matrix);
}
uint32_t matrixSprite410(int32_t index,uint32_t matrix,uint32_t word)
{
    return Game_NewIndexedCloneSprite_C02403(index,gptr<const void>(matrix),0,word,1,0.f,0.f,0.f).addr;
}
float distance410(uint32_t first,uint32_t second)
{
    auto a=vu::lqc2(first), b=vu::lqc2(second);
    b=vu::sub<vu::XYZ>(b,a,b); b=t35vu::squaredLength(b,b);
    vu::set(4,a); vu::set(5,b); vu::setQ(vu::sqrt(vu::lane<vu::x>(b)));
    return vu::q();
}
void stateZero410(gptr<void> command)
{
    const uint32_t unit=target410();
    if(!unit) return;
    const int32_t operation=Common_GetIndexedByte2B(command,1);
    if(operation==0) {
        store<uint8_t>(game410()+0xb85,2); store<uint32_t>(unit+0x23c,1); store<uint32_t>(unit+0x3bc,1);
        store<uint32_t>(unit+0x1c4,0); store<uint32_t>(unit+0x1c0,0); store<uint32_t>(unit+0x1c8,0);
        store<uint32_t>(unit+0x2cc,0); store<uint32_t>(unit+0x22c,0); store<uint32_t>(unit+0x3ac,1);
    } else if(operation==1) {
        store<uint32_t>(unit+0x370,0); store<uint32_t>(unit+0x374,0); store<uint32_t>(unit+0x378,0);
        if(5.f<distance410(unit+0x370,unit+0x190)) {
            store<uint32_t>(unit+0x3ac,1); store<float>(unit+0x1c8,1.f); store<uint32_t>(unit+0x3bc,1);
            store<float>(unit+0x1c4,1.f); store<float>(unit+0x1c0,1.f);
        } else {
            store<uint32_t>(unit+0x1c4,0); store<uint32_t>(unit+0x3bc,1); store<uint32_t>(unit+0x1c0,0);
            store<uint32_t>(unit+0x1c8,0); store<uint32_t>(unit+0x3ac,0);
        }
        store<uint32_t>(unit+0x23c,1); store<uint32_t>(unit+0x22c,1);
    } else if(operation==2) {
        store<uint32_t>(unit+0x23c,0); store<uint32_t>(unit+0x3ac,1); store<uint32_t>(unit+0x1c4,0);
        store<uint32_t>(unit+0x1c0,0); store<uint32_t>(unit+0x1c8,0); store<uint32_t>(unit+0x3bc,0);
    } else if(operation==3) {
        store<uint32_t>(unit+0x3ac,0); store<uint32_t>(unit+0x23c,0); C01941(gptr<void>(unit),0x1b);
    } else if(operation==4) store<uint8_t>(game410()+0xb85,4);
}
void stateOne410(uint32_t object,uint32_t sp)
{
    const uint32_t target=target410();
    const uint32_t selected=selected410();
    if(!selected) return;
    const uint32_t selectedTarget=load<uint32_t>(selected+0x360);
    if(selectedTarget && load<uint32_t>(selectedTarget+0x168)==load<uint32_t>(target+0x168)) {
        const uint32_t game=game410(), mode=load<uint32_t>(game+0x4f0);
        if(mode==2) { Game_SetWordMember_C01697(gptr<void>(game),1); return; }
        const uint32_t state=load<uint32_t>(selected+0x720);
        if(state==6 || state==7 || state==8 || mode==5) return;
    }
    store<uint32_t>(game410()+0xb8c,1);
    const uint32_t holder=load<uint32_t>(target+0x7a4);
    ::ga2::g_env.ctx->f[20]=0.f;
    const uint32_t clump=Common_CurrentRecordWord4(gptr<void>(load<uint32_t>(holder+8)));
    for(uint32_t i=0;i<4;++i) {
        const uint32_t frame=AxlClumpGetFrameByUserId(sx410(clump),0x12c+i).addr;
        if(!frame) continue;
        const uint32_t matrix=frame+0x70, slot=object+0xb0+12*i;
        uint32_t effect=sprite410(0x77,matrix,2,1,3.f);
        store<uint32_t>(slot,load<uint32_t>(effect+0x30)); store<uint32_t>(sp,load<uint32_t>(effect+0x30));
        effect=sprite410(0x78,matrix,2,1,8.f);
        store<uint32_t>(slot+4,load<uint32_t>(effect+0x30)); store<uint32_t>(sp+4,load<uint32_t>(effect+0x30));
        effect=Game_CreatePlacedTask_C02520(sx410(matrix)).addr;
        store<uint32_t>(slot+8,load<uint32_t>(effect+0x30)); store<uint32_t>(sp+8,load<uint32_t>(effect+0x30));
        if(i==0) (void)Game_CreateVoiceObject_C01866(gptr<void>(0x9d),sx410(target+0x190),gptr<void>(effect));
    }
    int32_t count=0;
    for(int32_t i=0;i<100;++i) {
        if(!Game_IsSlotFlagA(gptr<void>(target),i)) continue;
        if(!unit410(i)) continue;
        if(!load<uint32_t>(unit410(i)+0x3ec)) continue;
        if(load<int32_t>(unit410(i)+0x208)<=0) continue;
        store<uint32_t>(sp+0x10+4*static_cast<uint32_t>(count++),static_cast<uint32_t>(i));
    }
    if(count>0) {
        const uint32_t game=game410();
        const int32_t random=static_cast<int32_t>(Axl_NextRandomFromGlobalState());
        const int32_t chosen=load<int32_t>(sp+0x10+4*static_cast<uint32_t>(random%count));
        const uint32_t hit=Game_GetTableWord174(gptr<void>(game),chosen);
        Game_SetSelectionLink_C02147(gptr<void>(target),2,static_cast<int64_t>(sx410(hit)),1,1);
    }
}
void stateTwo410(gptr<void> command,uint32_t object,uint32_t sp)
{
    const uint32_t target=target410();
    if(!target || load<uint32_t>(game410()+0xb8c)) return;
    releaseEffects410(object,sp+0x1a0); store<uint32_t>(target+0x228,0); advance410(command);
}
void stateThree410(gptr<void> command,uint32_t object,uint32_t sp)
{
    const uint32_t target=target410();
    if(!target) return;
    const int32_t count=load<int32_t>(object+0xe0);
    if(count<10000) store<uint32_t>(object+0xe0,static_cast<uint32_t>(count)+1u);
    store<uint32_t>(game410()+0xb8c,0);
    releaseEffects410(object,sp+0x1ac);
    if(Common_GetIndexedByte2B(command,1)==0) store<uint32_t>(target+0x228,0);
    ::ga2::g_env.ctx->f[20]=0.f;
    const uint32_t game=game410();
    const uint32_t holder=load<uint32_t>(target+0x7a4);
    const uint32_t config=load<uint32_t>(game+0xea4)+0x1c80;
    const uint32_t clump=Common_CurrentRecordWord4(gptr<void>(load<uint32_t>(holder+8)));
    for(uint32_t i=0;i<4;++i) {
        const uint32_t bone=AxlClumpGetFrameByUserId(sx410(clump),0x12c+i).addr;
        if(!bone) continue;
        const uint32_t effect=sprite410(0x79,bone+0x70,1,1,0.f);
        const uint32_t handle=load<uint32_t>(effect+0x30);
        store<uint32_t>(object+0xb0+4*i,handle); store<uint32_t>(sp+0x1b8,handle);
        (void)Game_CreateTransformedTask_C03066(gptr<void>(config),sx410(target),gptr<void>(bone+0x70),0x32,0x33);
    }
}
void stateFour410(gptr<void> command,uint32_t object)
{
    const uint32_t target=target410();
    bool all=true;
    for(uint32_t i=0;i<4;++i) if(!HandleTable_GetValue(gptr<void>(handles410()),load<uint32_t>(object+0xb0+4*i))) all=false;
    if(!all) return;
    const uint32_t holder=load<uint32_t>(target+0x7a4);
    ::ga2::g_env.ctx->f[20]=0.f;
    const uint32_t clump=Common_CurrentRecordWord4(gptr<void>(load<uint32_t>(holder+8)));
    for(uint32_t i=0;i<4;++i) {
        const uint32_t bone=AxlClumpGetFrameByUserId(sx410(clump),0x12c+i).addr;
        if(bone) (void)sprite410(0x7a,bone+0x70,1,1,0.f);
    }
    advance410(command);
}
void stateFive410(gptr<void> command)
{
    uint32_t framework=load<uint32_t>(frameworkSlot);
    if(!framework) { framework=C00059(0xc8).addr; CFramework_Init_C00296(gptr<void>(framework)); store<uint32_t>(frameworkSlot,framework); }
    const auto children=Common_ElementAddr50(gptr<void>(framework),0);
    const uint32_t selected=selected410(), target=target410();
    if(!selected || !target || load<int32_t>(selected+0x228)<load<int32_t>(selected+0x224) || load<int32_t>(selected+0x21c)<=0) return;
    uint32_t game=game410(), manager=load<uint32_t>(game+0x5c4), current=load<uint32_t>(manager+0x28);
    if(!current || load<uint32_t>(current+0x168)!=load<uint32_t>(selected+0x168) || load<uint32_t>(manager+8)!=1) {
        game=game410(); manager=load<uint32_t>(game+0x5c4);
        if(load<uint32_t>(manager+8)!=2) return;
    }
    game=game410(); manager=load<uint32_t>(game+0x5c4);
    const uint32_t other=load<uint32_t>(manager+0x2c);
    if(!other || load<uint32_t>(other+0x168)!=load<uint32_t>(target+0x168)) return;
    const int32_t key=Game_GetIndexIfWord71C(gptr<void>(game),5);
    if(Common_DispatchKeyToObjects_C00361(children,key)) advance410(command);
}
void stateTwenty410(gptr<void> command,uint32_t object,uint32_t sp,float dt)
{
    bool allReady=true;
    ::ga2::g_env.ctx->f[20]=0.f;
    for(uint32_t i=0;i<6;++i) {
        store<uint32_t>(sp+0x1c0+4*i,0);
        const uint32_t unit=unit410(static_cast<int32_t>(i)+0x5a);
        if(!unit || !load<uint32_t>(unit+0x3ec) || load<int32_t>(unit+0x208)<=0) {
            const uint32_t a=unit+0x958, b=unit+0x95c;
            allReady=false;
            if(load<uint32_t>(a)!=load<uint32_t>(emptyHandle) || load<uint32_t>(b)!=load<uint32_t>(emptyHandle)) {
                release410(a); release410(b);
                identity410(sp+0x1e0);
                store<float>(sp+0x210,load<float>(unit+0x190)); store<uint32_t>(sp+0x214,0);
                store<float>(sp+0x218,load<float>(unit+0x198));
                (void)matrixSprite410(0x7d,sp+0x1e0,1);
            }
            continue;
        }
        if(Game_GetWord2F4(gptr<void>(unit))) {
            allReady=false;
            const float distance=distance410(unit+0x370,unit+0x190);
            if(distance<=3.f) {
                store<uint32_t>(unit+0x1c8,0); store<uint32_t>(unit+0x1c4,0); store<uint32_t>(unit+0x1c0,0);
                ::ga2::store128(unit+0x190,::ga2::load128(unit+0x370));
            } else if(distance<=1000.f) store<float>(unit+0x254,-load<float>(unit+0x24c));
            continue;
        }
        store<uint32_t>(unit+0x1c4,0); store<uint32_t>(unit+0x1c0,0); store<uint32_t>(unit+0x1c8,0);
        ::ga2::store128(unit+0x190,::ga2::load128(unit+0x370));
        if(load<uint32_t>(unit+0x95c)!=load<uint32_t>(emptyHandle)) continue;
        allReady=false;
        identity410(sp+0x220);
        store<float>(sp+0x250,load<float>(unit+0x190)); store<uint32_t>(sp+0x254,0);
        store<float>(sp+0x258,load<float>(unit+0x198));
        if(load<uint32_t>(unit+0x958)==load<uint32_t>(emptyHandle)) {
            const uint32_t effect=matrixSprite410(0x7b,sp+0x220,1);
            store<uint32_t>(unit+0x958,load<uint32_t>(effect+0x30)); store<float>(unit+0x954,0.f);
            store<uint32_t>(sp+0x1c0+4*i,1);
        } else if(!Game_TestWord700Mask(gptr<void>(game410()),4)) {
            const float time=load<float>(unit+0x954)+dt;
            store<float>(unit+0x954,time);
            if(::ga2::floatFromBits(0x3f266666u)<=time) {
                store<uint32_t>(unit+0x954,0);
                const uint32_t effect=matrixSprite410(0x7c,sp+0x220,2);
                store<uint32_t>(unit+0x95c,load<uint32_t>(effect+0x30));
            }
        }
    }
    if(!allReady) {
        for(uint32_t i=0;i<6;++i) if(load<uint32_t>(sp+0x1c0+4*i)) {
            const uint32_t unit=unit410(static_cast<int32_t>(i)+0x5a);
            Game_UpdateVoiceReference_C01873(gptr<void>(i+0xa0),sx410(unit+0x190));
        }
        return;
    }
    if(load<uint32_t>(object+0xb0)!=load<uint32_t>(emptyHandle)) return;
    for(int32_t i=0;i<6;++i) store<uint32_t>(unit410(i+0x5a)+0x2cc,0);
    Game_UpdateVoiceReference_C01873(gptr<void>(0x8d),0);
    identity410(sp+0x260);
    const uint32_t effect=matrixSprite410(0x7e,sp+0x260,1);
    store<uint32_t>(object+0xb0,load<uint32_t>(effect+0x30));
    store<uint32_t>(sp+0x2a0,load<uint32_t>(effect+0x30));
    advance410(command);
}
void stateTwentyOne410(uint32_t object,uint32_t sp)
{
    release410(object+0xb0); store<uint32_t>(sp+0x2a4,load<uint32_t>(object+0xb0));
    identity410(sp+0x2b0); (void)matrixSprite410(0x7f,sp+0x2b0,2);
}
void orient410(uint32_t unit,uint32_t matrix)
{
    identity410(matrix);
    auto *ctx=::ga2::g_env.ctx;
    ctx->f[21]=0.f;
    float angle=::ga2::floatFromBits(0x3fc90fdau);
    ctx->f[20]=angle;
    const float z=load<float>(unit+0x198);
    if(z!=0.f) {
        angle=Axl_WrapAngle(Libc_atanf(::ga2::fdivS(load<float>(unit+0x190),z)));
        ctx->f[20]=angle;
    }
    store<float>(matrix,Axl_Cos(angle)); store<float>(matrix+8,-Axl_Sin(angle));
    store<float>(matrix+0x20,Axl_Sin(angle)); store<float>(matrix+0x28,Axl_Cos(angle));
    store<float>(matrix+0x30,load<float>(unit+0x190)); store<uint32_t>(matrix+0x34,0);
    store<float>(matrix+0x38,load<float>(unit+0x198));
}
void stateThirty410(gptr<void> command,uint32_t object,uint32_t sp)
{
    if(!load<uint32_t>(object+0xe0)) store<uint32_t>(object+0xe0,0x1f);
    uint32_t mask=0;
    for(int32_t i=0;i<5;++i) {
        const uint32_t unit=unit410(i+0x23);
        if(unit && load<uint32_t>(unit+0x3ec) && load<int32_t>(unit+0x208)>0) mask|=1u<<i;
    }
    store<uint32_t>(sp+0x3d8,mask);
    if(!mask) {
        release410(object+0xb0); store<uint32_t>(sp+0x2f0,load<uint32_t>(object+0xb0));
        for(int32_t i=0;i<5;++i) { const uint32_t unit=unit410(i+0x23); release410(unit+0x958); }
        identity410(sp+0x300); (void)matrixSprite410(0x82,sp+0x300,1);
        Game_UpdateVoiceReference_C01873(gptr<void>(0xa7),0);
        advance410(command); return;
    }
    const uint32_t previous=load<uint32_t>(object+0xe0);
    if(mask==previous) return;
    if(!HandleTable_GetValue(gptr<void>(handles410()),load<uint32_t>(object+0xb0))) {
        identity410(sp+0x340);
        const uint32_t effect=matrixSprite410(0x81,sp+0x340,1);
        store<uint32_t>(object+0xb0,load<uint32_t>(effect+0x30)); store<uint32_t>(sp+0x380,load<uint32_t>(effect+0x30));
    }
    for(int32_t i=0;i<5;++i) {
        const uint32_t unit=unit410(i+0x23), bit=1u<<i;
        if(mask&bit) {
            if(!HandleTable_GetValue(gptr<void>(handles410()),load<uint32_t>(unit+0x958))) {
                orient410(unit,sp+0x390);
                const uint32_t effect=matrixSprite410(0x80,sp+0x390,1);
                store<uint32_t>(unit+0x958,load<uint32_t>(effect+0x30));
            } else {
                // 0x1c6174 branches to the same queue-and-clear path used for an absent unit.
                release410(unit+0x958);
            }
        } else release410(unit+0x958);
        const uint32_t old=load<uint32_t>(object+0xe0);
        if((mask&bit) && !(old&bit)) Game_UpdateVoiceReference_C01873(gptr<void>(0x8e),sx410(unit+0x190));
        if(!(mask&bit) && (old&bit)) Game_UpdateVoiceReference_C01873(gptr<void>(0xa6),sx410(unit+0x190));
    }
    store<uint32_t>(object+0xe0,mask);
}
}

// orig eigou-1 0x1c4fc8; cluster C02810
// Dispatch the script operation controlling the unit and its linked effects.
uint64_t C02810(gptr<void> command,gptr<void> context,float dt)
{
    ::ga2::GuestFrame frame(0x440);
    for(unsigned i=0;i<8;++i) w114::save(frame,0x3e0+8*i,16+i);
    w114::save(frame,0x420,30); w114::save(frame,0x428,31);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x430,ctx->f[20]); store<float>(frame.addr()+0x438,ctx->f[21]);
    struct Restore { uint32_t sp; ~Restore() { auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0x430); c->f[21]=load<float>(sp+0x438); } } restore{frame.addr()};
    ctx->f[21]=dt;
    switch(Common_GetIndexedByte2B(command,0)) {
    case 0: stateZero410(command); break;
    case 1: stateOne410(context.addr,frame.addr()); break;
    case 2: stateTwo410(command,context.addr,frame.addr()); break;
    case 3: stateThree410(command,context.addr,frame.addr()); break;
    case 4: stateFour410(command,context.addr); break;
    case 5: stateFive410(command); break;
    case 6: {
        const int32_t value=Common_GetIndexedByte2B(command,1);
        if(value==-1) store<uint32_t>(context.addr+0xe0,0);
        else if(load<int32_t>(context.addr+0xe0)==Common_GetIndexedByte2B(command,1)) advance410(command);
        break;
    }
    case 10:
        for(int32_t i=0;i<0x63;++i) {
            const uint32_t unit=unit410(i);
            if(unit && load<uint32_t>(unit+0x3ec) && Game_IsWord16COneOrConst(gptr<void>(unit))==1)
                (void)Game_WalkWordRange_C02214(gptr<void>(unit));
        }
        break;
    case 20: stateTwenty410(command,context.addr,frame.addr(),dt); break;
    case 21: stateTwentyOne410(context.addr,frame.addr()); break;
    case 30: stateThirty410(command,context.addr,frame.addr()); break;
    default: break;
    }
    return 0;
}
#endif
GA2_END_DISC_NS
