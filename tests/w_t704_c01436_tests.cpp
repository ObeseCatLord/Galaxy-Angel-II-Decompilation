#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

#if !GA2_DISC_IS(ZETTAI)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::load;

constexpr uint32_t kEntry[5]={0u,0x15a470u,0x156dd8u,0x15c468u,0x15b310u};
constexpr uint32_t kStateOff[5]={0u,0x64u,0x4cu,0x64u,0x64u};
constexpr uint32_t kReady[5]={0u,0x2d9484u,0x2bea84u,0x2e7524u,0x2da52cu};
constexpr uint32_t kBusy[5]={0u,0x2d9490u,0x2bea90u,0x2e7530u,0x2da538u};
constexpr uint32_t kChanged[5]={0u,0x2d948cu,0x2bea8cu,0x2e752cu,0x2da534u};
constexpr uint32_t kBgm[5]={0u,0x2d947cu,0x2bea7cu,0x2e751cu,0x2da524u};
constexpr uint32_t kBlend[5]={0u,0x2d2df4u,0x2b83f4u,0x2e0e74u,0x2d3e74u};
constexpr uint32_t kSelf=0x00b00000u, kObject=0x00b10000u;

// Read with frames.words(frames.elf(disc), tableAddress, count):
// M1 2fb7f0/22, M2 2e07f0/16, E1 309ba0/22, E2 2fcbf0/27.
// Table targets used below: M1 0=15a5a8, 6=15a718, 15=15ab48;
// M2 0=156f08, 2=156f28, 3=156f58; E1 0=15c5a0, 6=15c710, 15=15cb40;
// E2 0=15b3c0, 23=15b7c8. The exercised slots are M1 {0,6,15},
// M2 {0,2,3,16}, E1 {0,6,15}, E2 {0,23};
// M2 state 16 is the bounds-guard path (table length 16), not a table case.
constexpr uint32_t kInitialNext[5]={0u,1u,2u,1u,0x19u};
constexpr uint32_t kRandomState[5]={0u,13u,8u,13u,0u};
constexpr uint32_t kRandomInputState[5]={0u,6u,3u,6u,0u};
constexpr uint32_t kSelectedOff[5]={0u,0x5cu,0x44u,0x5cu,0x5cu};
constexpr uint32_t kLateInputState[5]={0u,15u,16u,15u,23u};
constexpr uint32_t kLateNext[5]={0u,13u,16u,13u,21u};

void seed(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(kReady[GA2_DISC],0u);
    put32(kBusy[GA2_DISC],0u);
    put32(kChanged[GA2_DISC],0u);
    constexpr uint32_t framework[]={0u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0u};
    constexpr uint32_t fw=0xb20000u,list=0xb30000u;
    if(framework[GA2_DISC]) {
        put32(framework[GA2_DISC],fw);
        put32(fw+0x24u,fw+0x200u);
    }
    put32(kBgm[GA2_DISC],list);
    put32(list,list);put32(list+4u,list);
    put32(kSelf+0x10u,4u);
    put32(kBlend[GA2_DISC],kObject);
    std::memset(mem(kObject),0,0x100u);
}

void checkFrameAndRegisters(Env &env,uint32_t oldSp,const uint64_t before[32],float oldF20)
{
    const bool compact=GA2_DISC_IS(EIGOU_2);
    const uint32_t frameSize=compact?0x40u:0x90u;
    const uint32_t base=oldSp-frameSize;
    const uint32_t saveBase=compact?0u:0x40u;
    const uint32_t savedCount=compact?6u:7u;
    for(uint32_t i=0;i<savedCount;++i) {
        GA2T_CHECK(load<uint64_t>(base+saveBase+8u*i)==pattern(16u+i));
        GA2T_CHECK(get(env.ctx,16u+i)==before[16u+i]);
    }
    GA2T_CHECK(load<uint64_t>(base+(compact?0x30u:0x78u))==kReturn);
    GA2T_CHECK(get(env.ctx,31u)==before[31u]);
    GA2T_CHECK(load<float>(base+(compact?0x38u:0x80u))==oldF20);
    GA2T_CHECK(get(env.ctx,29u)==oldSp);
    GA2T_CHECK(env.preserved());
    if(GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_1)) {
        // The listings explicitly save s6 at frame +0x70; check its slot and live value.
        GA2T_CHECK(load<uint64_t>(base+0x70u)==pattern(22u));
        GA2T_CHECK(get(env.ctx,22u)==before[22u]);
    }
}

void invokeAndCheckFrame(Env &env,bool guest,float dt)
{
    uint64_t before[32]{};
    for(uint32_t reg=0;reg<32u;++reg) before[reg]=get(env.ctx,reg);
    const uint32_t oldSp=static_cast<uint32_t>(before[29u]);
    const float oldF20=env.ctx.f[20];
    invoke<&CScene_DiscChange_vfn_2>(env,guest,kEntry[GA2_DISC],::ga2::gptr<void>(kSelf),dt);
    checkFrameAndRegisters(env,oldSp,before,oldF20);
}

void initialState(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(env);
    put32(kSelf+kStateOff[GA2_DISC],0u);
    if(GA2_DISC_IS(MUGEN_2)) put32(kSelf+0x54u,0u);
    invokeAndCheckFrame(env,guest,0.125f);
    GA2T_CHECK(load<uint32_t>(kSelf+kStateOff[GA2_DISC])==kInitialNext[GA2_DISC]);
    GA2T_CHECK(load<uint32_t>(kReady[GA2_DISC])==0u);
    GA2T_CHECK(load<uint32_t>(kBusy[GA2_DISC])==0u);
    GA2T_CHECK(load<uint32_t>(kChanged[GA2_DISC])==0u);
    GA2T_CHECK(stubs().seen.empty());
}

void randomSelection(bool guest)
{
    if(GA2_DISC_IS(EIGOU_2)) return;
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(env);
    const uint32_t state=kRandomInputState[GA2_DISC];
    put32(kSelf+kStateOff[GA2_DISC],state);
    if(GA2_DISC_IS(MUGEN_2)) put32(kSelf+0x54u,state);
    put32(kBusy[GA2_DISC],1u);
    invokeAndCheckFrame(env,guest,0.25f);
    GA2T_CHECK(load<uint32_t>(kSelf+kStateOff[GA2_DISC])==kRandomState[GA2_DISC]);
    const int32_t selected=load<int32_t>(kSelf+kSelectedOff[GA2_DISC]);
    const int32_t low=(GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_1))?6:0;
    GA2T_CHECK(selected>=low&&selected<low+6);
    GA2T_CHECK(load<uint32_t>(kChanged[GA2_DISC])==0u);
    GA2T_CHECK(load<uint32_t>(kBusy[GA2_DISC])==0u);
    GA2T_CHECK(stubs().seen.empty());
}

void mugen2State2(bool guest)
{
    if(!GA2_DISC_IS(MUGEN_2)) return;
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(env);
    put32(kSelf+0x4cu,2u);
    put32(kSelf+0x54u,2u);
    invokeAndCheckFrame(env,guest,0.125f);
    // Jump-table entry 2 is 0x156f28: blend transition, state 3 at +0x4c only. The resume state at +0x54 stays 2.
    GA2T_CHECK(load<uint32_t>(kSelf+0x4cu)==3u);
    GA2T_CHECK(load<uint32_t>(kSelf+0x54u)==2u);
    GA2T_CHECK(load<uint32_t>(kReady[GA2_DISC])==0u);
}

void lateOrGuardState(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(env);
    const uint32_t state=kLateInputState[GA2_DISC];
    put32(kSelf+kStateOff[GA2_DISC],state);
    if(GA2_DISC_IS(MUGEN_2)) put32(kSelf+0x54u,state);
    invokeAndCheckFrame(env,guest,0.0625f);
    GA2T_CHECK(load<uint32_t>(kSelf+kStateOff[GA2_DISC])==kLateNext[GA2_DISC]);
    GA2T_CHECK(load<uint32_t>(kReady[GA2_DISC])==0u);
}
}}
namespace tests {
int runW704C01436()
{
    const int before=::ga2test::counters().failures;
    initialState(false); initialState(true);
    mugen2State2(false); mugen2State2(true);
    randomSelection(false); randomSelection(true);
    lateOrGuardState(false); lateOrGuardState(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW704C01436);
}
GA2_END_DISC_NS
#endif
