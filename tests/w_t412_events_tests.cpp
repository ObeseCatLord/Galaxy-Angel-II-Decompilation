#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t owner=0x900000, table=0x910000, manager=0x920000, event=0x930000;
constexpr uint32_t slots=0x940000, generations=0x950000, bgm=0x960000, db=0x970000;
constexpr uint32_t script=0x980000, status=0x990000, objects=0xa00000;
constexpr uint32_t bgmSlots[]={0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
constexpr uint32_t resources[]={0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t statuses[]={0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
constexpr uint32_t windows[]={0x2d4810,0x2f0e64,0x2d6310,0x2feff4,0x2f1f24};
constexpr uint32_t frameworks[]={0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t scenes[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
uint32_t handle412(uint32_t i) { return 0x10000u+i; }
void setup412(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(kData_Ptr_HandleTable_t104,table); put32(kData_Ptr_InterfaceMgr_t104,manager);
    put32(kData_Ptr_EventMode_t104,event); put32(bgmSlots[GA2_DISC],bgm);
    put32(resources[GA2_DISC],db); put32(statuses[GA2_DISC],status);
    put32(table+4,slots); put32(table+8,slots+13*4); put32(table+0x14,generations);
    for (uint32_t i=0;i<13;++i) { put32(generations+4*i,1); put32(slots+4*i,objects+0x4000*i); }
    put32(owner+0x18,handle412(0)); put32(owner+0x14,handle412(1)); put32(owner+0x2c,handle412(2));
    put32(event+0x18,handle412(7)); put32(event+0x1c,handle412(3));
    put32(event+0x20,handle412(6)); put32(event+0x24,handle412(4)); put32(event+0x28,handle412(5));
    put32(manager+4,handle412(8)); put32(manager+8,handle412(9)); put32(manager+12,handle412(10));
    put32(manager+16,handle412(11)); put32(manager+24,handle412(12));
    for (uint32_t i=0;i<8;++i) put32(objects+6*0x4000+0x50+16*i,0xffffffffu);
    for (uint32_t i=0;i<4;++i) put32(objects+5*0x4000+0x50+i*0xa0,0xa40000+i*0x4000);
    put32(objects+8*0x4000+0x48,0x7c);
}
void reset412(bool guest)
{
    Env env; if (!env.ok) return; setup412(env);
    constexpr uint32_t clearOffset=GA2_DISC_IS(EIGOU_1)?0x114:0xf0;
    put32(owner+4,3); put32(owner+clearOffset,77); put32(owner+8,script);
    put32(script+4,0x123400); put32(script+8,0x80); put32(script+0x34,script+0x34);
    invoke<&C03719>(env,guest,kAddr_C03719,gptr<void>(owner));
    GA2T_CHECK((get32(owner+4)&1u)==0 && get32(owner+clearOffset)==0);
    GA2T_CHECK(get32(owner+0x30)==floatBitsOf(-1.f));
    GA2T_CHECK(get32(script+0x5c)==0xffffffffu && get32(script+0x10)==0x123480);
    GA2T_CHECK(!guest || env.preserved());
}
void state412(bool guest)
{
    Env env; if (!env.ok) return; setup412(env);
    constexpr uint32_t control=0x9a0000,window=0x9b0000;
    put32(kData_Ptr_EventMode_t104,owner); put32(windows[GA2_DISC],window);
    put32(owner+0x1c,handle412(3)); put32(owner+0x20,handle412(6));
    put32(owner+0x24,handle412(4)); put32(owner+0x28,handle412(5));
    put32(owner+0x30,floatBitsOf(3.f));
    invoke<&C04049>(env,guest,kAddr_C04049,gptr<void>(control),int64_t(0x100000002ll));
    GA2T_CHECK(get32(control+0x4c)==2 && get32(owner+0x30)==floatBitsOf(3.f));
    invoke<&C04049>(env,guest,kAddr_C04049,gptr<void>(control),int64_t(2));
    GA2T_CHECK(get32(owner+0x30)==floatBitsOf(-1.f));
    GA2T_CHECK(!guest || env.preserved());
}
void material412(bool guest)
{
    Env env; if (!env.ok) return; setup412(env);
    constexpr uint32_t args=0x9c0000;
    put32(args,0x1234); put32(args+4,0x5678);
    auto value=invoke<&C03808>(env,guest,kAddr_C03808,gptr<void>(owner),uint64_t(0),uint64_t(0),int64_t(0x100000002ll),gptr<uint32_t>(args));
    GA2T_CHECK(value==4);
    value=invoke<&C03808>(env,guest,kAddr_C03808,gptr<void>(owner),uint64_t(0),uint64_t(0),int64_t(2),gptr<uint32_t>(args));
    GA2T_CHECK(value==3 && get32(status+0x54)==4 && get32(status+0x58)==0x12345678);
    GA2T_CHECK(!guest || env.preserved());
}
void message412(bool guest)
{
    Env env; if (!env.ok) return; setup412(env);
    put32(owner+0x48,0); put32(owner+0x4c,3);
    invoke<&AdvMode_CMsgWin_vfn_2>(env,guest,kAddr_AdvMode_CMsgWin_vfn_2,gptr<void>(owner),0.25f);
    GA2T_CHECK(get32(owner+0x4c)==3);
    put32(owner+0x48,0x50); put32(owner+0x4c,3);
    put32(objects+12*0x4000+0x4c,1);
    invoke<&AdvMode_CMsgWin_vfn_2>(env,guest,kAddr_AdvMode_CMsgWin_vfn_2,gptr<void>(owner),0.25f);
    GA2T_CHECK(get32(owner+0x48)==0x50 && get32(owner+0x4c)==3);
    constexpr uint32_t framework=0x9d0000,input=0x9e0000,scene=0x9f0000,data=0xb00000;
    put32(frameworks[GA2_DISC],framework); put32(framework+0x24,input);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,data);
    put32(status+0x48,1); put32(owner+0x48,0x10); put32(owner+0x4c,4);
    invoke<&AdvMode_CMsgWin_vfn_2>(env,guest,kAddr_AdvMode_CMsgWin_vfn_2,gptr<void>(owner),0.25f);
    GA2T_CHECK(get32(owner+0x48)==0x10 && get32(owner+0x4c)==4);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW412Events()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) { reset412(guest); state412(guest); material412(guest); message412(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW412Events);
}
GA2_END_DISC_NS
