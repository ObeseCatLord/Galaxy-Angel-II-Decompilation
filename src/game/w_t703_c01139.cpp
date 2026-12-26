#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace {
struct C01139Config {
    uint32_t firstSection, firstKey, secondKey, sortedName, integerKey;
    uint32_t dataSection, dataPathKey, rowFormat, fallbackText;
    uint32_t sceneSlot, rowsGlobal;
    uint32_t mainPart, firstPart, partArray, duration, sortedNode, textureArray;
    uint32_t countField, rowData, secondaryData, primaryStride, secondaryStride;
    uint32_t textureCount, subPartCount;
    uint32_t finalA, finalB, finalFloat, finalCount, finalZero, finalFloatA, finalFloatB;
};
constexpr C01139Config kC01139[5] = {
    {0x2dd8f0u,0x2dd6d8u,0x2dd758u,0x286288u,0x2dd8f8u,0x2dd900u,0x2dd910u,0x2dd918u,0x2dd928u,
     0x2d3be8u,0x2bceb0u,0x18u,0x1cu,0u,0x60u,0x20u,0x24u,0x14u,0x64u,0x58u,0x9cu,0x7cu,6u,0u,
     0x3cu,0x48u,0x54u,0x40u,0x44u,0x4cu,0x50u},
    {0x2fa358u,0x2fa148u,0x2fa1c8u,0x2a20e8u,0x2fa360u,0x2fa338u,0x2fa368u,0x2fa390u,0x2fa398u,
     0x2f01e8u,0x2d93b0u,0x1cu,0x20u,0x28u,0xe4u,0x24u,0x34u,0x14u,0xe8u,0xd8u,0xa0u,0x8cu,10u,3u,
     0xdcu,0xe8u,0xf4u,0xe0u,0xe4u,0xecu,0xf0u},
    {0x2df4a0u,0x2df2d8u,0x2df308u,0x287d48u,0x2df4a8u,0x2df4b0u,0x2df4c0u,0x2df4c8u,0x2df4d8u,
     0x2d56e8u,0x2be9b0u,0x18u,0x1cu,0u,0x60u,0x20u,0x24u,0x14u,0x64u,0x58u,0x9cu,0x7cu,6u,0u,
     0x3cu,0x48u,0x54u,0x40u,0x44u,0x4cu,0x50u},
    {0x3086d8u,0x3083b8u,0x3083c8u,0x2af038u,0x3086e0u,0x308450u,0x3086e8u,0x308720u,0x308730u,
     0x2fe2e8u,0x2e7430u,0x1cu,0x20u,0x28u,0x104u,0x24u,0x34u,0x14u,0xe8u,0xf8u,0xa0u,0x8cu,10u,3u,
     0xdcu,0xe8u,0xf4u,0xe0u,0xe4u,0xecu,0xf0u},
    {0x2fb648u,0x2fb478u,0x2fb4b8u,0x2a3168u,0x2fb650u,0x2fb628u,0x2fb658u,0x2fb690u,0x2fb6a0u,
     0x2f12a8u,0x2ea458u,0x1cu,0x20u,0x28u,0xe4u,0x24u,0x34u,0x14u,0xe8u,0xd8u,0xa0u,0x8cu,10u,3u,
     0xbcu,0xc8u,0xd4u,0xc0u,0xc4u,0xccu,0xd0u}
};
uint64_t signedWord01139(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}
uint32_t indexedString01139(uint32_t reader, int32_t index)
{
    return CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),index,gptr<const char>(0u)).addr;
}
uint32_t keyedString01139(uint32_t reader, uint32_t key)
{
    return CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(key),gptr<const char>(0u)).addr;
}
void format01139(uint32_t dst,uint32_t format,uint32_t first,uint32_t second=0u)
{
    (void)Libc_sprintf_C05663(gptr<char>(dst),gptr<const char>(format),signedWord01139(first),
        signedWord01139(second),0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
}
uint32_t scene01139(const C01139Config &d)
{
    uint32_t scene=load<uint32_t>(d.sceneSlot);
    if(scene==0u) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(d.sceneSlot,scene);
    }
    return scene;
}
}

// orig zettai 0x143e78, mugen-1 0x1465a0, mugen-2 0x144790,
// eigou-1 0x1473b8, eigou-2 0x1470c8; cluster C01139
// Load the indexed scene records, create their display rows, and refresh the scene's totals and layout.
void C01139(gptr<void> self, gptr<CIdxRead> reader)
{
    const auto &d=kC01139[GA2_DISC];
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x100u);
    for(unsigned i=0;i<8u;++i) w114::save(frame,0x80u+8u*i,16u+i);
    w114::save(frame,0xc0u,30u); w114::save(frame,0xc8u,31u);
    const uint32_t f20=0xd0u,f21=0xd8u,f22=0xe0u,f23=0xe8u,f24=0xf0u;
#else
    ::ga2::GuestFrame frame(0xd0u);
    for(unsigned i=0;i<8u;++i) w114::save(frame,0x50u+8u*i,16u+i);
    w114::save(frame,0x90u,30u); w114::save(frame,0x98u,31u);
    const uint32_t f20=0xa0u,f21=0xa8u,f22=0xb0u,f23=0xb8u,f24=0xc0u;
#endif
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+f20,ctx->f[20]); store<float>(frame.addr()+f21,ctx->f[21]);
    store<float>(frame.addr()+f22,ctx->f[22]); store<float>(frame.addr()+f23,ctx->f[23]);
    store<float>(frame.addr()+f24,ctx->f[24]);
    struct RestoreFpu {
        uint32_t frame; R5900Context *ctx; uint32_t a,b,c,d,e;
        ~RestoreFpu() { ctx->f[20]=load<float>(frame+a); ctx->f[21]=load<float>(frame+b);
            ctx->f[22]=load<float>(frame+c); ctx->f[23]=load<float>(frame+d); ctx->f[24]=load<float>(frame+e); }
    } restore{frame.addr(),ctx,f20,f21,f22,f23,f24};

    const uint32_t obj=self.addr, idx=reader.addr, sp=frame.addr();
    const uint32_t indexBase=obj+d.textureArray;
    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.firstSection));
    const uint32_t prefix=keyedString01139(idx,d.firstKey);
    const uint32_t background=keyedString01139(idx,d.secondKey);
    const auto mainPart=C00581(gptr<void>(load<uint32_t>(obj+4u)),gptr<const char>(background),
        gptr<const char>(prefix),0u,0u);
    store<uint32_t>(obj+d.mainPart,mainPart.addr);
    store<uint32_t>(obj+d.firstPart,Cg_FindPart(gptr<void>(load<uint32_t>(obj+4u)),mainPart,1).addr);
    store<float>(obj+d.duration,Cg_GetDuration(gptr<void>(load<uint32_t>(obj+4u)),mainPart));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    for(uint32_t i=0;i<d.subPartCount;++i) {
        const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(obj+4u)),mainPart,static_cast<int32_t>(i+2u));
        store<uint32_t>(obj+d.partArray+4u*i,part.addr);
        (void)Cg_SetBit30(gptr<void>(load<uint32_t>(obj+4u)),part,0);
    }
#endif
    store<uint32_t>(obj+d.sortedNode,Common_AllocSortedNode(gptr<void>(load<uint32_t>(obj+4u)),
        d.sortedName,obj,1u,0u).addr);
    for(uint32_t i=0;i<d.textureCount;++i) {
        const uint32_t name=indexedString01139(idx,static_cast<int32_t>(i));
        store<uint32_t>(indexBase+4u*i,C00191(gptr<const char>(name),signedWord01139(prefix)).addr);
    }
    store<uint32_t>(obj+d.countField,static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader,
        gptr<const char>(d.integerKey),-1)));
    store<uint32_t>(d.rowsGlobal,indexBase);
    CIdxRead_CloseSection(reader);

    const uint32_t localReader=sp;
    CIdxRead_CIdxRead(gptr<void>(localReader));
    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.dataSection));
    const uint32_t fileKey=keyedString01139(idx,d.dataPathKey);
    (void)C00234(gptr<void>(localReader),gptr<const char>(fileKey),1u);
    CIdxRead_CloseSection(reader);
    uint32_t count=0u;
    while(indexedString01139(localReader,static_cast<int32_t>(count))!=0u) ++count;
    const uint32_t tableA=C00061(static_cast<uint64_t>(count)*d.primaryStride).addr;
    store<uint32_t>(obj+d.rowData,tableA);
    const uint32_t tableB=C00061(static_cast<uint64_t>(count)*d.secondaryStride).addr;
    store<uint32_t>(obj+d.secondaryData,tableB);
    if(count!=0u) {
        for(uint32_t i=0;i<count;++i) {
            const uint32_t row=tableB+i*d.secondaryStride;
            store<uint32_t>(row,0u);
            if(d.secondaryStride==0x7cu) {
                store<uint32_t>(row+0x54u,0u); store<float>(row+0x58u,0.f);
                store<float>(row+0x5cu,0.f); store<float>(row+0x60u,1.f);
                store<uint32_t>(row+0x6cu,0x3d4cccccu); store<uint32_t>(row+0x70u,0x3d4cccccu);
                store<uint32_t>(row+0x74u,0xbdeeeeeeu); store<uint32_t>(row+0x78u,0x3deeeeeeu);
            } else {
                store<uint32_t>(row+0x5cu,0u); store<uint32_t>(row+0x60u,0u);
                store<uint32_t>(row+0x64u,0u); store<float>(row+0x68u,0.f);
                store<float>(row+0x6cu,0.f); store<float>(row+0x70u,1.f);
                store<uint32_t>(row+0x7cu,0x3d4cccccu); store<uint32_t>(row+0x80u,0x3d4cccccu);
                store<uint32_t>(row+0x84u,0xbdeeeeeeu); store<uint32_t>(row+0x88u,0x3deeeeeeu);
            }
            (void)Libc_memset(gptr<void>(row+0x14u),0,d.secondaryStride==0x7cu?0x42u:0x40u);
        }
    }
    const uint32_t scene=scene01139(d);
    const uint32_t indexed=load<uint32_t>(scene+0x1cu);
    for(uint32_t i=0;i<count;++i) {
        const uint32_t scratch=sp+0x20u;
        (void)CIdxRead_GetIntsFromIdx(gptr<CIdxRead>(localReader),static_cast<int32_t>(i),gptr<int32_t>(scratch),4);
        const uint32_t row=tableA+i*d.primaryStride;
        const uint32_t dest=tableB+i*d.secondaryStride;
        const uint32_t first=load<uint32_t>(scratch), second=load<uint32_t>(scratch+4u);
        const uint32_t third=load<uint32_t>(scratch+8u), fourth=load<uint32_t>(scratch+12u);
        store<uint32_t>(row,first); store<uint32_t>(row+4u,second);
        store<uint32_t>(row+8u,third); store<uint32_t>(row+12u,fourth);
        store<uint32_t>(row+0x10u,i);
        if(first==0u && second==0u) {
            store<uint32_t>(dest+0x54u,load<uint32_t>(obj+0x38u));
        } else {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            (void)Game_OpenVariantSection_C01625(reader,signedWord01139(first),signedWord01139(second),1);
#endif
            format01139(sp+0x30u,d.rowFormat,first,second);
            (void)CIdxRead_OpenSection(gptr<CIdxRead>(localReader),gptr<const char>(sp+0x30u));
            const uint32_t name=indexedString01139(localReader,0);
            if(name==0u || load<uint8_t>(name)==0u) {
                (void)Libc_strncpy(gptr<char>(dest+0x14u),gptr<const char>(d.fallbackText),0x3eu);
            } else {
                (void)Libc_strncpy(gptr<char>(dest+0x14u),gptr<const char>(name),0x3eu);
            }
            const uint32_t assetIndex=load<uint32_t>(row+0x10u);
            const uint32_t asset=load<uint32_t>(indexed+assetIndex*4u+0x34u);
            store<uint32_t>(dest+4u,asset);
            for(uint32_t j=0;j<3u;++j) {
                const uint32_t label=indexedString01139(localReader,static_cast<int32_t>(j+2u));
                if(label) (void)Libc_strncpy(gptr<char>(dest+0x56u+j*0x16u),gptr<const char>(label),0x14u);
            }
            CIdxRead_CloseSection(gptr<CIdxRead>(localReader));
        }
        store<uint32_t>(dest,first); store<uint32_t>(dest+8u,third); store<uint32_t>(dest+0xcu,fourth);
    }
    CIdxRead_CloseSection(gptr<CIdxRead>(localReader));
    CIdxRead_Delete_C00251(gptr<void>(localReader),2u);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    Game_UpdateSceneWordPairTotal_C01145(self);
#else
    Game_UpdateSceneWordTotal_C06745(self);
#endif
    Game_LayoutRowSlots_C01220(self);
    Game_FillScaleRows_C01146(self);
}
GA2_END_DISC_NS
