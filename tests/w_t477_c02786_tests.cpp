// Synthetic direct and guest tests of C02786's child-dispatch and stream routes.
#include "ga2gen.h"
#include "w_t115_support.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t frameworkSlot=0x2f01e4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t frameworkSlot=0x2fe2e4u;
#else
constexpr uint32_t frameworkSlot=0x2f12a4u;
#endif
constexpr uint32_t framework=0x00940000u, child=0x00950000u, entries=0x00960000u;
constexpr uint32_t stream=0x00970000u, table=0x00990000u;
constexpr uint32_t inner=0x009a0000u, block=0x009b0000u, object=0x009c0000u, vtable=0x009d0000u;

void base(Env &env, bool childPresent)
{
    clearArena(); env.prepare();
    put32(frameworkSlot,framework);
    put32(framework+0x24u,childPresent?child:0u);
    put32(child+0x48u,entries);
    // Both stream helpers dereference self once: Common_GetIndexedByte2 reads inner+8,
    // while Common_SeekStream clears inner+0x10 and advances inner+8 from inner+4.
    put32(stream,inner); put32(inner+4u,0x100u); put32(inner+8u,block);
    put32(inner+0x10u,0x55667788u); put32(table+4u,0x34u); *mem(block+2u)=5u;
}

void noChild(bool guest)
{
    Env env; if(!env.ok) return;
    base(env,false);
    const int32_t result=invoke<&C02786>(env,guest,kAddr_C02786,gptr<uint32_t>(stream));
    GA2T_CHECK(result==0);
    GA2T_CHECK(get32(inner+0x10u)==0x55667788u);
    GA2T_CHECK(t115test::get(env.ctx,29u)==kStack);
    GA2T_CHECK(env.preserved());
}

void fallbackClear(bool guest)
{
    Env env; if(!env.ok) return;
    base(env,true);
    const int32_t result=invoke<&C02786>(env,guest,kAddr_C02786,gptr<uint32_t>(stream));
    GA2T_CHECK(result==1);
    GA2T_CHECK(get32(inner+0x10u)==0u);
    GA2T_CHECK(t115test::get(env.ctx,29u)==kStack);
    GA2T_CHECK(env.preserved());
}

void firstDispatchSeeks(bool guest)
{
    Env env; if(!env.ok) return;
    base(env,true);
    put32(child+0x48u,entries); put32(entries+0x26u*4u,1u);
    put32(inner+8u,table);
    put32(child,object); put32(object,vtable); put16(vtable+0x10u,0u);
    put32(vtable+0x14u,stubAddress(0));
    stubs().results[0].push_back(1u);
    const int32_t result=invoke<&C02786>(env,guest,kAddr_C02786,gptr<uint32_t>(stream));
    GA2T_CHECK(result==0);
    GA2T_CHECK(stubs().seen.size()==1u);
    if(!stubs().seen.empty()) {
        GA2T_CHECK(stubs().seen[0].a0==object);
        GA2T_CHECK(stubs().seen[0].a1==1u);
        GA2T_CHECK(stubs().seen[0].sp==kStack-0x80u);
    }
    GA2T_CHECK(get32(inner+0x10u)==0u);
    GA2T_CHECK(get32(inner+8u)==0x134u);
    GA2T_CHECK(t115test::get(env.ctx,29u)==kStack);
    GA2T_CHECK(env.preserved());
}
}

int runW477C02786()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        noChild(guest);
        fallbackClear(guest);
        firstDispatchSeeks(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW477C02786);
}
GA2_END_DISC_NS
#endif
