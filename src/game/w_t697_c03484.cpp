#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace
{
struct Config697
{
    uint32_t dbSlot, sceneManagerSlot, dbSection, indexPathKey, sectionFormat;
    uint32_t sectionCountKey, itemCountKey, itemDataKey, itemFormat;
    uint32_t secondFormat, sceneKey;
};
#if GA2_DISC_IS(ZETTAI)
constexpr Config697 k697{0x2d4820u,0x2b6640u,0x2e4db0u,0x2e4db8u,0x2e4dc0u,0x2e4dc8u,0x2e4dd0u,0x2e4dd8u,0x2e4dd8u,0x2e4dd8u,0x2e4de0u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Config697 k697{0x2f0e70u,0x2d2b40u,0x302480u,0x302488u,0x302490u,0x302498u,0x3024a0u,0x3024a8u,0x3024a8u,0x3024a8u,0x3024b0u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Config697 k697{0x2d6320u,0x2b8140u,0x2e6a50u,0x2e6a58u,0x2e6a60u,0x2e6a68u,0x2e6a70u,0x2e6a78u,0x2e6a78u,0x2e6a78u,0x2e6a80u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Config697 k697{0x2ff000u,0x2e0bc0u,0x310bf8u,0x310c00u,0x310c08u,0x310c10u,0x310c18u,0x310c20u,0x310c20u,0x310c20u,0x310c28u};
#else
constexpr Config697 k697{0x2f1f30u,0x2d3bc0u,0x3038b0u,0x3038b8u,0x3038c0u,0x3038c8u,0x3038d0u,0x3038d8u,0x3038d8u,0x3038d8u,0x3038e0u};
#endif

uint64_t s697(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
void fmt697(uint32_t dst, uint32_t fmt, uint32_t n)
{
    (void)Libc_sprintf_C05663(gptr<char>(dst),gptr<const char>(fmt),s697(n),0,0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
}
}

// orig zettai 0x1d8d40, mugen-1 0x1f13e0, mugen-2 0x1da7e8, eigou-1 0x1fb718, eigou-2 0x1f1fc0; cluster C03484
void C03484(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x250u);
    const uint32_t sp=frame.addr(), me=self.addr;
    w114::save(frame,0x1f0u,16u); w114::save(frame,0x1f8u,17u); w114::save(frame,0x200u,18u);
    w114::save(frame,0x208u,19u); w114::save(frame,0x210u,20u); w114::save(frame,0x218u,21u);
    w114::save(frame,0x220u,22u); w114::save(frame,0x228u,23u); w114::save(frame,0x230u,30u);
    w114::save(frame,0x238u,31u); store<float>(sp+0x240u,::ga2::g_env.ctx->f[20]);
    for(uint32_t i=0;i<16;i++) store<uint32_t>(me+0x4cu+i*4u,0u);

    uint32_t db=load<uint32_t>(k697.dbSlot);
    if(!db) { db=C00059(0x154u).addr; Game_InitAdvModeResourceDB_C03221(gptr<void>(db)); store<uint32_t>(k697.dbSlot,db); }
    const uint32_t dbReader=Game_GetWord150(gptr<void>(db));
    const gptr<void> readerObj(sp); const gptr<CIdxRead> reader(sp);
    CIdxRead_CIdxRead(readerObj);
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(dbReader),gptr<const char>(k697.dbSection));
    const uint32_t path0=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(dbReader),0,gptr<const char>(0)).addr;
    const uint32_t path1=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(dbReader),1,gptr<const char>(0)).addr;
    (void)C00234(readerObj,gptr<const char>(path0),1u);
    CIdxRead_CloseSection(gptr<CIdxRead>(dbReader));
    (void)CIdxRead_OpenSection(reader,gptr<const char>(k697.indexPathKey));
    const uint32_t sharedSuffix=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(k697.indexPathKey),gptr<const char>(0)).addr;
    CIdxRead_CloseSection(reader);

    uint32_t sectionCount=0;
    for(;sectionCount<100u;sectionCount++) {
        fmt697(sp+0x20u,k697.sectionFormat,sectionCount);
        if(!CIdxRead_OpenSection(reader,gptr<const char>(sp+0x20u))) break;
        CIdxRead_CloseSection(reader);
    }
    const uint32_t vec=me+0x18cu, begin=load<uint32_t>(vec+4u), end=load<uint32_t>(vec+8u);
    const uint32_t oldCount=(end-begin)>>2;
    if(sectionCount<oldCount) {
        const uint32_t cut=begin+sectionCount*4u;
        (void)Libc_memmove(gptr<void>(cut),gptr<const void>(end),0u);
        store<uint32_t>(vec+8u,cut);
    } else if(sectionCount>oldCount) {
        store<uint32_t>(sp+0x1d0u,0u);
        Game_MeTmplFillInsert_C06562(gptr<void>(vec),gptr<void>(end),sectionCount-oldCount,gptr<const void>(sp+0x1d0u));
    }

    // First pass: parse every named section into the 12-byte timing records.
    for(uint32_t group=0;group<sectionCount;group++) {
        fmt697(sp+0x40u,k697.sectionFormat,group);
        (void)CIdxRead_OpenSection(reader,gptr<const char>(sp+0x40u));
        const int32_t n=CIdxRead_GetIntFromKey(reader,gptr<const char>(k697.sectionCountKey),0);
        const uint32_t row=C03500(static_cast<uint32_t>(n)).addr;
        uint32_t slot=load<uint32_t>(vec+4u)+group*4u;
        store<uint32_t>(slot,row);
        const int32_t itemCount=CIdxRead_GetIntFromKey(reader,gptr<const char>(k697.itemCountKey),0);
        store<uint32_t>(row+4u,static_cast<uint32_t>(itemCount));
        float elapsed=0.f; uint32_t flags=0u, special=0xffffffffu;
        for(int32_t j=0;j<n;j++) {
            const uint32_t item=CIdxRead_GetStrPtrFromIdx(reader,j,gptr<const char>(0)).addr;
            uint32_t p=item, itemFlags=0;
            while(load<uint8_t>(p)!=0u && load<uint8_t>(p)!=static_cast<uint8_t>(':')) {
                const uint8_t c=load<uint8_t>(p++);
                if(c==static_cast<uint8_t>('L')) itemFlags|=2u;
                else if(c==static_cast<uint8_t>('S')) itemFlags|=1u;
            }
            const uint32_t rec=row+0x14u+static_cast<uint32_t>(j)*0x0cu;
            const uint32_t asset=C00581(gptr<void>(load<uint32_t>(me+0x48u)),gptr<const char>(p+1u),gptr<const char>(sharedSuffix),0u,0u).addr;
            store<uint32_t>(rec+0u,asset); store<float>(rec+4u,elapsed);
            const float duration=Cg_GetEndTime(gptr<void>(load<uint32_t>(me+0x48u)),gptr<void>(asset));
            elapsed+=duration; store<float>(rec+8u,elapsed);
            if((itemFlags&2u)==0u || (flags&2u)!=0u) {
                if(static_cast<uint32_t>(j)==static_cast<uint32_t>(n-1)) flags|=itemFlags&1u;
            } else {
                flags|=2u; special=static_cast<uint32_t>(j);
            }
        }
        store<uint32_t>(row,flags); store<float>(row+0x10u,elapsed); store<uint32_t>(row+0x0cu,special);
        CIdxRead_CloseSection(reader);
    }
    CIdxRead_Delete_C00251(readerObj,2u);

    // Second pass reads the companion index and grows the 0x100-byte group table.
    const gptr<void> secondObj(sp+0x60u); const gptr<CIdxRead> second(sp+0x60u);
    CIdxRead_CIdxRead(secondObj);
    (void)C00234(secondObj,gptr<const char>(path1),0u);
    uint32_t groups2=0;
    for(;;) {
        fmt697(sp+0x80u,k697.secondFormat,groups2);
        if(!CIdxRead_OpenSection(second,gptr<const char>(sp+0x80u))) break;
        CIdxRead_CloseSection(second);
        ++groups2;
    }
    (void)Libc_memset(gptr<void>(sp+0xa0u),0,0x100u);
    const uint32_t vec2=me+0x19cu, begin2=load<uint32_t>(vec2+4u), end2=load<uint32_t>(vec2+8u);
    const uint32_t old2=(end2-begin2)>>8;
    if(groups2<old2) {
        const uint32_t cut=begin2+groups2*0x100u;
        store<uint32_t>(vec2+8u,cut);
    } else if(groups2>old2) {
        Game_VectorFillInsert256_C06563(gptr<void>(vec2),static_cast<uint64_t>(end2),groups2-old2,gptr<const void>(sp+0xa0u));
    }
    for(uint32_t i=0;i<groups2;i++) {
        fmt697(sp+0x80u,k697.secondFormat,i);
        if(CIdxRead_OpenSection(second,gptr<const char>(sp+0x80u))) {
            C03524(second,gptr<void>(load<uint32_t>(vec2+4u)+i*0x100u));
            CIdxRead_CloseSection(second);
        }
    }
    CIdxRead_Delete_C00251(secondObj,2u);

    // Initialize the scene transform and bind it into the disc-local scene manager.
    const uint32_t scene=C00059(0xd0u).addr;
    Common_InitViewParams(gptr<void>(scene));
    const float y=-load<float>(scene+0xbcu);
    store<uint32_t>(sp+0x1b0u,0u); store<uint32_t>(sp+0x1b4u,0u);
    store<float>(sp+0x1b8u,y); store<float>(sp+0x1bcu,1.f);
    store<uint32_t>(sp+0x1c0u,0u); store<uint32_t>(sp+0x1c4u,0u);
    store<float>(sp+0x1c8u,y); store<float>(sp+0x1ccu,1.f);
    ::ga2::vu0::sqc2(scene,::ga2::vu0::lqc2(sp+0x1b0u));
    Common_ReplaceSlotObject_C00464(gptr<void>(load<uint32_t>(load<uint32_t>(k697.sceneManagerSlot)+0x0cu)),1,gptr<void>(scene));
    ::ga2::g_env.ctx->f[20]=load<float>(sp+0x240u);
}
GA2_END_DISC_NS
