// Scene selection and interface transitions.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlot343[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t handles343[]{0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
uint64_t signed343(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
uint32_t scene343()
{
    const uint32_t slot=sceneSlot343[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return scene;
}
uint32_t handlesTable343()
{
    const uint32_t slot=handles343[GA2_DISC];
    uint32_t table=load<uint32_t>(slot);
    if(!table) {
        table=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(slot,table);
    }
    return table;
}

}

// orig zettai 0x148330, mugen-1 0x14b188, mugen-2 0x148b98, eigou-1 0x14c460, eigou-2 0x14bd10; cluster C01236
// Combine the two scene halfwords with the indexed scene word.
uint32_t C01236()
{
    ::ga2::GuestFrame f(0x30u);
    w114::save(f,0x0u,16u);
    w114::save(f,0x8u,17u);
    w114::save(f,0x10u,18u);
    w114::save(f,0x18u,19u);
    w114::save(f,0x20u,31u);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t high=0x8b4au, low=0x8b48u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t high=0x9d96u, low=0x9d94u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t high=0x8b52u, low=0x8b50u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t high=0xaeaau, low=0xaea8u;
#else
    constexpr uint32_t high=0x9d9au, low=0x9d98u;
#endif
    const uint32_t upper=load<uint16_t>(load<uint32_t>(scene343()+0x1cu)+high);
    const uint32_t lower=load<uint16_t>(load<uint32_t>(scene343()+0x1cu)+low);
    const auto child=gptr<void>(load<uint32_t>(scene343()+0x1cu));
#if GA2_FAMILY_IS(A)
    const uint32_t word=Game_GetIndexedWord(Game_AddressOf5C54(child),0x14);
#else
    const uint32_t word=Game_GetIndexedWord(Game_AddressOf5C54(child),0x18);
#endif
    return (((upper<<8)+(lower?lower:1u))<<8)+word;
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x16edf0, eigou-1 0x171e50, eigou-2 0x16f910; cluster C01678
// Claim the first available record and store its type for the selected index.
void C01678(gptr<void> self,int64_t index)
{
    ::ga2::GuestFrame f(0x30u);
    w114::save(f,0x0u,16u);
    w114::save(f,0x8u,17u);
    w114::save(f,0x10u,18u);
    w114::save(f,0x18u,19u);
    w114::save(f,0x20u,31u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t gate=0xd80u, enabled=0xae9cu, table=0x2f7074u, output=0xc70u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t gate=0xb94u, enabled=0x9d89u, table=0x2e8fc0u, output=0xb04u;
#else
    constexpr uint32_t gate=0xb94u, enabled=0x9d8du, table=0x2ea070u, output=0xb04u;
#endif
    if(!load<uint32_t>(self.addr+gate) || index<0) return;
    if(!load<uint8_t>(load<uint32_t>(scene343()+0x1cu)+enabled)) return;
    const uint32_t selection=C01675(self,static_cast<uint64_t>(index));
    auto count=[&](int64_t type) {
        return Game_CountEntriesOfKeyedRecord_C01812(gptr<void>(load<uint32_t>(table)),
            static_cast<int32_t>(index),signed343(selection),type);
    };
    auto claim=[&](uint32_t type) {
        (void)Game_ClaimPickedRecordNoExtras_C01819(signed343(load<uint32_t>(table)),
            static_cast<uint64_t>(index),signed343(selection),type);
        store<uint32_t>(self.addr+output+4u*static_cast<uint32_t>(index),type);
    };
    if(count(0x24)>0) { claim(0x24u); return; }
    if(count(0x25)>0) { claim(0x25u); return; }
    if(count(0x26)>0) claim(0x26u);
}
#endif

#if GA2_FAMILY_IS(A)
// orig zettai 0x1649d0, mugen-2 0x166470; cluster C06814
// Update a scene slot when the corresponding record can be claimed.
void C06814(gptr<void> self,int64_t index)
{
    ::ga2::GuestFrame f(0x40u);
    w114::save(f,0x0u,16u);
    w114::save(f,0x8u,17u);
    w114::save(f,0x10u,18u);
    w114::save(f,0x18u,19u);
    w114::save(f,0x20u,20u);
    w114::save(f,0x28u,21u);
    w114::save(f,0x30u,22u);
    w114::save(f,0x38u,31u);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t enabled=0x8b40u, keys=0x2dff48u, table=0x2cca70u;
#else
    constexpr uint32_t enabled=0x8b48u, keys=0x2e1be8u, table=0x2ce590u;
#endif
    if(!load<uint32_t>(self.addr+0x6f0u) || index<0) return;
    const uint32_t child=load<uint32_t>(scene343()+0x1cu);
    if(!load<uint8_t>(child+enabled)) return;
    const uint32_t slot=static_cast<uint32_t>(index);
    uint32_t selection=0;
    if(slot-1u<5u) {
        const auto words=Game_AddressOf5C54(gptr<void>(child));
        selection=Game_GetIndexedWord(words,static_cast<int32_t>(load<uint32_t>(keys+4u*slot)));
    }
    auto count=[&](int64_t type) {
        return Game_CountEntriesOfKeyedRecord_C01812(gptr<void>(load<uint32_t>(table)),
            static_cast<int32_t>(index),signed343(selection),type);
    };
    const uint32_t dest=self.addr+0x670u+4u*slot;
    auto claim=[&](uint32_t type) {
        (void)Game_ClaimPickedRecordNoExtras_C01819(signed343(load<uint32_t>(table)),
            static_cast<uint64_t>(index),signed343(selection),type);
        store<uint32_t>(dest,type);
    };
    if(count(0x24)>0) { claim(0x24u); return; }
    const int32_t second=count(0x25);
    const uint32_t old=load<uint32_t>(dest);
    if(old-0x25u>=2u && second>0) { claim(0x25u); return; }
    const int32_t third=count(0x26);
    if(load<uint32_t>(dest)==0x25u && third>0) claim(0x26u);
}
#endif

// orig zettai 0x1fe2b0, mugen-1 0x2178f8, mugen-2 0x1ffd58, eigou-1 0x2244a8, eigou-2 0x218800; cluster C04051
// Set the interface flag or dispatch the selected resource transition.
void C04051(gptr<void> self,gptr<void> object,int64_t mode)
{
    ::ga2::GuestFrame f(0x30u);
    w114::save(f,0x0u,16u);
    w114::save(f,0x8u,17u);
    w114::save(f,0x10u,18u);
    w114::save(f,0x18u,19u);
    w114::save(f,0x20u,20u);
    w114::save(f,0x28u,31u);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t interfaceSlot=0x2d4810u, managerSlot=0x2d481cu, callbackSlot=0x2b6640u;
    constexpr uint32_t sceneOffset=0x144u, resource=0x1fee58u, armWord=0x295a10u, interfaceSize=0x84u, managerSize=0x48u, managerIndex=10u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t interfaceSlot=0x2f0e64u, managerSlot=0x2f0e60u, callbackSlot=0x2d2b40u;
    constexpr uint32_t sceneOffset=0x1814u, resource=0x2284f8u, armWord=0x2b1ec8u, interfaceSize=0x88u, managerSize=0x48u, managerIndex=10u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t interfaceSlot=0x2d6310u, managerSlot=0x2d631cu, callbackSlot=0x2b8140u;
    constexpr uint32_t sceneOffset=0x14cu, resource=0x200900u, armWord=0x297520u, interfaceSize=0x84u, managerSize=0x48u, managerIndex=10u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t interfaceSlot=0x2feff4u, managerSlot=0x2feff0u, callbackSlot=0x2e0bc0u;
    constexpr uint32_t sceneOffset=0x1b4cu, resource=0x2250f8u, armWord=0x2bff10u, interfaceSize=0x88u, managerSize=0x4cu, managerIndex=11u;
#else
    constexpr uint32_t interfaceSlot=0x2f1f24u, managerSlot=0x2f1f20u, callbackSlot=0x2d3bc0u;
    constexpr uint32_t sceneOffset=0x1818u, resource=0x219568u, armWord=0x2b2f48u, interfaceSize=0x88u, managerSize=0x48u, managerIndex=10u;
#endif
    auto interface343=[&]() {
        uint32_t p=load<uint32_t>(interfaceSlot);
        if(!p) {
            p=C00059(interfaceSize).addr;
            Game_InitObject2D6308(gptr<void>(p));
            store<uint32_t>(interfaceSlot,p);
        }
        return gptr<void>(p);
    };
    auto manager343=[&]() {
        uint32_t p=load<uint32_t>(managerSlot);
        if(!p) {
            p=C00059(managerSize).addr;
            AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(p));
            store<uint32_t>(managerSlot,p);
        }
        return gptr<void>(p);
    };
    if(mode==3) {
        const uint32_t flags=load<uint32_t>(self.addr+0x48u);
        if(!(flags&1u)) {
            store<uint32_t>(self.addr+0x48u,flags|1u);
            Game_SetFlag8AndRefresh_C03964(interface343(),1u);
        }
        return;
    }
    if(mode!=5) return;
    if(Game_GetBit2OfWord6C(object)) {
        const uint32_t flags=load<uint32_t>(self.addr+0x48u);
        if(flags&1u) {
            store<uint32_t>(self.addr+0x48u,flags&~1u);
            Game_SetFlag8AndRefresh_C03964(interface343(),0u);
        }
        return;
    }
    const int32_t state=Game_GetWord_C01522(object);
    if(state==1) {
        const uint32_t handles=handlesTable343();
        const uint32_t target=HandleTable_GetValue(gptr<void>(handles),load<uint32_t>(self.addr+0x9cu));
        const uint32_t child=load<uint32_t>(scene343()+0x1cu);
        (void)Game_ArmListEntry_C04172(gptr<void>(target),9999u,child+sceneOffset,0x4f30u,armWord,self.addr);
        return;
    }
    if(state==3) {
        const uint32_t handles=handlesTable343();
        const uint32_t key=Game_GetTableWord4OrDefault(manager343(),managerIndex);
        const uint32_t target=HandleTable_GetValue(gptr<void>(handles),key);
        Game_SetWordPair1FC(gptr<void>(target),resource,self.addr);
#if GA2_DISC_IS(EIGOU_2)
        const uint32_t child=load<uint32_t>(scene343()+0x1cu);
        if(!load<uint32_t>(child+8u)) {
            const uint32_t h=HandleTable_GetValue(gptr<void>(handlesTable343()),
                Game_GetTableWord4OrDefault(manager343(),managerIndex));
            Game_BeginCgSlotChange_C01530(gptr<void>(h),28,1,0u);
            return;
        }
        const uint32_t h=HandleTable_GetValue(gptr<void>(handlesTable343()),
            Game_GetTableWord4OrDefault(manager343(),managerIndex));
        Game_BeginCgSlotChange_C01530(gptr<void>(h),47,1,0u);
#else
        const uint32_t h=HandleTable_GetValue(gptr<void>(handlesTable343()),
            Game_GetTableWord4OrDefault(manager343(),managerIndex));
        Game_BeginCgSlotChange_C01530(gptr<void>(h),28,1,0u);
#endif
        return;
    }
    if(state!=0 && state!=2) return;
    store<uint32_t>(self.addr+0xa0u,state==0?2u:1u);
    const uint32_t owner=load<uint32_t>(load<uint32_t>(callbackSlot));
    const uint32_t table=load<uint32_t>(owner+0x34u)+0x20u;
    const uint32_t target=owner+static_cast<int32_t>(load<int16_t>(table));
    (void)::ga2::call<uint64_t(gptr<void>,uint32_t,uint64_t,gptr<void>)>(
        load<uint32_t>(table+4u),gptr<void>(target),state==0?9u:5u,state==0?1u:0u,gptr<void>(owner));
}
GA2_END_DISC_NS
