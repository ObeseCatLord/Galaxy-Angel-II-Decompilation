// Capacity rejection and empty-record materialization through both entry paths.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x009a0000u, out=0x009a1000u, data=0x009a2000u;

void emptyRecord(bool guest)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(self),0,0xa0u);
    put32(self+4u,data);
    put32(self+8u,0x40u);
    put32(self+0x30u,0u);
    put32(self+0x5cu,0u);
    put16(self+0x6cu,0u);
    put16(self+0x70u,0u);
    std::memset(mem(out),0x5a,0x40u);

    const int32_t refused=invoke<&C04496>(env,guest,kAddr_C04496,gptr<void>(self),gptr<void>(out),19ull);
    GA2T_CHECK(refused==0);
    GA2T_CHECK(get32(out)==0x5a5a5a5au && get32(self+0x10u)==0u);

    const int32_t accepted=invoke<&C04496>(env,guest,kAddr_C04496,gptr<void>(self),gptr<void>(out),20ull);
    GA2T_CHECK(accepted==1);
    GA2T_CHECK(get32(out)==0xffffffffu);
    GA2T_CHECK(get16(out+4u)==0xffffu && get16(out+6u)==0u);
    GA2T_CHECK(get16(out+8u)==0u && get16(out+0xau)==0u);
    GA2T_CHECK(get32(out+0xcu)==0u && get32(out+0x10u)==0u);
    GA2T_CHECK(get32(self+0x14u)==data);
    GA2T_CHECK(get32(self+0x10u)==data+0x40u);

    // A populated entry copies its payload only after record and flag initialization.
    put32(self+0x30u,1u);
    put32(self+0x5cu,1u);
    put32(self+0x0cu,data+8u);
    put32(data,0x13579bdfu);
    put32(data+4u,0x2468ace0u);
    std::memset(mem(out),0,0x40u);
    const int32_t populated=invoke<&C04496>(env,guest,kAddr_C04496,gptr<void>(self),gptr<void>(out),28ull);
    GA2T_CHECK(populated==1);
    GA2T_CHECK(get32(out+0x14u)==0x13579bdfu);
    GA2T_CHECK(get32(out+0x18u)==0x2468ace0u);
    GA2T_CHECK(get32(self+0x14u)==data+8u);
    GA2T_CHECK(get32(self+0x10u)==data+0x40u);
    put32(self+0x30u, 2u);
    put32(out, 0x2468ace0u);
    GA2T_CHECK(invoke<&C04496>(env,guest,kAddr_C04496,gptr<void>(self),gptr<void>(out),28ull)==0u);
    GA2T_CHECK(get32(out)==0x2468ace0u);
    GA2T_CHECK(env.preserved());
}
}
int runW428C04496Tests()
{
    const int before=::ga2test::counters().failures;
    emptyRecord(false);
    emptyRecord(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW428C04496Tests);
}
GA2_END_DISC_NS
