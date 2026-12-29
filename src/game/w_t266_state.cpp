#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include <bit>
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t100.h"
#include "ga2/data_addr_wave_t91.h"
#include "ga2/data_addr_wave_t202.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
    gptr<void> ptr266(uint32_t p) { return gptr<void>(p); }
    uint64_t sx266(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t base266=0x10c0u, child266=0x1b0u, recordChild266=0x1b0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t base266=0xe50u, child266=0x1e4u, recordChild266=0x1e4u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t base266=0xe54u, child266=0x1e8u, recordChild266=0x1e8u;
#else
    constexpr uint32_t base266=0xd14u, child266=0x148u, recordChild266=0x148u;
#endif
    uint32_t take266(uint32_t rec)
    {
#if GA2_DISC_IS(EIGOU_1)
        const int32_t code=Game_TakeFlagCode_C01339(ptr266(rec));
#else
        const uint32_t active=load<uint32_t>(rec), bits=load<uint32_t>(rec+4u);
        int32_t code=-1;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t first=0x20u, second=0x40u;
#else
        constexpr uint32_t first=0x40u;
#if !GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t second=0x80u;
#endif
#endif
        if(!active && (bits&first)) { store<uint32_t>(rec+4u,bits&~first); code=0x27; }
#if !GA2_DISC_IS(EIGOU_2)
        else if(bits&second) { store<uint32_t>(rec+4u,bits&~second); if(!active) code=0x25; }
#endif
#endif
        store<int32_t>(rec+0x0cu,code);
        return static_cast<uint32_t>(code);
    }

}


#if !GA2_DISC_IS(ZETTAI)
 // orig mugen-1 0x15ae58, mugen-2 0x1576e8, eigou-1 0x15ce50, eigou-2 0x15b888; cluster C01437
 // Advance the small slot state, starting a change when its phase reaches the limit.
void Game_AdvanceSmallCgChange_C01437(gptr<void> self)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kS1); w114::save(f,0x10u,w114::kRa);
    const uint32_t p=self.addr;
    const bool starting=load<uint32_t>(p+0x10u)!=4u && load<uint32_t>(p+0x20u)>=31u;
    if(starting) {
        Game_EndCgSlotChange_C01531(ptr266(load<uint32_t>(p+8u)));
        const uint32_t old=load<uint32_t>(p+0x10u), index=load<uint32_t>(p+0x18u);
        store<uint32_t>(p+0x0cu,old);
        store<uint32_t>(p+0x14u,index);
        Game_BeginCgSlotChange_C01530(ptr266(load<uint32_t>(p+8u)),static_cast<int32_t>(index),
            load<int32_t>(p+0x1cu),1u);
        if(load<uint32_t>(p+0x0cu)==3u) {
            const uint32_t value=load<uint32_t>(p+0x1cu);
            store<uint32_t>(p+0x20u,0xffffffffu);
            store<uint32_t>(p+0x28u,value);
        } else store<uint32_t>(p+0x20u,0u);
        store<uint32_t>(p+0x10u,4u);
        store<uint32_t>(p+0x24u,0xffffffffu);
        store<uint32_t>(p+0x18u,0xffffffffu);
    }
    if(!starting) {
        const int32_t phase=load<int32_t>(p+0x20u);
        if(phase>=0) store<uint32_t>(p+0x20u,static_cast<uint32_t>(phase)+1u);
    }
    const int32_t state=load<int32_t>(p+0x0cu);
    if(state>=2 && state<4 && load<uint32_t>(p+0x24u)!=0xffffffffu) {
        store<uint32_t>(p+0x20u,0xffffffffu);
        store<uint32_t>(p+0x0cu,4u);
    }
}
#endif

// orig zettai 0x152a18, mugen-1 0x1567f8, mugen-2 0x153300, eigou-1 0x1587e0, eigou-2 0x157690; cluster C01351
// Advance the slot change and finish the appropriate slot when its phase ends.
void Game_AdvanceCgChange_C01351(gptr<void> self)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kS1); w114::save(f,0x10u,w114::kRa);
    const uint32_t p=self.addr, base=base266;
    const bool starting=load<uint32_t>(p+base)!=4u && load<uint32_t>(p+base+0x18u)>=31u;
    if(starting) {
        Game_EndCgSlotChange_C01531(ptr266(load<uint32_t>(p+child266)));
        const uint32_t old=load<uint32_t>(p+base);
        const uint32_t index=load<uint32_t>(p+base+8u);
        store<uint32_t>(p+base-4u,old);
        store<uint32_t>(p+base+4u,index);
        Game_BeginCgSlotChange_C01530(ptr266(load<uint32_t>(p+child266)),static_cast<int32_t>(index),
            load<int32_t>(p+base+0x14u),1u);
        if(load<uint32_t>(p+base-4u)==3u) {
            const uint32_t value=load<uint32_t>(p+base+0x14u);
            store<uint32_t>(p+base+0x18u,0xffffffffu);
            store<uint32_t>(p+base+0x220u,value);
        } else {
            store<uint32_t>(p+base+0x18u,0u);
        }
        store<uint32_t>(p+base,4u);
        store<uint32_t>(p+base+0x1cu,0xffffffffu);
        store<uint32_t>(p+base+8u,0xffffffffu);
    }
    const int32_t phase=load<int32_t>(p+base+0x18u);
    if(!starting && phase>=0) store<uint32_t>(p+base+0x18u,static_cast<uint32_t>(phase)+1u);
    const uint32_t state=load<uint32_t>(p+base-4u);
    if(state==2u) {
        if(load<uint32_t>(p+base+0x1cu)!=0xffffffffu) {
            store<uint32_t>(p+base+0x18u,0xffffffffu);
            store<uint32_t>(p+base-4u,4u);
            Common_SetWord2bcac0(load<uint32_t>(p+base+0x0cu));
        }
    } else if(state==3u) {
        const uint32_t step=load<uint32_t>(p+base+0x1cu);
        if(step!=0xffffffffu) {
            if(step==0u) Common_SetWord2bcac0(load<uint32_t>(p+base+0x0cu));
            else if(step==1u) Common_SetWord2bcac0(load<uint32_t>(p+base+0x10u));
            store<uint32_t>(p+base+0x18u,0xffffffffu);
            store<uint32_t>(p+base-4u,4u);
        }
    }
}

// orig zettai 0x1636c8, mugen-1 0x16da90, mugen-2 0x165168, eigou-1 0x1708a0, eigou-2 0x16e5b0; cluster C01662
// Change the BGM and reference mode for the current game object.
void Game_SetReferenceMode_C01662(gptr<void> self, int64_t mode)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kRa);
    store<uint32_t>(f.addr()+0x10u,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    if(mode!=0 && mode!=1) return;
    if(mode==0) {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const bool pending=Game_GetWord_C01540(self)!=0;
#else
        const bool pending=Game_GetWord1F0(self)!=0u;
#endif
        if(!pending) {
            const float t=std::bit_cast<float>(0x3e4cccccu);
            Common_SetBlend(self,2,0x80000000u,1u,t);
#if GA2_DISC_IS(ZETTAI)
            Game_FadeOutBgm_C06709(ptr266(load<uint32_t>(kData_Ptr_2b68f4_t100-4u)),t);
#else
            Common_BgmMgrStop_C00705(ptr266(load<uint32_t>(kData_Ptr_2b68f4_t100-4u)),t);
#endif
            const uint32_t obj=load<uint32_t>(kData_GamePtr_2cca6c);
#if GA2_DISC_IS(EIGOU_1)
            store<uint32_t>(obj+0x164u,3u); store<uint32_t>(obj+0x170u,5u);
#else
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            store<uint32_t>(obj+0x164u,3u); store<uint32_t>(obj+0x170u,5u);
#else
            store<uint32_t>(obj+0x160u,3u); store<uint32_t>(obj+0x16cu,5u);
#endif
#endif
            return;
        }
    }
    const uint32_t obj=load<uint32_t>(kData_GamePtr_2cca6c);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off=0x5e8u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t off=0x548u;
#else
    constexpr uint32_t off=0x538u;
#endif
    const uint32_t target=load<uint32_t>(obj+off);
    if(target) {
        Game_StartSlotAndNotify_C01517(ptr266(target),0u);
        (void)Game_ReplaceReferencesByModeBit_C01521(ptr266(load<uint32_t>(obj+off)),3u);
    }
}

 // orig zettai 0x151668, mugen-1 0x1553b8, mugen-2 0x151f18, eigou-1 0x1573e0, eigou-2 0x156028; cluster C01348
 // Start a CG and music change, or finish the pending change.
 void Game_UpdateCgAndMusic_C01348(gptr<void> self)
 {
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kS1);
    w114::save(f,0x10u,w114::kS2); w114::save(f,0x18u,w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t state=0x1090u, child=0x1b0u, callback=0x159600u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t state=0xe24u, child=0x1e4u, callback=0x157650u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t state=0xe28u, child=0x1e8u, callback=0x1584c0u;
#else
    constexpr uint32_t state=0xce8u, child=0x148u;
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t callback=0x154020u;
#else
    constexpr uint32_t callback=0x153730u;
#endif
#endif
    const uint32_t p=self.addr;
    if(!load<uint32_t>(p+state)) {
        if(Game_TestVisibleOfSelectedRecord(ptr266(load<uint32_t>(p+child)))!=0u) return;
        const uint32_t rec=C00059(0x14u).addr;
        constexpr uint32_t activeMode=GA2_DISC_IS(EIGOU_2) ? 5u : 4u;
        const uint32_t active=load<uint32_t>(p+state+0xcu)==activeMode ? 1u : 0u;
        const uint32_t flags=load<uint32_t>(p+state-4u), object=load<uint32_t>(p+child);
        store<uint32_t>(rec+0xcu,0xffffffffu); store<uint32_t>(rec,active);
        store<uint32_t>(rec+4u,flags); store<uint32_t>(rec+0x10u,
#if GA2_DISC_IS(EIGOU_1)
            0x73u
#else
            0x40u
#endif
        ); store<uint32_t>(rec+8u,object);
        Game_SetWordPair1FC(ptr266(object),callback,rec);
        const uint32_t initial=take266(rec);
        if(static_cast<int32_t>(initial)>=0) {
            Game_BeginCgSlotChange_C01530(ptr266(load<uint32_t>(rec+8u)),static_cast<int32_t>(initial),0,1u);
            (void)Game_SwitchBgmAtFullVolume_C00695(
                ptr266(load<uint32_t>(kData_Ptr_2b68f4_t100-4u)),sx266(load<uint32_t>(rec+0x10u)),0u,0.0f,0.0f);
        }
        store<uint32_t>(p+state,rec);
        return;
    }
    const uint32_t rec=load<uint32_t>(p+state);
    // The next update observes the previous selection before polling the child.
    if(load<int32_t>(rec+0xcu)<0) {
        store<uint32_t>(p+state+8u,3u);
        return;
    }
    if(Game_TestVisibleOfSelectedRecord(ptr266(load<uint32_t>(rec+8u)))!=0u) return;
    const uint32_t manager=load<uint32_t>(kData_Ptr_2b68f4_t100-4u);
#if GA2_DISC_IS(ZETTAI)
    if(Common_GetNotSignBit7840_C06707(ptr266(manager))) return;
#else
    if(Common_WordTailNonNegative(ptr266(manager))) return;
#endif
    const uint32_t begin=take266(rec);
    if(static_cast<int32_t>(begin)<0) return;
    Game_BeginCgSlotChange_C01530(ptr266(load<uint32_t>(rec+8u)),static_cast<int32_t>(begin),0,1u);
    (void)Game_SwitchBgmAtFullVolume_C00695(ptr266(load<uint32_t>(kData_Ptr_2b68f4_t100-4u)),
        sx266(load<uint32_t>(rec+0x10u)),0u,0.0f,0.0f);
 }


#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x176da8, eigou-1 0x17aa68, eigou-2 0x1778c8; cluster C01874
uint32_t Game_AcquireSoundEntry_C01874(uint64_t index, uint64_t params)
{
    ::ga2::GuestFrame f(0x50u);
    w114::save(f,0x30u,w114::kS0); w114::save(f,0x38u,w114::kS1); w114::save(f,0x40u,w114::kRa);
    Common_SetWordAndFloats5(gptr<void>(f.addr()),static_cast<uint32_t>(index),1.0f,
        std::bit_cast<float>(0x3b03126eu),0.0f,0.0f,0.0f);
    const uint32_t r=C00931(ptr266(load<uint32_t>(kData_TwoVectorObjectPtr_2ccfac_t91)),
        static_cast<int32_t>(index),params,0u);
    C00910(gptr<void>(f.addr()),2u);
    return r;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x16c3b8, mugen-2 0x16de58; cluster C06834
uint32_t Game_AcquireSoundEntry4_C06834(uint64_t index, uint64_t params)
{
    ::ga2::GuestFrame f(0x40u);
    w114::save(f,0x20u,w114::kS0); w114::save(f,0x28u,w114::kS1); w114::save(f,0x30u,w114::kRa);
    Common_SetWordAndFloats4(gptr<void>(f.addr()),static_cast<uint32_t>(index),1.0f,
        std::bit_cast<float>(0x3b03126eu),0.0f,0.0f);
    const uint32_t r=C06721(ptr266(load<uint32_t>(kData_TwoVectorObjectPtr_2ccfac_t91)),
        static_cast<int32_t>(index),params,0u);
    C00910(gptr<void>(f.addr()),2u);
    return r;
}
#endif

// orig zettai 0x1ee1b8, mugen-1 0x207180, mugen-2 0x1efc70, eigou-1 0x2133c0, eigou-2 0x207de8; cluster C03806
int32_t Game_ResetSceneInterface_C03806()
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kS1); w114::save(f,0x10u,w114::kRa);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t size=0x84u;
#else
    constexpr uint32_t size=0x88u;
#endif
    const auto manager=[] {
        uint32_t p=load<uint32_t>(kData_HandleMgr_t202);
        if(!p) {
            p=C00059(size).addr;
            Game_InitObject2D6308(ptr266(p));
            store<uint32_t>(kData_HandleMgr_t202,p);
        }
        return ptr266(p);
    };
    if(Game_Bit7At4_C03958(manager())) Game_ResetSlotsAndPlay_C03951(manager());
    return 0;
}

GA2_END_DISC_NS
