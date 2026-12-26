// Synthetic direct and guest checks for C07367's gate, virtual dispatch, reload, and scene-clear paths.
#include "ga2gen.h"
#include "w_t115_support.h"

#if GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00940000u, gateHolder=0x00950000u, gateObject=0x00960000u;
constexpr uint32_t managerRoot=0x00970000u, rootA=0x00980000u, rootB=0x00981000u;
constexpr uint32_t managerA=0x00990000u, managerB=0x00991000u, tableA=0x009a0000u, tableB=0x009a1000u;
constexpr uint32_t scene=0x009b0000u, node=0x009c0000u;
constexpr uint32_t gateGlobal=0x002d3e70u, managerRootSlot=0x002d3bc0u, sceneSlot=0x002f12a8u;
uint32_t replacementRoot=0u;

void put16(uint32_t address, uint16_t value) { std::memcpy(mem(address),&value,sizeof(value)); }
void switchRoot(unsigned stub, R5900Context *)
{
    if(stub==0u && replacementRoot!=0u)
        ::ga2::store<uint32_t>(managerRootSlot,replacementRoot);
}
void setup(Env &env)
{
    clearArena(); env.prepare();
    put32(self+0x10u,gateHolder); put32(gateHolder,1u);
    put32(gateGlobal,gateObject);
    put32(managerRootSlot,rootA); put32(rootA,managerA); put32(rootB,managerB);
    put32(managerA+0x34u,tableA); put32(managerB+0x34u,tableB);
    put32(sceneSlot,scene); put32(scene+0x1cu,node); put32(node+8u,0xfeedbeefu);
}
void setEntry(uint32_t table,uint32_t off,int16_t adjust,uint32_t target)
{
    put16(table+off,static_cast<uint16_t>(adjust));
    put32(table+off+4u,target);
}

void gatedOff(bool guest, bool nonnegative)
{
    Env env; if(!env.ok) return;
    setup(env);
    if(nonnegative) put32(gateObject+0xab80u,0u);
    else { put32(gateObject+0xab80u,0x80000000u); put32(gateHolder,0u); }
    invoke<&C07367>(env,guest,kAddr_C07367,gptr<void>(self));
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(t115test::get(env.ctx,29u)==kStack);
    GA2T_CHECK(env.preserved());
}

void positiveDispatch(bool guest)
{
    Env env; if(!env.ok) return;
    setup(env); put32(gateObject+0xab80u,0x80000000u);
    setEntry(tableA,0x40u,4,stubAddress(0));
    setEntry(tableB,0x28u,-8,stubAddress(1));
    replacementRoot=rootB;
    stubs().effect=&switchRoot;
    stubs().results[0].push_back(0xffffffffull); // Positive in the full EE register.
    stubs().results[1].push_back(0u);
    invoke<&C07367>(env,guest,kAddr_C07367,gptr<void>(self));
    GA2T_CHECK(stubs().seen.size()==2u);
    if(stubs().seen.size()==2u) {
        GA2T_CHECK(stubs().seen[0].a0==managerA+4u && stubs().seen[0].a1==1u);
        GA2T_CHECK(stubs().seen[0].a2==managerA && stubs().seen[1].a2==managerB);
        GA2T_CHECK(stubs().seen[1].a0==managerB-8u && stubs().seen[1].a1==0u);
        for (const auto &call : stubs().seen) {
            const bool bridge = call.ra == 0x10u;
            GA2T_CHECK(call.sp == kStack - 0x20u - (bridge ? kCalloutGap : 0u));
            GA2T_CHECK(call.frame[bridge ? 3u : 1u] == kReturn);
        }
    }
    GA2T_CHECK(t115test::get(env.ctx,29u)==kStack);
    GA2T_CHECK(env.preserved());
}

void negativeDispatchClearsNode(bool guest)
{
    Env env; if(!env.ok) return;
    setup(env); put32(gateObject+0xab80u,0x80000000u);
    setEntry(tableA,0x40u,6,stubAddress(0));
    setEntry(tableB,0x10u,12,stubAddress(1));
    replacementRoot=rootB;
    stubs().effect=&switchRoot;
    stubs().results[0].push_back(0xffffffffffffffffull);
    stubs().results[1].push_back(0u);
    invoke<&C07367>(env,guest,kAddr_C07367,gptr<void>(self));
    GA2T_CHECK(stubs().seen.size()==2u);
    if(stubs().seen.size()==2u) {
        GA2T_CHECK(stubs().seen[0].a0==managerA+6u && stubs().seen[0].a1==1u);
        GA2T_CHECK(stubs().seen[1].a0==managerB+12u && stubs().seen[1].a3==managerB);
        GA2T_CHECK(stubs().seen[1].a1==1u && stubs().seen[1].a2==1u);
    }
    GA2T_CHECK(get32(node+8u)==0u);
    GA2T_CHECK(t115test::get(env.ctx,29u)==kStack);
    GA2T_CHECK(env.preserved());
}
}

int runW483C07367()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        gatedOff(guest,true);
        gatedOff(guest,false);
        positiveDispatch(guest);
        negativeDispatchClearsNode(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW483C07367);
}
GA2_END_DISC_NS
#endif
