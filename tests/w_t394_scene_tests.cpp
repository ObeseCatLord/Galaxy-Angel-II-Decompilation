// Scene setup, completed-count comparisons, and fade progression.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t227.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void scene394(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t scene=0x900000, framework=0x910000, input=0x920000;
    constexpr uint32_t manager=0x930000, cg=0x940000;
    constexpr uint32_t frameworkSlots[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t stage=GA2_FAMILY_IS(A)?0xd4:GA2_DISC_IS(EIGOU_1)?0x15c:0x124;
    constexpr uint32_t timer=GA2_FAMILY_IS(A)?0x90:GA2_DISC_IS(EIGOU_1)?0x10c:0xd8;
    constexpr uint32_t ratio=GA2_FAMILY_IS(A)?0xbc:GA2_DISC_IS(EIGOU_1)?0x144:0x10c;
    constexpr uint32_t extra=GA2_FAMILY_IS(A)?0xc0:GA2_DISC_IS(EIGOU_1)?0x148:0x110;
    put32(frameworkSlots[GA2_DISC],framework); put32(framework+0x24,input);
    put32(scene+4,manager); put32(manager,manager);
    put32(scene+0xc,cg); put32(cg+8,4); put32(cg+0x10,4);
    put32(scene,2); put32(scene+stage,99); put32(scene+stage+4,99);
    put32(scene+stage+8,99); put32(scene+stage+12,99); put32(scene+stage+16,99); put32(scene+extra,99);
    env.prepare(); invoke<&C01321>(env,guest,kAddr_C01321,gptr<void>(scene),0.1f);
    GA2T_CHECK(get32(scene)==3 && get32(scene+stage)==0 && get32(scene+stage+4)==0);
    GA2T_CHECK(get32(scene+stage+8)==1 && get32(scene+stage+12)==5 && get32(scene+stage+16)==0 && get32(scene+extra)==0);
    GA2T_CHECK(!guest || env.preserved());
    put32(scene,3); put32(scene+stage,5);
#if GA2_FAMILY_IS(A)
    // Signed comparison: -1 is not less than -2.
    put32(scene+0xa8,0xffffffff); put32(scene+0xa4,0xfffffffe);
#elif GA2_DISC_IS(EIGOU_1)
    put32(scene+0x128,0xffffffff); put32(scene+0x120,1); put32(scene+0x124,1); put32(scene+0x12c,1);
#else
    put32(scene+0xf4,0xffffffff); put32(scene+0xec,1); put32(scene+0xf0,1); put32(scene+0xf8,1);
#endif
    env.prepare(); invoke<&C01321>(env,guest,kAddr_C01321,gptr<void>(scene),0.1f);
    GA2T_CHECK(get32(scene)==5); GA2T_CHECK(!guest || env.preserved());
    // A completed display needing an update marks the relevant panel(s),
    // clears the outgoing CG flag, resets its timer and enters state 4.
    constexpr uint32_t voiceList=0x9b0000, voiceEntry=0x9c0000;
    constexpr uint32_t panelA=0x9d0000, panelB=0x9e0000;
    put32(kData_Word_VoiceManager_t227,voiceList); put32(voiceEntry+8,1);
    for (uint32_t i=0;i<24;++i) put32(voiceList+8+4*i,voiceEntry);
    put32(scene,3); put32(scene+stage,5); put32(scene+timer,floatBitsOf(4.f));
#if GA2_FAMILY_IS(A)
    put32(scene+0xa8,0xffffffff); put32(scene+0xa4,0);
    put32(scene+0x10c,panelA);
#elif GA2_DISC_IS(EIGOU_1)
    put32(scene+0x128,0); put32(scene+0x120,1); put32(scene+0x124,0); put32(scene+0x12c,1);
    put32(scene+0x1a0,panelA); put32(scene+0x1a4,panelB);
#else
    put32(scene+0xf4,0); put32(scene+0xec,1); put32(scene+0xf0,0); put32(scene+0xf8,1);
    put32(scene+0x168,panelA); put32(scene+0x16c,panelB);
#endif
    put32(cg+0x10,0x1004);
    env.prepare(); invoke<&C01321>(env,guest,kAddr_C01321,gptr<void>(scene),0.1f);
    GA2T_CHECK(get32(scene)==4 && get32(scene+timer)==0);
    GA2T_CHECK((get32(panelA+0x10)&0x40000000u)!=0 && (get32(cg+0x10)&0x1000u)==0);
#if !GA2_FAMILY_IS(A)
    GA2T_CHECK((get32(panelB+0x10)&0x40000000u)!=0);
#endif
    GA2T_CHECK(!guest || env.preserved());
    // A null outgoing CG permits fade completion, including the threshold boundary.
    put32(scene,7); put32(scene+0xc,0); put32(scene+8,0);
    put32(scene+timer,floatBitsOf(0.0f)); put32(scene+ratio,floatBitsOf(99.f));
    env.prepare(); invoke<&C01321>(env,guest,kAddr_C01321,gptr<void>(scene),0.125f);
    GA2T_CHECK(get32(scene)==7 && floatOf(get32(scene+ratio))>0.f);
    GA2T_CHECK(!guest || env.preserved());
    env.prepare(); invoke<&C01321>(env,guest,kAddr_C01321,gptr<void>(scene),0.25f);
    GA2T_CHECK(get32(scene)==8 && get32(scene+ratio)==0);
    GA2T_CHECK(!guest || env.preserved());
#if GA2_DISC_IS(MUGEN_2)
    // C00703 reads +0x8380, not the Zettai-only +0x7840 field.
    constexpr uint32_t bgm=0x950000;
    put32(0x2b83f0,bgm); put32(scene,8);
    put32(bgm+0x8380,0x80000000); put32(bgm+0x7840,0);
    env.prepare(); invoke<&C01321>(env,guest,kAddr_C01321,gptr<void>(scene),0.1f);
    GA2T_CHECK(get32(scene)==0); GA2T_CHECK(!guest || env.preserved());
    put32(scene,8); put32(bgm+0x8380,0); put32(bgm+0x7840,0x80000000);
    env.prepare(); invoke<&C01321>(env,guest,kAddr_C01321,gptr<void>(scene),0.1f);
    GA2T_CHECK(get32(scene)==8); GA2T_CHECK(!guest || env.preserved());

    // Dispatch a key while all voice slots are busy; C00705 begins the BGM fade.
    constexpr uint32_t keys=0x960000, receiver=0x970000, vtable=0x980000;
    constexpr uint32_t voices=0x990000, busy=0x9a0000;
    put32(input+0x48,keys); put32(keys+20,1); put32(input,receiver);
    vtableSlot(receiver,vtable,0x10,0,stubAddress(0));
    put32(kData_Word_VoiceManager_t227,voices); put32(busy+8,1);
    for (uint32_t i=0;i<24;++i) put32(voices+8+4*i,busy);
    put32(scene,5); put32(scene+0xb8,0); put32(bgm+0x8384,0);
    put32(bgm+0x83b8,0); put32(bgm+0x83a4,0); put32(bgm+0x7864,0x12345678);
    stubs().reset(); stubs().results[0]={1};
    env.prepare(); invoke<&C01321>(env,guest,kAddr_C01321,gptr<void>(scene),0.1f);
    GA2T_CHECK(get32(scene)==7 && get32(bgm+0x83a4)==0xffffffff);
    GA2T_CHECK(get32(bgm+0x83c0)==floatBitsOf(0.5f) && get32(bgm+0x83b8)==1);
    GA2T_CHECK(get32(bgm+0x7864)==0x12345678 && stubs().seen.size()==1);
    GA2T_CHECK(!guest || env.preserved());
#endif
}
}
int runW394Scene()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) scene394(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW394Scene);
}
GA2_END_DISC_NS
