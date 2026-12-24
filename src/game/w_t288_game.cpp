// t288: model collection timing and scene transition routines.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
uint64_t sx288(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t timer288=0x9c4, state288=0x970, flag288=0x338, clear288=0x1e8, child288=0x624;
constexpr uint32_t limit288=0x2cd138, manager288=0x2b68f0;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t timer288=0x9c4, state288=0x970, flag288=0x338, clear288=0x1e8, child288=0x624;
constexpr uint32_t limit288=0x2cec58, manager288=0x2b83f0;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t timer288=0xbb4, state288=0xb50, flag288=0x398, clear288=0x228, child288=0x764;
constexpr uint32_t limit288=0x2f7770, manager288=0x2e0e70;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t timer288=0xab4, state288=0xa50, flag288=0x378, clear288=0x21c, child288=0x684;
constexpr uint32_t limit288=0x2e96c0, manager288=0x2d2df0;
#else
constexpr uint32_t timer288=0xab4, state288=0xa50, flag288=0x378, clear288=0x21c, child288=0x684;
constexpr uint32_t limit288=0x2ea770, manager288=0x2d3e70;
#endif
uint64_t childCall288(uint32_t child,uint32_t slot,uint64_t a1,uint64_t a2) {
    const uint32_t entry=load<uint32_t>(child)+slot;
    const uint32_t adjusted=child+static_cast<uint32_t>(load<int16_t>(entry));
    return ::ga2::call<uint64_t(uint64_t,uint64_t,uint64_t)>(load<uint32_t>(entry+4),sx288(adjusted),a1,a2);
}
}

// orig zettai 0x17a1c0, mugen-1 0x184eb8, mugen-2 0x17bc60, eigou-1 0x188dd8, eigou-2 0x1859d8; cluster C02068
void Game_AdvanceModelCollectionEffect_C02068(gptr<void> self,float dt) {
    ::ga2::GuestFrame f(0x20);
    w114::save(f,0,w114::kS0); w114::save(f,8,w114::kS1); w114::save(f,0x10,w114::kRa);
    const uint32_t p=self.addr;
    store<uint32_t>(p+flag288,1);
    const uint32_t state=load<uint32_t>(p+state288);
    store<uint32_t>(p+clear288,0);
    store<float>(p+timer288,load<float>(p+timer288)+dt);
    if(!state) {
        const uint32_t child=load<uint32_t>(p+child288);
        store<uint32_t>(p+state288,1);
        (void)childCall288(child,0x28,1,sx288(child));
#if GA2_FAMILY_IS(A)
        Game_UpdateModelVoice_C06833(gptr<void>(0x30),sx288(p+0x180));
#else
        Game_UpdateVoiceReference_C01873(gptr<void>(0x30),sx288(p+0x190));
#endif
    }
    if(load<uint32_t>(p+state288)==1) {
        const uint32_t child=load<uint32_t>(p+child288);
        const uint32_t entry=load<uint32_t>(child)+0x38;
        const uint32_t adjusted=child+static_cast<uint32_t>(load<int16_t>(entry));
        const uint64_t done=::ga2::call<uint64_t(uint64_t,uint64_t)>(load<uint32_t>(entry+4),sx288(adjusted),sx288(child));
        if(!done) {
            const uint32_t next=load<uint32_t>(p+child288);
            store<uint32_t>(p+state288,2);
            (void)childCall288(next,0x28,2,sx288(next));
        }
    }
    if(load<float>(limit288)<=load<float>(p+timer288)) {
        store<uint32_t>(p+timer288,0);
        store<uint32_t>(p+state288-0x10,2);
    }
}

// orig zettai 0x153538, mugen-1 0x157458, mugen-2 0x153e28, eigou-1 0x159460, eigou-2 0x1582e8; cluster C01358
void Game_SetPostEffectRecord_C01358(gptr<void> self,uint32_t a,uint32_t b,uint32_t c) {
    {
        ::ga2::GuestFrame f(0x10);
        w114::save(f,0,w114::kRa);
        store<uint32_t>(self.addr+0xc,0xffffffffu);
        store<uint32_t>(self.addr,a); store<uint32_t>(self.addr+4,b); store<uint32_t>(self.addr+8,c);
    }
    Game_BeginPostEffect_C01359(self);
}

// orig zettai 0x153610, mugen-1 0x157530, mugen-2 0x153f00, eigou-1 0x159538, eigou-2 0x1583c0; cluster C01361
void Game_UpdatePostEffectWhenReady_C01361(gptr<void> self) {
    ::ga2::GuestFrame f(0x10);
    w114::save(f,0,w114::kS0); w114::save(f,8,w114::kRa);
    if(load<int32_t>(self.addr+0xc)<0) return;
    if(Game_TestVisibleOfSelectedRecord(gptr<void>(load<uint32_t>(self.addr+8)))) return;
    const auto manager=gptr<void>(load<uint32_t>(manager288));
#if GA2_DISC_IS(ZETTAI)
    if(Common_GetNotSignBit7840_C06707(manager)) return;
#else
    if(Common_WordTailNonNegative(manager)) return;
#endif
    Game_UpdatePendingScene_C01362(self);
}

// orig zettai 0x148898, mugen-1 0x14b730, mugen-2 0x149100, eigou-1 0x14ca78, eigou-2 0x14c2b8; cluster C01242
void CScene_Slg_vfn_4(gptr<void> self,uint64_t mode) {
    ::ga2::GuestFrame f(0x10); w114::save(f,0,w114::kRa);
    const uint32_t slot=load<uint32_t>(self.addr+8);
    const uint32_t object=load<uint32_t>(slot);
    if(!object) return;
    if(!mode) (void)Game_ClearFlag2AndRunHandlers_C01714(gptr<void>(object));
    else (void)Game_UpdateSlotAndMode_C01705(gptr<void>(object),2,0);
}

// orig zettai 0x1fee58, mugen-1 0x2184f8, mugen-2 0x200900, eigou-1 0x2250f8, eigou-2 0x219568; cluster C04065
void Game_SetInterfaceSceneReordered_C04065(gptr<void> object,uint64_t mode,gptr<void> self) {
    ::ga2::GuestFrame f(0x10); w114::save(f,0,w114::kRa);
    Game_SetInterfaceScene_C04050(self,object,mode);
}
GA2_END_DISC_NS
