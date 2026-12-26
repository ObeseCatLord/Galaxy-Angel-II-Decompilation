#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

// orig zettai 0x1555e8, mugen-1 0x159500, mugen-2 0x155ee0, eigou-1 0x15b4c8, eigou-2 0x15a370; cluster C01417
// CScene_SlgNowLoading vtable slot 1.
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct Data695 {
    uint32_t table, sceneSlot, formatLoading, formatIndex, chara, filename;
    uint32_t map, material, routebar, stageinfo, stageno;
    uint32_t lookupFirst, lookupSecond, variantWord;
};
constexpr Data695 data695[] = {
    {0x2bcf48,0x2d3be8,0x2dea70,0x2dea88,0x2deab0,0x2deac0,0x2dead0,0x2deae0,0x2deaf0,0x2deb00,0x2deb10,0x8b4au,0x8b48u,0},
    {0x2d9448,0x2f01e8,0x2fb5d0,0x2fb5e8,0x2fb610,0x2fb620,0x2fb630,0x2fb640,0x2fb650,0x2fb660,0x2fb670,0x9d96,0x9d94,0x9d9c},
    {0x2bea48,0x2d56e8,0x2e0620,0x2e0638,0x2e0660,0x2e0670,0x2e0680,0x2e0690,0x2e06a0,0x2e06b0,0x2e06c0,0x8b52u,0x8b50u,0},
    {0x2e74e8,0x2fe2e8,0x3099c0,0x3099d8,0x309a00,0x309a10,0x309a20,0x309a30,0x309a40,0x309a50,0x309a60,0xaeaA,0xaea8,0xaeb0},
    {0x2da4f0,0x2f12a8,0x2fc9f0,0x2fca08,0x2fca30,0x2fca40,0x2fca50,0x2fca60,0x2fca70,0x2fca80,0x2fca90,0x9d9a,0x9d98,0x9da0}
};
inline const Data695 &d695() { return data695[GA2_DISC]; }
uint64_t sx695(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
uint32_t scene695() {
    uint32_t scene=load<uint32_t>(d695().sceneSlot);
    if(!scene) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(d695().sceneSlot,scene);
    }
    return scene;
}
}

// The vtable routine initializes and populates the loading scene's index-backed resources.
void C01417(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x250u);
    const uint32_t sp=frame.addr(), obj=self.addr;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    w114::save(frame,0x210u,w114::kS0);
    w114::save(frame,0x218u,w114::kS1);
    w114::save(frame,0x220u,w114::kS2);
    w114::save(frame,0x228u,w114::kS3);
    w114::save(frame,0x230u,w114::kS4);
    w114::save(frame,0x238u,w114::kS5);
    w114::save(frame,0x240u,w114::kRa);
#else
    w114::save(frame,0x220u,w114::kS0);
    w114::save(frame,0x228u,w114::kS1);
    w114::save(frame,0x230u,w114::kS2);
    w114::save(frame,0x238u,w114::kS3);
    w114::save(frame,0x240u,w114::kS4);
    w114::save(frame,0x248u,w114::kRa);
#endif
    const Data695 &d=d695();
    C01043(gptr<void>(0u));

    const uint32_t scene=scene695();
    const uint32_t sceneData=load<uint32_t>(scene+0x1cu);
    store<uint32_t>(obj+0x30u,static_cast<uint32_t>(load<uint16_t>(sceneData+d.lookupFirst)));
    store<uint32_t>(obj+0x34u,static_cast<uint32_t>(load<uint16_t>(sceneData+d.lookupSecond)));
    const auto indexed=Game_AddressOf5C54(gptr<void>(sceneData));
    store<uint32_t>(obj+0x38u,Game_GetIndexedWord(indexed,GA2_FAMILY_IS(A)?0x14:0x18));

    (void)Libc_sprintf_C05663(gptr<char>(sp),gptr<const char>(d.formatLoading),
        sx695(load<uint32_t>(obj+0x30u)),sx695(load<uint32_t>(obj+0x34u)),0,0,0,0,
        0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    (void)C00225(gptr<uint32_t>(sp+0x100u),gptr<const char>(sp),gptr<void>(0u),1u,0u);

    const uint32_t reader1=C00059(0x14u).addr;
    CIdxRead_CIdxRead(gptr<void>(reader1));
    store<uint32_t>(obj+0x10u,reader1);
    (void)Libc_sprintf_C05663(gptr<char>(sp+0x110u),gptr<const char>(d.formatIndex),
        sx695(load<uint32_t>(obj+0x30u)),sx695(load<uint32_t>(obj+0x34u)),0,0,0,0,
        0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    (void)C00234(gptr<void>(reader1),gptr<const char>(sp+0x110u),1u);
    const uint32_t reader2=C00059(0x14u).addr;
    CIdxRead_CIdxRead(gptr<void>(reader2));
    store<uint32_t>(obj+0x14u,reader2);

    const gptr<::ga2::types::CIdxRead> r1(reader1),r2(reader2);
    const gptr<const char> none(0u);
    if(CIdxRead_OpenSection(r1,gptr<const char>(d.chara))) {
        const auto path=CIdxRead_GetStrPtrFromKey(r1,gptr<const char>(d.filename),none);
        if(path.addr) (void)C00234(gptr<void>(reader2),path,1u);
    }
    if(CIdxRead_OpenSection(r1,gptr<const char>(d.map))) {
        const auto path=CIdxRead_GetStrPtrFromIdx(r1,static_cast<int32_t>(load<uint32_t>(obj+0x38u)),none);
        if(path.addr) store<uint32_t>(obj+0x0cu,C00546(gptr<void>(load<uint32_t>(obj+8u)),path,1u,0u).addr);
    }
    const auto createNamed=[&](uint32_t section,uint32_t field) {
        if(CIdxRead_OpenSection(r1,gptr<const char>(section))) {
            const auto path=CIdxRead_GetStrPtrFromIdx(r1,static_cast<int32_t>(load<uint32_t>(obj+0x38u)),none);
            if(path.addr) store<uint32_t>(obj+field,C00191(path,0u).addr);
        }
    };
    createNamed(d.material,0x18u);
    createNamed(d.routebar,0x1cu);
    createNamed(d.stageno,0x20u);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if(CIdxRead_OpenSection(r2,gptr<const char>(d.stageinfo))) {
        // These two builds use the direct pair of indexed scene words for STAGEINFO.
        const uint32_t source=Game_AddressOf5C54(gptr<void>(sceneData)).addr;
        const uint32_t first=Game_GetIndexedWord(gptr<void>(source),0x15);
        const uint32_t second=Game_GetIndexedWord(gptr<void>(source),0x16);
        const uint32_t index=first*10u+second;
        store<uint32_t>(obj+0x3cu,CIdxRead_GetStrPtrFromIdx(r2,static_cast<int32_t>(index),none).addr);
    }
#else
    {
        const uint32_t source=Game_AddressOf5C54(gptr<void>(sceneData)).addr;
        uint32_t index=Game_GetIndexedWord(gptr<void>(source),0x19)*10u;
        if(index==0x14u) index=Game_GetIndexedWord(gptr<void>(source),0x25)+0x14u;
        store<uint32_t>(obj+0x3cu,CIdxRead_GetStrPtrFromIdx(r2,static_cast<int32_t>(index),none).addr);
    }
#endif
    for(uint32_t off=0x40u;off<=0x54u;off+=4u) store<uint32_t>(obj+off,0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t source=Game_AddressOf5C54(gptr<void>(sceneData)).addr;
    const uint32_t variant=load<uint32_t>(source+d.variantWord);
    if(Game_OpenVariantSection_C01625(r2,load<uint32_t>(obj+0x30u),load<uint32_t>(obj+0x34u),static_cast<int32_t>(variant)))
        for(int32_t i=2;i<=7;++i)
            store<uint32_t>(obj+0x40u+4u*static_cast<uint32_t>(i-2),CIdxRead_GetStrPtrFromIdx(r2,i,none).addr);
#endif
    for(uint32_t i=0;i<13u;++i) {
        const uint32_t fn=load<uint32_t>(d.table+4u*i);
        if(fn) {
            const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(obj+8u)),gptr<void>(load<uint32_t>(obj+0x0cu)),static_cast<int32_t>(i));
            Cg_SetPair(gptr<void>(load<uint32_t>(obj+8u)),part,fn,obj);
        }
    }
    store<uint32_t>(obj+0x28u,0u);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp+0x100u),2u);
}

GA2_END_DISC_NS
