// t257: scene selection and effect transitions.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t145.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t124.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
int32_t rem257(int32_t a, int32_t b, uint32_t branch) {
    if (b == 0) trap::breakAt(branch + 4u, branch);
    return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(trap::divLo(a,b)) * static_cast<uint32_t>(b));
}
}

// orig zettai 0x146e68, mugen-1 0x149ca0, mugen-2 0x147710, eigou-1 0x14b148, eigou-2 0x14a868; cluster C01194
// Rotate the selection, refresh references and optionally play clip 1.
void Game_RotateSelection_C01194(gptr<void> self, int64_t direction, uint64_t sound) {
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t idx=0x10cu, count=0x110u, reset=0x114u;
#else
    constexpr uint32_t idx=0xf8u, count=0xfcu, reset=0x100u;
#endif
    const int32_t n=load<int32_t>(self.addr+count), old=load<int32_t>(self.addr+idx);
    const int32_t v=direction<0 ? rem257(static_cast<int32_t>(static_cast<uint32_t>(old)+static_cast<uint32_t>(n)-1u),n,kAddr_Game_RotateSelection_C01194+0x20u)
        : rem257(static_cast<int32_t>(static_cast<uint32_t>(old)+1u),n,kAddr_Game_RotateSelection_C01194+0x48u);
    store<int32_t>(self.addr+idx,v); store<uint32_t>(self.addr+reset,0u);
    Game_UpdateSelectionReferences_C01128(self);
    if(sound) (void)Common_C00842(1);
}

// orig zettai 0x157680, mugen-1 0x15d728, mugen-2 0x159118, eigou-1 0x15f788, eigou-2 0x15e158; cluster C01483
// Step through the enabled bits until a selection is found or the start is reached.
void Game_RotateMaskedSelection_C01483(gptr<void> self, uint64_t forward) {
    ::ga2::GuestFrame f(0x10u); w114::save(f,0u,w114::kRa);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t idx=0xa4u, mask=0xacu;
#else
    constexpr uint32_t idx=0x194u, mask=0x19cu;
#endif
    const uint32_t initial=load<uint32_t>(self.addr+idx);
    uint32_t cur=initial;
    do {
        const int32_t n=load<int32_t>(self.addr+0x50u);
        if(forward) {
            if(static_cast<int32_t>(cur)<0) cur=0u;
            else cur=static_cast<uint32_t>(rem257(static_cast<int32_t>(cur+1u),n,kAddr_Game_RotateMaskedSelection_C01483+0x38u));
        } else {
            if(static_cast<int32_t>(cur)<0) cur=static_cast<uint32_t>(n)-1u;
            else cur=static_cast<uint32_t>(rem257(static_cast<int32_t>(cur+static_cast<uint32_t>(n)-1u),n,kAddr_Game_RotateMaskedSelection_C01483+0x90u));
        }
        store<uint32_t>(self.addr+idx,cur);
        if((load<uint32_t>(self.addr+mask)&(1u<<(cur&31u)))!=0u) break;
    } while(cur!=initial);
    if(cur!=initial) (void)Common_C00842(0);
}

// orig zettai 0x146d98, mugen-1 0x149bd0, mugen-2 0x147660, eigou-2 0x14a798; cluster C06749
// Advance the six entries and set the rounded duration.
#if !GA2_DISC_IS(EIGOU_1)
void Game_RotateSixEntries_C06749(gptr<void> self, int64_t direction, uint64_t sound) {
#if GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame f(0x10u); w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kRa);
#else
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kS1); w114::save(f,0x10u,w114::kRa);
#endif
    const uint32_t sum=load<uint32_t>(self.addr+0xf4u)+(direction<0?5u:1u);
    const int32_t idx=trap::divLo(static_cast<int32_t>(sum),6);
    const uint32_t rem=sum-static_cast<uint32_t>(idx)*6u;
    store<uint32_t>(self.addr+0xf4u,rem); store<uint32_t>(self.addr+0xf8u,0u); store<uint32_t>(self.addr+0x100u,0u);
    const uint32_t ptr=load<uint32_t>(self.addr+0x108u)+rem*16u;
    const int32_t duration=trap::divLo(static_cast<int32_t>(load<uint32_t>(ptr+8u)+5u),6);
    store<int32_t>(self.addr+0xfcu,duration);
#if !GA2_DISC_IS(MUGEN_2)
    Game_UpdateSelectionReferences_C01128(self);
    (void)Game_CallSlotObjectMethod_C01225(gptr<void>(load<uint32_t>(self.addr)),5u,0u,rem);
#endif
    if(sound) (void)Common_C00842(1);
}
#endif

// orig zettai 0x147270, mugen-1 0x14a0a8, mugen-2 0x147b18, eigou-2 0x14ac70; cluster C06750
// Advance by the supplied stride past entries marked 2.
#if !GA2_DISC_IS(EIGOU_1)
void Game_SkipMarkedEntries_C06750(gptr<void> self, int32_t stride) {
    ::ga2::GuestFrame f(0x10u); w114::save(f,0u,w114::kRa);
    #if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t index=0x88u, base=0x78u;
#else
    constexpr uint32_t index=0x8cu, base=0x7cu;
#endif
    uint32_t idx=load<uint32_t>(self.addr+index)+static_cast<uint32_t>(stride);
    while(idx<4u) {
        const uint32_t value=load<uint32_t>(self.addr+base+idx*4u);
        if(value!=2u) {
            store<uint32_t>(self.addr+index,idx);
            (void)Game_ReplaceFourReferences_C06754(self); (void)Common_C00842(0); return;
        }
        idx+=static_cast<uint32_t>(stride);
    }
}

#endif

// orig zettai 0x1f8430, mugen-1 0x2119e8, mugen-2 0x1f9ed8, eigou-1 0x21e080, eigou-2 0x212748; cluster C03951
// Reset the slots and play clip 9.
void Game_ResetSlotsAndPlay_C03951(gptr<void> self) {
    ::ga2::GuestFrame f(0x10u); w114::save(f,0u,w114::kRa);
    Game_ResetSlotObjects_C03925(gptr<void>(load<uint32_t>(self.addr+0x10u))); (void)Common_C00842(9);
}

// orig zettai 0x1f8900, mugen-1 0x211eb8, mugen-2 0x1fa3a8, eigou-1 0x21e550, eigou-2 0x212c18; cluster C03970
// Set the two flag bits, refresh and store the word at +0x84.
void Game_SetFlagsAndPlay_C03970(gptr<void> self, uint32_t word) {
    ::ga2::GuestFrame f(0x20u); w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kS1); w114::save(f,0x10u,w114::kRa);
    store<uint32_t>(self.addr+4u,load<uint32_t>(self.addr+4u)|0x60u);
    Game_SetRaNodeAndInterfaceFlags_C03941(self);
#if GA2_FAMILY_IS(A)
    store<uint32_t>(self.addr+0x80u,word);
#else
    store<uint32_t>(self.addr+0x84u,word);
#endif
     (void)Common_C00842(6);
}

// orig zettai 0x1585a8, mugen-1 0x15e9f8, mugen-2 0x15a040, eigou-1 0x160a58, eigou-2 0x15f428; cluster C01517
// Start the CG slot and notify the callback when not already active.
void Game_StartSlotAndNotify_C01517(gptr<void> self, uint64_t sound) {
    ::ga2::GuestFrame f(0x20u); w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kS1); w114::save(f,0x10u,w114::kRa);
    if(Game_GetBit0OfWord6C(self)!=0u) return;
    store<uint32_t>(self.addr+0x74u,0xffffffffu);
    store<uint32_t>(self.addr+0x6cu,(load<uint32_t>(self.addr+0x6cu)&0xffffffe9u)|8u);
    (void)Game_RotateIndexAndReplaceRefs_C01510(self,1u);
    (void)Cg_Start(0.0f,gptr<void>(load<uint32_t>(self.addr+0x48u)),gptr<void>(load<uint32_t>(self.addr+0x50u)),1);
    store<uint32_t>(self.addr+0x6cu,load<uint32_t>(self.addr+0x6cu)|1u);
    const uint32_t cb=load<uint32_t>(self.addr+0x78u);
    if(cb) ::ga2::call<void(gptr<void>,int32_t,uint32_t)>(cb,self,3,load<uint32_t>(self.addr+0x7cu));
    if(sound) (void)Common_C00842(3);
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x153348, eigou-1 0x154ea0, eigou-2 0x153f60; cluster C01330
// Clear visible bits on the selected objects, reset state and play clip 11.
void Game_ClearSelectionBits_C01330(gptr<void> self) {
    ::ga2::GuestFrame f(0x10u); w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t a=0x120u,b=0x124u,c=0x128u,d=0x12cu,x=0x1a0u,y=0x1a4u,z=0x10cu;
#else
    constexpr uint32_t a=0xecu,b=0xf0u,c=0xf4u,d=0xf8u,x=0x168u,y=0x16cu,z=0xd8u;
#endif
    if(load<uint32_t>(self.addr+c)<load<uint32_t>(self.addr+a))
        (void)Cg_SetBit30(gptr<void>(load<uint32_t>(self.addr+4u)),gptr<void>(load<uint32_t>(self.addr+x)),1);
    if(load<uint32_t>(self.addr+b)<load<uint32_t>(self.addr+d))
        (void)Cg_SetBit30(gptr<void>(load<uint32_t>(self.addr+4u)),gptr<void>(load<uint32_t>(self.addr+y)),1);
    (void)Unknown_C00592(load<uint32_t>(self.addr+4u),load<uint32_t>(self.addr+0xcu),0u);
    store<uint32_t>(self.addr+z,0u); (void)Common_C00842(11);
}
#endif

// orig zettai 0x158e68, mugen-1 0x15f318, mugen-2 0x15a900, eigou-1 0x161378, eigou-2 0x15fd48; cluster C01530
namespace {
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t flag257=0x24cu, index257=0x254u, count257=0x258u, current257=0x25cu, callback257=0x260u, arg257=0x264u, table257=0x158u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr uint32_t flag257=0x1ecu, index257=0x1f4u, count257=0x1f8u, current257=0x1fcu, callback257=0x200u, arg257=0x204u, table257=0x128u;
#else
constexpr uint32_t flag257=0x1e8u, index257=0x1f0u, count257=0x1f4u, current257=0x1f8u, callback257=0x1fcu, arg257=0x200u, table257=0x124u;
#endif
uint32_t slot257(gptr<void> self) {
    return load<uint32_t>(self.addr+table257+load<uint32_t>(self.addr+index257)*4u);
}
void notify257(gptr<void> self,int32_t event) {
    const uint32_t cb=load<uint32_t>(self.addr+callback257);
    if(cb) ::ga2::call<void(gptr<void>,int32_t,int64_t)>(cb,self,event,static_cast<int64_t>(load<int32_t>(self.addr+arg257)));
}
void refs257(gptr<void> self,bool zero) {
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    (void)zero;
    Game_ReplaceReferencesByMode_C01528(self);
#else
    auto lwSigned=[&](uint32_t off) -> uint64_t {
        return static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(self.addr+off)));
    };
    (void)Common_ReplaceReference_C00617(lwSigned(0x48u),lwSigned(0x50u),lwSigned(zero?0x60u:0x5cu));
    (void)Common_ReplaceReference_C00617(lwSigned(0x48u),lwSigned(0x54u),lwSigned(zero?0x5cu:0x60u));
#endif
}
void start257(gptr<void> self,int mode) {
    (void)Cg_Start(0.0f,gptr<void>(load<uint32_t>(self.addr+0x48u)),gptr<void>(slot257(self)),mode);
}
}

// Find the parts for the selected record and start its first change.
void Game_BeginCgSlotChange_C01530(gptr<void> self,int32_t index,int32_t count,uint64_t sound) {
    ::ga2::GuestFrame f(0x30u);
    w114::save(f,0,w114::kS0); w114::save(f,8,w114::kS1); w114::save(f,0x10,w114::kS2);
    w114::save(f,0x18,w114::kS3); w114::save(f,0x20,w114::kS4); w114::save(f,0x28,w114::kRa);
    if(Game_GetBit0OfWord1E8(self)) return;
    store<uint32_t>(self.addr+current257,0); store<int32_t>(self.addr+index257,index); store<int32_t>(self.addr+count257,count);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t n=3;
#else
    constexpr uint32_t n=4;
#endif
    for(uint32_t i=0;i<n;++i) {
        auto part=Cg_FindPart(gptr<void>(load<uint32_t>(self.addr+0x48u)),gptr<void>(slot257(self)),static_cast<int32_t>(i));
        store<uint32_t>(self.addr+0x50u+4u*i,part.addr);
    }
    uint32_t current=0;
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    // The scan skips slot 2: the branches at 0x16143c, 0x15f3dc and 0x15fe0c advance the
    // cursor without loading that slot.
    if(load<uint32_t>(self.addr+0x50u)) {
        current=1;
        if(load<uint32_t>(self.addr+0x54u)) {
            current=2;
            if(load<uint32_t>(self.addr+0x5cu)) current=3;
        }
    }
#else
    if(load<uint32_t>(self.addr+0x50u)) {
        do {
            ++current;
            if(current>=n-1u || !load<uint32_t>(self.addr+0x50u+current*4u)) break;
        } while(true);
    }
#endif
    store<uint32_t>(self.addr+current257,current);
    if(load<int32_t>(self.addr+count257)>=static_cast<int32_t>(current))
        store<uint32_t>(self.addr+count257,current-1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const bool zero=load<uint32_t>(self.addr+count257)==0u;
    auto lwSigned=[&](uint32_t off) -> uint64_t {
        return static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(self.addr+off)));
    };
    (void)Common_ReplaceReference_C00617(lwSigned(0x48u),lwSigned(0x50u),lwSigned(zero?0x60u:0x5cu));
    (void)Common_ReplaceReference_C00617(lwSigned(0x48u),lwSigned(0x54u),lwSigned(zero?0x5cu:0x60u));
#else
    Game_ReplaceReferencesByMode_C01528(self);
#endif
    start257(self,1);
    store<uint32_t>(self.addr+flag257,1u);
    const uint32_t cb=load<uint32_t>(self.addr+callback257);
    if(cb)
        ::ga2::call<void(gptr<void>,int32_t,int64_t)>(cb,self,3,static_cast<int64_t>(load<int32_t>(self.addr+arg257)));
    current=load<uint32_t>(self.addr+current257);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if(current==2u && sound) (void)Common_C00842(4);
#elif GA2_DISC_IS(EIGOU_1)
    if(static_cast<int32_t>(current)>=2 && sound) (void)Common_C00842(static_cast<int32_t>(load<uint32_t>(self.addr+0x268u)));
#else
    if(static_cast<int32_t>(current)>=2 && sound) (void)Common_C00842(4);
#endif
}

// orig zettai 0x158b30, mugen-1 0x15f070, mugen-2 0x15a5c8, eigou-1 0x1610d0, eigou-2 0x15faa0; cluster C01529
// Each disc saves s0, s1 and ra in the 0x20-byte frame. On eigou-1 the
// cluster size used by the frame scanner extends into the C01530 prologue.
void Game_UpdateCgSlotChange_C01529(gptr<void> self) {
    ::ga2::GuestFrame f(0x20u); w114::save(f,0,w114::kS0); w114::save(f,8,w114::kS1); w114::save(f,0x10,w114::kRa);
    if(!Game_GetBit0OfWord1E8(self)) return;
    uint32_t flags=load<uint32_t>(self.addr+flag257);
    if(flags&6u) {
        if(Cg_TestVisible(gptr<void>(load<uint32_t>(self.addr+0x48u)),gptr<void>(slot257(self)))) return;
        notify257(self,(flags&2u)?0:1); Game_EndCgSlotChange_C01531(self); return;
    }
    if(load<int32_t>(self.addr+current257)<1) return;
    const auto children=gptr<void>(load<uint32_t>(self.addr+0x4cu));
    bool changed=false;
    if(Common_DispatchKeyToObjects_C00361(children,4)) {
        const uint32_t next=load<uint32_t>(self.addr+count257)+1u;
        if(static_cast<int32_t>(next)<load<int32_t>(self.addr+current257)) {
            store<uint32_t>(self.addr+count257,next);
            refs257(self,next==0u);
            changed=true;
        }
    } else if(Common_DispatchKeyToObjects_C00361(children,3)) {
        const int32_t cur=load<int32_t>(self.addr+count257);
        if(cur>0) {
            store<int32_t>(self.addr+count257,cur-1);
            refs257(self,cur==1);
            changed=true;
        }
    }
    // The boundary branches jump directly to the confirm/cancel check.
    if(changed) {
        notify257(self,2);
        (void)Common_C00842(0);
    }
    if(load<int32_t>(self.addr+current257)<1) return;
    if(Common_DispatchKeyToObjects_C00361(children,5)) {
        store<uint32_t>(self.addr+flag257,load<uint32_t>(self.addr+flag257)|2u);
        start257(self,2);
        const int32_t cur=load<int32_t>(self.addr+count257);
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t soundOffset=cur==1 && load<int32_t>(self.addr+current257)==2 ? 0x274u : 0x270u;
        (void)Common_C00842(static_cast<int32_t>(load<uint32_t>(self.addr+soundOffset)));
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        (void)Common_C00842(cur==1 && load<int32_t>(self.addr+current257)==2 ? 5 : 1);
#else
        (void)Common_C00842(cur==1 ? 5 : 1);
#endif
    } else if(Common_DispatchKeyToObjects_C00361(children,6)) {
        store<uint32_t>(self.addr+count257,1);
        store<uint32_t>(self.addr+flag257,load<uint32_t>(self.addr+flag257)|4u);
        refs257(self,false);
        start257(self,2);
#if GA2_DISC_IS(EIGOU_1)
        (void)Common_C00842(static_cast<int32_t>(load<uint32_t>(self.addr+0x274u)));
#else
        (void)Common_C00842(5);
#endif
    }
}

// orig zettai 0x1581d8, mugen-1 0x15e628, mugen-2 0x159c70, eigou-1 0x160688, eigou-2 0x15f058; cluster C01511
void Game_UpdateSysMenu_C01511(gptr<void> self) {
    ::ga2::GuestFrame f(0x20u); w114::save(f,0,w114::kS0); w114::save(f,8,w114::kS1); w114::save(f,0x10,w114::kRa);
    auto children=gptr<void>(load<uint32_t>(self.addr+0x4cu));
    const uint32_t active=Game_GetBit0OfWord6C(self);
    uint32_t flags=load<uint32_t>(self.addr+0x6cu);
    auto notify=[&](int32_t event) {
        const uint32_t cb=load<uint32_t>(self.addr+0x78u);
        if(cb) ::ga2::call<void(gptr<void>,int32_t,int64_t)>(cb,self,event,static_cast<int64_t>(load<int32_t>(self.addr+0x7cu)));
    };
    if(!active) {
        if((flags&0x10u) && !Cg_TestVisible(gptr<void>(load<uint32_t>(self.addr+0x48u)),gptr<void>(load<uint32_t>(self.addr+0x50u)))) {
            notify(5); store<uint32_t>(self.addr+0x6cu,load<uint32_t>(self.addr+0x6cu)&~0x10u);
        }
        return;
    }
    if(flags&2u) { notify(0); (void)Game_StartCgSlotObject_C01518(self.addr); }
    else if(flags&4u) { notify(1); (void)Game_StartCgSlotObject_C01518(self.addr); }
    else {
        int direction=-1;
        if(Common_AnyChildVfn20ByIndex_C00363(children,1)) direction=0;
        else if(Common_AnyChildVfn20ByIndex_C00363(children,2)) direction=1;
        if(direction>=0) { (void)Game_RotateIndexAndReplaceRefs_C01510(self,direction); notify(2); (void)Common_C00842(0); }
        if(Common_DispatchKeyToObjects_C00361(children,5)) {
            store<uint32_t>(self.addr+0x6cu,load<uint32_t>(self.addr+0x6cu)|2u); (void)Common_C00842(1);
        } else if(Common_DispatchKeyToObjects_C00361(children,6) ||
                 (!(load<uint32_t>(self.addr+0x6cu)&8u) && Common_DispatchKeyToObjects_C00361(children,8))) {
            store<uint32_t>(self.addr+0x6cu,load<uint32_t>(self.addr+0x6cu)|4u); (void)Common_C00842(2);
        }
    }
    store<uint32_t>(self.addr+0x6cu,load<uint32_t>(self.addr+0x6cu)&~8u);
}

// orig zettai 0x14e838, mugen-1 0x152310, mugen-2 0x14f0a0, eigou-1 0x153c10, eigou-2 0x152f28; cluster C01318
// Advance the five numeric displays at the accumulated time threshold.
void Game_StepNumberDisplay_C01318(float dt,gptr<void> self,int64_t fast) {
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t idx=0x15cu, count=0x160u, scale=0x164u, phase=0x168u, acc=0x16cu, target=0x110u, value=0x148u, trap1=0xe4u, trap2=0x1a4u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t idx=0x124u, count=0x128u, scale=0x12cu, phase=0x130u, acc=0x134u, target=0xdcu, value=0x110u, trap1=0xdcu, trap2=0x19cu;
#else
    constexpr uint32_t idx=0xd4u, count=0xd8u, scale=0xdcu, phase=0xe0u, acc=0xe4u, target=0x94u, value=0xc0u, trap1=0xdcu, trap2=0x19cu;
#endif
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame f(0x30u); w114::save(f,0,w114::kS0); w114::save(f,8,w114::kS1);
    w114::save(f,0x10,w114::kS2); w114::save(f,0x18,w114::kS3); w114::save(f,0x20,w114::kRa);
#else
    ::ga2::GuestFrame f(0x20u); w114::save(f,0,w114::kS0); w114::save(f,8,w114::kS1);
    w114::save(f,0x10,w114::kS2); w114::save(f,0x18,w114::kRa);
#endif
    if(load<uint32_t>(self.addr+idx)>=5u) return;
    if(fast) dt=dt+dt;
    const float elapsed=load<float>(self.addr+acc)+dt;
    store<float>(self.addr+acc,elapsed);
    if(!(elapsed>=::ga2::floatFromBits(0x3d088888u))) return;
    const uint32_t i=load<uint32_t>(self.addr+idx)*4u;
    store<uint32_t>(self.addr+acc,0);
    const int32_t goal=load<int32_t>(self.addr+target+i);
    int32_t v=load<int32_t>(self.addr+value+i);
    auto mul=[](int32_t a,uint32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a)*b); };
    auto sub=[](int32_t a,int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a)-static_cast<uint32_t>(b)); };
    if(load<uint32_t>(self.addr+phase)==5u) {
        uint32_t n=load<uint32_t>(self.addr+count);
        int32_t sc;
        if(n==0u) { store<uint32_t>(self.addr+count,1); sc=1; }
        else { store<uint32_t>(self.addr+count,n+1u); sc=mul(load<int32_t>(self.addr+scale),10); }
        store<int32_t>(self.addr+scale,sc); store<uint32_t>(self.addr+phase,0);
        const int32_t mod=mul(sc,10);
        const int32_t digit=trap::divLo(rem257(v,mod,kAddr_Game_StepNumberDisplay_C01318+trap1-4u),sc);
        const int32_t gd=trap::divLo(rem257(goal,mod,kAddr_Game_StepNumberDisplay_C01318+trap1-4u),sc);
        v=static_cast<int32_t>(static_cast<uint32_t>(sub(v,mul(digit,static_cast<uint32_t>(sc))))+
            static_cast<uint32_t>(mul(rem257(static_cast<int32_t>(static_cast<uint32_t>(gd)+5u),10,0),static_cast<uint32_t>(sc))));
    } else if(!fast) {
        const int32_t sc=load<int32_t>(self.addr+scale), mod=mul(sc,10);
        store<uint32_t>(self.addr+phase,load<uint32_t>(self.addr+phase)+1u);
        const int32_t digit=trap::divLo(rem257(v,mod,kAddr_Game_StepNumberDisplay_C01318+trap2-4u),sc);
        v=static_cast<int32_t>(static_cast<uint32_t>(sub(v,mul(digit,static_cast<uint32_t>(sc))))+
          static_cast<uint32_t>(mul(rem257(static_cast<int32_t>(static_cast<uint32_t>(digit)+1u),10,0),static_cast<uint32_t>(sc))));
    } else {
        int32_t sc=load<int32_t>(self.addr+scale);
        if(mul(sc,10)<goal) {
            uint32_t n=load<uint32_t>(self.addr+count);
            do { ++n; const int32_t limit=mul(sc,100); sc=mul(sc,10); if(limit>=goal) break; } while(true);
            store<uint32_t>(self.addr+count,n); store<int32_t>(self.addr+scale,sc);
        }
        store<uint32_t>(self.addr+phase,5); v=goal;
    }
    (void)Common_C00842(0);
    store<int32_t>(self.addr+value+load<uint32_t>(self.addr+idx)*4u,v);
    if(load<uint32_t>(self.addr+phase)==5u && goal<mul(load<int32_t>(self.addr+scale),10)) {
        const uint32_t next=load<uint32_t>(self.addr+idx)+1u;
        store<uint32_t>(self.addr+idx,next);
        if(next<5u) {
            store<uint32_t>(self.addr+scale,1); store<uint32_t>(self.addr+count,0);
            store<uint32_t>(self.addr+acc,0); store<uint32_t>(self.addr+value+next*4u,0);
        }
    }
}

// orig zettai 0x1e2978, mugen-1 0x1faf40, mugen-2 0x1e4420, eigou-1 0x205778, eigou-2 0x1fbb20; cluster C03645
namespace {
gptr<void> handles257() {
    uint32_t p=load<uint32_t>(kData_Ptr_C00091_HandleTables_t145);
    if(!p) { auto b=C00059(0x144cu); Common_InitRaHandleTables_C00077(b); p=b.addr; store<uint32_t>(kData_Ptr_C00091_HandleTables_t145,p); }
    return gptr<void>(p);
}
gptr<void> interface257() {
    uint32_t p=load<uint32_t>(kData_Word_InterfaceMgr_t191);
    if(!p) {
#if GA2_DISC_IS(EIGOU_1)
        auto b=C00059(0x4cu);
#else
        auto b=C00059(0x48u);
#endif
        AdvMode_CIntefaceMgr_CIntefaceMgr(b); p=b.addr; store<uint32_t>(kData_Word_InterfaceMgr_t191,p);
    }
    return gptr<void>(p);
}
gptr<void> history257() {
    uint32_t p=load<uint32_t>(kData_Ptr_HistoryMgr_t124);
    if(!p) { auto b=C00059(0x14u); AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(b); p=b.addr; store<uint32_t>(kData_Ptr_HistoryMgr_t124,p); }
    return gptr<void>(p);
}
uint32_t object257() {
    auto h=handles257(); auto m=interface257();
    return HandleTable_GetValue(h,Game_GetTableWord4OrDefault(m,4));
}
}

int32_t Game_BeginHistoryTransition_C03645(gptr<void> self) {
    ::ga2::GuestFrame f(0x40u);
    w114::save(f,0,w114::kS0); w114::save(f,8,w114::kS1); w114::save(f,0x10,w114::kS2);
    w114::save(f,0x18,w114::kS3); w114::save(f,0x20,w114::kS4); w114::save(f,0x28,w114::kS5);
    w114::save(f,0x30,w114::kRa); store<uint32_t>(f.addr()+0x38u,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    if(load<uint32_t>(self.addr+0x4cu)) return 1;
    // Store the resolved word before creating the history manager.
    store<uint32_t>(self.addr+0xecu,Game_GetWord1AC(gptr<void>(object257())));
    auto h=history257();
    store<uint32_t>(self.addr+0x9cu,Game_CallWord18_C04022(h));
    h=history257();
    const int32_t n=Game_GetWord_C04023(h);
    store<int32_t>(self.addr+0xa0u,n);
    const int32_t count=load<int32_t>(self.addr+0x9cu);
    if(!count) return 0;
    h=history257();
    const int32_t kind=Game_ClassifyListNode_C04030(h,static_cast<int64_t>(count)-1);
    if(kind==1 && load<int32_t>(self.addr+0x9cu)==1) return 0;
    const uint32_t selected=load<uint32_t>(self.addr+0x9cu)-(kind==1?2u:1u);
    store<uint32_t>(self.addr+0xa4u,selected); store<uint32_t>(self.addr+0xc8u,0);
    store<uint32_t>(self.addr+0xa8u,selected);
    for(uint32_t off: {0xccu,0xd0u,0xd4u,0xd8u,0xdcu,0xc4u,0xe8u}) store<uint32_t>(self.addr+off,0);
    Game_StepHistoryCgTime_C03644(self,1);
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t state=12;
#else
    constexpr int32_t state=10;
#endif
    Game_SelectStateRecords_C03287(0.25f,gptr<void>(object257()),state,0,0);
    (void)Cg_Start(0.0f,gptr<void>(load<uint32_t>(self.addr+0x50u)),gptr<void>(load<uint32_t>(self.addr+0x58u)),1);
    store<uint32_t>(self.addr+0x4cu,3); (void)Common_C00842(12);
    return 1;
}

GA2_END_DISC_NS
