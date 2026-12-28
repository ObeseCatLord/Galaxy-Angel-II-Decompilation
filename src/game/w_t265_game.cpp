// Wave t265: scene references, voice objects and interface transitions.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
uint64_t sx265(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
void frame265(const ::ga2::GuestFrame &f, uint32_t start, unsigned n, uint32_t ra) {
    for(unsigned i=0;i<n;++i) w114::save(f,start+8u*i,i==8u?30u:16u+i);
    w114::save(f,ra,w114::kRa);
}
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t bg265=0x2b68f0u, bank265=0x2ccfac, status265=0x2cca6c;
constexpr uint32_t counter265=0x2bceb8, v1265=0x2d4e90, v0265=0x2d4ed0, a1265=0x2d4eb8;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t bg265=0x2d2df0, bank265=0x2e952c, status265=0x2e8fbc;
constexpr uint32_t counter265=0x2d93b8, v1265=0x2f1588, v0265=0x2f15c8, a1265=0x2f15b0;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t bg265=0x2b83f0, bank265=0x2ceacc, status265=0x2ce58c;
constexpr uint32_t counter265=0x2be9b8, v1265=0x2d69d8, v0265=0x2d6a18, a1265=0x2d6a00;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t bg265=0x2e0e70, bank265=0x2f75dc, status265=0x2f7070;
constexpr uint32_t counter265=0x2e7438, v1265=0x2ff718, v0265=0x2ff758, a1265=0x2ff740;
#else
constexpr uint32_t bg265=0x2d3e70, bank265=0x2ea5dc, status265=0x2ea06c;
constexpr uint32_t counter265=0x2da460, v1265=0x2f2648, v0265=0x2f2688, a1265=0x2f2670;
#endif
gptr<void> ptr265(uint32_t p) { return gptr<void>(load<uint32_t>(p)); }
}

// orig zettai 0x153678, mugen-1 0x157598, mugen-2 0x153f68, eigou-1 0x1595a0, eigou-2 0x158428; cluster C01362
void Game_UpdatePendingScene_C01362(gptr<void> self) {
    ::ga2::GuestFrame f(0x10); frame265(f,0,1,8);
#if GA2_DISC_IS(EIGOU_1)
    int32_t idx=Game_TakeFlagCode_C01339(self);
#elif GA2_DISC_IS(EIGOU_2)
    int32_t idx=C07368(self);
#else
    int32_t idx=Game_TakePendingEvent_C06769(self);
#endif
    store<int32_t>(self.addr+0xc,idx);
    if(idx<0) return;
    Game_BeginCgSlotChange_C01530(ptr265(self.addr+8),idx,0,1);
    (void)Game_SwitchBgmAtFullVolume_C00695(ptr265(bg265),load<int32_t>(self.addr+0x10),0,0.f,0.f);
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x176d00, eigou-1 0x17a9c0, eigou-2 0x177820; cluster C01873
void Game_UpdateVoiceReference_C01873(gptr<void> self, uint64_t flag) {
    ::ga2::GuestFrame f(0x20); frame265(f,0,2,0x10);
    const auto bank=ptr265(bank265);
    const int32_t index=static_cast<int32_t>(self.addr);
    if(!flag) { C00932(bank,index); return; }
    if(load<uint32_t>(ptr265(status265).addr+
#if GA2_DISC_IS(EIGOU_1)
        0x4f0
#else
        0x450
#endif
        )) {
        (void)C00930(bank,index,gptr<const void>(static_cast<uint32_t>(flag)));
    } else if(Common_GetRangeEntryWord16(bank,index)&2u) {
        C00932(bank,index);
    }
}
#else
// orig zettai 0x16c340, mugen-2 0x16dde0; cluster C06833
void Game_UpdateModelVoice_C06833(gptr<void> self, uint64_t flag) {
    ::ga2::GuestFrame f(0x20); frame265(f,0,2,0x10);
    const auto bank=ptr265(bank265);
    if(!flag) { C00932(bank,static_cast<int32_t>(self.addr)); return; }
    if(Game_GetWord448(ptr265(status265)))
        (void)C06720(bank,static_cast<int32_t>(self.addr),gptr<const void>(static_cast<uint32_t>(flag)));
}
#endif

// orig zettai 0x16c050, mugen-1 0x176a18, mugen-2 0x16daf0, eigou-1 0x17a6d8, eigou-2 0x177538; cluster C01866
gptr<void> Game_CreateVoiceObject_C01866(gptr<void> self, uint64_t params, gptr<void> list) {
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame f(0x60); frame265(f,0x20,7,0x58);
#else
    ::ga2::GuestFrame f(0x70); frame265(f,0x30,6,0x60);
#endif
    auto obj=C00059(0x160);
    (void)Common_ConstructObjBase_C01461(obj,0x9d,kAddr_Game_EmptyFn1876,0);
    const uint32_t count=load<uint32_t>(counter265)+1u;
    store<uint32_t>(obj.addr+8,v1265);
    store<uint32_t>(obj.addr+0x2c,a1265);
    store<uint32_t>(obj.addr+0x24,v0265);
    store<uint32_t>(counter265,count);
    store<uint32_t>(obj.addr+0x50,kAddr_Game_ReleaseKeyAt60_C01877);
#if GA2_FAMILY_IS(A)
    Common_SetWordAndFloats4(gptr<void>(f.addr()),self.addr,1.f,::ga2::floatFromBits(0x3b03126e),0.f,0.f);
    uint32_t h=C06721(ptr265(bank265),static_cast<int32_t>(self.addr),params,0);
#else
    Common_SetWordAndFloats5(gptr<void>(f.addr()),self.addr,1.f,::ga2::floatFromBits(0x3b03126e),0.f,0.f,0.f);
    uint32_t h=C00931(ptr265(bank265),static_cast<int32_t>(self.addr),params,0);
#endif
    (void)C00910(gptr<void>(f.addr()),2);
    store<uint32_t>(obj.addr+0x60,h);
    (void)Common_MoveHandleNodeToList_C00092(list,load<uint32_t>(obj.addr+0x30));
    return obj;
}

// orig zettai 0x1654f8, mugen-1 0x16f7c8, mugen-2 0x166f98, eigou-1 0x173490, eigou-2 0x1702e8; cluster C01705
uint32_t Game_UpdateSlotAndMode_C01705(gptr<void> self, uint64_t mode, uint64_t sound) {
    ::ga2::GuestFrame f(0x20); frame265(f,0,2,0x10);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off=0x5e8;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t off=0x548;
#else
    constexpr uint32_t off=0x538;
#endif
    const auto slot=ptr265(self.addr+off);
    if(!slot.addr) return 0u;
    Game_StartSlotAndNotify_C01517(slot,sound);
    return Game_ReplaceReferencesByModeBit_C01521(ptr265(self.addr+off),mode);
}

namespace {
void refs265(gptr<void> self) {
#if GA2_FAMILY_IS(A)
    constexpr uint32_t idx=0xa4, mask=0xac, first=0xbc, second=0xd0, third=0xf8;
    constexpr uint32_t tableIndex=0x68, tableBase=0x90, indicator=0x7c;
#else
    constexpr uint32_t idx=0x194, mask=0x19c, first=0x1ac, second=0x1d4, third=0x224;
    constexpr uint32_t tableIndex=0x7c, tableBase=0x16c, indicator=0xa4;
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t zeroFloat=0x2fb93c;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t zeroFloat=0x309cec;
#else
    constexpr uint32_t zeroFloat=0x2fcd54;
#endif
#endif
    if(!Game_AnyLowFlagBelowIndex(self)) store<int32_t>(self.addr+idx,-1);
    int32_t selected=load<int32_t>(self.addr+idx);
    if(selected>=0 && !(load<uint32_t>(self.addr+mask)&(1u<<(static_cast<uint32_t>(selected)&31u))))
        Game_RotateMaskedSelection_C01483(self,1);
    auto word=[&](uint32_t off){return load<uint32_t>(self.addr+off);};
    auto replace=[&](uint32_t obj,uint32_t val){
        (void)Common_ReplaceReference_C00617(sx265(word(0x48)),sx265(obj),sx265(val));
    };
    for(uint32_t i=0;static_cast<int32_t>(i)<load<int32_t>(self.addr+0x50);++i) {
        #if GA2_FAMILY_IS(A)
        uint32_t p=word(0x10c+4u*(2u*i+word(tableBase+4*i)));
#else
        uint32_t p=word(0x364+4u*(2u*i+word(tableBase+4*i)));
#endif
#if !GA2_FAMILY_IS(A)
        if(p) {
#endif
            uint32_t a=word(first+4*i);
#if !GA2_FAMILY_IS(A)
            if(a) {
#endif
                uint32_t v=load<uint32_t>(p+4u*word(tableIndex+4*i));
#if !GA2_FAMILY_IS(A)
                if(!v) v=load<uint32_t>(p);
#endif
                replace(a,v);
#if !GA2_FAMILY_IS(A)
            }
#endif
            a=word(second+4*i);
#if !GA2_FAMILY_IS(A)
            if(a)
#endif
                replace(a,load<uint32_t>(p+0x10));
#if !GA2_FAMILY_IS(A)
        }
#endif
        uint32_t a3=word(third+4*i);
        if(a3) {
            const bool visible=word(indicator+4*i)!=0;
            (void)Cg_SetBit30(ptr265(self.addr+0x48),gptr<void>(a3),visible ? 1:0);
            if(visible) {
#if GA2_FAMILY_IS(A)
                constexpr uint32_t icons=0x138;
#else
                constexpr uint32_t icons=0x3b8;
#endif
                replace(word(third+4*i),word(icons+4u*word(indicator+4*i)));
            }
        }
#if !GA2_FAMILY_IS(A)
        const uint32_t fs[]={0xcc,0xcc,0xf4,0xf4,0x11c,0x11c,0x11c};
        const uint32_t os[]={0x24c,0x2c4,0x274,0x2ec,0x29c,0x314,0x33c};
        for(unsigned j=0;j<7;++j) {
            float x=::ga2::floatFromBits(word(fs[j]+4*i));
            float z=::ga2::floatFromBits(load<uint32_t>(zeroFloat));
            (void)Cg_SetBit30(ptr265(self.addr+0x48),ptr265(self.addr+os[j]+4*i),x==z?0:1);
        }
#endif
    }
    for(uint32_t i=0;static_cast<int32_t>(i)<load<int32_t>(self.addr+0x50);++i) {
#if GA2_FAMILY_IS(A)
        replace(word(0xe4+4*i),word(word(idx)==i?0x138:0x134));
#else
        replace(word(0x1fc+4*i),word(word(idx)==i?0x3b8:0x3b4));
#endif
    }
}
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x156e28, mugen-2 0x1588c0; cluster C06775
void Game_UpdateGroupReferences_C06775(gptr<void> self) {
    ::ga2::GuestFrame f(0x50); frame265(f,0,9,0x48);
    refs265(self);
}
#else
// orig mugen-1 0x15cbf8, eigou-1 0x15ec58, eigou-2 0x15d628; cluster C01474
void Game_UpdateGroupReferences_C01474(gptr<void> self) {
    ::ga2::GuestFrame f(0x70); frame265(f,0x10,9,0x58);
    auto *ctx=::ga2::g_env.ctx;
    const float saved=ctx->f[20];
    store<uint32_t>(f.addr()+0x60,::ga2::bitsOfFloat(saved));
    refs265(self);
    ctx->f[20]=saved;
}
#endif

namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t table265=0x2b64c0, interface265=0x2d481c, scene265=0x2d4810;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t table265=0x2d29c0, interface265=0x2f0e60, scene265=0x2f0e64;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t table265=0x2b7fc0, interface265=0x2d631c, scene265=0x2d6310;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t table265=0x2e0a40, interface265=0x2feff0, scene265=0x2feff4;
#else
constexpr uint32_t table265=0x2d3a40, interface265=0x2f1f20, scene265=0x2f1f24;
#endif
gptr<void> ensureTable265() {
    auto p=ptr265(table265);
    if(!p.addr) {
        p=C00059(0x144c); Common_InitRaHandleTables_C00077(p);
        store<uint32_t>(table265,p.addr);
    }
    return p;
}
gptr<void> ensureInterface265() {
    auto p=ptr265(interface265);
    if(!p.addr) {
#if GA2_DISC_IS(EIGOU_1)
        p=C00059(0x4c);
#else
        p=C00059(0x48);
#endif
        AdvMode_CIntefaceMgr_CIntefaceMgr(p);
        store<uint32_t>(interface265,p.addr);
    }
    return p;
}
gptr<void> lookup265(uint32_t index) {
    auto t=ensureTable265();
    auto m=ensureInterface265();
    return gptr<void>(HandleTable_GetValue(t,Game_GetTableWord4OrDefault(m,index)));
}
void ensureScene265() {
    auto p=ptr265(scene265);
    if(!p.addr) {
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2) || GA2_DISC_IS(MUGEN_1)
    p=C00059(0x88);
#else
    p=C00059(0x84);
#endif
    Game_InitObject2D6308(p);
    store<uint32_t>(scene265,p.addr);
    }
    Game_SetFlag8AndRefresh_C03964(p,1);
}
}

// orig zettai 0x1fde38, mugen-1 0x217480, mugen-2 0x1ff8e0, eigou-1 0x224030, eigou-2 0x2182f0; cluster C04050
void Game_SetInterfaceScene_C04050(gptr<void> self, gptr<void> object, uint64_t mode) {
#if GA2_DISC_IS(EIGOU_2)
    ::ga2::GuestFrame f(0x50); frame265(f,0,9,0x48);
#else
    ::ga2::GuestFrame f(0x40); frame265(f,0,7,0x38);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t state=Game_GetWord1F0(object);
#else
    const uint32_t state=static_cast<uint32_t>(Game_GetWord_C01540(object));
#endif
#if GA2_DISC_IS(EIGOU_2)
    if(state!=28 && state!=47) return;
#else
    if(state!=28) return;
#endif
    if(mode>1) return;
    bool start=mode==1;
    if(!start) {
        auto slot=lookup265(10u
#if GA2_DISC_IS(EIGOU_1)
            +1u
#endif
        );
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        start=Game_GetWord_C01540(slot)!=0;
#else
        start=Game_GetWord1F0(slot)!=0;
#endif
        if(!start) {
            uint32_t flags=load<uint32_t>(self.addr+0x48);
            if(!(flags&1u)) {
                store<uint32_t>(self.addr+0x48,flags|1u);
                ensureScene265();
            }
            store<uint32_t>(self.addr+0x48,load<uint32_t>(self.addr+0x48)|
#if GA2_DISC_IS(EIGOU_2)
                (state==47u ? 4u : 2u)
#else
                2u
#endif
            );
#if GA2_DISC_IS(ZETTAI)
                Game_FadeOutBgm_C06709(ptr265(bg265),0.5f);
#else
                Common_BgmMgrStop_C00705(ptr265(bg265),0.5f);
#endif
            Common_SetBlendDefault(ptr265(bg265+4),2,0);
        }
    }
    if(start) {
        Game_StartSlotAndNotify_C01517(lookup265(9),0);
        (void)Game_ReplaceReferencesByModeBit_C01521(lookup265(9),3);
    }
    Game_SetWordPair1FC(lookup265(10u
#if GA2_DISC_IS(EIGOU_1)
        +1u
#endif
    ),0,0);
}
GA2_END_DISC_NS
