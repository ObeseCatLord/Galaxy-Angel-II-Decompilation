// Scene references and event callbacks from a synthetic galaxy scene.
#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
#if !GA2_FAMILY_IS(A)
using namespace ::t115test;
using ::ga2::gptr;
void scene383test(bool guest) {
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t self=0x940000,scene=0x950000,child=0xa00000,objects=0x980000,assets=0x9a0000;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t slot=0x2fe2e8, sceneIndex=0xaeac, base=0xc, words=0x1530, half=0x16b0, off=0x170, extra=0x188;
    constexpr uint32_t selectionA=0x88, selectionB=0xc8, face=0x48;
    constexpr uint32_t callback=0x2af780;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t slot=0x2f01e8, sceneIndex=0x9d98, base=0x14, words=0x11f0, half=0x1370, off=0x138, extra=0x150;
    constexpr uint32_t selectionA=0x74, selectionB=0xa4, face=0x3c;
    constexpr uint32_t callback=0x2a2830;
#else
    constexpr uint32_t slot=0x2f12a8, sceneIndex=0x9d9c, base=0x18, words=0x11f0, half=0x1370, off=0x138, extra=0x150;
    constexpr uint32_t selectionA=0x74, selectionB=0xa4, face=0x3c;
    constexpr uint32_t callback=0x2a38b0;
#endif
    put32(slot,scene); put32(scene+0x1c,child); put32(child+sceneIndex,0);
    put32(child+base+words,0); put32(child+base+words+0x300,0xffffffffu);
    put16(child+base+half,1); put16(child+base+half+0xc0,0);
    put16(child+base+half+0x300,1); put16(child+base+half+0x3c0,0);
    put32(self+selectionA,assets); put32(self+selectionB,assets+0x100);
#if GA2_DISC_IS(EIGOU_1)
    put32(self+face,assets+0x200);
#else
    put32(self+face+8,assets+0x200);
#endif
    for(unsigned i=0;i<4;++i) put32(self+off+4*i,objects+0x100*i);
    put32(self+extra,objects+0x400); put32(self+0xc,objects+0x600); put32(objects+0x608,4);
    put32(self+off+0x10,objects+0x700); put32(self+off+0x14,objects+0x800);
    put32(objects+0x10,0x40000000); put32(objects+0x110,0x40000000);
    invoke<&C01320>(env,guest,kAddr_C01320,gptr<void>(self));
    GA2T_CHECK(get32(objects+0x728)==assets && get32(objects+0x828)==assets+0x100);
    GA2T_CHECK(get32(objects+0x28)==assets+0x200);
    GA2T_CHECK(get32(objects+0x78+0x200)==callback && get32(objects+0x7c+0x200)==self);
    GA2T_CHECK((get32(objects+0x10)&0x40000000u)==0);
    GA2T_CHECK((get32(objects+0x110)&0x40000000u)==0);
    GA2T_CHECK((get32(objects+0x610)&0x1000u)!=0);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW383Scene() {
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest:{false,true}) scene383test(guest);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW383Scene);
}
GA2_END_DISC_NS
