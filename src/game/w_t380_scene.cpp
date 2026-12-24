// Post effect scene record selection and unit state updates.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if !GA2_FAMILY_IS(A)
namespace {
constexpr uint32_t sceneSlots380[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
}

// orig mugen-1 0x17c180, eigou-1 0x17edf0, eigou-2 0x17cca0; cluster C01925
// Submit the selected record after checking the current index and count.
void C01925(gptr<void> self)
{
    constexpr uint32_t indexOffset=GA2_DISC_IS(EIGOU_1)?0x760u:0x680u;
    constexpr uint32_t countOffset=GA2_DISC_IS(EIGOU_1)?0x21cu:0x210u;
    constexpr uint32_t stateOffset=GA2_DISC_IS(EIGOU_1)?0x354u:0x334u;
    int32_t index;
    uint64_t value;
    {
        ::ga2::GuestFrame frame(0x10);
#if GA2_DISC_IS(EIGOU_1)
        w114::save(frame,0,16);
        w114::save(frame,8,31);
#else
        w114::save(frame,0,31);
#endif
        index=load<int32_t>(self.addr+indexOffset);
        if(index<0 || load<int32_t>(self.addr+countOffset)<=0) return;
        if(load<uint32_t>(self.addr+stateOffset)==2) {
            value=0;
        } else {
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t table=load<uint32_t>(self.addr+8)+0x60u;
            const uint32_t adjusted=self.addr+static_cast<uint32_t>(load<int16_t>(table));
            const uint64_t result=::ga2::call<uint64_t(gptr<void>)>(
                load<uint32_t>(table+4),gptr<void>(adjusted));
            if(!result) return;
            index=load<int32_t>(self.addr+indexOffset);
            if(index<0) return;
            Game_ClaimPostEffectSceneRecord_C01722(
                gptr<void>(load<uint32_t>(sceneSlots380[GA2_DISC])),index,0x23u);
            return;
#else
            Game_ClaimPostEffectSceneRecord_C01722(
                gptr<void>(load<uint32_t>(sceneSlots380[GA2_DISC])),index,0x23u);
            return;
#endif
        }
    }
    Game_ClaimPostEffectSceneRecord_C01722(
        gptr<void>(load<uint32_t>(sceneSlots380[GA2_DISC])),index,value);
}
namespace {
struct SavedFloat380 {
    uint32_t address;
    explicit SavedFloat380(uint32_t p):address(p) {
        store<uint32_t>(p,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    }
    ~SavedFloat380() {
        ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(address));
    }
};

void unitVirtual380(gptr<void> self,uint32_t slot,float dt)
{
    const uint32_t entry=load<uint32_t>(self.addr+8u)+slot;
    const uint32_t adjusted=self.addr+static_cast<uint32_t>(load<int16_t>(entry));
    ::ga2::call<void(gptr<void>,float)>(load<uint32_t>(entry+4u),gptr<void>(adjusted),dt);
}
}

// orig mugen-1 0x188f88, eigou-1 0x18e0d8, eigou-2 0x189aa8; cluster C02140
// Dispatch the active unit state, or resolve and steer toward its linked unit.
void CUnit_vfn_4(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0x10,16); w114::save(frame,0x18,31);
    SavedFloat380 saved(frame.addr()+0x20u);
    ::ga2::g_env.ctx->f[20]=dt;
    constexpr uint32_t bias=GA2_DISC_IS(EIGOU_1)?0x20u:0u;
    const uint32_t s=self.addr;
    if(load<uint32_t>(s+0x330u+bias)!=1u) return;
    switch(load<uint32_t>(s+0x334u+bias)) {
    case 0: C02143(self,dt); return;
    case 1: C02170(self,dt); return;
    case 2:
        if(load<uint32_t>(s+0x338u+bias))
            unitVirtual380(self,GA2_DISC_IS(EIGOU_1)?0x48u:0x40u,dt);
        return;
    case 3: {
        const uint32_t target=load<uint32_t>(s+0x340u+bias);
        if(target && load<uint32_t>(target+(GA2_DISC_IS(EIGOU_1)?0x184u:0x3bcu)) &&
           (!GA2_DISC_IS(EIGOU_1) || load<uint32_t>(target+0x3ecu))) {
            store<uint32_t>(s+0x334u+bias,2);
            const auto output=gptr<float>(frame.addr());
            (void)Game_CallResolveTransitionIfNoCrossing_C01699(
                gptr<void>(load<uint32_t>(sceneSlots380[GA2_DISC])),output,
                gptr<float>(s+0x190u),gptr<float>(target+0x190u));
            Game_TrackTargetDirection_C02148(self,output,dt);
        } else {
            const uint32_t pending=load<uint32_t>(s+(GA2_DISC_IS(EIGOU_1)?0x238u:0x22cu));
            store<uint32_t>(s+0x334u+bias,0);
            store<uint32_t>(s+0x33cu+bias,0);
            store<uint32_t>(s+(GA2_DISC_IS(EIGOU_1)?0x720u:0x648u),0);
            store<uint32_t>(s+0x340u+bias,s);
            if(pending) Game_RandomizeFloatPair(self);
        }
        return;
    }
    case 4: unitVirtual380(self,GA2_DISC_IS(EIGOU_1)?0x50u:0x48u,dt); return;
    case 5: unitVirtual380(self,GA2_DISC_IS(EIGOU_1)?0x58u:0x50u,dt); return;
    default: return;
    }
}

#endif

GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
uint64_t signed380(uint32_t word)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
}
}

// orig zettai 0x1d7118, mugen-2 0x1d8bc0; cluster C07198
// Retire, replace or move an effect slot and maintain its sorted node.
void C07198(gptr<void> self,int64_t index,int32_t type,uint64_t key,uint64_t flags,int32_t order)
{
    ::ga2::GuestFrame frame(0x60);
    for(unsigned i=0;i<8;++i) w114::save(frame,0x10+8*i,16+i);
    w114::save(frame,0x50,30); w114::save(frame,0x58,31);
    store<uint32_t>(frame.addr(),static_cast<uint32_t>(order));
    if(Game_GetBit0OfWord48(self)) return;
    constexpr uint32_t database=GA2_DISC_IS(ZETTAI)?0x2d4820u:0x2d6320u;
    constexpr uint32_t pool=GA2_DISC_IS(ZETTAI)?0x2cda08u:0x2cf528u;
    constexpr uint32_t initial=GA2_DISC_IS(ZETTAI)?0x2cd9d8u:0x2cf4f8u;
    uint32_t db=load<uint32_t>(database);
    if(!db) {
        db=C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(database,db);
    }
    if(!Game_FindIntMapValue3236(gptr<void>(db),type)) return;
    const int32_t previous=Game_FindSlotIndexByWord8(self,type);
    const uint32_t slot=self.addr+0x50u+static_cast<uint32_t>(index)*8u;
    const auto reorder = [&] {
        if(static_cast<uint32_t>(order)-10u<10u) {
            (void)Game_RekeyCgSlotsBySortedWord_C03426(self,static_cast<uint64_t>(index));
        } else {
            const uint32_t rank=static_cast<uint32_t>(order<0?0:order>29?29:order);
            const uint32_t effect=load<uint32_t>(slot);
            (void)Common_ReinsertSortedNodeIfAny(gptr<void>(load<uint32_t>(effect+4)),
                gptr<void>(load<uint32_t>(effect+0x18)),0x4b0u+rank,0);
        }
    };
    if(previous>=0 && static_cast<int64_t>(previous)==index) {
        const uint32_t effect=load<uint32_t>(slot);
        if(signed380(load<uint32_t>(effect+0xcu))!=key) {
            C07197(gptr<void>(effect),static_cast<int64_t>(key),flags==0?1u:0u);
            reorder();
        }
        return;
    }
    if(previous<0) {
        Game_RetirePanelSlot_C03421(self,static_cast<uint32_t>(index),flags?1u:0u);
    } else if(!flags) {
        Game_RetirePanelSlot_C03421(self,static_cast<uint32_t>(index),0);
        Game_RetirePanelSlot_C03421(self,static_cast<uint32_t>(previous),0);
    } else {
        Game_RetirePanelSlot_C03421(self,static_cast<uint32_t>(index),1);
        const uint32_t oldSlot=self.addr+0x50u+8u*static_cast<uint32_t>(previous);
        if(flags==2) {
            const uint32_t effect=load<uint32_t>(oldSlot);
            if(signed380(load<uint32_t>(effect+0xc))!=key) {
                const uint32_t retiring=load<uint32_t>(effect+0x14);
                if(retiring) Game_DestroyPanel_C03311(gptr<void>(retiring),3);
                const uint32_t current=load<uint32_t>(effect+0x10);
                store<uint32_t>(effect+0xc,static_cast<uint32_t>(key));
                store<uint32_t>(effect+0x14,current);
                const uint32_t replacement=Game_CreateModelEffect_C07194(load<uint32_t>(effect+8),key).addr;
                store<uint32_t>(effect+0x38,0);
                store<uint32_t>(effect+0x10,replacement);
                if(current) Game_SetBit0ClearWordA0(gptr<void>(current),0);
            }
            store<uint32_t>(effect+0x34,0x3f800000u);
            const uint32_t bits=load<uint32_t>(effect);
            const uint32_t x=load<uint32_t>(effect+0x1c), y=load<uint32_t>(effect+0x20);
            store<uint32_t>(slot,effect);
            store<uint32_t>(effect+0x40,6);
            store<uint32_t>(effect+0x2c,load<uint32_t>(initial+4u*static_cast<uint32_t>(index)));
            store<uint32_t>(effect+0x30,0x43f00000u);
            store<uint32_t>(effect+0x3c,2);
            store<uint32_t>(effect,bits|2u);
            store<uint32_t>(effect+0x50,x); store<uint32_t>(effect+0x54,y);
            store<uint32_t>(effect+0x44,0x3f000000u);
            store<uint32_t>(effect+0x48,0x3e999999u);
            store<uint32_t>(effect+0x4c,0x3f199999u);
            store<uint32_t>(oldSlot,0);
            store<uint32_t>(effect+0x58,0);
        } else {
            Game_RetirePanelSlot_C03421(self,static_cast<uint32_t>(previous),1);
        }
    }
    if(previous<0 || flags!=2) {
        const uint32_t effect=AxlFixedMemPool_Alloc(gptr<void>(pool)).addr;
        C07196(gptr<void>(effect),load<uint32_t>(self.addr+0x4c),static_cast<int32_t>(index),
               signed380(static_cast<uint32_t>(type)),key,flags);
        store<uint32_t>(slot,effect);
        if(previous>=0)
            store<uint32_t>(self.addr+0x50u+8u*static_cast<uint32_t>(previous),0);
    }
    reorder();
}
#endif
GA2_END_DISC_NS
