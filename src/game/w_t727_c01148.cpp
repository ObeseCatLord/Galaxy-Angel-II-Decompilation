#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct Layout727 {
    uint32_t frame, pathCache, pathIndex, sectionMain, sectionExtra, songSlot;
    uint32_t historyVtable, topSize, topVtable, scoreSize, scoreVtable, bgmSize, bgmVtable;
    uint32_t bgVtable;
};
#if GA2_DISC_IS(ZETTAI)
constexpr Layout727 k727{0x70u,0x2dd940u,0x2dd948u,0x2dd8f8u,0u,0x2b68f0u,
  0u,0x90u,0x2d46f0u,0x68u,0x2d4618u,0xa0u,0x2d4660u,0u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Layout727 k727{0x90u,0x2fa3e8u,0x2fa3f0u,0x2fa360u,0x2fa3a0u,0x2d2df0u,
  0u,0x98u,0x2f0d40u,0xecu,0x2f0c68u,0xa4u,0x2f0cb0u,0u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Layout727 k727{0x70u,0x2df4f0u,0x2df4f8u,0x2df4a8u,0u,0x2b83f0u,
  0u,0x34u,0x2d61f0u,0x68u,0x2d6118u,0x9cu,0x2d6160u,0u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Layout727 k727{0xa0u,0x3083f8u,0x308400u,0x3086e0u,0x308720u,0x2e0e70u,
  0u,0x80u,0x2feed0u,0x60u,0x2feed8u,0x58u,0x2fedf0u,0u};
#else
constexpr Layout727 k727{0x90u,0x2fb6d8u,0x2fb6e0u,0x2fb650u,0x2fb690u,0x2d3e70u,
  0u,0x48u,0x2f1e00u,0xecu,0x2f1d28u,0x40u,0x2f1db8u,0u};
#endif

void saveFrame727(const ::ga2::GuestFrame &frame)
{
#if GA2_DISC_IS(ZETTAI)
    for (unsigned i=0;i<7u;++i) w114::save(frame,0x30u+i*8u,16u+i);
    w114::save(frame,0x68u,w114::kRa);
#elif GA2_DISC_IS(MUGEN_2)
    for (unsigned i=0;i<6u;++i) w114::save(frame,0x30u+i*8u,16u+i);
    w114::save(frame,0x60u,w114::kRa);
#elif GA2_DISC_IS(EIGOU_1)
    for (unsigned i=0;i<8u;++i) w114::save(frame,0x50u+i*8u,16u+i);
    w114::save(frame,0x90u,w114::kRa);
    store<float>(frame.addr()+0x98u,::ga2::g_env.ctx->f[20]);
#else
    for (unsigned i=0;i<7u;++i) w114::save(frame,0x40u+i*8u,16u+i);
    w114::save(frame,0x78u,w114::kRa);
    store<float>(frame.addr()+0x80u,::ga2::g_env.ctx->f[20]);
#endif
}

void basePage727(uint32_t page,uint32_t owner,uint32_t ownerSlot,uint32_t vtable)
{
    store<uint32_t>(page,owner);
    store<uint32_t>(page+4u,ownerSlot);
    store<uint32_t>(page+8u,0u);
    store<uint32_t>(page+0xcu,0u);
    store<uint32_t>(page+0x10u,vtable);
}

void setPageState727(uint32_t page,uint32_t state)
{
    if(load<uint32_t>(page+0xcu)==state) return;
    store<uint32_t>(page+0xcu,state);
    const uint32_t table=load<uint32_t>(page+0x10u)+0x38u;
    const int16_t adjust=load<int16_t>(table);
    const uint32_t function=load<uint32_t>(table+4u);
    using Fn=void(gptr<void>);
    ::ga2::call<Fn>(function,gptr<void>(page+static_cast<uint32_t>(static_cast<int32_t>(adjust))));
}

void pageAction727(uint32_t page,uint32_t action,uint32_t arg,uint32_t extra=0u)
{
    const uint32_t table=load<uint32_t>(page+0x10u)+0x20u;
    const int16_t adjust=load<int16_t>(table);
    const uint32_t function=load<uint32_t>(table+4u);
    using Fn=void(gptr<void>,uint32_t,uint32_t,uint32_t);
    ::ga2::call<Fn>(function,gptr<void>(page+static_cast<uint32_t>(static_cast<int32_t>(adjust))),action,arg,extra);
}

void pageAction3_727(uint32_t page,uint32_t action,uint32_t arg)
{
    const uint32_t table=load<uint32_t>(page+0x10u)+0x20u;
    const int16_t adjust=load<int16_t>(table);
    const uint32_t function=load<uint32_t>(table+4u);
    using Fn=void(gptr<void>,uint32_t,uint32_t);
    ::ga2::call<Fn>(function,gptr<void>(page+static_cast<uint32_t>(static_cast<int32_t>(adjust))),action,arg);
}

uint32_t makePage727(gptr<void> owner,gptr<void> reader,uint32_t bytes,uint32_t slot,uint32_t vtable,uint32_t kind)
{
    const uint32_t page=C00059(bytes).addr;
#if GA2_DISC_IS(EIGOU_2)
    if(kind==3u) {
        C06739(gptr<void>(page),gptr<::ga2::types::CIdxRead>(reader.addr));
        store<uint32_t>(owner.addr+slot,page);
        return page;
    }
#endif
    if(kind==4u) {
        Game_LoadSceneBackground_C01099(gptr<void>(page),gptr<::ga2::types::CIdxRead>(reader.addr));
        store<uint32_t>(owner.addr+slot,page);
        return page;
    }
    basePage727(page,owner.addr,load<uint32_t>(owner.addr+4u),vtable);
    if(kind==0u) C01102(gptr<void>(page),gptr<::ga2::types::CIdxRead>(reader.addr));
    else if(kind==1u) {
        Common_InitFileCache_C00733(gptr<void>(page+0x110u),0x200000u,0u);
        Game_InitOmakeSceneSaveLoad_C01121(gptr<void>(page),gptr<::ga2::types::CIdxRead>(reader.addr));
    } else if(kind==2u) C01139(gptr<void>(page),gptr<::ga2::types::CIdxRead>(reader.addr));
#if !GA2_DISC_IS(EIGOU_1)
    else if(kind==3u) C06739(gptr<void>(page),gptr<::ga2::types::CIdxRead>(reader.addr));
#endif
    store<uint32_t>(owner.addr+slot,page);
    return page;
}
}

// orig zettai 0x1451a8, mugen-1 0x147ea0, mugen-2 0x145ac8, eigou-1 0x148d58, eigou-2 0x1489f0; cluster C01148
// Construct the omake save/load controller, load its index selections, and update the active page state.
void C01148(gptr<void> self,int64_t mode)
{
    ::ga2::GuestFrame frame(k727.frame);
    saveFrame727(frame);
    const uint32_t s=self.addr, sp=frame.addr();
    (void)C00225(gptr<uint32_t>(sp),gptr<const char>(k727.pathCache),gptr<void>(0u),1u,0u);
    store<uint32_t>(s,8u);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(s+0x1cu,0u);
    store<uint32_t>(s+0x24u,0u);
#else
    store<uint32_t>(s+0x18u,0u);
    store<uint32_t>(s+0x20u,0u);
#endif
    store<uint32_t>(s+4u,C00059(8u).addr);
    Common_ListInit(gptr<void>(load<uint32_t>(s+4u)));
#if GA2_DISC_IS(EIGOU_1)
    for(uint32_t off=0x30u;off<=0x44u;off+=4u) store<uint32_t>(s+off,0u);
#elif GA2_DISC_IS(EIGOU_2)
    store<uint32_t>(s+0x30u,0u); store<uint32_t>(s+0x34u,0u);
#else
    for(uint32_t off=0x2cu;off<=0x38u;off+=4u) store<uint32_t>(s+off,0u);
#endif

    const gptr<::ga2::types::CIdxRead> reader(sp+0x10u);
    CIdxRead_CIdxRead(gptr<void>(reader.addr));
    (void)C00234(gptr<void>(reader.addr),gptr<const char>(k727.pathIndex),1u);

#if GA2_DISC_IS(EIGOU_1)
    const uint32_t top=makePage727(self,gptr<void>(reader.addr),0x80u,0x30u,k727.topVtable,0u);
    const uint32_t galleryExtra=C00059(0xb7cu).addr;
    store<uint32_t>(s+0x34u,galleryExtra);
    basePage727(galleryExtra,s,load<uint32_t>(s+4u),0x2fee88u);
    store<uint32_t>(galleryExtra+0xb78u,0u);
    const uint32_t galleryHead=C00059(0xa0u).addr;
    basePage727(galleryHead,s,load<uint32_t>(s+4u),0x2fee40u);
    C01111(gptr<void>(galleryHead),reader);
    store<uint32_t>(s+0x38u,galleryHead);
    const uint32_t gallery=C00059(0x1a8u).addr;
    basePage727(gallery,s,load<uint32_t>(s+4u),0x2fedf8u);
    Common_InitFileCache_C00733(gptr<void>(gallery+0x124u),0x200000u,0u);
    Game_InitOmakeSceneSaveLoad_C01121(gptr<void>(gallery),reader);
    store<uint32_t>(s+0x3cu,gallery);
    const uint32_t score=C00059(0x60u).addr;
    basePage727(score,s,load<uint32_t>(s+4u),0x2fedb0u);
    store<uint32_t>(score+0x5cu,1u);
    C01131(gptr<void>(score),reader); store<uint32_t>(s+0x40u,score);
    const uint32_t omake=C00059(0x10cu).addr;
    basePage727(omake,s,load<uint32_t>(s+4u),0x2fed68u);
    C01139(gptr<void>(omake),reader); store<uint32_t>(s+0x44u,omake);
    const uint32_t background=C00059(0x58u).addr;
    Game_LoadSceneBackground_C01099(gptr<void>(background),reader); store<uint32_t>(s+0x48u,background);
#else
    const uint32_t top=makePage727(self,gptr<void>(reader.addr),k727.topSize,0x2cu,k727.topVtable,0u);
    const uint32_t gallery=makePage727(self,gptr<void>(reader.addr),0x194u,0x30u,
#if GA2_DISC_IS(ZETTAI)
      0x2d46a8u,
#elif GA2_DISC_IS(MUGEN_1)
      0x2f0cf8u,
#elif GA2_DISC_IS(MUGEN_2)
      0x2d61a8u,
#else
      0x2f1db8u,
#endif
      1u);
    const uint32_t score=makePage727(self,gptr<void>(reader.addr),k727.scoreSize,0x34u,k727.scoreVtable,2u);
#if !GA2_DISC_IS(EIGOU_2)
    const uint32_t bgm=makePage727(self,gptr<void>(reader.addr),k727.bgmSize,0x38u,k727.bgmVtable,3u);
    (void)bgm;
#endif
    const uint32_t background=makePage727(self,gptr<void>(reader.addr),0x40u,GA2_DISC_IS(EIGOU_2)?0x38u:0x3cu,0u,4u);
    (void)background;
#endif

    (void)CIdxRead_OpenSection(reader,gptr<const char>(k727.sectionMain));
    int32_t selected=CIdxRead_GetIntFromIdx(reader,0,-1);
    int32_t volume=0xc8;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    volume=CIdxRead_GetIntFromIdx(reader,1,0xc8);
    (void)CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(k727.sectionExtra));
    // Delay-slot default precedes GetIntsFromIdx on all three discs.
#if GA2_DISC_IS(MUGEN_1)
    store<uint32_t>(s+0x48u,0x10001u);
#elif GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(s+0x54u,0x10001u);
#else
    store<uint32_t>(s+0x44u,0x10001u);
#endif
#if GA2_DISC_IS(EIGOU_1)
    const int32_t got=CIdxRead_GetIntsFromIdx(reader,1,gptr<int32_t>(sp+0x30u),5);
#else
    const int32_t got=CIdxRead_GetIntsFromIdx(reader,1,gptr<int32_t>(sp+0x30u),4);
#endif
    if(got==
#if GA2_DISC_IS(EIGOU_1)
       5
#else
       4
#endif
    ) {
        const uint32_t packed=(load<uint32_t>(sp+0x30u)<<16u)|load<uint32_t>(sp+0x34u);
#if GA2_DISC_IS(MUGEN_1)
        store<uint32_t>(s+0x48u,packed);
#elif GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(s+0x54u,packed);
#elif GA2_DISC_IS(EIGOU_2)
        store<uint32_t>(s+0x44u,packed);
#endif
    }
#endif
    (void)CIdxRead_CloseSection(reader);
    CIdxRead_Delete_C00251(gptr<void>(reader.addr),2u);

    int32_t selector=0;
    uint32_t active=load<uint32_t>(s+0x38u);
#if GA2_DISC_IS(EIGOU_1)
    active=load<uint32_t>(s+0x48u);
#endif
#if GA2_DISC_IS(EIGOU_1)
    if(mode==0 || mode==3) {
        store<uint32_t>(s+8u,0u); store<uint32_t>(s+0x14u,0u); store<uint32_t>(s+0x18u,0u);
        setPageState727(top,1u);
        if(mode==3) pageAction3_727(top,4u,4u);
        if(selected>=0) {
            ::ga2::g_env.ctx->f[20]=0.0f;
            constexpr uint32_t bgmCtl=0x2e0e70u;
            (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(load<uint32_t>(bgmCtl)),selected,0u,0.0f,0.0f);
            Common_SetTailVolumeBoth_C00701(gptr<void>(load<uint32_t>(bgmCtl)),volume,0.0f);
        }
    } else if(mode>0 && mode<3) {
        selector=5;
        store<uint32_t>(s+8u,0u); store<uint32_t>(s+0x0cu,5u);
        // 0x149138 stores s6 (1) at +0x14, the sync selector.
        store<uint32_t>(s+0x14u,1u); store<uint32_t>(s+0x18u,0u);
        pageAction727(top,4u,3u,top);
        const uint32_t omake=load<uint32_t>(s+0x44u);
        pageAction3_727(omake,10u,0u);
        setPageState727(omake,1u);
    }
#else
#if GA2_DISC_IS(EIGOU_2)
    if(mode==0 || mode==3) {
#else
    if(mode==0) {
#endif
        store<uint32_t>(s+8u,0u); store<uint32_t>(s+0x10u,0u); store<uint32_t>(s+0x14u,0u);
        setPageState727(top,1u);
#if !GA2_DISC_IS(EIGOU_2)
        setPageState727(active,1u);
#endif
        if(selected>=0) {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            ::ga2::g_env.ctx->f[20]=0.0f;
#endif
            constexpr uint32_t bgmCtl[]{0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
            (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(load<uint32_t>(bgmCtl[GA2_DISC])),selected,0u,0.0f,0.0f);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            Common_SetTailVolumeBoth_C00701(gptr<void>(load<uint32_t>(bgmCtl[GA2_DISC])),volume,0.0f);
#endif
        }
    } else if(mode>0 && mode<3) {
        selector=2;
        store<uint32_t>(s+8u,0u); store<uint32_t>(s+0x0cu,2u);
        store<uint32_t>(s+0x10u,1u); store<uint32_t>(s+0x14u,0u);
#if GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t actionArg=GA2_DISC_IS(MUGEN_2)?1u:2u;
#else
        constexpr uint32_t actionArg=6u;
#endif
        pageAction727(top,5u,actionArg,static_cast<uint32_t>(mode)^2u);
        pageAction3_727(score,11u,0u);
        setPageState727(score,1u);
    }
#endif

    constexpr uint32_t backgroundSlot=GA2_DISC_IS(EIGOU_1)?0x48u:(GA2_DISC_IS(EIGOU_2)?0x38u:0x3cu);
    const uint32_t target=load<uint32_t>(s+backgroundSlot);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t pairOffset=0x40u, auxOffset=0x48u, floatOffset=0x50u;
#else
    constexpr uint32_t pairOffset=0x28u, auxOffset=0x30u, floatOffset=0x38u;
#endif
    // Every variant starts at pair zero. Only modes 1 and 2 change the selector.
    const uint32_t pair=target+static_cast<uint32_t>(selector)*8u;
    const uint32_t a=load<uint32_t>(pair+0x10u),b=load<uint32_t>(pair+0x14u);
    store<uint32_t>(target+auxOffset,load<uint32_t>(target+pairOffset));
    store<uint32_t>(target+pairOffset,a);
    store<uint32_t>(target+auxOffset+4u,load<uint32_t>(target+pairOffset+4u));
    store<uint32_t>(target+pairOffset+4u,b);
    store<float>(target+floatOffset,mode==2? -1.0f : 0.0f);
    Game_SyncSelectedObjectStates_C01222(self);
    (void)Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp),2u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::g_env.ctx->f[20]=load<float>(sp+0x98u);
#else
    ::ga2::g_env.ctx->f[20]=load<float>(sp+0x80u);
#endif
#endif
}
GA2_END_DISC_NS
