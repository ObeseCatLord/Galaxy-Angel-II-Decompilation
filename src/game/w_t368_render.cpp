// Update the rambling scene's records and the associated group references.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t handlesSlot368[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t interfaceSlot368[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
constexpr uint32_t rambleSlot368[]{0x2d4810,0x2f0e64,0x2d6310,0x2feff4,0x2f1f24};
constexpr uint32_t sceneSlot368[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t vtable368[]{0x2d6308,0x2f2b20,0x2d7e50,0x300d60,0x2f3be0};
constexpr uint32_t initialWord368[]{0x7eb988,0x5094a8,0x7ed618,0x517d38,0x50a928};
constexpr uint32_t template368[]{0x2e5da8,0x3034f0,0x2e7a48,0x311d30,0x304970};
constexpr uint32_t cameraSlot368[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
constexpr uint32_t scale368[]{0x2cdb3c,0x2ea16c,0x2cf65c,0x2f826c,0x2eb21c};
constexpr bool familyA368=GA2_FAMILY_IS(A);
int64_t signedRender368(uint32_t n) { return static_cast<int32_t>(n); }
uint32_t handlesRender368() {
    const uint32_t slot=handlesSlot368[GA2_DISC];
    uint32_t table=load<uint32_t>(slot);
    if(!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(slot,table);
    }
    return table;
}
uint32_t rambleRender368() {
    const uint32_t slot=rambleSlot368[GA2_DISC];
    uint32_t object=load<uint32_t>(slot);
    if(!object) {
        object=C00059(familyA368?0x84:0x88).addr;
        store<uint32_t>(object,vtable368[GA2_DISC]);
        store<uint32_t>(object+4,0);
        for(uint32_t off=0x10;off<=0x20;off+=4) store<uint32_t>(object+off,0);
        store<uint32_t>(object+0x24,load<uint32_t>(initialWord368[GA2_DISC]));
        for(uint32_t off=0x28;off<=0x64;off+=4) store<uint32_t>(object+off,0);
        store<uint32_t>(object+0x68,0);
        store<uint32_t>(object+0x74,0xffffffffu);
        for(uint32_t off=0x78;off<=(familyA368?0x80u:0x84u);off+=4) store<uint32_t>(object+off,0);
        store<uint32_t>(slot,object);
    }
    return object;
}
uint32_t interfaceNode368(uint32_t slot) {
    const uint32_t table=handlesRender368();
    // The interface is created before resolving its entry.
    uint32_t iface=load<uint32_t>(interfaceSlot368[GA2_DISC]);
    if(!iface) {
        iface=C00059(GA2_DISC_IS(EIGOU_1)?0x4c:0x48).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(iface));
        store<uint32_t>(interfaceSlot368[GA2_DISC],iface);
    }
    return HandleTable_GetValue(gptr<void>(table),Game_GetTableWord4OrDefault(gptr<void>(iface),slot));
}
uint32_t sceneRender368() {
    const uint32_t slot=sceneSlot368[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1c))).addr;
}
struct SavedFloats368 {
    uint32_t sp,offset;
    ~SavedFloats368() {
        for(unsigned i=0;i<3;++i)
            ::ga2::g_env.ctx->f[20+i]=std::bit_cast<float>(load<uint32_t>(sp+offset+8*i));
    }
};
}

// orig zettai 0x1f7040, mugen-1 0x210530, mugen-2 0x1f8af8, eigou-1 0x21cb58, eigou-2 0x211290; cluster C03940
// Update the selected scene records, their transforms and group modes.
void C03940(gptr<void> self,int64_t selection,int64_t apply) {
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x1f0);
#else
    ::ga2::GuestFrame frame(0x280);
#endif
    const uint32_t sp=frame.addr(), p=self.addr;
    const uint32_t save=familyA368?0x180:0x210;
    for(unsigned i=0;i<8;++i) w114::save(frame,save+8*i,16+i);
    w114::save(frame,save+0x40,30);
    w114::save(frame,save+0x48,31);
    const uint32_t fs=familyA368?0x1d0:0x260;
    for(unsigned i=0;i<3;++i) store<uint32_t>(sp+fs+8*i,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20+i]));
    SavedFloats368 saved{sp,fs};
    const uint32_t templateSize=familyA368?0x30:0x80;
    for(uint32_t off=0;off<templateSize;off+=4)
        store<uint32_t>(sp+off,load<uint32_t>(template368[GA2_DISC]+off));
    if(!familyA368) {
        (void)Libc_memset(gptr<void>(sp+0x80),0,0x40);
        store<uint32_t>(sp+0x98,3);
        store<uint32_t>(p+0x7c,static_cast<uint32_t>(selection)+1);
    }
    store<uint32_t>(p+0x78,static_cast<uint32_t>(selection));
    const uint32_t listOffset=familyA368?0x7c:0x80;
    if(apply!=0) {
        const uint32_t list=load<uint32_t>(p+listOffset);
        const uint32_t flags=list+(familyA368?0x1c:0x20);
        if(!load<uint32_t>(flags) && !load<uint32_t>(flags+4)) {
            const uint32_t node=interfaceNode368(8);
            Game_SetSlotPage_C04159(gptr<void>(node),selection,signedRender368(load<uint32_t>(list)));
        }
    }
    for(int32_t i=0;i<load<int32_t>(p+0x68);++i) {
        const uint32_t table=handlesRender368();
        const uint32_t node=HandleTable_GetValue(gptr<void>(table),load<uint32_t>(p+0x28+4u*static_cast<uint32_t>(i)));
        Game_C04120(gptr<void>(node),0);
    }
    const uint32_t ramble=rambleRender368(), groups=load<uint32_t>(ramble+0x14);
    Game_ClearEntryFlags_C03893(gptr<void>(groups));
    const uint32_t records=sp+(familyA368?0x30:0xc0);
    const int32_t n=static_cast<int32_t>(C04111(gptr<void>(load<uint32_t>(p+listOffset)),selection,gptr<void>(records),0x40));
    const int32_t limit=n;
    for(int32_t r=0;r<limit;++r) {
        const uint32_t record=load<uint32_t>(records+4u*static_cast<uint32_t>(r));
        Game_UpdateRecordFlags_C03894(gptr<void>(groups),signedRender368(load<uint32_t>(record+0xc)),record);
        if(!(load<uint32_t>(record)&1)) continue;
        for(int32_t i=0;i<load<int32_t>(record+0x10);++i) {
            const uint32_t entry=record+0x14+12u*static_cast<uint32_t>(i);
            if(load<int16_t>(entry)<0) continue;
            const uint32_t node=Game_FindHandleObjectByWord74_C03967(self,load<int16_t>(entry)).addr;
            if(!familyA368 && !node) continue;
            if(Game_GetBitZeroAt70_C04121(gptr<void>(node))) continue;
            const uint32_t quad=sp+(familyA368?0x130:0x1c0);
            const int32_t index=Game_FindEntryWord14_C03901(gptr<void>(groups),signedRender368(load<uint32_t>(record+0xc)));
            if(index>=0 && Game_GetRecordQuadAndSegment_C03906(gptr<void>(groups),index,gptr<void>(quad))) {
                const int32_t count=load<int32_t>(record+0x10);
                float angle,scale;
                if(familyA368) {
                    angle=load<float>(sp+8u*static_cast<uint32_t>(count))+
                        ::ga2::fdivS((static_cast<float>(i)*std::bit_cast<float>(uint32_t(0x40490fda)))*2.f,static_cast<float>(count));
                    scale=load<float>(sp+8u*static_cast<uint32_t>(count)+4)*load<float>(scale368[GA2_DISC]);
                } else {
                    const int32_t start=load<int32_t>(sp+0x80+4u*static_cast<uint32_t>(count));
                    const int32_t rem=static_cast<int32_t>(static_cast<uint32_t>(i)+static_cast<uint32_t>(start))%count;
                    angle=load<float>(sp+8u*static_cast<uint32_t>(count))+
                        ::ga2::fdivS((static_cast<float>(rem)*std::bit_cast<float>(uint32_t(0x40490fda)))*2.f,static_cast<float>(count));
                    scale=load<float>(sp+8u*static_cast<uint32_t>(count)+4)*load<float>(scale368[GA2_DISC]);
                }
                const float cosine=Axl_Cos(angle);
                const float sine=Axl_Sin(angle);
                store<float>(quad,load<float>(quad)+scale*cosine);
                store<float>(quad+8,load<float>(quad+8)+scale*sine);
                for(uint32_t k=0;k<0x20;k+=4) store<uint32_t>(node+0x50+k,load<uint32_t>(quad+k));
            }
            Game_C04120(gptr<void>(node),1);
            const uint32_t pair=(load<uint32_t>(record)&2)?entry+4:entry+8;
            Game_StoreModeAndIndex_C04124(gptr<void>(node),static_cast<uint64_t>(static_cast<int64_t>(load<int16_t>(pair))),
                static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(pair+2))));
            const uint32_t value=static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry+2)));
#if GA2_DISC_IS(EIGOU_1)
            uint32_t set=value;
            if(load<int16_t>(entry)==2 && !value) {
                const uint32_t target=sceneRender368();
                set=Game_GetIndexedWord(gptr<void>(target),0)==1?1u:0u;
            }
            Game_SetWord_C04123(gptr<void>(node),set);
#else
            Game_SetWord_C04123(gptr<void>(node),value);
#endif
        }
    }
    const uint32_t panel=interfaceNode368(6);
    const uint32_t target=sceneRender368();
    for(int32_t i=0;i<load<int32_t>(p+0x68);++i) {
        const uint32_t handle=load<uint32_t>(load<uint32_t>(p+listOffset)+8+4u*static_cast<uint32_t>(i));
        const int32_t size=static_cast<int32_t>(Game_GetIndexedWord(gptr<void>(target),static_cast<int32_t>(handle-1)));
#if GA2_FAMILY_IS(A)
        const uint32_t value=Game_GetIndexedWord(gptr<void>(target),static_cast<int32_t>(handle+4));
#endif
            const int32_t level=size<=0 || size>=4 ? 2 : 0;
        if(familyA368) {
#if GA2_FAMILY_IS(A)
            const int32_t threshold=Game_FindThresholdIndex5(static_cast<int32_t>(value));
            Game_SetGroupReferenceLevel_C06779(gptr<void>(panel),handle,level);
            Game_SetGroupMode_C06780(gptr<void>(panel),handle,threshold);
#endif
        } else {
#if !GA2_FAMILY_IS(A)
            Game_SetGroupValue_C01490(gptr<void>(panel),handle,size<=0?2:size<4?0:1);
            Game_SetGroupReferenceLevel_C01491(gptr<void>(panel),handle,size+(size<3?1:0));
            const uint32_t node=Game_FindHandleObjectByWord74_C03967(self,handle).addr;
            const uint32_t bit=Game_GetBitZeroAt70_C04121(gptr<void>(node));
            Game_SetGroupBitByKey_C01489(gptr<void>(panel),signedRender368(handle),bit);
#endif
        }
    }
    const uint32_t quad=sp+(familyA368?0x150:0x1e0);
    const uint32_t key=Game_GetIndexedWord(gptr<void>(target),familyA368?0x18:0x1c);
    const int32_t index=Game_FindEntryWord14_C03901(gptr<void>(groups),signedRender368(key));
    const uint32_t node=Game_GetRaHandleValue_C03966(self);
    if(index>=0 && Game_GetRecordQuadAndSegment_C03906(gptr<void>(groups),index,gptr<void>(quad))) {
        for(uint32_t k=0;k<0x20;k+=4) store<uint32_t>(node+0x50+k,load<uint32_t>(quad+k));
    } else {
        (void)Game_ResetVecAndFindBit_C03854(gptr<void>(node));
    }
    const uint32_t camera=load<uint32_t>(load<uint32_t>(load<uint32_t>(cameraSlot368[GA2_DISC])+0xc));
    Game_InitializeFloatQuad_C03873(gptr<void>(camera));
    Game_FollowRaHandleNodeSnap_C03877(gptr<void>(camera));
}
GA2_END_DISC_NS
