#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;using ::ga2::gptr;
constexpr uint32_t self=0x00950000u,root=0x00951000u,owner=0x00952000u,path=0x00953000u;
constexpr uint32_t entry[5]={0x18a208u,0x197820u,0x18bca8u,0x19ced0u,0x198380u};
constexpr uint32_t ownerSlot[5]={0x002b6640u,0x002d2b40u,0x002b8140u,0x002e0bc0u,0x002d3bc0u};
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();t36test::seedHeap(kData_Heap_Default,0xa00000u,0x18000u);t44idx::setupLibc();t157test::seedStdio();
 std::memset(mem(self),0,0x100u);std::memset(mem(owner),0,0x50u);std::strcpy(reinterpret_cast<char*>(mem(path)),"random/model");
 put32(ownerSlot[GA2_DISC],root);put32(root+4u,owner);put32(owner+0x28u,owner+0x28u);put32(owner+0x2cu,owner+0x28u);
 put32(kData_RandomIndex,0u);const uint32_t vals[4]={0x2468ace0u,0xabcdef00u,0x7ffffffeu,0x13579bdeu};for(uint32_t i=0;i<4u;++i)put32(kData_RandomState+i*4u,vals[i]);
 const uint32_t sp=get(e.ctx,29u);invoke<&C02303>(e,guest,entry[GA2_DISC],gptr<void>(self),gptr<const char>(path));
 const uint32_t model=get32(self+0x60u);GA2T_CHECK(model!=0u);if(!model)return;
 auto expected=[&](uint32_t i){const float random=static_cast<float>(static_cast<int32_t>(vals[i]>>1u));return ::ga2::fdivS(random*::ga2::floatFromBits(0x43c80000u),::ga2::floatFromBits(0x4effffffu))-::ga2::floatFromBits(0x43c80000u);};
 GA2T_CHECK(get32(model+0x70u)==::ga2::bitsOfFloat(expected(1u)));
 GA2T_CHECK(get32(model+0x74u)==::ga2::bitsOfFloat(expected(2u)));
 GA2T_CHECK(get32(model+0x78u)==::ga2::bitsOfFloat(expected(3u)));
 GA2T_CHECK(get32(model+0x64u)==0u&&get32(model+0x68u)==0u&&get32(model+0x7cu)==0u);
 GA2T_CHECK(get32(model+0xdcu)==1u&&get32(model+0xe0u)==0u&&get32(model+0xe4u)==0u&&get32(model+0xe8u)==1u);
 GA2T_CHECK(get32(kData_RandomIndex)==3u&&get32(kData_RandomState+4u)==vals[1]);
 GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
 GA2T_CHECK(get64(sp-0x20u)==pattern(16u)&&get64(sp-0x18u)==kReturn);
 GA2T_CHECK(get32(sp-0x10u)==floatBitsOf(e.ctx.f[20])&&get32(sp-8u)==floatBitsOf(e.ctx.f[21]));
}
}
int runW611C02303(){const int b=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-b;}
GA2T_REGISTER(runW611C02303);
}
GA2_END_DISC_NS
