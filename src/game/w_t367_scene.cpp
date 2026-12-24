// Scene collision records and post effect transitions.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <bit>
#include "ga2/vu0.h"
#include <climits>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
#if GA2_DISC_IS(EIGOU_1)
int32_t recordCount367(uint32_t descriptor)
{
    const uint32_t span=load<uint32_t>(descriptor+8)-load<uint32_t>(descriptor+4);
    const int32_t eighth=static_cast<int32_t>(span)>>3;
    return static_cast<int32_t>(static_cast<uint32_t>(eighth)*0xcccccccdu);
}
#endif
void saveFloat367(const ::ga2::GuestFrame &frame,uint32_t offset,unsigned reg)
{
    store<uint32_t>(frame.addr()+offset,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[reg]));
}
struct Floats367 {
    uint32_t address, offset;
    unsigned count;
    ~Floats367() {
        for (unsigned i=0;i<count;++i)
            ::ga2::g_env.ctx->f[20+i]=std::bit_cast<float>(load<uint32_t>(address+offset+8*i));
    }
};
}

#if GA2_DISC_IS(EIGOU_1)
// orig zettai -, mugen-1 -, mugen-2 -, eigou-1 0x1727f8, eigou-2 -; cluster C01683
// Consume eligible indices into the current record set, then initialize its next object.
void C01683(float delta,gptr<void> base,gptr<void> self,gptr<void> indices,uint64_t value)
{
    ::ga2::GuestFrame frame(0x70);
    for (unsigned i=0;i<8;++i) w114::save(frame,0x20+8*i,16+i);
    w114::save(frame,0x60,31);
    const uint32_t begin=load<uint32_t>(indices.addr+4);
    const uint32_t end=load<uint32_t>(indices.addr+8);
    if ((static_cast<int32_t>(end-begin)>>2)==0 || !load<uint32_t>(self.addr+0x10)) return;
    const uint32_t s=self.addr;
    float elapsed=load<float>(s+0x18);
    uint32_t group=load<uint32_t>(s+0x1c);
    const uint32_t descriptors=load<uint32_t>(s+4);
    int32_t filled;
    if (elapsed==0.0f) {
        store<uint32_t>(s+0x24,0);
        filled=0;
        for (uint32_t cursor=begin;cursor!=end;cursor+=4) {
            const uint32_t index=load<uint32_t>(cursor);
            const uint32_t object=load<uint32_t>(base.addr+0x178+4*index);
            const uint32_t descriptor=descriptors+16*group;
            if ((!object || !load<uint32_t>(object+0x3ec)) && filled<recordCount367(descriptor)) {
                store<uint32_t>(load<uint32_t>(descriptor+4)+40u*static_cast<uint32_t>(filled),
                                load<uint32_t>(object+0x168));
                group=load<uint32_t>(s+0x1c);
                ++filled;
                store<uint32_t>(s+0x24,static_cast<uint32_t>(filled));
            }
        }
    } else filled=load<int32_t>(s+0x24);
    const uint32_t descriptor=descriptors+16*group;
    const int32_t count=recordCount367(descriptor);
    if (filled<count) return;
    if (!load<uint32_t>(base.addr+0xd90)) {
        elapsed+=delta;
        store<float>(s+0x18,elapsed);
    }
    if (!(load<float>(s+0x14)<elapsed)) return;
    for (int32_t i=0;i<count;++i) {
        group=load<uint32_t>(s+0x1c);
        const uint32_t row=load<uint32_t>(descriptors+16*group+4)+40u*static_cast<uint32_t>(i);
        const uint32_t object=load<uint32_t>(base.addr+0x178+4*load<uint32_t>(row));
        if (const uint32_t origin=load<uint32_t>(s+0x2c))
            group=load<uint32_t>(object+0x168)-origin;
        const uint32_t selected=descriptors+16*group;
        const uint32_t data=load<uint32_t>(selected+4)+40u*static_cast<uint32_t>(i);
        const uint32_t axis=frame.addr();
        for (unsigned j=0;j<3;++j) {
            const uint32_t word=load<uint32_t>(data+4+4*j);
            store<uint32_t>(axis+4*j,word);
            store<uint32_t>(axis+0x10+4*j,word);
        }
        store<uint32_t>(axis+12,0x3f800000);
        store<uint32_t>(axis+0x1c,0x3f800000);
        (void)Game_InitLargeObjectAxisAngle_C01928(gptr<void>(object),gptr<void>(axis),load<float>(data+0x10));
        (void)Game_CreateFixedModelTask_C02498(gptr<void>(object));
        const uint32_t link=load<uint32_t>(data+0x14);
        if (link==1)
            Game_ResetSceneObject_C02172(load<float>(data+0x1c),load<float>(data+0x20),
                                        load<float>(data+0x24),gptr<void>(object),group);
        else if (link && load<uint32_t>(data+0x18))
            Game_SetSelectionLink_C02147(gptr<void>(object),static_cast<int32_t>(link),
                                          load<int32_t>(data+0x18),1,1);
    }
    const int32_t index=load<int32_t>(s+0x28);
    if (load<uint32_t>(base.addr+0xd80) && index>=0) {
        constexpr uint32_t sceneSlot=0x2fe2e8, tableSlot=0x2f7074;
        uint32_t scene=load<uint32_t>(sceneSlot);
        if (!scene) {
            scene=C00059(0x20).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(sceneSlot,scene);
        }
        if (load<uint8_t>(load<uint32_t>(scene+0x1c)+0xae9c)) {
            const uint32_t selection=C01675(base,static_cast<uint64_t>(index));
            (void)Game_ClaimPickedRecordNoExtras_C01819(load<uint32_t>(tableSlot),
                static_cast<uint64_t>(index),selection,value);
            store<uint32_t>(base.addr+0xc70+4u*static_cast<uint32_t>(index),static_cast<uint32_t>(value));
        }
    }
    group=load<uint32_t>(s+0x1c);
    store<uint32_t>(s+0x20,group);
    const uint32_t groups=(load<uint32_t>(s+8)-descriptors)>>4;
    if (!groups) __builtin_trap();
    const uint32_t step=Rng_NextGlobal();
    store<uint32_t>(s+0x1c,(group+step)%groups);
    store<uint32_t>(s+0x18,0);
    store<uint32_t>(s+0x24,0);
}
#endif

#if GA2_FAMILY_IS(A)
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t game367=0x2cca6c, globalFlag367=0x2ccfcc;
#else
constexpr uint32_t game367=0x2ce58c, globalFlag367=0x2ceaec;
#endif
uint32_t unit367(int32_t index)
{
    return Game_GetTableWord174(gptr<void>(load<uint32_t>(game367)),index);
}
uint32_t distance367(uint32_t a,uint32_t b)
{
    namespace vu=::ga2::vu0;
    const auto first=vu::lqc2(a);
    auto d=vu::lqc2(b);
    d=vu::sub<vu::XYZ>(d,first,d);
    d=vu::mul<vu::XYZ>(d,d,d);
    d=vu::add<vu::X>(d,d,vu::bc<1>(d));
    d=vu::add<vu::X>(d,d,vu::bc<2>(d));
    vu::set(4,first); vu::set(5,d);
    return std::bit_cast<uint32_t>(vu::lane<vu::x>(d));
}
int32_t percent367(uint32_t value,int32_t divisor)
{
    if (!divisor) __builtin_trap();
    const int32_t numerator=std::bit_cast<int32_t>(value*100u);
    if (numerator==INT32_MIN && divisor==-1) return INT32_MIN;
    return numerator/divisor;
}
}

// orig zettai 0x171928, mugen-2 0x1733c8; cluster C06853
// Advance the collision state and choose a target from the scene's active units.
void C06853(float delta,gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50);
    for (unsigned i=0;i<6;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x30,31);
    saveFloat367(frame,0x38,20); saveFloat367(frame,0x40,21);
    Floats367 saved{frame.addr(),0x38,2};
    ::ga2::g_env.ctx->f[21]=delta;
    const uint32_t game=load<uint32_t>(game367);
    (void)Game_GetTableWord174(gptr<void>(game),static_cast<int32_t>(load<uint32_t>(game+0x544)));
    const uint32_t s=self.addr;
    if (!load<uint32_t>(s+0x160) || load<int32_t>(s+0x1d0)<=0) return;
    const uint32_t vtable=load<uint32_t>(s+8);
    const int32_t adjust=load<int16_t>(vtable+0x38);
    ::ga2::call<void(gptr<void>)>(load<uint32_t>(vtable+0x3c),gptr<void>(s+static_cast<uint32_t>(adjust)));
    uint32_t choice=load<uint32_t>(s+0x990);
    if (!load<uint32_t>(s+0x338) && load<int32_t>(s+0x1dc)>0) {
        const int32_t threshold=load<int32_t>(s+0x998);
        if (threshold && threshold>=percent367(load<uint32_t>(s+0x1dc),load<int32_t>(s+0x1d8)) &&
            (load<uint32_t>(s+0x2f4)==4 || !load<uint32_t>(s+0x2f8))) {
            const uint32_t first=unit367(0);
            bool available=load<int32_t>(first+0x1dc)>0;
            if (!available) {
                const uint32_t second=unit367(0x32);
                available=second && load<uint32_t>(second+0x364) &&
                          load<int32_t>(second+0x1d0)>0 && load<int32_t>(second+0x1dc)>0;
            }
            if (available) {
                const uint32_t target=load<uint32_t>(s+0x168);
                const uint32_t mode=Game_GetWord448(gptr<void>(game));
                if (target!=load<uint32_t>(game+0x544) ||
                    (mode!=2 && mode!=5 && !load<uint32_t>(s+0xad0))) {
                    if (load<uint32_t>(s+0x2f4)!=6) Game_ClaimCurrentSceneRecord_C06848(self,0x22);
                    store<uint32_t>(s+0x2f4,6);
                    store<uint32_t>(s+0x2f8,0); store<uint32_t>(s+0x5ec,0);
                    uint32_t selected=0;
                    const uint32_t second=unit367(0x32);
                    if (second && load<uint32_t>(second+0x364) && !load<uint32_t>(game+0x54c)) {
                        const uint32_t firstUnit=unit367(0);
                        const float d0=std::bit_cast<float>(distance367(firstUnit+0x180,s+0x180));
                        const float d1=std::bit_cast<float>(distance367(second+0x180,s+0x180));
                        if (!(d1<=d0) && load<int32_t>(firstUnit+0x1dc)>0) selected=0;
                        else selected=0x32;
                    } else if (load<uint32_t>(game+0x54c) && Game_RangeBaseOfWord168(self)==0x33)
                        selected=0x32;
                    Game_StoreTableWordIfRecordActive(self,static_cast<int32_t>(selected));
                    store<uint32_t>(s+0x300,load<uint32_t>(s+0x2fc));
                }
            }
        }
    }
    if (choice && load<int32_t>(s+0x1cc) && 
        percent367(load<uint32_t>(s+0x1d0),load<int32_t>(s+0x1cc))>static_cast<int32_t>(choice))
        store<uint32_t>(s+0x994,0);
    if (load<uint32_t>(s+0x1e8)==load<uint32_t>(s+0x1e4) && !load<uint32_t>(s+0x97c)) {
        (void)Game_CreateModelCollectionTask_C07000(self);
        store<uint32_t>(s+0x97c,1);
    }
    uint32_t target=load<uint32_t>(s+0x168);
    if (target==load<uint32_t>(game+0x544) && !load<uint32_t>(game+0x9b4) &&
        load<uint32_t>(s+0x994) && Game_GetWord448(gptr<void>(game))==2)
        Game_ClaimCurrentSceneRecord_C06848(self,0x1a);
    const bool sameTick=load<uint32_t>(s+0x1e8)==load<uint32_t>(s+0x1e4);
    if (!sameTick) {
        if (load<uint32_t>(s+0x97c)) store<uint32_t>(s+0x97c,0);
        store<uint32_t>(s+0x980,0);
    }
    if (sameTick) {
        if (load<uint32_t>(s+0x2f4)==3) store<uint32_t>(s+0x980,0);
        else store<float>(s+0x980,load<float>(s+0x980)+delta);
    }
    if (load<float>(game+0x568)<=load<float>(s+0x980)) {
        store<uint32_t>(s+0x980,0);
        store<uint32_t>(s+0x1e8,static_cast<uint32_t>(static_cast<int32_t>(load<uint32_t>(s+0x1e4))/10)<<2);
    }
    target=load<uint32_t>(s+0x168);
    uint32_t next=load<uint32_t>(s+0x2f4);
    if (target==3 || target==0x37) {
        if (load<uint32_t>(s+0x1dc)>0) {
            const uint32_t old=load<uint32_t>(game+0x9b4);
            if (old) {
                store<uint32_t>(s+0x2f8,0); store<uint32_t>(old+0x994,1);
                if (old!=s) {
                    const uint32_t other=load<uint32_t>(old+0x3ec);
                    if (!other || load<int32_t>(old+0x1d0)<=0) store<uint32_t>(old+0x994,0);
                }
            }
            store<uint32_t>(s+0x2fc,s); store<uint32_t>(s+0x300,s); store<uint32_t>(s+0x2f4,0);
            next=0;
        }
    } else if (next!=2 && next!=1 && next!=5) {
        if (load<int32_t>(s+0x210)>0 && load<int32_t>(s+0x21c)>=load<int32_t>(s+0x218) &&
            !load<uint32_t>(s+0x378) && (load<uint32_t>(s+0x1f0) || load<uint32_t>(s+0x2f8)==3)) {
            if (!load<uint32_t>(globalFlag367)) {
                (void)Game_CreateOwnerEffect_C07088(self.addr);
                store<uint32_t>(s+0x2fc,s); store<uint32_t>(s+0x300,s); store<uint32_t>(s+0x2f4,3);
            }
        } else if (load<int32_t>(s+0x210)>0 && load<int32_t>(s+0x21c)>=load<int32_t>(s+0x218) &&
                   !load<uint32_t>(s+0x378) && load<uint32_t>(s+0x334)!=6) {
            (void)Game_CreateUnitTask_C07174(self);
            store<uint32_t>(s+0x2fc,s); store<uint32_t>(s+0x300,s);
            store<uint32_t>(s+0x2f4,load<uint32_t>(game+0x450));
        }
        next=load<uint32_t>(s+0x2f4);
    }
    if (next!=6 && next!=3 && !load<uint32_t>(s+0x2f8) && Game_PickRepairSlot_C06859(self)) {
        store<uint32_t>(s+0x5ec,0); store<uint32_t>(s+0x2f4,7);
    }
}
#endif

#if !GA2_FAMILY_IS(A)
uint32_t distanceB367(uint32_t a,uint32_t b)
{
    namespace vu=::ga2::vu0;
    const auto first=vu::lqc2(a);
    auto d=vu::lqc2(b);
    d=vu::sub<vu::XYZ>(d,first,d); d=vu::mul<vu::XYZ>(d,d,d);
    d=vu::add<vu::X>(d,d,vu::bc<1>(d)); d=vu::add<vu::X>(d,d,vu::bc<2>(d));
    vu::set(4,first); vu::set(5,d);
    return std::bit_cast<uint32_t>(vu::lane<vu::x>(d));
}
int32_t percentB367(uint32_t value,int32_t divisor)
{
    if (!divisor) __builtin_trap();
    const int32_t numerator=std::bit_cast<int32_t>(value*100u);
    if (numerator==INT32_MIN && divisor==-1) return INT32_MIN;
    return numerator/divisor;
}
#endif

#if !GA2_FAMILY_IS(A)
namespace {
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t gameB367=0x2f7070, effectGateB367=0x2f7604;
constexpr uint32_t gameIndexB367=0x5fc, activeB367=0x3ec, rankB367=0x208;
constexpr uint32_t remainingB367=0x21c, denominatorB367=0x218;
constexpr uint32_t modeB367=0x354, pendingB367=0x35c, targetB367=0x360, priorB367=0x364;
constexpr uint32_t flagsB367=0x720, choiceB367=0xb70, readyB367=0xb74, limitB367=0xb78;
constexpr uint32_t animationB367=0xb5c, timerB367=0xb60, protectedB367=0xba4, guardB367=0xda0;
constexpr uint32_t compareB367=0x224, endB367=0x228, specialB367=0x3c;
constexpr uint32_t holdB367=0x398, voiceB367=0x230, receiverB367=0x764;
#else
constexpr uint32_t gameB367=GA2_DISC_IS(MUGEN_1)?0x2e8fbc:0x2ea06c;
constexpr uint32_t effectGateB367=GA2_DISC_IS(MUGEN_1)?0x2e9554:0x2ea604;
constexpr uint32_t gameIndexB367=0x554, activeB367=0x3bc, rankB367=0x204;
constexpr uint32_t remainingB367=0x210, denominatorB367=0x20c;
constexpr uint32_t modeB367=0x334, pendingB367=0x33c, targetB367=0x340, priorB367=0x344;
constexpr uint32_t flagsB367=0x648, choiceB367=0xa70, readyB367=0xa74, limitB367=0xa78;
constexpr uint32_t animationB367=0xa5c, timerB367=0xa60, protectedB367=0xaa4, guardB367=0xca0;
constexpr uint32_t compareB367=0x218, endB367=0x21c, specialB367=0x32;
constexpr uint32_t holdB367=0x378, voiceB367=0x224, receiverB367=0x684;
#endif
uint32_t unitB367(int32_t index)
{
    return Game_GetTableWord178(gptr<void>(load<uint32_t>(gameB367)),index);
}
uint32_t modeGameB367()
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t offset=0x4f0;
#else
    constexpr uint32_t offset=0x450;
#endif
    return load<uint32_t>(load<uint32_t>(gameB367)+offset);
}
void claimB367(gptr<void> self,uint64_t value) { C01941(self,value); }
}

// orig mugen-1 0x17c470, eigou-1 0x180280, eigou-2 0x17cf90; cluster C01953
// Step the unit's motion, resolve the collision target and advance its scene state.
void C01953(float delta,gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50);
    for (unsigned i=0;i<7;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x38,31);
    saveFloat367(frame,0x40,20); saveFloat367(frame,0x48,21);
    Floats367 saved{frame.addr(),0x40,2};
    ::ga2::g_env.ctx->f[21]=delta;
    const uint32_t s=self.addr, game=load<uint32_t>(gameB367);
    const uint32_t leader=load<int32_t>(game+gameIndexB367)>0?unitB367(static_cast<int32_t>(load<uint32_t>(game+gameIndexB367))):0;
    if (!load<uint32_t>(s+0x160) || load<int32_t>(s+rankB367)<=0) return;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t animState=0xd88, animActive=0xd8c, animTime=0xd90, decrement=0x394, countdown=0x21c, vslot=0x68;
#else
    constexpr uint32_t animState=0xc88, animActive=0xc8c, animTime=0xc90, decrement=0x374, countdown=0x210, vslot=0x58;
#endif
    if (leader==s) {
        if (load<uint32_t>(s+animState)==1) {
            store<uint32_t>(s+animActive,1);
            const float time=load<float>(s+animTime)+delta;
            store<float>(s+animTime,time);
            if (time>=1.0f) {
                store<uint32_t>(s+animTime,0);
                const int32_t left=load<int32_t>(s+countdown);
                if (left>0) store<uint32_t>(s+countdown,static_cast<uint32_t>(left)-load<uint32_t>(s+decrement));
                else store<uint32_t>(leader+animState,0);
            }
        } else {
            store<uint32_t>(s+animTime,0); store<uint32_t>(s+animActive,0);
        }
        store<uint32_t>(leader+animState,0);
    }
    const uint32_t vt=load<uint32_t>(s+8);
    ::ga2::call<void(gptr<void>)>(load<uint32_t>(vt+vslot+4),
        gptr<void>(s+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(vt+vslot)))));
    if (!load<uint32_t>(s+holdB367) && load<int32_t>(s+countdown)>0) {
        const int32_t threshold=load<int32_t>(s+limitB367);
        if (threshold && threshold>=percentB367(load<uint32_t>(s+countdown),load<int32_t>(s+denominatorB367)) &&
            (load<uint32_t>(s+modeB367)==4 || !load<uint32_t>(s+pendingB367))) {
            const uint32_t first=unitB367(0), second=unitB367(specialB367);
            const bool moving=load<int32_t>(first+countdown)>0 ||
                (second && load<uint32_t>(second+activeB367) && load<int32_t>(second+rankB367)>0 &&
                 load<int32_t>(second+countdown)>0);
            if (moving && (load<uint32_t>(s+0x168)!=load<uint32_t>(game+gameIndexB367) ||
                ((modeGameB367()!=2 && modeGameB367()!=5) && !load<uint32_t>(s+guardB367)))) {
                if (load<uint32_t>(s+modeB367)!=6) claimB367(self,0x22);
                store<uint32_t>(s+modeB367,6);
                store<uint32_t>(s+pendingB367,0); store<uint32_t>(s+flagsB367,0);
                if (load<uint32_t>(s+0x16c)==0x33) {
                    Game_StoreTableWordIfRecordActive(self,static_cast<int32_t>(specialB367));
                } else if (second && load<uint32_t>(second+activeB367)) {
                    const float d0=std::bit_cast<float>(distanceB367(first+0x190,s+0x190));
                    const float d1=std::bit_cast<float>(distanceB367(second+0x190,s+0x190));
                    if (d0<d1 && load<int32_t>(first+countdown)>0) {
                        if (Game_IsSlotFlagB(self,0)) Game_StoreTableWordIfRecordActive(self,0);
                    } else if (Game_IsSlotFlagB(self,static_cast<int32_t>(specialB367))) {
                        Game_StoreTableWordIfRecordActive(self,static_cast<int32_t>(specialB367));
                    }
                }
                store<uint32_t>(s+priorB367,load<uint32_t>(s+targetB367));
            }
        }
    }
    const uint32_t choice=load<uint32_t>(s+choiceB367);
    if (choice && load<int32_t>(s+denominatorB367) &&
        percentB367(load<uint32_t>(s+rankB367),load<int32_t>(s+denominatorB367))>static_cast<int32_t>(choice))
        store<uint32_t>(s+readyB367,0);
    if (load<int32_t>(s+endB367)>=load<int32_t>(s+compareB367) && !load<uint32_t>(s+animationB367)) {
        const uint32_t receiver=load<uint32_t>(s+receiverB367);
        const uint32_t table=load<uint32_t>(receiver)+0x78;
        const int32_t adjustment=load<int16_t>(table);
        const uint64_t matrix=::ga2::call<uint64_t(gptr<void>)>(load<uint32_t>(table+4),
            gptr<void>(receiver+static_cast<uint32_t>(adjustment)));
        const uint32_t tag=load<uint32_t>(s+0x170);
        const uint32_t spriteTag=tag>=1 && tag<=6?0x69u+tag:8u;
        (void)Game_NewIndexedCloneSprite_C02404(static_cast<int32_t>(spriteTag),matrix,1,0,0,0,0);
        Game_UpdateVoiceReference_C01873(gptr<void>(0x69),0);
        store<uint32_t>(s+animationB367,1);
    }
    if (load<uint32_t>(s+0x168)==load<uint32_t>(game+gameIndexB367) &&
        load<uint32_t>(s+voiceB367) && load<uint32_t>(s+endB367)!=load<uint32_t>(s+compareB367) &&
        modeGameB367()==2) claimB367(self,0x1a);
    if (load<int32_t>(s+endB367)<load<int32_t>(s+compareB367) && load<uint32_t>(s+animationB367))
        store<uint32_t>(s+animationB367,0);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t interval=0x624, intervalSentinel=0x30c070;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t interval=0x578, intervalSentinel=0x2fda30;
#else
    constexpr uint32_t interval=0x578, intervalSentinel=0x2fee60;
#endif
    const float period=load<float>(game+interval);
    if (period!=load<float>(intervalSentinel)) {
        if (load<int32_t>(s+endB367)<load<int32_t>(s+compareB367) || load<uint32_t>(s+modeB367)==3)
            store<uint32_t>(s+timerB367,0);
        else store<float>(s+timerB367,load<float>(s+timerB367)+delta);
        if (period<=load<float>(s+timerB367)) {
            store<uint32_t>(s+timerB367,0);
            store<uint32_t>(s+endB367,static_cast<uint32_t>(static_cast<int32_t>(load<uint32_t>(s+compareB367))/10)<<2);
        }
    }
    const uint32_t target=load<uint32_t>(s+0x168);
    uint32_t mode=load<uint32_t>(s+modeB367);
    if (target==3) {
        if (leader) {
            const bool protectedLeader=load<uint32_t>(leader+protectedB367)!=0;
            if (protectedLeader && leader!=s) {
                store<uint32_t>(s+pendingB367,0);
                store<uint32_t>(leader+readyB367,1);
            }
            if (!load<uint32_t>(leader+activeB367) || load<int32_t>(leader+rankB367)<=0) {
                store<uint32_t>(leader+readyB367,0);
                store<uint32_t>(s+targetB367,s); store<uint32_t>(s+priorB367,s);
                store<uint32_t>(s+modeB367,0);
                mode=0;
                if (leader==s && modeGameB367()!=2 && modeGameB367()!=1 && modeGameB367()!=5 &&
                    load<int32_t>(s+countdown)>0) {
                    (void)Game_CreateUnitTask_C03060(self);
                    store<uint32_t>(s+modeB367,3); mode=3;
                }
            }
        }
    } else if (mode!=2 && mode!=1 && mode!=5) {
        if (load<int32_t>(s+countdown)>0 && load<int32_t>(s+endB367)>=load<int32_t>(s+compareB367) &&
            !load<uint32_t>(s+holdB367) && (load<uint32_t>(s+voiceB367) || load<uint32_t>(s+pendingB367)==3)) {
            if (!load<uint32_t>(effectGateB367)) {
                (void)Game_CreateBusyEffect_C03153(s);
                store<uint32_t>(s+targetB367,s); store<uint32_t>(s+priorB367,s); store<uint32_t>(s+modeB367,3);
            }
        } else if (load<int32_t>(s+countdown)>0 && load<int32_t>(s+endB367)>=load<int32_t>(s+compareB367) &&
                   !load<uint32_t>(s+holdB367) && mode!=6) {
            (void)Game_CreateUnitTask_C03060(self);
            store<uint32_t>(s+targetB367,s); store<uint32_t>(s+priorB367,s);
            store<uint32_t>(s+modeB367,modeGameB367());
        }
        mode=load<uint32_t>(s+modeB367);
    }
    if (mode!=6 && mode!=3 && !load<uint32_t>(s+pendingB367) && Game_PickRepairSlot_C01962(self)) {
        store<uint32_t>(s+flagsB367,0); store<uint32_t>(s+modeB367,7);
    }
}
#endif



#if GA2_DISC_IS(EIGOU_1)
namespace {
namespace vu367 = ::ga2::vu0;
void placeVertex367(uint32_t self,uint32_t vertex,uint32_t out)
{
    for (unsigned i=0;i<4;++i) vu367::set(4+i,vu367::lqc2(self+0x870+16*i));
    const auto point=vu367::lqc2(vertex);
    vu367::set(8,point);
    auto acc=vu367::mula<vu367::XYZW>(vu367::acc(),vu367::reg(4),vu367::bc<0>(point));
    acc=vu367::madda<vu367::XYZW>(acc,vu367::reg(5),vu367::bc<1>(point));
    acc=vu367::madda<vu367::XYZW>(acc,vu367::reg(6),vu367::bc<2>(point));
    vu367::setAcc(acc);
    vu367::set(9,vu367::madd<vu367::XYZW>(vu367::reg(9),acc,vu367::reg(7),vu367::bc<3>(point)));
    vu367::sqc2(out,vu367::reg(9));
    vu367::set(4,vu367::lqc2(out));
    vu367::set(5,vu367::lqc2(self+0x190));
    vu367::set(4,vu367::add<vu367::XYZW>(vu367::reg(4),vu367::reg(4),vu367::reg(5)));
    vu367::sqc2(out,vu367::reg(4));
}
uint32_t distanceE367(uint32_t a,uint32_t b)
{
    vu367::set(4,vu367::lqc2(a)); vu367::set(5,vu367::lqc2(b));
    vu367::set(5,vu367::sub<vu367::XYZ>(vu367::reg(5),vu367::reg(4),vu367::reg(5)));
    vu367::set(5,vu367::mul<vu367::XYZ>(vu367::reg(5),vu367::reg(5),vu367::reg(5)));
    vu367::set(5,vu367::add<vu367::X>(vu367::reg(5),vu367::reg(5),vu367::bc<1>(vu367::reg(5))));
    vu367::set(5,vu367::add<vu367::X>(vu367::reg(5),vu367::reg(5),vu367::bc<2>(vu367::reg(5))));
    return std::bit_cast<uint32_t>(vu367::lane<0>(vu367::reg(5)));
}
uint32_t unitE367(int32_t index)
{
    return Game_GetTableWord174(gptr<void>(load<uint32_t>(0x2f7070)),index);
}
}

// orig zettai -, mugen-1 -, mugen-2 -, eigou-1 0x18c100, eigou-2 -; cluster C02125
// Update the leader's transformed shape or search nearby units for the next target.
void C02125(float delta,gptr<void> self)
{
    ::ga2::GuestFrame frame(0xf0);
    for (unsigned i=0;i<8;++i) w114::save(frame,0x90+8*i,16+i);
    w114::save(frame,0xd0,31);
    saveFloat367(frame,0xd8,20); saveFloat367(frame,0xe0,21); saveFloat367(frame,0xe8,22);
    Floats367 saved{frame.addr(),0xd8,3};
    ::ga2::g_env.ctx->f[20]=delta;
    const uint32_t s=self.addr, game=load<uint32_t>(0x2f7070);
    if (load<uint32_t>(s+0x160) && load<int32_t>(s+0x208)>0 && load<uint32_t>(s+0x22c)) {
        int32_t end=load<int32_t>(s+0x228);
        const int32_t compare=load<int32_t>(s+0x224);
        if (end>=compare) {
            if (!load<uint32_t>(s+0xc78)) {
                Game_UpdateVoiceReference_C01873(gptr<void>(0x98),0);
                store<uint32_t>(s+0xc78,1);
                C01941(self,0x1a);
                end=load<int32_t>(s+0x228);
            }
        }
        if (end<load<int32_t>(s+0x224)) store<uint32_t>(s+0xc78,0);
        const float interval=load<float>(game+0x624);
        if (interval!=load<float>(0x30cb68) && load<uint32_t>(s+0x170)!=0x3d) {
            if (end<load<int32_t>(s+0x224) || load<uint32_t>(s+0x354)==3)
                store<uint32_t>(s+0xc7c,0);
            else store<float>(s+0xc7c,load<float>(s+0xc7c)+delta);
            if (interval<=load<float>(s+0xc7c)) {
                store<uint32_t>(s+0xc7c,0);
                store<uint32_t>(s+0x228,static_cast<uint32_t>(compare/10)<<2);
            }
        }
    }
    const int32_t last=load<int32_t>(game+0x5fc);
    const uint32_t leader=last>0?unitE367(last):0;
    if (leader==s && load<int32_t>(leader+0x720)<7) {
        Common_UpdateModelMotion_C00398(gptr<void>(load<uint32_t>(s+0xb50)),delta);
        if (!load<uint32_t>(leader+0xd9c)) {
            store<uint32_t>(s+0xb54,0);
            for (uint32_t i=0;i<8;++i) {
                const uint32_t out=frame.addr()+16*i;
                placeVertex367(s,s+0xb60+16*i,out);
                const uint32_t best=load<uint32_t>(s+0xb54);
                const float previous=std::bit_cast<float>(distanceE367(frame.addr()+16*best,leader+0x190));
                const float current=std::bit_cast<float>(distanceE367(out,leader+0x190));
                if (!(previous<current)) store<uint32_t>(s+0xb54,i);
            }
            ::ga2::store128(s+0xc60,::ga2::load128(frame.addr()+16*load<uint32_t>(s+0xb54)));
        } else {
            placeVertex367(s,s+0xb60+16*load<uint32_t>(s+0xb54),frame.addr()+0x80);
            ::ga2::store128(s+0xc60,::ga2::load128(frame.addr()+0x80));
        }
    } else if (leader && load<int32_t>(leader+0x720)>=7 &&
               leader!=s && load<uint32_t>(s+0x360)==leader) {
        const float radius=load<float>(s+0x2b0);
        const float limit=radius==0.0f?std::bit_cast<float>(0x501502f8u):radius*radius;
        float other=limit, marked=limit;
        int32_t otherIndex=0, markedIndex=0;
        ::ga2::g_env.ctx->f[22]=limit;
        for (int32_t i=0;i<=last;++i) {
            const uint32_t unit=unitE367(i);
            if (!unit || !load<uint32_t>(unit+0x3ec) || load<int32_t>(unit+0x208)<=0 ||
                unit==leader || !Game_IsSlotFlagA(self,i)) continue;
            const float distance=std::bit_cast<float>(distanceE367(s+0x190,unit+0x190));
            if (load<uint32_t>(unit+0x3f4) && distance<marked) {
                marked=distance; markedIndex=i;
            } else if (distance<other) { other=distance; otherIndex=i; }
        }
        auto select=[&](int32_t index) {
            if (!Game_IsSlotFlagA(self,index)) return false;
            Game_StoreTableWordIfRecordActive(self,index);
            store<uint32_t>(s+0x354,2);
            return true;
        };
        if (!(other<limit-1.0f && select(otherIndex)) && marked<limit-1.0f) (void)select(markedIndex);
    }
    const uint32_t vt=load<uint32_t>(s+8);
    const int32_t adjustment=load<int16_t>(vt+0x38);
    ::ga2::call<void(gptr<void>)>(load<uint32_t>(vt+0x3c),gptr<void>(s+static_cast<uint32_t>(adjustment)));
}
#endif

GA2_END_DISC_NS
