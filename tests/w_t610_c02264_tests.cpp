#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t119.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t self=0x00950000u,root=0x00951000u,owner=0x00952000u,path=0x00953000u;
constexpr uint32_t entry[5]={0x188850u,0x195e58u,0x18a2f0u,0x19b508u,0x1969b8u};
constexpr uint32_t ownerSlot[5]={0x002b6640u,0x002d2b40u,0x002b8140u,0x002e0bc0u,0x002d3bc0u};
uint32_t word(uint32_t p){return get32(p);} void textAt(uint32_t p,const char*s){std::strcpy(reinterpret_cast<char*>(mem(p)),s);}
void seed(Env&e){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();t36test::seedHeap(kData_Heap_Default,0xa00000u,0x18000u);t44idx::setupLibc();t157test::seedStdio();
 std::memset(mem(self),0x5a,0x100u);std::memset(mem(owner),0,0x50u);textAt(path,"angles/model");
 put32(ownerSlot[GA2_DISC],root);put32(root+4u,owner);put32(owner+0x28u,owner+0x28u);put32(owner+0x2cu,owner+0x28u);
}
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);const uint32_t sp=get(e.ctx,29u);
 constexpr float x=1.25f,y=-2.5f,z=3.75f,a=4.0f,b=-4.0f,c=8.0f;constexpr uint32_t raw=0x31415926u;
 invoke<&C02264>(e,guest,entry[GA2_DISC],x,y,z,a,b,c,gptr<void>(self),gptr<const char>(path),raw);
 const uint32_t model=get32(self+0x60u);GA2T_CHECK(model!=0u);if(!model)return;
 GA2T_CHECK(get32(model+0x70u)==::ga2::bitsOfFloat(x)&&get32(model+0x74u)==::ga2::bitsOfFloat(y)&&get32(model+0x78u)==::ga2::bitsOfFloat(z));
 GA2T_CHECK(get32(model+0x64u)==0u&&get32(model+0x68u)==0u);
 GA2T_CHECK(get32(model+0xdcu)==1u&&get32(model+0xe0u)==1u&&get32(model+0xe4u)==1u&&get32(model+0xe8u)==1u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
 const float turn=::ga2::floatFromBits(0x40c90fdau);
 GA2T_CHECK(get32(self+0x70u)==raw);
 GA2T_CHECK(get32(model+0x80u)==::ga2::bitsOfFloat(a-turn));
 GA2T_CHECK(get32(model+0x84u)==::ga2::bitsOfFloat(b+turn));
 GA2T_CHECK(get32(model+0x88u)==::ga2::bitsOfFloat(c-turn));
#else
 GA2T_CHECK(get32(model+0x80u)==::ga2::bitsOfFloat(a)&&get32(model+0x84u)==::ga2::bitsOfFloat(b)&&get32(model+0x88u)==::ga2::bitsOfFloat(c));
#endif
 GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
 GA2T_CHECK(get64(sp-0x40u)==pattern(16u)&&get64(sp-0x38u)==kReturn);
 constexpr uint32_t offs[]={0x10u,0x18u,0x20u,0x28u,0x30u,0x38u};
 for(unsigned i=0;i<6u;++i) GA2T_CHECK(get32(sp-0x40u+offs[i])==floatBitsOf(e.ctx.f[20u+i]));
#else
 GA2T_CHECK(get64(sp-0x50u)==pattern(16u)&&get64(sp-0x48u)==pattern(17u)&&get64(sp-0x40u)==kReturn);
 constexpr uint32_t offs[]={0x18u,0x20u,0x28u,0x30u,0x38u,0x40u};
 for(unsigned i=0;i<6u;++i) GA2T_CHECK(get32(sp-0x50u+offs[i])==floatBitsOf(e.ctx.f[20u+i]));
#endif
}
}
int runW610C02264(){const int b=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-b;}
GA2T_REGISTER(runW610C02264);
}
GA2_END_DISC_NS
