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
void choices407(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return;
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
    constexpr uint32_t entries[]={0x1fc930u,0x215ee0u,0x1fe3d8u,0x222858u,0x216c40u};
    invoke<&C04034>(env,guest,entries[GA2_DISC],uint64_t(77),gptr<void>(object-0x20u),uint64_t(1),int64_t(1));
    GA2T_CHECK(get32(dialog+countOff)==2 && get32(dialog+0x6c)==12 && get32(dialog+0x70)==34);
    GA2T_CHECK(::ga2::load<uint8_t>(dialog+textOff)=='A');
    GA2T_CHECK(::ga2::load<uint8_t>(dialog+textOff+0x41)=='B');
    GA2T_CHECK(get16(dialog+orderOff)==1 && get16(dialog+orderOff+2)==0);
    GA2T_CHECK(env.preserved() && get64(kStack-16u)==kReturn);
}
}
int runW720C04034()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) choices407(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW720C04034);
}
GA2_END_DISC_NS
