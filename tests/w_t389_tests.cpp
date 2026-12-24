// Synthetic timed-selection and panel-record cases.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
#if GA2_FAMILY_IS(A)
void selection389(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t object=0x900000,scene=0x910000,data=0x920000,
        voices=0xa00000,voice=0xa10000,reference=0xa20000;
    constexpr uint32_t sceneSlot=GA2_DISC_IS(ZETTAI)?0x2d3be8:0x2d56e8;
    constexpr uint32_t table=GA2_DISC_IS(ZETTAI)?0x5c54:0x5c5c;
    constexpr uint32_t base=GA2_DISC_IS(ZETTAI)?4:12;
    put32(sceneSlot,scene); put32(scene+0x1c,data);
    put32(data+table+4*0x15,0x1234); put32(data+table+4*0x16,0x5678);
    put32(kData_Word_VoiceManager_t227,voices);
    for(unsigned i=0;i<24;++i) put32(voices+8+4*i,voice);
    put32(voice+8,1);
    put32(object+0xf0,reference); put32(object+0xa4,0x11223344); put32(object+0xac,2);
    put32(object+0x90,0x3f000000); put32(object,0xabcdef01);
    env.prepare();
    invoke<&C06764>(env,guest,kAddr_C06764,gptr<void>(object),0.5f);
    GA2T_CHECK(get32(object+0x90)==0x3f800000 && get32(object)==0xabcdef01);
    env.prepare();
    invoke<&C06764>(env,guest,kAddr_C06764,gptr<void>(object),0.25f);
    GA2T_CHECK(get32(object+0x90)==0x3fa00000 && get32(object)==5);
    GA2T_CHECK(get32(object+0xa8)==0x11223344 && get32(object+0xb8)==1);
    GA2T_CHECK(get32(data+base+0x30+8)==0x11223344);
    GA2T_CHECK(get16(data+base+0xb0+4)==0x1234 && get16(data+base+0xf0+4)==0x5678);
    GA2T_CHECK(!guest || env.preserved());
}
void panels389(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t object=0x900000,records=0x910000;
    for(unsigned i=0;i<3;++i) { put16(records+6*i,0xffff); put16(records+6*i+2,0x3322); }
    put32(object+0x48,0x12345678);
    env.prepare();
    invoke<&C07200>(env,guest,kAddr_C07200,gptr<void>(object),gptr<void>(records));
    GA2T_CHECK(get32(object+0x48)==0x12345678);
    for(unsigned i=0;i<3;++i) GA2T_CHECK(get32(object+0x50+8*i)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW389Scene()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for(bool guest:{false,true}) { selection389(guest); panels389(guest); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW389Scene);
}
GA2_END_DISC_NS
