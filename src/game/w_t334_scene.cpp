// Wave 80: crest construction and scene selection.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t117.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/fpu.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlots334[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t handles334[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t event334[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t eventSize334[]{0xf8,0x100,0xf8,0x138,0x100};
constexpr uint32_t sceneWord334[]{0x5d74,0x7444,0x5d7c,0x77bc,0x7448};
uint32_t scene334() {
    const uint32_t slot=sceneSlots334[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return scene;
}
uint64_t signed334(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x176db8, mugen-2 0x178858; cluster C06872
// Construct the crest and install its three table pointers.
void C06872(gptr<void> self) {
    ::ga2::GuestFrame f(0x10);
    w114::save(f,0,16); w114::save(f,8,31);
    CUnitCrest_Init_C06860(self);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t crest=0x2d5308, table=0x2d5368, other=0x2d5380;
#else
    constexpr uint32_t crest=0x2d6e50, table=0x2d6eb0, other=0x2d6ec8;
#endif
    store<uint32_t>(self.addr+0x2c,table);
    store<uint32_t>(self.addr+8,crest);
    store<uint32_t>(self.addr+0x24,other);
}
#endif

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x16ed18, eigou-1 0x171b50, eigou-2 0x16f838; cluster C01675
// Find the first scene entry matching the supplied word.
uint32_t C01675(gptr<void> self,uint64_t key) {
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,31);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t state=0x760, limit=13, words=0x30b788;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t state=0x680, limit=7, words=0x2fd1a8;
#else
    constexpr uint32_t state=0x680, limit=7, words=0x2fe5d8;
#endif
    // The original starts its loop counter at one and skips null slots.
    for(uint32_t i=0;i<limit;++i) {
        const uint32_t entry=load<uint32_t>(self.addr+0x17c+4*i);
        if(!entry) continue;
        if(signed334(load<uint32_t>(entry+state))!=key) continue;
        const uint32_t index=load<uint32_t>(entry+0x170);
        if(index-1u>=6u) return 2;
        const uint32_t object=load<uint32_t>(scene334()+0x1c);
        return Game_GetIndexedWord(Game_AddressOf5C54(gptr<void>(object)),
                                   static_cast<int32_t>(load<uint32_t>(words+4*index)));
    }
    return 0;
}
#endif

// orig zettai 0x1f8e68, mugen-1 0x212420, mugen-2 0x1fa910, eigou-1 0x21eb40, eigou-2 0x213180; cluster C03975
// Copy the scene halfword and the resolved event word into the output.
void C03975(gptr<void> out) {
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,31);
    const uint32_t object=load<uint32_t>(scene334()+0x1c);
    const uint32_t handleSlot=handles334[GA2_DISC];
    uint32_t handles=load<uint32_t>(handleSlot);
    store<uint16_t>(out.addr,load<uint16_t>(object+sceneWord334[GA2_DISC]));
    store<uint16_t>(out.addr+2,load<uint16_t>(object+sceneWord334[GA2_DISC]+2));
    if(!handles) {
        handles=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handles));
        store<uint32_t>(handleSlot,handles);
    }
    const uint32_t eventSlot=event334[GA2_DISC];
    uint32_t event=load<uint32_t>(eventSlot);
    if(!event) {
        event=C00059(eventSize334[GA2_DISC]).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(eventSlot,event);
    }
    const uint32_t key=Game_GetTableWord14(gptr<void>(event),4);
    const uint32_t value=HandleTable_GetValue(gptr<void>(handles),key);
    store<uint16_t>(out.addr+4,static_cast<uint16_t>(Game_GetWord228(gptr<void>(value))));
}

namespace {
// The scene command has different record layouts on the five discs.
struct Layout334 {
    uint32_t selector, firstSource, extraSource, parts, initialParts, totalParts;
    uint32_t rect, refs, target, chosen, count, mode, clear;
    uint32_t table, fallback, pair, flagOffset, mask;
    uint32_t fade, bgm;
};
#if GA2_DISC_IS(ZETTAI)
constexpr Layout334 layout{0x44,0x10,0x1c,0x28,4,5,0,0x3c,0x54,0x58,0x5c,0x68,0x6c,
    0,0x2bcfb0,0x285ad0,4,0x20,0x2b68f4,0x2b68f0};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Layout334 layout{0x48,0x10,0x20,0x28,5,6,0,0x40,0x58,0x5c,0x60,0x68,0x6c,
    0x2dee90,0x2beacc,0x287590,0xc,0x20,0x2b83f4,0x2b83f0};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Layout334 layout{0x68,0x10,0x18,0x20,5,6,0x38,0x60,0x78,0x7c,0x80,0x88,0x8c,
    0x307da0,0x2e7594,0x2ae660,0xc,0x40,0x2e0e74,0x2e0e70};
#elif GA2_DISC_IS(EIGOU_2)
constexpr Layout334 layout{0x80,0x18,0x20,0x28,6,8,0x48,0x78,0x90,0x94,0x98,0xa0,0xa4,
    0x2fae50,0x2da59c,0x2a2960,0xc,0x40,0x2d3e74,0x2d3e70};
#else
constexpr Layout334 layout{0x80,0x18,0x20,0x28,6,8,0x48,0x78,0x90,0x94,0x98,0xa0,0xa4,
    0x2f9b20,0x2d94f4,0x2a18e0,0xc,0x40,0x2d2df4,0x2d2df0};
#endif
uint32_t word334(uint32_t self,uint32_t offset) { return load<uint32_t>(self+offset); }
void put334(uint32_t self,uint32_t offset,uint32_t value) { store<uint32_t>(self+offset,value); }
gptr<void> pointer334(uint32_t self,uint32_t offset) { return gptr<void>(word334(self,offset)); }
void initializeParts334(uint32_t self,const ::ga2::GuestFrame &frame) {
    const uint32_t scene=scene334();
    const uint32_t flags=word334(word334(scene,0x1c),layout.flagOffset);
    put334(self,layout.selector,(flags&layout.mask)?1u:0u);
    for(uint32_t i=0;i<(GA2_DISC_IS(MUGEN_2)?layout.initialParts:layout.totalParts);++i) {
        const uint32_t source=(i<layout.initialParts || GA2_DISC_IS(MUGEN_2))?layout.firstSource:layout.extraSource;
        const uint32_t selector=word334(self,layout.selector);
        const auto part=Cg_FindPart(pointer334(self,0xc),pointer334(self,source+4*selector),static_cast<int32_t>(i));
        put334(self,layout.parts+4*i,part.addr);
        if(layout.rect && i<layout.initialParts) {
            if(i==0) {
                (void)Cg_GetRect(pointer334(self,0xc),part,frame.ptr<float>(0));
                store<float>(self+layout.rect,0.f);
                store<float>(self+layout.rect+4,0.f);
            } else {
                (void)Cg_GetRect(pointer334(self,0xc),part,frame.ptr<float>(0x10));
                store<float>(self+layout.rect+8*i,load<float>(frame.addr()+0x10)-load<float>(frame.addr()));
                store<float>(self+layout.rect+8*i+4,load<float>(frame.addr()+0x14)-load<float>(frame.addr()+4));
            }
        }
    }
#if GA2_DISC_IS(MUGEN_2)
    // This disc stores the fifth part from the alternate source after the sixth part.
    const auto sixth=Cg_FindPart(pointer334(self,0xc),pointer334(self,layout.firstSource+4*word334(self,layout.selector)),5);
    put334(self,layout.parts+4*(layout.initialParts-1),sixth.addr);
    const uint32_t alternateSelector=word334(self,layout.selector);
    const auto alternate=Cg_FindPart(pointer334(self,0xc),pointer334(self,layout.extraSource+4*alternateSelector),4);
    put334(self,layout.parts+4*layout.initialParts,alternate.addr);
    const auto extra=alternate;
#else
    const auto extra=pointer334(self,layout.parts+4*layout.initialParts);
#endif
    if(extra.addr) Cg_SetPair(pointer334(self,0xc),extra,layout.pair,self);
    const auto first=pointer334(self,layout.parts);
    uint32_t ref=Common_GetWord28IfState0(word334(self,0xc),first);
    put334(self,layout.refs,ref);
    ref=Common_GetWord28IfState0(word334(self,0xc),pointer334(self,layout.parts+8));
    put334(self,layout.refs+4,ref);
    if(word334(self,layout.refs)) Axl_AddRef(pointer334(self,layout.refs));
    if(word334(self,layout.refs+4)) Axl_AddRef(pointer334(self,layout.refs+4));
    const int32_t target=static_cast<int32_t>(word334(self,layout.target));
    if(!layout.table || GA2_DISC_IS(MUGEN_2)) {
        if(target>=0) put334(self,layout.chosen,static_cast<uint32_t>(target));
        else if(load<uint32_t>(layout.fallback)) put334(self,layout.chosen,1);
    } else {
        if(target<0) {
            if(load<uint32_t>(layout.fallback)) put334(self,layout.chosen,1);
            return;
        }
        const uint32_t selector=word334(self,layout.selector);
        put334(self,layout.chosen,0);
        const uint32_t stride=(GA2_DISC_IS(MUGEN_2)||GA2_DISC_IS(EIGOU_1))?5u:6u;
        if(load<uint32_t>(layout.table+4*stride*selector)==static_cast<uint32_t>(target)) return;
        const int32_t count=static_cast<int32_t>(word334(self,layout.count+4*selector));
        uint32_t i=1;
        for(;static_cast<int32_t>(i)<count;++i) {
            if(load<uint32_t>(layout.table+4*(stride*selector+i))==static_cast<uint32_t>(target)) {
                put334(self,layout.chosen,i);
                return;
            }
        }

    }
}
}

// orig zettai 0x13b988, mugen-1 0x13c7a0, mugen-2 0x13c3e8, eigou-1 0x13c908, eigou-2 0x13d680; cluster C01012
// Resolve the scene parts on first use, switch their references, and apply the music settings.
void C01012(gptr<void> self) {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,31);
#elif GA2_DISC_IS(EIGOU_2)
    ::ga2::GuestFrame f(0x70);
    for(unsigned i=0;i<7;++i) w114::save(f,0x20+8*i,16+i);
    w114::save(f,0x58,31);
    uint32_t saved; std::memcpy(&saved,&::ga2::g_env.ctx->f[20],4); store<uint32_t>(f.addr()+0x60,saved);
#else
    ::ga2::GuestFrame f(0x60);
    for(unsigned i=0;i<(GA2_DISC_IS(EIGOU_1)?5u:6u);++i) w114::save(f,0x20+8*i,16+i);
    w114::save(f,GA2_DISC_IS(EIGOU_1)?0x48:0x50,31);
    uint32_t saved; std::memcpy(&saved,&::ga2::g_env.ctx->f[20],4); store<uint32_t>(f.addr()+(GA2_DISC_IS(EIGOU_1)?0x50:0x58),saved);
#endif
    const uint32_t p=self.addr;
    if(static_cast<int32_t>(word334(p,layout.selector))<0) initializeParts334(p,f);
    put334(p,layout.clear,0);
    put334(p,layout.mode,GA2_DISC_IS(MUGEN_2)?5u:4u);
    put334(p,layout.selector+8,0);
    uint32_t index=0;
    auto source=[&](uint32_t i) { return pointer334(p,0x10+4*i); };
    auto manager=[&] { return pointer334(p,0xc); };
    (void)Cg_SetVisible(manager(),source(word334(p,layout.selector)),0);
#if GA2_DISC_IS(MUGEN_2)
    // The intro animation is the object polled by C01013, separate from the menu.
    auto intro=[&] { return pointer334(p,0x18+4*word334(p,layout.selector)); };
    (void)Cg_SetVisible(manager(),intro(),0);
    (void)Cg_Start(0.f,manager(),intro(),1);
#else
    (void)Cg_Start(0.f,manager(),source(word334(p,layout.selector)),1);
#endif
    (void)Cg_SetVisible(manager(),pointer334(p,(GA2_DISC_IS(ZETTAI)?0x1cu:GA2_DISC_IS(EIGOU_1)?0x18u:0x20u)+4*word334(p,layout.selector)),0);
    for(;;) {
        const uint32_t selector=word334(p,layout.selector);
        if(static_cast<int32_t>(index)>=static_cast<int32_t>(word334(p,layout.count+4*selector))) break;
        uint32_t part=index;
        if(layout.table) {
            const uint32_t stride=(GA2_DISC_IS(MUGEN_2)||GA2_DISC_IS(EIGOU_1))?5u:6u;
            const uint32_t row=stride*selector+index;
            part=load<uint32_t>(layout.table+4*row);
        }
        const uint32_t ref=layout.refs+(word334(p,layout.chosen)==index?0:4);
        Common_ReplaceReference_C00617(signed334(word334(p,0xc)),signed334(pointer334(p,(GA2_DISC_IS(EIGOU_1)?0x20u:0x28u)+4*part).addr),
                                      signed334(word334(p,ref)));
        ++index;
    }
#if !GA2_FAMILY_IS(A)
    ::ga2::g_env.ctx->f[20]=0.f;
#endif
    Common_InitFade(gptr<void>(load<uint32_t>(layout.fade)));
    (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(load<uint32_t>(layout.bgm)),
                static_cast<int64_t>(static_cast<int32_t>(word334(p,layout.mode+8))),1,0.5f,0.f);
#if !GA2_FAMILY_IS(A)
    Common_SetTailVolumeBoth_C00701(gptr<void>(load<uint32_t>(layout.bgm)),
                                   static_cast<int32_t>(word334(p,layout.mode+12)),0.f);
#endif
#if !GA2_FAMILY_IS(A)
    std::memcpy(&::ga2::g_env.ctx->f[20],&saved,4);
#endif
}
GA2_END_DISC_NS
