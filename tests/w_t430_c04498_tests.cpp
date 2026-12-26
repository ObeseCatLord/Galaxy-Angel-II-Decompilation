#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entry[]{0x2201e0u,0x239bd8u,0x221c90u,0x2468d8u,0x23ac48u};
constexpr uint32_t object=0x900000u, input=0x910000u;

void negativeInput(bool guest)
{
    Env env;
    if(!env.ok) return;
    clearArena(); env.prepare();
    std::memset(mem(object),0x5a,0x80u);
    put32(input,0xffffffffu);
    put32(object+4u,0x920000u); put32(object+8u,0x340u);
    put32(object+0x34u,object+0x34u); put32(object+0x38u,object+0x34u);
    const int32_t result=invoke<&C04498>(env,guest,entry[GA2_DISC],gptr<void>(object),gptr<void>(input));
    GA2T_CHECK(result==1);
    GA2T_CHECK(get32(object+0x5cu)==0xffffffffu);
    GA2T_CHECK(get32(object+0x1cu)==0u);
    GA2T_CHECK(get32(object+0x10u)==0x920340u);
    GA2T_CHECK(get32(object+0x0cu)==0x920000u && get32(object+0x14u)==0x920000u);
    GA2T_CHECK(get32(object+0x20u)==0xffffffffu);
    GA2T_CHECK(get32(object+0x2cu)==0u && get32(object+0x30u)==0u);
    GA2T_CHECK(get32(object+0x60u)==0u && get32(object+0x64u)==0u);
    GA2T_CHECK(!guest || env.preserved());
}

void matchingKey(bool guest)
{
    Env env;
    if(!env.ok) return;
    clearArena(); env.prepare();
    constexpr uint32_t record=0x920000u, node=0x930000u, data=0x940000u;
    std::memset(mem(object),0,0x80u);
    put32(input,0u); put32(input+4u,0xfffffff9u); put16(input+6u,3u);
    put32(input+0x0cu,0u); put32(input+0x10u,0u);
    put32(object+4u,record); put32(object+8u,0x180u);
    put32(object+0x1cu,0xaaaaaaaa); put32(object+0x34u,node); put32(object+0x38u,node);
    put32(node,object+0x34u); put32(node+4u,object+0x34u); put32(node+8u,data);
    std::memcpy(mem(record+4u),"/folder/file.ext",17u);
    std::memcpy(mem(data+4u),"file",5u);
    put32(record+0x24u,0u);
    const int32_t result=invoke<&C04498>(env,guest,entry[GA2_DISC],gptr<void>(object),gptr<void>(input));
    GA2T_CHECK(result==1);
    GA2T_CHECK(get32(object+0x20u)==0u && get32(object+0x5cu)==0xfffffff9u);
    GA2T_CHECK(get32(object+0x60u)==3u && get32(object+0x30u)==1u);
    GA2T_CHECK(get32(object+0x64u)==record-12u);
    GA2T_CHECK(get32(object+0x1cu)==record && get32(object+0x0cu)==record);
    GA2T_CHECK(get32(record+0x24u)==data);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW430C04498()
{
    const int before=::ga2test::counters().failures;
    negativeInput(false); negativeInput(true);
    matchingKey(false); matchingKey(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW430C04498);
}
GA2_END_DISC_NS
