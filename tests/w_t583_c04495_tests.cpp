#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kEntry[]{0x21fbb8u,0x2395b0u,0x221668u,0x2462b0u,0x23a620u};
constexpr uint32_t kSelf=0x009a0000u,kOut=0x009a1000u,kContext=0x009a2000u;
void prepare583(Env &env,uint32_t state,uint32_t flags,int32_t cursor)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kSelf),0,0xa0u); std::memset(mem(kOut),0x6du,0x60u);
    put32(kSelf,flags); put32(kSelf+4u,0x009a3000u); put32(kSelf+8u,0x40u);
    put32(kSelf+0x0cu,0x009a3040u); put32(kSelf+0x10u,0x009a3000u);
    put32(kSelf+0x18u,0x009a3040u); put32(kSelf+0x1cu,kContext);
    put32(kSelf+0x30u,state); put32(kSelf+0x5cu,static_cast<uint32_t>(cursor));
    put32(kSelf+0x60u,0u); put32(kSelf+0x6cu,0u); put32(kSelf+0x70u,0u);
}
void earlyReturn583(bool guest)
{
    Env env; if(!env.ok) return;
    prepare583(env,0u,0u,0);
    auto got=invoke<&C04495>(env,guest,kEntry[GA2_DISC],gptr<void>(kSelf),gptr<void>(kOut),64ull,0xabcdef01u);
    GA2T_CHECK(got==4u && get32(kSelf)==0u && get32(kOut)==0x6d6d6d6du);
    GA2T_CHECK(env.preserved());

    prepare583(env,1u,2u,0);
    got=invoke<&C04495>(env,guest,kEntry[GA2_DISC],gptr<void>(kSelf),gptr<void>(kOut),64ull,0xabcdef01u);
    GA2T_CHECK(got==4u && get32(kSelf)==2u && get32(kSelf+0x24u)==0u);
    GA2T_CHECK(env.preserved());
}
void successfulStateTransition583(bool guest)
{
    Env env; if(!env.ok) return;
    prepare583(env,1u,4u,0);
    constexpr uint32_t image=0x009a4000u, bytes=0x009a5000u, node=0x009a6000u, nodeData=0x009a7000u;
    put32(kSelf+4u,kContext); put32(kSelf+8u,0x100u); put32(kSelf+0x0cu,kContext+0x40u);
    put32(kSelf+0x10u,kContext); put32(kSelf+0x18u,kContext+0x40u); put32(kSelf+0x1cu,kContext);
    put32(kSelf+0x20u,0u); put32(kSelf+0x24u,0u); put32(kSelf+0x28u,0u);
    put32(kSelf+0x5cu,0u); put32(kSelf+0x60u,0u); put32(kSelf+0x64u,0u);
    put32(kContext+0x24u,image); put16(kContext+0x2au,0u);
    put32(image+0x2cu,bytes); put32(image+0x30u,1u); mem(bytes)[0]=44u;
    std::memcpy(mem(kContext+4u),"dir/name",9u);
    put32(kSelf+0x34u,node); put32(node,kSelf+0x34u); put32(node+8u,nodeData);
    std::memcpy(mem(nodeData+4u),"name",5u);

    const auto got=invoke<&C04495>(env,guest,kEntry[GA2_DISC],gptr<void>(kSelf),gptr<void>(kOut),0x100ull,0x13572468u);
    GA2T_CHECK(got==0);
    GA2T_CHECK(get32(kSelf)==0u && get32(kSelf+0x30u)==1u);
    GA2T_CHECK(get32(kSelf+0x5cu)==0u && get32(kSelf+0x64u)==kContext+0x40u);
    GA2T_CHECK(get32(kSelf+0x24u)==0x13572468u);
    GA2T_CHECK(get32(kSelf+0x0cu)==kContext+0x40u);
    GA2T_CHECK(get32(kContext+0x24u)==nodeData);
    GA2T_CHECK(get32(kOut+0x0cu)==0x40u && get32(kOut+0x10u)==0u);
    GA2T_CHECK(env.preserved());
}

void capacityAndRecordRefusal583(bool guest)
{
    Env env; if(!env.ok) return;
    prepare583(env,1u,0u,-1);
    auto got=invoke<&C04495>(env,guest,kEntry[GA2_DISC],gptr<void>(kSelf),gptr<void>(kOut),19ull,0x76543210u);
    GA2T_CHECK(got==4u && get32(kSelf)==0u && get32(kSelf+0x24u)==0u);
    GA2T_CHECK(get32(kOut)==0x6d6d6d6du && get32(kSelf+0x5cu)==0xffffffffu);
    GA2T_CHECK(env.preserved());

    prepare583(env,1u,0u,-1);
    got=invoke<&C04495>(env,guest,kEntry[GA2_DISC],gptr<void>(kSelf),gptr<void>(kOut),20ull,0x76543210u);
    // C04507 requires 20 bytes; C04496 declines a nonzero-state entry whose current index is negative.
    GA2T_CHECK(got==4u && get32(kSelf)==0u && get32(kOut)==0x6d6d6d6du);
    GA2T_CHECK(get32(kSelf+0x5cu)==0xffffffffu && get32(kSelf+0x24u)==0u);
    GA2T_CHECK(env.preserved());
}
}
int runW583C04495()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { earlyReturn583(guest); capacityAndRecordRefusal583(guest); successfulStateTransition583(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW583C04495);
}
GA2_END_DISC_NS
