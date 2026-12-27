// Scene event dispatch and selection.
#include "ga2gen.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t sceneSlots347[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
uint32_t scene347() {
    const uint32_t slot=sceneSlots347[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return load<uint32_t>(scene+0x1c);
}
}

// orig zettai 0x1e1258, mugen-1 0x1f9838, mugen-2 0x1e2d00, eigou-1 0x203fc8, eigou-2 0x1fa418; cluster C03616
// Resolve the interface entry's handle and dispatch the event.
void Game_DispatchInterfaceEvent_C03616(gptr<void> unused,uint64_t category,int32_t index,uint64_t user) {
    (void)unused;
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0x0,16);
    w114::save(frame,0x8,17);
    w114::save(frame,0x10,18);
    w114::save(frame,0x18,19);
    w114::save(frame,0x20,20);
    w114::save(frame,0x28,21);
    w114::save(frame,0x30,31);
    constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t managers[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
    uint32_t table=load<uint32_t>(handles[GA2_DISC]);
    if(!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(handles[GA2_DISC],table);
    }
    uint32_t manager=load<uint32_t>(managers[GA2_DISC]);
    if(!manager) {
        manager=C00059(GA2_DISC_IS(EIGOU_1)?0x4c:0x48).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
        store<uint32_t>(managers[GA2_DISC],manager);
    }
    const uint32_t handle=Game_GetTableWord4OrDefault(gptr<void>(manager),2);
    const auto object=gptr<void>(HandleTable_GetValue(gptr<void>(table),handle));
#if GA2_FAMILY_IS(A)
    C07209(object,category,index,user);
#else
    Game_SetEventResource_C03578(object,static_cast<uint32_t>(category),static_cast<uint32_t>(index),user);
#endif
}

// orig zettai 0x13b5f8, mugen-1 0x13c398, mugen-2 0x13c058, eigou-1 0x13c500, eigou-2 0x13d278; cluster C01010
// Collect eligible words and choose one using the global random state.
uint32_t Game_SelectSceneWord_C01010(gptr<void> self) {
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0x0,16);
    w114::save(frame,0x8,17);
    w114::save(frame,0x10,18);
    w114::save(frame,0x18,19);
    w114::save(frame,0x20,31);
    // The scene flags follow a disc-specific prefix in the save data.
    constexpr uint32_t prefix=GA2_DISC_IS(ZETTAI)?0u:GA2_DISC_IS(EIGOU_2)?12u:8u;
    const uint32_t scene=scene347()+prefix;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t countOff=0x8c, listOff=0x90;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t countOff=0xb0, listOff=0xb4;
#else
    constexpr uint32_t countOff=0xc8, listOff=0xcc;
#endif
    const uint32_t bytes=static_cast<uint32_t>(load<int32_t>(self.addr+countOff))<<2;
    const uint32_t output=C00061(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(bytes)))).addr;
    int32_t accepted=0;
    for(int32_t i=0;i<load<int32_t>(self.addr+countOff);++i) {
        const uint32_t row=load<uint32_t>(self.addr+listOff)+static_cast<uint32_t>(i)*12;
        const uint32_t value=load<uint32_t>(row);
        const uint32_t selector=load<uint32_t>(row+4);
        const int32_t type=load<int32_t>(row+8);
        int32_t include=1;
        if(type==1 || type==2) {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t limit=5, firstMask=0x80;
#else
            constexpr uint32_t limit=6, firstMask=0x100;
#endif
            const uint32_t n=selector-1;
            #if GA2_FAMILY_IS(A)
            include=n>=limit || (load<uint32_t>(scene+4)&((type==1?firstMask:1u)<<(n&31)))!=0;
#else
            include=n<limit && (load<uint32_t>(scene+4)&((type==1?firstMask:1u)<<(n&31)))!=0;
#endif
        }
#if !GA2_FAMILY_IS(A)
        else if(type==3 || type==4) {
            constexpr uint32_t mask=GA2_DISC_IS(EIGOU_1)?0x3f:0x1f;
            const uint32_t bits=load<uint32_t>(scene+4)&mask;
            include=type==3 ? bits!=0 : bits==mask;
        }
#endif
        if(include) {
            store<uint32_t>(output+static_cast<uint32_t>(accepted)*4,value);
            ++accepted;
        }
    }
    uint32_t result=0xffffffffu;
    if(accepted>0) {
        const int32_t random=static_cast<int32_t>(Axl_NextRandomFromGlobalState());
        const int32_t selected=random%accepted;
        result=load<uint32_t>(output+static_cast<uint32_t>(selected)*4);
    }
    if(output) (void)C00062(gptr<void>(output));
    return result;
}

// orig zettai 0x1f7ba8, mugen-1 0x211148, mugen-2 0x1f9650, eigou-1 0x21d7e0, eigou-2 0x211ea8; cluster C03943
// Select a matching entry and apply its flags and material.
uint32_t Game_ApplySceneEntry_C03943(gptr<void> self,int64_t key) {
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0x0,16);
    w114::save(frame,0x8,17);
    w114::save(frame,0x10,18);
    w114::save(frame,0x18,19);
    w114::save(frame,0x20,20);
    w114::save(frame,0x28,21);
    w114::save(frame,0x30,22);
    w114::save(frame,0x38,23);
    w114::save(frame,0x40,31);
    if(key<0) return 0;
    constexpr uint32_t handleSlots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t sceneStates[]{0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
    constexpr uint32_t modes[]{0x2d4810,0x2f0e64,0x2d6310,0x2feff4,0x2f1f24};
    constexpr uint32_t vtables[]{0x2d6308,0x2f2b20,0x2d7e50,0x300d60,0x2f3be0};
    constexpr uint32_t initialWords[]{0x7eb988,0x5094a8,0x7ed618,0x517d38,0x50a928};
    const uint32_t handleTable=load<uint32_t>(handleSlots[GA2_DISC]);
    const auto node=gptr<void>(load<uint32_t>(load<uint32_t>(handleTable+0xc)));
    if(!Game_RaHandleNodeNearFloat_C03867(node)) return 0;
    const uint32_t sceneState=load<uint32_t>(sceneStates[GA2_DISC]);
    if(load<uint32_t>(sceneState+0x54)) return 0;
    const uint32_t slot=modes[GA2_DISC];
    uint32_t mode=load<uint32_t>(slot);
    if(!mode) {
        mode=C00059(GA2_FAMILY_IS(A)?0x84:0x88).addr;
        store<uint32_t>(mode+4,0);
        store<uint32_t>(mode,vtables[GA2_DISC]);
        for(uint32_t off=0x10;off<=0x20;off+=4) store<uint32_t>(mode+off,0);
        store<uint32_t>(mode+0x24,load<uint32_t>(initialWords[GA2_DISC]));
        for(uint32_t off=0x28;off<0x68;off+=4) store<uint32_t>(mode+off,0);
        store<uint32_t>(mode+0x68,0);
        store<uint32_t>(mode+0x74,0xffffffffu);
        for(uint32_t off=0x78;off<=0x80;off+=4) store<uint32_t>(mode+off,0);
#if !GA2_FAMILY_IS(A)
        store<uint32_t>(mode+0x84,0);
#endif
        store<uint32_t>(slot,mode);
    }
    const int32_t found=Game_FindEntryWord54_C03908(gptr<void>(load<uint32_t>(mode+0x14)),key);
    if(!found) return 0;
    const auto scene=Game_AddressOf5C54(gptr<void>(scene347()));
    const uint32_t entry=static_cast<uint32_t>(found);
    const uint32_t flags=load<uint32_t>(entry);
    uint32_t material=0, action=0, enable=0xffffffffu;
    if(flags&1) {
        if(flags&2) {
            material=entry+(GA2_FAMILY_IS(A)?0x54:0x60); action=1;
            enable=load<uint32_t>(entry+(GA2_FAMILY_IS(A)?0x7c:0x88));
        } else if(flags&4) { material=entry+(GA2_FAMILY_IS(A)?0x84:0x90); action=2; }
    } else if(flags&8) {
        material=entry+(GA2_FAMILY_IS(A)?0xac:GA2_DISC_IS(EIGOU_1)?0xbc:0xb8); action=1;
        enable=load<uint32_t>(entry+(GA2_FAMILY_IS(A)?0xd4:GA2_DISC_IS(EIGOU_1)?0xe4:0xe0));
    }
    if(!material) return 0;
    Game_SetSceneHandleWords_C03944(self,static_cast<int32_t>(key));
    if(static_cast<int32_t>(enable)>=0) Game_C01610(scene,enable,1);
    if(action==1) Game_SetFlagsAndPlay_C03970(self,material);
    else {
        store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)|2u);
        Game_SetRaNodeAndInterfaceFlags_C03941(self);
        Game_UpdateCgDisplayFromFlags_C03936(self);
        (void)Game_SetMaterialName_C04057(gptr<void>(sceneState),action,0,material);
    }
    return 1;
}
// orig zettai 0x2071f8, mugen-1 0x2209a0, mugen-2 0x208ca8, eigou-1 0x22d6a0, eigou-2 0x221a10; cluster C04208
// Reset and load the staff roll configuration, or process its pending requests.
void Game_ConfigureStaffRoll_C04208(gptr<void> self,int64_t mode) {
    ::ga2::GuestFrame frame(0x60);
    w114::save(frame,0x30,16); w114::save(frame,0x38,17);
    w114::save(frame,0x40,18); w114::save(frame,0x48,19);
    w114::save(frame,0x50,31);
    auto &float20=::ga2::g_env.ctx->f[20];
    const float saved20=float20;
    store<float>(frame.addr()+0x58,saved20);
    if(mode==1) { Game_ProcessStaffRollRequests_C04205(self); return; }
    if(mode!=0) return;
    uint32_t roll=load<uint32_t>(self.addr+0x54);
    if(roll) {
        Game_DestroyNestedVector_C04191(gptr<void>(roll),3);
        store<uint32_t>(self.addr+0x54,0);
    }
    for(uint32_t offset:{0x74u,0x90u}) {
        const uint32_t node=load<uint32_t>(self.addr+offset);
        if(node) {
            Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(node))));
            store<uint32_t>(self.addr+offset,0);
        }
    }
    constexpr uint32_t paths[]{0x2e6878,0x304008,0x2e8518,0x312870,0x305498};
    constexpr uint32_t databases[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
    const uint32_t path=paths[GA2_DISC];
    (void)C00225(gptr<uint32_t>(frame.addr()),gptr<const char>(path),gptr<void>(0),1,0);
    const gptr<void> local(frame.addr()+0x10);
    const gptr<CIdxRead> reader(local.addr);
    CIdxRead_CIdxRead(local);
    const uint32_t slot=databases[GA2_DISC];
    uint32_t database=load<uint32_t>(slot);
    if(!database) {
        database=C00059(0x154).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(database));
        store<uint32_t>(slot,database);
    }
    const gptr<CIdxRead> index(Game_GetWord150(gptr<void>(database)));
    float20=0.f;
    (void)CIdxRead_OpenSection(index,gptr<const char>(path+8));
    const auto file=CIdxRead_GetStrPtrFromIdx(index,0,gptr<const char>(0));
    CIdxRead_CloseSection(index);
    (void)C00234(local,file,0);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(path+0x18));
    const float count=static_cast<float>(CIdxRead_GetIntFromKey(reader,gptr<const char>(path+0x20),0));
    constexpr uint32_t shift=GA2_FAMILY_IS(A)?0u:0x10u;
    for(uint32_t off:{0xa0u,0xa8u}) store<float>(self.addr+off+shift,count);
    constexpr uint32_t firstKeys[]{0x30,0x38,0x40};
    for(unsigned i=0;i<3;++i) {
        const float value=CIdxRead_GetFloatFromKey_C00267(reader,gptr<const char>(path+firstKeys[i]),0.f);
        store<float>(self.addr+0xb0+shift+4*i,value);
    }
    uint32_t color=0;
    for(unsigned i=0;i<3;++i) {
        const uint32_t channel=static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader,gptr<const char>(path+0x48+8*i),0));
        color|=(channel&255u)<<(8*i);
    }
    store<uint32_t>(self.addr+0xac+shift,color);
    constexpr uint32_t keys[]{0x60,0x70,0x80,0x90,0x98,0xa0,0xb0};
    for(unsigned i=0;i<7;++i) {
        float value=CIdxRead_GetFloatFromKey_C00267(reader,gptr<const char>(path+keys[i]),0.f);
        if(i==1) value*=::ga2::floatFromBits(0x3c8efa34u);
        constexpr uint32_t offsetsA[]{0xbc,0xc0,0xc4,0xc8,0xcc,0xd0,0xd4};
        constexpr uint32_t offsetsOther[]{0xcc,0xd0,0xd4,0xd8,0xdc,0xe0,0xe4};
        store<float>(self.addr+(GA2_FAMILY_IS(A)?offsetsA[i]:offsetsOther[i]),value);
    }
#if GA2_FAMILY_IS(A)
    const auto text=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(path+0xc0),gptr<const char>(0));
#else
    (void)CIdxRead_OpenSection(reader,gptr<const char>(path+0xc0));
    const uint32_t child=scene347();
    const auto table=Game_AddressOf5C54(gptr<void>(child));
    const uint32_t textIndex=Game_GetIndexedWord(table,0x18);
    const auto text=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(textIndex),gptr<const char>(0));
#endif
    CIdxRead_CloseSection(reader);
    roll=C00059(0x50).addr;
    Game_ResetSlotHeader_C04197(gptr<void>(roll));
    store<uint32_t>(self.addr+0x54,roll);
    Game_LoadRollText_C04198(gptr<void>(roll),text);
    CIdxRead_Delete_C00251(local,2);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(frame.addr()),2);
    store<uint32_t>(self.addr+0x60,0);
    store<uint32_t>(self.addr+0x48,1);
    store<uint32_t>(self.addr+0x64,0xffffffffu);
    store<float>(self.addr+(GA2_FAMILY_IS(A)?0x9cu:0xacu),0.f);
    store<float>(self.addr+0x70,0.f);
    float20=saved20;
}
GA2_END_DISC_NS
