#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t galaxy=0x900000, data=0x910000, scene=0x930000, record=0x940000;
constexpr uint32_t reference=0x950000, sprite=0x960000, glyphs=0x970000, nodes=0x980000;
void digits397(bool guest,int32_t value,int32_t selector,uint32_t status,int expected,uint32_t sourceMode=0)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
#if GA2_DISC_IS(ZETTAI)
    put32(0x2d3be8,galaxy); put32(0x2cca6c,scene); put32(data+0x8b4c,status);
#elif GA2_DISC_IS(MUGEN_1)
    put32(0x2f01e8,galaxy); put32(0x2e8fbc,scene); put32(data+0x9d9c,status);
#elif GA2_DISC_IS(MUGEN_2)
    put32(0x2d56e8,galaxy); put32(0x2ce58c,scene); put32(data+0x8b54,status);
#elif GA2_DISC_IS(EIGOU_1)
    put32(0x2fe2e8,galaxy); put32(0x2f7070,scene); put32(data+0xaeb0,status);
#else
    put32(0x2f12a8,galaxy); put32(0x2ea06c,scene); put32(data+0x9da0,status);
#endif
    put32(galaxy+0x1c,data); put32(sprite,3);
#if GA2_FAMILY_IS(A)
    put32(scene+0x544,3); put32(scene+0x174+12,record);
    put32(record+0x61c,static_cast<uint32_t>(value));
#elif GA2_DISC_IS(EIGOU_1)
    put32(data+0x769c+0x31*4,sourceMode);
    put32(scene+0x5fc,3); put32(scene+0x178+12,record);
    put32(record+0x75c,static_cast<uint32_t>(value));
    put32(record+0x758,static_cast<uint32_t>(value)); put32(record+0x170,7);
#else
    put32(scene+0x554,3); put32(scene+0x178+12,record);
    put32(record+0x67c,static_cast<uint32_t>(value));
#endif
    for(uint32_t i=0;i<10;++i) put32(glyphs+0x84+4*i,nodes+0x40*i);
#if GA2_FAMILY_IS(A)
    invoke<&C07133>(env,guest,kAddr_C07133,0ull,static_cast<uint64_t>(reference),selector,gptr<void>(sprite),gptr<void>(glyphs));
#else
    invoke<&C02762>(env,guest,kAddr_C02762,0ull,static_cast<uint64_t>(reference),selector,gptr<void>(sprite),gptr<void>(glyphs));
#endif
    GA2T_CHECK(get32(reference+0x28)==(expected<0 ? 0u : nodes+0x40u*static_cast<uint32_t>(expected)));
    if (expected>=0) GA2T_CHECK(get32(nodes+0x40u*static_cast<uint32_t>(expected)+0x18)==1);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW397Digits()
{
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) {
        for(int i=0;i<8;++i) digits397(guest,98765432,10+i,1,i+2);
        digits397(guest,-7,10,1,0);
        digits397(guest,98765432,18,1,-1);
        digits397(guest,98765432,10,0,-1);
#if !GA2_FAMILY_IS(A)
        digits397(guest,98765432,10,3,-1);
#endif
#if GA2_DISC_IS(EIGOU_1)
        digits397(guest,98765432,11,1,3,1);
        digits397(guest,98765432,12,1,4,2);
        digits397(guest,98765432,10,1,0,4);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW397Digits);
}
GA2_END_DISC_NS
