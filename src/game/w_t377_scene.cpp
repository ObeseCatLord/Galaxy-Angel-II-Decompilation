// Scene resource construction and interface selection.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
uint64_t guestAddress377(uint32_t address) {
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(address)));
}
constexpr uint32_t scene377[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t game377[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t settings377[]{0x8b4c,0x9d9c,0x8b54,0xaeb0,0x9da0};
constexpr uint32_t counter377[]{0x2bceb8,0x2d93b8,0x2be9b8,0x2e7438,0x2da460};
constexpr uint32_t vtable377[]{0x2d4e90,0x2f1588,0x2d69d8,0x2ff718,0x2f2648};
constexpr uint32_t desc24377[]{0x2d4ed0,0x2f15c8,0x2d6a18,0x2ff758,0x2f2688};
constexpr uint32_t desc2c377[]{0x2d4eb8,0x2f15b0,0x2d6a00,0x2ff740,0x2f2670};
constexpr uint32_t handler377[]{0x1bb390,0x1bced8,0x1bce30,0x1c2a00,0x1bda70};
constexpr uint32_t callback377[]{0x1bb9b0,0x1bd4f8,0x1bd450,0x1c3020,0x1be090};
constexpr uint32_t format377[]{0x2e3d18,0x300d68,0x2e59b8,0x30f308,0x302198};
constexpr uint32_t indexFormat377[]{0x2e3d20,0x300d70,0x2e59c0,0x30f310,0x3021a0};
constexpr uint32_t reset377[]{0,0x2e9af0,0,0x2f7ba0,0x2eaba0};
}

namespace {
constexpr uint32_t handleSlot377[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t interfaceSlot377[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
constexpr uint32_t wordSlot377[]{0x7eb988,0x5094a8,0x7ed618,0x517d38,0x50a928};
constexpr uint32_t bgmSlot377[]{0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
constexpr uint32_t volume377[]{0x2cdb40,0x2ea170,0x2cf660,0x2f8270,0x2eb220};
uint32_t sceneHandles377() {
    const uint32_t slot=handleSlot377[GA2_DISC];
    uint32_t table=load<uint32_t>(slot);
    if(!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(slot,table);
    }
    return table;
}
}

// orig zettai 0x1f6110, mugen-1 0x20f5f0, mugen-2 0x1f7bc8, eigou-1 0x21bc18, eigou-2 0x210350; cluster C03932
uint32_t C03932(gptr<void> self,int64_t advance) {
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,31);
    const uint32_t p=self.addr;
    if(!Game_GetBit0OfWord4(self)) return 1;
    const uint32_t flags=load<uint32_t>(p+4);
    const bool reapply=(flags&0x100)!=0;
    if(reapply) store<uint32_t>(p+4,flags&~0x100u);
    if(Game_GetBit2OfWord4(self)) return 0;
    constexpr uint32_t listOffset=GA2_FAMILY_IS(A)?0x7c:0x80;
    if(advance) {
        if(!reapply) Game_ClearSceneMaterialWords_C03961();
        const uint32_t selection=load<uint32_t>(p+0x78);
        const uint32_t list=load<uint32_t>(p+listOffset);
        const bool same=!reapply && selection==load<uint32_t>(list);
        if(same && !load<uint32_t>(list+(GA2_FAMILY_IS(A)?0x20:0x24))) return 0;
        uint32_t next=selection;
        if(GA2_FAMILY_IS(A)) {
            if(!reapply && !same) ++next;
        } else {
            // On a changed list the existing selection at +0x7c is passed through.
            if(!reapply && !same) next=load<uint32_t>(p+0x7c);
            else store<uint32_t>(p+0x7c,next);
        }
        C03940(self,static_cast<int32_t>(next),0);
    }
    const uint32_t handle=Game_GetRaHandleValue_C03966(self);
    Game_StoreWord88_C03862(gptr<void>(handle),load<uint32_t>(wordSlot377[GA2_DISC]));
    Game_SetRaHandleIndexedBitsAndVisible_C03959(self,0);
    Game_ClearSlotObjects_C03924(gptr<void>(load<uint32_t>(p+0x10)));
    uint32_t list=load<uint32_t>(p+listOffset);
    if(advance && !load<uint32_t>(list+0x1c+(GA2_FAMILY_IS(A)?0:4)) &&
                  !load<uint32_t>(list+0x20+(GA2_FAMILY_IS(A)?0:4))) {
        const uint32_t table=sceneHandles377();
        const uint32_t slot=interfaceSlot377[GA2_DISC];
        uint32_t manager=load<uint32_t>(slot);
        if(!manager) {
            manager=C00059(GA2_DISC_IS(EIGOU_1)?0x4c:0x48).addr;
            AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
            store<uint32_t>(slot,manager);
        }
        const uint32_t node=HandleTable_GetValue(gptr<void>(table),
            Game_GetTableWord4OrDefault(gptr<void>(manager),8));
        if(reapply) Game_ReapplySlotPage_C04161(gptr<void>(node));
        else Game_NextSlotPage_C04160(gptr<void>(node));
        list=load<uint32_t>(p+listOffset);
    }
    const int32_t bg=load<int32_t>(list+(GA2_FAMILY_IS(A)?0x2c:0x30));
    if(bg>=0) {
        const uint32_t volume=static_cast<uint32_t>(::ga2::cvtWS(
            load<float>(volume377[GA2_DISC])*std::bit_cast<float>(uint32_t(0x467ffc00))));
#if GA2_DISC_IS(ZETTAI)
        (void)Game_SwitchBgmEntry_C06701(gptr<void>(load<uint32_t>(bgmSlot377[GA2_DISC])),bg,volume,volume,1,0.5f,0.f);
#else
        (void)Game_SwitchBgmEntry_C00696(gptr<void>(load<uint32_t>(bgmSlot377[GA2_DISC])),bg,volume,volume,1,0.5f,0.f);
#endif
    }
    store<uint32_t>(p+4,load<uint32_t>(p+4)&~0x21u);
    Game_SetRaNodeAndInterfaceFlags_C03941(self);
    Game_UpdateCgDisplayFromFlags_C03936(self);
    return 1;
}

// orig zettai 0x1bb528, mugen-1 0x1bcff0, mugen-2 0x1bcfc8, eigou-1 0x1c2b18, eigou-2 0x1bdb88; cluster C02766
gptr<void> C02766() {
    ::ga2::GuestFrame frame(0x130);
    w114::save(frame,0x100,16); w114::save(frame,0x108,17);
    w114::save(frame,0x110,18); w114::save(frame,0x118,19);
    w114::save(frame,0x120,20);
    w114::save(frame,0x128,31);
    const uint32_t object=C00059(0x160).addr;
    (void)Common_ConstructObjBase_C01461(gptr<void>(object),0x8c,handler377[GA2_DISC],0);
    const uint32_t counter=counter377[GA2_DISC];
    store<uint32_t>(object+8,vtable377[GA2_DISC]);
    store<uint32_t>(object+0x2c,desc2c377[GA2_DISC]);
    store<uint32_t>(object+0x24,desc24377[GA2_DISC]);
    store<uint32_t>(counter,load<uint32_t>(counter)+1);
    store<uint32_t>(object+0x50,callback377[GA2_DISC]);
    bool loadResources=load<uint32_t>(load<uint32_t>(game377[GA2_DISC])+
        (GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_2)?0xa88:GA2_DISC_IS(EIGOU_1)?0xb94:0x5fc))!=0;
    if(!loadResources) {
        const uint32_t slot=scene377[GA2_DISC];
        uint32_t scene=load<uint32_t>(slot);
        if(!scene) {
            scene=C00059(0x20).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(slot,scene);
        }
        const uint32_t setting=load<uint32_t>(load<uint32_t>(scene+0x1c)+settings377[GA2_DISC]);
        loadResources=setting!=0 && (GA2_FAMILY_IS(A)||setting!=3);
    }
    if(loadResources) {
        const uint32_t base=frame.addr(), path=base+0x80;
        (void)Libc_snprintf(gptr<void>(base),0x80,gptr<const char>(format377[GA2_DISC]),
            0,0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        for(uint32_t i=0;i<10;++i) {
            (void)Libc_snprintf(gptr<void>(path),0x80,gptr<const char>(indexFormat377[GA2_DISC]),
                i+20,0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            const auto resource=C00191(gptr<const char>(path),guestAddress377(base));
            store<uint32_t>(object+0x84+4*i,resource.addr);
        }
    } else {
        for(uint32_t i=0;i<10;++i) store<uint32_t>(object+0x84+4*i,0);
    }
    if(!GA2_FAMILY_IS(A)) store<uint32_t>(reset377[GA2_DISC],0);
    return gptr<void>(object);
}

// orig zettai 0x19f3e8, mugen-1 0x1ad138, mugen-2 0x1a0e88, eigou-1 0x1b2bb8, eigou-2 0x1adcc0; cluster C02535
void C02535(gptr<void> self,gptr<uint32_t> paths,int64_t count) {
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,31);
    store<uint32_t>(self.addr+0x180,static_cast<uint32_t>(count));
    for(int64_t i=0;i<count;++i) {
        const auto path=gptr<const char>(load<uint32_t>(paths.addr+4*static_cast<uint32_t>(i)));
        store<uint32_t>(self.addr+0x174+4*static_cast<uint32_t>(i),C00191(path,0).addr);
    }
}

// orig zettai 0x1d5a00, mugen-1 0x1edc40, mugen-2 0x1d74a8, eigou-1 0x1f7cf0, eigou-2 0x1ee820; cluster C03384
void C03384(gptr<void> self,uint64_t enabled) {
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,31);
    const uint32_t flags=load<uint32_t>(self.addr+0x48);
    store<uint32_t>(self.addr+0x48,enabled?(flags|4u):(flags&~4u));
    Game_UpdateInterfaceCg_C03371(self);
}
GA2_END_DISC_NS
