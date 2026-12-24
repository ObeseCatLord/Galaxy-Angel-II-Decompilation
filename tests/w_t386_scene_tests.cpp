// Synthetic scene table and CG reference setup for C06766.
#include "ga2gen.h"
#include "w_t115_support.h"
#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void scene386(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t object=0x900000, scene=0x910000, data=0x920000;
    constexpr uint32_t ref1=0x930000, ref2=0x930100, ref3=0x930200;
    constexpr uint32_t val1=0x940000, val2=0x940100, val3=0x940200;
    constexpr uint32_t callbackObject=0x950000, flagged=0x960000;
    constexpr uint32_t sceneSlot=GA2_DISC_IS(ZETTAI)?0x2d3be8:0x2d56e8;
    constexpr uint32_t tableOffset=GA2_DISC_IS(ZETTAI)?0x5c54:0x5c5c;
    constexpr uint32_t base=GA2_DISC_IS(ZETTAI)?4:12;
    constexpr uint32_t cb=GA2_DISC_IS(ZETTAI)?0x2869d0:0x288490;
    constexpr uint32_t listCb=GA2_DISC_IS(ZETTAI)?0x286a68:0x288528;
    put32(sceneSlot,scene); put32(scene+0x1c,data);
    put32(data+tableOffset+4*0x15,2); put32(data+tableOffset+4*0x16,1);
    put32(object+0xe8,ref1); put32(object+0xec,ref2); put32(object+0xf0,ref3);
    put32(object+0x34+5*4,val1); put32(object+0x5c+5*4,val2);
    put32(object+0x34+2*4,val3); put32(object+0xac,3);
    put16(data+base+0xb0+6,1); put16(data+base+0xf0+6,0);
    put32(data+base+0x30+12,0x13579bdf);
    put32(object+0xf4,callbackObject);
    for(unsigned i=0;i<5;++i) put32(object+0xf8+4*i,callbackObject+0x100+0x100*i);
    put32(object+0x10c,flagged); put32(flagged+0x10,0x40000001);
    env.prepare();
    invoke<&C06766>(env,guest,kAddr_C06766,gptr<void>(object));
    GA2T_CHECK(get32(ref1+0x28)==val1 && get32(ref2+0x28)==val2 && get32(ref3+0x28)==val3);
    GA2T_CHECK(get32(val1+0x18)==1 && get32(val2+0x18)==1 && get32(val3+0x18)==1);
    GA2T_CHECK(get32(object+0xa8)==0x13579bdf);
    GA2T_CHECK(get32(callbackObject+0x78)==cb && get32(callbackObject+0x7c)==object);
    for(unsigned i=0;i<5;++i) {
        const uint32_t p=callbackObject+0x100+0x100*i;
        GA2T_CHECK(get32(p+0x78)==listCb && get32(p+0x7c)==object);
    }
    GA2T_CHECK(get32(flagged+0x10)==1);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW386Scene()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) scene386(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW386Scene);
}
GA2_END_DISC_NS
#endif
