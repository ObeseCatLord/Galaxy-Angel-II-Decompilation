// Synthetic checks of C03093 and its collision helpers.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "game/w_t104_singletons.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t222.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace c03093_412 {
int32_t advanceLifetime(::ga2::gptr<void>,float);
float buildInitialProbe(::ga2::gptr<void>,float,uint32_t);
void visitTargets(::ga2::gptr<void>,uint32_t,float,uint32_t);
}
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, params=0x910000, matrix=0x920000;
constexpr uint32_t owner=0x930000, scratch=0x940000;

void lifetime412(float initial,float delta,uint32_t expectedPercentage,int32_t collision)
{
    Env env; if (!env.ok) return; clearArena(); env.prepare();
    put32(self+0x84,floatBitsOf(initial));
    const int32_t result=c03093_412::advanceLifetime(gptr<void>(self),delta);
    GA2T_CHECK(result==collision);
    GA2T_CHECK(get32(self+0x84)==floatBitsOf(initial-delta));
    GA2T_CHECK(get32(self+0x88)==expectedPercentage);
    GA2T_CHECK(get32(self+0x98)==1);
}
void initialRay412()
{
    Env env; if (!env.ok) return; clearArena(); env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x94,params); put32(self+0x8c,owner);
    put32(params+8,matrix); put32(params+0x20,5);
    put32(owner+0x168,0x314); put32(self+0x88,floatBitsOf(50.f));
    for (uint32_t i=0;i<4;++i) put32(matrix+i*0x14,floatBitsOf(1.f));
    put32(matrix+0x30,floatBitsOf(2.f)); put32(matrix+0x34,floatBitsOf(4.f));
    put32(matrix+0x38,floatBitsOf(6.f)); put32(scratch+0x74,0xfeedface);
    const float damage=c03093_412::buildInitialProbe(gptr<void>(self),2.f,scratch);
    const float distance=GA2_DISC_IS(EIGOU_1)?150000.f:40000.f;
    GA2T_CHECK(floatBitsOf(damage)==floatBitsOf(1.f));
    GA2T_CHECK(get32(self+0x6c)==floatBitsOf(2.f));
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(4.f));
    GA2T_CHECK(get32(self+0x74)==floatBitsOf(26.f));
    GA2T_CHECK(get32(self+0x78)==floatBitsOf(2.f));
    GA2T_CHECK(get32(self+0x7c)==floatBitsOf(4.f));
    GA2T_CHECK(get32(self+0x80)==floatBitsOf(26.f+distance));
    GA2T_CHECK(get32(scratch+0x30)==floatBitsOf(2.f));
    GA2T_CHECK(get32(scratch+0x38)==floatBitsOf(26.f));
    GA2T_CHECK(get32(scratch+0x48)==floatBitsOf(26.f+distance));
    GA2T_CHECK(get32(scratch+0x50)==1 && get32(scratch+0x54)==0x314);
    GA2T_CHECK(get32(scratch+0x60)==2 && get32(scratch+0x64)==1);
    GA2T_CHECK(get32(scratch+0x68)==1);
    GA2T_CHECK(get32(scratch+0x6c)==(GA2_DISC_IS(EIGOU_1)?1u:0u));
    GA2T_CHECK(get32(scratch+0x74)==(GA2_DISC_IS(EIGOU_1)?0u:0xfeedfaceu));
}
void entryGates412(bool guest,bool liveOwner)
{
    constexpr uint32_t table=0x970000,slots=0x980000,generations=0x990000;
    constexpr uint32_t entries[]{0,0x1d18b8,0,0x1d9018,0x1d2450};
    Env env; if (!env.ok) return; clearArena(); env.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(self+0x8c,owner); put32(owner+0x160,liveOwner?1:0);
    put32(owner+(GA2_DISC_IS(EIGOU_1)?0x398u:0x378u),7);
    put32(self+0x84,floatBitsOf(3.f)); put32(self+0x9c,2);
    put32(kData_Ptr_HandleTable_t104,table);
    put32(table+4,slots); put32(table+8,slots+4); put32(table+0x14,generations);
    put32(generations,1); put32(slots,0xa00000); put32(self+0xc0,0x10000);
    invoke<&C03093>(env,guest,entries[GA2_DISC],gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x84)==floatBitsOf(3.f));
    GA2T_CHECK(get32(self+0x9c)==2);
    GA2T_CHECK(get32(owner+(GA2_DISC_IS(EIGOU_1)?0x398u:0x378u))==7);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(floatBitsOf(env.ctx.f[23])==0x3f000017u);
    GA2T_CHECK(floatBitsOf(env.ctx.f[24])==0x3f000018u);
}
void expiredEffect412(bool guest)
{
    constexpr uint32_t table=0x970000, slots=0x980000, generations=0x990000;
    constexpr uint32_t entries[]{0,0x1d18b8,0,0x1d9018,0x1d2450};
    Env env; if (!env.ok) return; clearArena(); env.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(self+0x8c,owner); put32(owner+0x160,1);
    put32(owner+(GA2_DISC_IS(EIGOU_1)?0x398u:0x378u),1);
    put32(kData_Ptr_HandleTable_t104,table); put32(table+4,slots);
    put32(table+8,slots+4); put32(table+0x14,generations);
    const uint32_t different=get32(kData_Word_NullHandle_t222)+1u;
    put32(self+0xc4,different); put32(self+0xc8,different);
    put32(self+0x84,floatBitsOf(0.25f)); put32(self+0x9c,2);
    invoke<&C03093>(env,guest,entries[GA2_DISC],gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+0x84)==floatBitsOf(-0.25f));
    GA2T_CHECK(get32(self+0x88)==floatBitsOf(0.f));
    GA2T_CHECK(get32(self+0x98)==1 && get32(self+0x9c)==2);
    GA2T_CHECK(get32(owner+(GA2_DISC_IS(EIGOU_1)?0x398u:0x378u))==0);
    GA2T_CHECK(env.preserved());
}
void targetRange412(float depth,bool rejectedByDepth)
{
    constexpr uint32_t game=0x950000,target=0x960000;
    Env env; if (!env.ok) return; clearArena(); env.prepare();
    env.ctx.pc=0x400100;
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(kData_Ptr_GameSystem_t196,game); put32(self+0x8c,owner);
    put32(self+0x94,params); put32(params+8,matrix);
    for (uint32_t i=0;i<4;++i) put32(matrix+i*0x14,floatBitsOf(1.f));
    put32(self+0x80,floatBitsOf(100.f));
    put32(owner+0x174,1);
    const uint32_t stride=GA2_DISC_IS(EIGOU_1)?0x64u:0x50u;
    const uint32_t list=game+(GA2_DISC_IS(EIGOU_1)?0x904u:0x804u)+stride;
    ::ga2::store<uint8_t>(list,1); ::ga2::store<uint8_t>(list+1,0xff);
    put32(game+0x17c,target);
    put32(target+(GA2_DISC_IS(EIGOU_1)?0x3ecu:0x3bcu),1);
    put32(target+(GA2_DISC_IS(EIGOU_1)?0x208u:0x204u),1);
    put32(target+0x16c,GA2_DISC_IS(EIGOU_1)?0x14:0x0a);
    put32(target+0x190,floatBitsOf(1200.f));
    put32(target+0x198,floatBitsOf(depth)); put32(target+0x19c,floatBitsOf(1.f));
    put32(scratch+0x50,0xdecafbad);
    c03093_412::visitTargets(gptr<void>(self),0,12.f,scratch);
    GA2T_CHECK(get32(scratch+0x50)==0xdecafbad);
    GA2T_CHECK(get32(scratch+0x140)==floatBitsOf(1200.f));
    GA2T_CHECK(get32(scratch+0x148)==floatBitsOf(rejectedByDepth?depth:0.f));
    GA2T_CHECK(floatBitsOf(env.ctx.f[20])==
               (rejectedByDepth?0x3f000014u:floatBitsOf(1200.f)));
}
void filteredTargets412()
{
    constexpr uint32_t game=0x950000, target=0x960000;
    Env env; if (!env.ok) return; clearArena(); env.prepare();
    put32(kData_Ptr_GameSystem_t196,game); put32(self+0x8c,owner);
    put32(owner+0x174,1);
    const uint32_t stride=GA2_DISC_IS(EIGOU_1)?0x64u:0x50u;
    const uint32_t base=game+(GA2_DISC_IS(EIGOU_1)?0x904u:0x804u);
    ::ga2::store<uint8_t>(base+stride,1);
    ::ga2::store<uint8_t>(base+stride+1,2);
    ::ga2::store<uint8_t>(base+stride+2,3);
    ::ga2::store<uint8_t>(base+stride+3,0xff);
    put32(game+0x178+4, target);
    put32(game+0x178+8, 0);
    put32(game+0x178+12,target+0x1000);
    put32(scratch+0x50,0xdecafbad);
    c03093_412::visitTargets(gptr<void>(self),target,12.f,scratch);
    GA2T_CHECK(get32(scratch+0x50)==0xdecafbad);
    GA2T_CHECK(floatBitsOf(env.ctx.f[22])==floatBitsOf(100.f));
}
}
int runW412C03093Helpers()
{
    const int before=::ga2test::counters().failures;
    lifetime412(3.f,0.5f,floatBitsOf(100.f),1);
    lifetime412(1.f,0.25f,floatBitsOf(50.f),1);
    lifetime412(0.f,0.25f,floatBitsOf(0.f),0);
    for (bool guest : {false,true}) { entryGates412(guest,false); entryGates412(guest,true); expiredEffect412(guest); }
    initialRay412();
    filteredTargets412();
    targetRange412(20.f,false);
    targetRange412(100.f,true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW412C03093Helpers);
}
GA2_END_DISC_NS
#endif
