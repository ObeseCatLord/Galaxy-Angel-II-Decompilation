#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/data_addr_wave_t11.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t table=0x900000, slots=0x910000, generations=0x920000;
constexpr uint32_t manager=0x930000, event=0x940000, first=0x950000, panel=0x960000;
constexpr uint32_t dialog=0x970000, image=0x980000, widget=0x990000, object=0x9a0000;
void setup407()
{
    put32(kData_Ptr_HandleTable_t104,table); put32(kData_Ptr_InterfaceMgr_t104,manager);
    put32(kData_Ptr_EventMode_t104,event);
    put32(table+4,slots); put32(table+8,slots+20); put32(table+0x14,generations);
    const uint32_t objects[]{first,panel,dialog,image,widget};
    for(uint32_t i=0;i<5;++i) { put32(slots+4*i,objects[i]); put32(generations+4*i,1); }
    put32(event+0x14,0x10000); put32(event+0x18,0x10001);
    put32(manager+4,0x10002); put32(manager+8,0x10002);
    put32(manager+0xc,0x10003); put32(manager+0x10,0x10004);
    put32(dialog+0x48,0x40); put32(dialog+0x70,0xffffffffu);
}
void reset407(bool guest,bool activate)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    setup407();
    constexpr uint32_t activeMgr=0x9b0000;
    constexpr uint32_t cg1=GA2_DISC_IS(EIGOU_1)?0x7c:0x78;
    constexpr uint32_t cg2=GA2_DISC_IS(EIGOU_1)?0x8c:0x88;
    constexpr uint32_t slotOff=GA2_DISC_IS(EIGOU_1)?0x10c:0xe8;
    constexpr uint32_t pending=GA2_DISC_IS(EIGOU_1)?0x114:0xf0;
    constexpr uint32_t slotBase=GA2_DISC_IS(EIGOU_1)?0xd0:0xa0;
    constexpr uint32_t flagOff=GA2_DISC_IS(EIGOU_1)?0:8;
    constexpr uint32_t idOff=GA2_DISC_IS(EIGOU_1)?8:0x10;
    constexpr uint32_t timeOff=GA2_DISC_IS(EIGOU_1)?0xc:0x14;
    put32(kData_Ptr_ActivateSlotMgr_t104,activeMgr);
    put32(activeMgr+slotBase+0x48+flagOff,1);
    put32(activeMgr+slotBase+0x48+idOff,0x101);
    put32(object+4,0x55); put32(object+0x14,0x10000); put32(object+0x18,0x10001);
    put32(object+slotOff,activate?0x101:0); put32(object+pending,7);
    put32(object+cg1+8,7); put32(object+cg2+0xc,9);
    invoke<&C03710>(env,guest,kAddr_C03710,gptr<void>(object));
    GA2T_CHECK(get32(object+4)==0x54 && get32(object+pending)==0);
    GA2T_CHECK(get32(object+0x30)==0xbf800000 && get32(object+0xb0)==0xffffffff);
    GA2T_CHECK(get32(object+0xb4)==0 && get32(object+0xb8)==0 && get32(object+0xbc)==0);
    GA2T_CHECK(get32(object+0xc0)==0xffffffff && get32(object+slotOff)==0);
    GA2T_CHECK(get32(object+cg1+8)==0 && get32(object+cg1+0xc)==0x42c80000);
    GA2T_CHECK(get32(object+cg2+0xc)==0 && get32(dialog+0x4c)==0);
    GA2T_CHECK(get32(activeMgr+slotBase+0x48+flagOff)==(activate?3u:1u));
    if(activate) GA2T_CHECK(get32(activeMgr+slotBase+0x48+timeOff)==0x3e000000);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(object+0xec)==0xffffffff && get32(object+0x128)==0xbf800000);
#else
    GA2T_CHECK(get32(object+0xc8)==0xffffffff);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
void update407(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    setup407();
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t posts[]{0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
    constexpr uint32_t framework=0x9b0000, input=0x9c0000, keys=0x9d0000, post=0x9e0000;
    constexpr uint32_t flagOff=GA2_DISC_IS(EIGOU_1)?0x1c0:0x1a8;
    constexpr uint32_t floatOff=GA2_DISC_IS(EIGOU_1)?0x1bc:0x1a4;
    put32(frameworks[GA2_DISC],framework); put32(framework+0x24,input); put32(input+0x48,keys);
    put32(posts[GA2_DISC],post); put32(post+0x48,1); put32(manager+0x14,0x10004);
    put32(widget+flagOff,1); put32(widget+floatOff,0xbf800000);
    put32(object+0x4c,1);
    invoke<&C03595>(env,guest,kAddr_C03595,gptr<void>(object),0.125f);
    GA2T_CHECK(get32(object+0x4c)==3);
    put32(widget+flagOff,0); put32(object+0x4c,4); put32(object+0x48,0x80);
    invoke<&C03595>(env,guest,kAddr_C03595,gptr<void>(object),0.125f);
    GA2T_CHECK(get32(object+0x4c)==0 && get32(object+0x48)==0xa0);
    put32(object+0x4c,3); put32(object+0x48,0);
    invoke<&C03595>(env,guest,kAddr_C03595,gptr<void>(object),0.125f);
    GA2T_CHECK(get32(object+0x4c)==3 && get32(object+0x48)==0);
    // One active up key with a single choice wraps to the same index.
    constexpr uint32_t child=0x9f0000, vtable=0xa00000;
    constexpr uint32_t selected=GA2_DISC_IS(EIGOU_1)?0xc4:GA2_FAMILY_IS(B)?0x9c:0x98;
    constexpr uint32_t count=GA2_DISC_IS(EIGOU_1)?0xc8:GA2_FAMILY_IS(B)?0xa0:0x9c;
    constexpr uint32_t target=GA2_DISC_IS(EIGOU_1)?0x698:GA2_FAMILY_IS(B)?0x670:0x66c;
    constexpr uint32_t previous=target+4, elapsed=target+8;
    put32(post+0x48,0); put32(input,child); put32(keys+4,0x1234);
    vtableSlot(child,vtable,0x20,0,stubAddress(0));
    stubs().reset(); stubs().results[0].push_back(1);
    put32(object+0x48,1); put32(object+selected,0); put32(object+count,1);
    put32(object+target,floatBitsOf(200.f)); put32(object+elapsed,floatBitsOf(1.f));
    invoke<&C03595>(env,guest,kAddr_C03595,gptr<void>(object),0.125f);
    GA2T_CHECK(get32(object+selected)==0 && get32(object+elapsed)==0);
    GA2T_CHECK(get32(object+previous)==floatBitsOf(200.f) && get32(object+target)==floatBitsOf(137.f));
    GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].a0==child && stubs().seen[0].a1==0x1234);
    GA2T_CHECK(!guest || env.preserved());
}
void dialog407(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    setup407();
    constexpr uint32_t db=0x9b0000, header=0x9c0000, textObject=0x9d0000;
    constexpr uint32_t bias=GA2_DISC_IS(EIGOU_1)?0x1e:GA2_FAMILY_IS(B)?0xe:0;
    constexpr uint32_t keyOff=GA2_DISC_IS(EIGOU_1)?0x4c:GA2_FAMILY_IS(B)?0x3c:0x2c;
    constexpr uint32_t textOff=GA2_DISC_IS(EIGOU_1)?0x80:GA2_FAMILY_IS(B)?0x4c:0x40;
    constexpr uint32_t objOff=GA2_DISC_IS(EIGOU_1)?0x6a8:GA2_FAMILY_IS(B)?0x680:0x67c;
    constexpr uint32_t modeOff=GA2_DISC_IS(EIGOU_1)?0xb4:GA2_FAMILY_IS(B)?0x8c:0x88;
    put32(kData_Ptr_ResourceDb_C04209_t166,db); put32(db+8,header);
    put16(object+8,0xffff); put16(object+10,static_cast<uint16_t>(-13));
    put16(object+12,27); put16(object+14,0xffff); put16(object+16,0xffff);
#if GA2_FAMILY_IS(A)
    for(uint32_t i=0;i<3;++i) put16(object+0x18+6*i,0xffff);
#else
    for(uint32_t i=0;i<(GA2_DISC_IS(EIGOU_1)?6u:4u);++i) put16(object+0x1c+8*i,0xffff);
#endif
    put16(object+keyOff,12);
#if GA2_FAMILY_IS(A)
    put16(object+0x2e,34);
#else
    put32(object+(GA2_DISC_IS(EIGOU_1)?0x48:0x38),34);
#endif
    ::ga2::store<uint8_t>(object+0x34+bias,0);
    ::ga2::store<uint8_t>(object+0x35+bias,3);
    ::ga2::store<uint8_t>(object+textOff,0);
    put32(dialog+objOff,textObject);
    invoke<&C03978>(env,guest,kAddr_C03978,gptr<void>(object),uint64_t(1),int64_t(1));
    GA2T_CHECK(get32(dialog+0x6c)==0xffffffffu && get32(dialog+0x70)==34);
    GA2T_CHECK(get32(dialog+0x78)==3 && get32(dialog+0x7c)==0xffffffffu);
    GA2T_CHECK(get32(dialog+0x80)==100);
    GA2T_CHECK(get32(dialog+modeOff)==(GA2_DISC_IS(EIGOU_1)?12u:10u));
    GA2T_CHECK(!guest || env.preserved());
}
void choices407(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    setup407();
    constexpr uint32_t db=0x9b0000, header=0x9c0000;
    constexpr uint32_t bias=GA2_DISC_IS(EIGOU_1)?0x1c:GA2_FAMILY_IS(B)?0xc:0;
    constexpr uint32_t countOff=GA2_DISC_IS(EIGOU_1)?0xc8:GA2_FAMILY_IS(B)?0xa0:0x9c;
    constexpr uint32_t textOff=GA2_DISC_IS(EIGOU_1)?0x500:GA2_FAMILY_IS(B)?0x4d8:0x4d4;
    constexpr uint32_t orderOff=GA2_DISC_IS(EIGOU_1)?0x686:GA2_FAMILY_IS(B)?0x65e:0x65a;
    put32(kData_Ptr_ResourceDb_C04209_t166,db); put32(db+8,header);
#if GA2_FAMILY_IS(A)
    put32(kData_Word_2cda28,0);
#endif
    put16(object+8,0xffff); put16(object+10,static_cast<uint16_t>(-13));
    put16(object+12,27); put16(object+14,0xffff); put16(object+16,0xffff);
#if GA2_FAMILY_IS(A)
    for(uint32_t i=0;i<3;++i) put16(object+0x18+6*i,0xffff);
#else
    for(uint32_t i=0;i<(GA2_DISC_IS(EIGOU_1)?6u:4u);++i) put16(object+0x1c+8*i,0xffff);
#endif
    put16(object+0x30+bias,12); put16(object+0x32+bias,34);
    ::ga2::store<int8_t>(object+0x36+bias,2); ::ga2::store<int8_t>(object+0x37+bias,1);
    ::ga2::store<int8_t>(object+0x38+bias,1); ::ga2::store<int8_t>(object+0x39+bias,0);
    ::ga2::store<uint8_t>(object+0x3e + bias,'A'); ::ga2::store<uint8_t>(object+0x3f+bias,0);
    ::ga2::store<uint8_t>(object+0x7f + bias,'B'); ::ga2::store<uint8_t>(object+0x80+bias,0);
    invoke<&C03980>(env,guest,kAddr_C03980,gptr<void>(object),uint64_t(1),int64_t(1));
    GA2T_CHECK(get32(dialog+countOff)==2 && get32(dialog+0x6c)==12 && get32(dialog+0x70)==34);
    GA2T_CHECK(::ga2::load<uint8_t>(dialog+textOff)=='A');
    GA2T_CHECK(::ga2::load<uint8_t>(dialog+textOff+0x41)=='B');
    GA2T_CHECK(get16(dialog+orderOff)==1 && get16(dialog+orderOff+2)==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW407Reset()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) for(bool activate:{false,true}) reset407(guest,activate);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW407Reset);
int runW407Choices()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) choices407(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW407Choices);
int runW407Dialog()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) dialog407(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW407Dialog);
int runW407Update()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) update407(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW407Update);
}
GA2_END_DISC_NS
