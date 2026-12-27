#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"

#include <cmath>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf645=0x00960000u,kOwner645=0x00950000u,kHead645=0x00950100u,kPath645=0x00951000u,kStack645=0x01fc0000u;
constexpr uint32_t kOwnerRoot645[5]={0x002b6640u,0x002d2b40u,0x002b8140u,0x002e0bc0u,0x002d3bc0u};
constexpr uint32_t kEntry645[5]={0x00189a98u,0x001970c8u,0x0018b538u,0x0019c778u,0x00197c28u};
constexpr unsigned d645=GA2_DISC;

void setup645(Env &e)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    t36test::seedHeap(kData_Heap_Default,0x00a00000u,0x10000u);
    t44idx::setupLibc();
    t157test::seedStdio();
    std::memset(mem(kSelf645),0,0x100u);
    std::memset(mem(kOwner645),0,0x40u);
    std::memset(mem(kHead645),0,8u);
    std::strcpy(reinterpret_cast<char *>(mem(kPath645)),"synthetic/");
    put32(kOwnerRoot645[d645],kOwner645+0x80u);
    put32(kOwner645+0x84u,kOwner645);
    put32(kOwner645+0x2cu,kHead645);
    put32(kHead645,kHead645); put32(kHead645+4u,kHead645);
}

void modelCase645(bool guest,float scale)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
    setup645(e);
    e.ctx.f[20]=5.25f;e.ctx.f[21]=-4.5f;e.ctx.f[22]=3.75f;e.ctx.f[23]=2.125f;e.ctx.f[24]=1.5f;e.ctx.f[25]=-2.25f;
    const uint32_t f20=::ga2::bitsOfFloat(e.ctx.f[20]),f21=::ga2::bitsOfFloat(e.ctx.f[21]),f22=::ga2::bitsOfFloat(e.ctx.f[22]);
    const uint32_t f23=::ga2::bitsOfFloat(e.ctx.f[23]),f24=::ga2::bitsOfFloat(e.ctx.f[24]),f25=::ga2::bitsOfFloat(e.ctx.f[25]);
    invoke<&C02297>(e,guest,kEntry645[d645],gptr<void>(kSelf645),gptr<const char>(kPath645),0.25f,-0.5f,0.75f,scale);
    const uint32_t model=get32(kSelf645+0x60u);
    GA2T_CHECK(model!=0u);
    if(model!=0u){
       GA2T_CHECK(get32(model+0x70u)==::ga2::bitsOfFloat(0.25f));
       GA2T_CHECK(get32(model+0x74u)==::ga2::bitsOfFloat(-0.5f));
       GA2T_CHECK(get32(model+0x78u)==::ga2::bitsOfFloat(0.75f));
       GA2T_CHECK(get32(model+0x7cu)==0x3f800000u);
       GA2T_CHECK(get32(model+0x64u)==0u&&get32(model+0x68u)==0u&&get32(model+0xdcu)==1u);
       GA2T_CHECK((get32(model+0xe8u)==1u)==(scale>3.0f));
       for(uint32_t off:{0x80u,0x84u,0x88u}) {
         const float angle=::ga2::floatFromBits(get32(model+off));
         GA2T_CHECK(angle>=-3.141593f&&angle<=3.141593f);
       }
    }
    GA2T_CHECK(get32(kHead645+4u)==get32(kHead645));
    GA2T_CHECK(get32(kHead645)!=kHead645 && get32(get32(kHead645)+8u)==model);
    GA2T_CHECK(get(e.ctx,29u)==kStack645&&get(e.ctx,31u)==kReturn);
    GA2T_CHECK(get32(kStack645-0x50u+0x18u)==f20&&get32(kStack645-0x50u+0x20u)==f21);
    GA2T_CHECK(get32(kStack645-0x50u+0x28u)==f22&&get32(kStack645-0x50u+0x30u)==f23);
    GA2T_CHECK(get32(kStack645-0x50u+0x38u)==f24&&get32(kStack645-0x50u+0x40u)==f25);
    GA2T_CHECK(::ga2::bitsOfFloat(e.ctx.f[20])==f20&&::ga2::bitsOfFloat(e.ctx.f[25])==f25);
    for(unsigned reg:{16u,17u,18u,19u,20u,21u,22u,23u,28u,30u})
        GA2T_CHECK(get(e.ctx,reg)==pattern(reg));
    GA2T_CHECK(floatBitsOf(e.ctx.f[21])==f21 && floatBitsOf(e.ctx.f[22])==f22);
    GA2T_CHECK(floatBitsOf(e.ctx.f[23])==f23 && floatBitsOf(e.ctx.f[24])==f24);
}
}

int runW645C02297()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { modelCase645(guest,2.5f); modelCase645(guest,3.5f); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW645C02297);
}
GA2_END_DISC_NS
