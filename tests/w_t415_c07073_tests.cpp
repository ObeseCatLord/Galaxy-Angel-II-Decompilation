#include "ga2gen.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, model=0x910000, owner=0x920000, config=0x930000;
constexpr uint32_t game=0x940000, target=0x950000, table=0x960000, slots=0x970000;
constexpr uint32_t generations=0x980000, node=0x990000, object=0x9a0000, vtable=0x9b0000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x64,model); put32(self+0xd4,config); put32(self+0xd8,owner); put32(self+0xdc,target);
    put32(kData_Ptr_Game_t200,game); put32(game+0x54c,1); put32(game+0x5f0,1);
    put32(owner+0x168,3); put32(owner+0x9a0,floatBitsOf(1.f)); put32(owner+0x9a4,floatBitsOf(1.f));
    put32(config+0x30,floatBitsOf(10.f)); put32(config+0x94,floatBitsOf(10.f));
    put32(config+0x1c,21); put32(config+0x2c,7); put32(config+0x84,42); put32(config+0x90,14);
    put32(self+0xd0,floatBitsOf(4.f)); put32(self+0xc0,floatBitsOf(2.f));
    put32(self+0xc4,floatBitsOf(-1.f)); put32(self+0xc8,floatBitsOf(0.5f));
    put32(self+0x70,floatBitsOf(1.f)); put32(self+0x74,floatBitsOf(3.f)); put32(self+0x78,floatBitsOf(-2.f));
    for (uint32_t i=0;i<4;++i) put32(self+0x80+0x14*i,floatBitsOf(1.f));
    put32(kData_Ptr_HandleTable_t104,table); put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots,node); put32(slots+4,object); put32(generations,0x40); put32(generations+4,0x41);
    put32(self+0x30,0x00400000); put32(node+0x30,0x00410001);
    put32(object+8,vtable); put16(vtable+0x18,0x20); put32(vtable+0x1c,stubAddress(0));
}
void delayed415(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x148,floatBitsOf(0.125f)); put32(model+0x10,0x12345678);
    invoke<&C07073>(env,guest,kAddr_C07073,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x148)==floatBitsOf(-0.125f));
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(1.f) && get32(model+0x10)==0x12345678);
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
void steering415(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(game+0x448,4); put32(self+0x150,1); put32(self+0x154,floatBitsOf(1.f));
    put32(self+0x144,floatBitsOf(1.f)); put32(self+0x7c,floatBitsOf(1.f));
    put32(self+0xe0,floatBitsOf(13.f)); put32(self+0xe4,floatBitsOf(2.f));
    put32(self+0xe8,floatBitsOf(-1.5f)); put32(self+0xec,floatBitsOf(1.f));
    put32(config+0x9c,floatBitsOf(10.f)); put32(config+0xa0,floatBitsOf(1.f));
    put32(config+0xa4,0); put32(config+0x98,0);
    invoke<&C07073>(env,guest,kAddr_C07073,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(3.f));
    GA2T_CHECK(get32(self+0x74)==floatBitsOf(2.f));
    GA2T_CHECK(get32(self+0x78)==floatBitsOf(-1.5f));
    GA2T_CHECK(get32(self+0xd0)==floatBitsOf(4.f));
    GA2T_CHECK(get32(self+0x144)==floatBitsOf(1.25f));
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
void travel415(bool guest,bool alternate,bool small,bool expiry)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(game+0x448,small?0:4); put32(self+0x150,alternate?1:0);
    put32(self+0x144,floatBitsOf(1.f)); put32(self+0x154,floatBitsOf(expiry?0.5f:0.f));
    if (expiry) { put32(config+0x30,floatBitsOf(1.125f)); put32(config+0x94,floatBitsOf(1.125f)); }
    invoke<&C07073>(env,guest,kAddr_C07073,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(3.f));
    GA2T_CHECK(get32(self+0x74)==floatBitsOf(2.f));
    GA2T_CHECK(get32(self+0x78)==floatBitsOf(-1.5f));
    GA2T_CHECK(get32(self+0x158)==(small?0u:4u));
    if (!small) {
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(3.f));
        GA2T_CHECK(get32(model+0x44)==floatBitsOf(2.f));
        GA2T_CHECK(get32(model+0x48)==floatBitsOf(-1.5f));
    } else GA2T_CHECK(get32(model+0x44)==0);
    const uint32_t probe=kStack-0x110u;
    GA2T_CHECK(get32(probe+0x20)==(alternate?42u:21u));
    GA2T_CHECK(get32(probe+0x24)==3 && get32(probe+0x28)==(alternate?14u:7u));
    GA2T_CHECK(get32(self+0x144)==floatBitsOf(expiry?1.25f:1.f));
    GA2T_CHECK(get32(self+0x154)==floatBitsOf(expiry?0.5f:0.25f));
    GA2T_CHECK(stubs().seen.size()==(expiry?1u:0u));
    if (expiry && stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==object+0x20);
        GA2T_CHECK(stubs().seen[0].f20==floatBitsOf(0.25f));
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW415C07073()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for (bool guest : {false,true}) {
        delayed415(guest); steering415(guest);
        for (bool alternate : {false,true}) for (bool small : {false,true}) {
            travel415(guest,alternate,small,false); travel415(guest,alternate,small,true);
        }
    }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW415C07073);
}
GA2_END_DISC_NS
