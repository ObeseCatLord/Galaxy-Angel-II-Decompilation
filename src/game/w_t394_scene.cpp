// Number-display scene update.
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x14efb8, mugen-1 0x152a88, mugen-2 0x14f820, eigou-1 0x154468, eigou-2 0x1536a0; cluster C01321
void C01321(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    store<float>(frame.addr()+0x20,::ga2::g_env.ctx->f[20]);
    store<float>(frame.addr()+0x28,::ga2::g_env.ctx->f[21]);
    struct Restore { uint32_t p; ~Restore() { ::ga2::g_env.ctx->f[20]=load<float>(p+0x20); ::ga2::g_env.ctx->f[21]=load<float>(p+0x28); } } restore{frame.addr()};
    ::ga2::g_env.ctx->f[21]=dt;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t frameworkSlot=0x2d3be4, managerSlot=0x2b6640, bgmSlot=0x2b68f0;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t frameworkSlot=0x2f01e4, managerSlot=0x2d2b40, bgmSlot=0x2d2df0;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t frameworkSlot=0x2d56e4, managerSlot=0x2b8140, bgmSlot=0x2b83f0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t frameworkSlot=0x2fe2e4, managerSlot=0x2e0bc0, bgmSlot=0x2e0e70;
#else
    constexpr uint32_t frameworkSlot=0x2f12a4, managerSlot=0x2d3bc0, bgmSlot=0x2d3e70;
#endif
#if GA2_FAMILY_IS(A)
    constexpr uint32_t stage=0xd4, timer=0x90, ratio=0xbc, selection=0xb8, panel1=0x10c;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t stage=0x15c, timer=0x10c, ratio=0x144, selection=0x140, panel1=0x1a0, panel2=0x1a4;
#else
    constexpr uint32_t stage=0x124, timer=0xd8, ratio=0x10c, selection=0x108, panel1=0x168, panel2=0x16c;
#endif
    const uint32_t p=self.addr;
    auto manager=[&] { return gptr<void>(load<uint32_t>(p+4)); };
    auto object=[&](uint32_t offset) { return gptr<void>(load<uint32_t>(p+offset)); };
    uint32_t framework=load<uint32_t>(frameworkSlot);
    if (!framework) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot,framework);
    }
    const gptr<void> input=Common_ElementAddr50(gptr<void>(framework),0);
    switch (load<uint32_t>(p)) {
    case 1:
        if (Cg_TestFlag4(manager(),object(8))) {
            (void)Cg_Start(0.f,manager(),object(0xc),1);
            store<uint32_t>(p,2);
        }
        break;
    case 2:
        if (Cg_TestFlag4(manager(),object(0xc))) {
            store<uint32_t>(p+stage+8,1); store<uint32_t>(p+stage+12,5);
            store<uint32_t>(p,3); store<uint32_t>(p+stage,0);
            store<uint32_t>(p+stage+4,0); store<uint32_t>(p+stage+16,0);
#if GA2_FAMILY_IS(A)
            store<uint32_t>(p+0xc0,0);
#elif GA2_DISC_IS(EIGOU_1)
            store<uint32_t>(p+0x148,0);
#else
            store<uint32_t>(p+0x110,0);
#endif
        }
        break;
    case 3:
        if (load<uint32_t>(p+stage)!=5) {
            const bool fast=Common_AnyChildVfn08ByIndex_C00360(input,5)!=0;
            Game_StepNumberDisplay_C01318(dt,self,fast?1:0);
        } else {
#if GA2_FAMILY_IS(A)
            const bool first=load<int32_t>(p+0xa8)<load<int32_t>(p+0xa4);
            if (!first) { store<uint32_t>(p,5); break; }
            (void)Cg_SetBit30(manager(),object(panel1),1);
#else
#if GA2_DISC_IS(EIGOU_1)
            const bool first=load<uint32_t>(p+0x128)<load<uint32_t>(p+0x120);
            const bool second=load<uint32_t>(p+0x124)<load<uint32_t>(p+0x12c);
#else
            const bool first=load<uint32_t>(p+0xf4)<load<uint32_t>(p+0xec);
            const bool second=load<uint32_t>(p+0xf0)<load<uint32_t>(p+0xf8);
#endif
            if (!first && !second) { store<uint32_t>(p,5); break; }
            if (first) (void)Cg_SetBit30(manager(),object(panel1),1);
#if GA2_DISC_IS(EIGOU_1)
            if (load<uint32_t>(p+0x124)<load<uint32_t>(p+0x12c))
#else
            if (load<uint32_t>(p+0xf0)<load<uint32_t>(p+0xf8))
#endif
                (void)Cg_SetBit30(manager(),object(panel2),1);
#endif
            (void)Unknown_C00592(manager().addr,object(0xc).addr,0);
            store<uint32_t>(p+timer,0);
            (void)Common_C00842(11);
            store<uint32_t>(p,4);
        }
        break;
    case 4:
#if GA2_FAMILY_IS(A)
        C06764(self,dt);
#else
        C01319(self,dt);
#endif
        break;
    case 5:
        if (Common_DispatchKeyToObjects_C00361(input,5)) {
            ::ga2::g_env.ctx->f[20]=0.f;
            (void)Common_C00842(4);
            (void)Cg_Start(0.f,manager(),object(0xc),2);
            (void)Cg_SetBit30(manager(),object(panel1),0);
#if !GA2_FAMILY_IS(A)
            (void)Cg_SetBit30(manager(),object(panel2),0);
#endif
            store<float>(p+timer,0.f);
            if (load<uint32_t>(p+selection)) {
                const uint32_t target=load<uint32_t>(load<uint32_t>(managerSlot));
                const uint32_t slot=load<uint32_t>(target+0x34)+0x20;
                const int16_t adjust=load<int16_t>(slot);
                (void)::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(slot+4),gptr<void>(target+static_cast<uint32_t>(adjust)),9,4);
                store<uint32_t>(p,6);
            } else {
                store<uint32_t>(p,7);
#if GA2_DISC_IS(ZETTAI)
                Game_FadeOutBgm_C06709(gptr<void>(load<uint32_t>(bgmSlot)),0.5f);
#else
                Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(bgmSlot)),0.5f);
#endif
            }
        }
        break;
    case 7: {
        const float elapsed=load<float>(p+timer)+dt;
        const float duration=::ga2::floatFromBits(0x3eaaaaaa);
        store<float>(p+timer,elapsed);
        store<float>(p+ratio,duration<elapsed?0.f : ::ga2::fdivS(duration-elapsed,duration));
        if (!Cg_TestVisible(manager(),object(0xc)) && load<float>(p+ratio)==0.f) {
            (void)Cg_Start(0.f,manager(),object(8),2);
            store<uint32_t>(p,8);
        }
        break;
    }
    case 8:
        if (!Cg_TestVisible(manager(),object(8))) {
#if GA2_DISC_IS(ZETTAI)
            const uint32_t playing=Common_GetNotSignBit7840_C06707(gptr<void>(load<uint32_t>(bgmSlot)));
#else
            const uint32_t playing=Common_WordTailNonNegative(gptr<void>(load<uint32_t>(bgmSlot)));
#endif
            if (!playing) store<uint32_t>(p,0);
        }
        break;
    default: break;
    }
    Cg_UpdateAll(dt,manager());
}
GA2_END_DISC_NS
