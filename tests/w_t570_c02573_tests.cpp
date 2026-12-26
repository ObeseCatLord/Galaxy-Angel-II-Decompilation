#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_n6_b.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t self=0x00950000u, root=0x00951000u, owner=0x00952000u, path=0x00953000u;
constexpr uint32_t entries[]{0x1a2248u,0x1afd00u,0x1a3ce8u,0x1b57c8u,0x1b0898u};
void one(bool guest) {
 Env e; GA2T_CHECK(e.ok); if(!e.ok)return; clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare(); t36test::seedHeap(kData_Heap_Default,0xa00000u,0x18000u); t44idx::setupLibc(); t157test::seedStdio();
 std::memset(mem(self),0,0x100u); std::memset(mem(owner),0,0x50u); std::strcpy(reinterpret_cast<char*>(mem(path)),"synthetic/");
 put32(kData_ObjPtr_2b6640,root); put32(root+4u,owner); constexpr uint32_t head=owner+0x100u; put32(owner+0x2cu,head); put32(head,head); put32(head+4u,head);
 const uint32_t sp=get(e.ctx,29u);
 invoke<&C02573>(e,guest,entries[GA2_DISC],gptr<void>(self),gptr<const char>(path));
 const uint32_t model=get32(self+0x60u); GA2T_CHECK(model!=0u);
 GA2T_CHECK(get32(self+0x64u)==0u);
 GA2T_CHECK(get32(model+0x70u)==0u && get32(model+0x18u)==1u);
 GA2T_CHECK(get32(model+0x64u)==0u && get32(model+0x68u)==0u);
 GA2T_CHECK(get32(model+0x74u)==0u && get32(model+0x78u)==0u && get32(model+0x7cu)==0u);
 GA2T_CHECK(get32(model+0xe0u)==0u && get32(model+0xe4u)==0u && get32(model+0x14u)==0u && get32(model+0xe8u)==1u);
 GA2T_CHECK(get(e.ctx,29u)==sp && get(e.ctx,31u)==kReturn && e.preserved());
 GA2T_CHECK(get64(sp-0x20u)==pattern(16u) && get64(sp-0x18u)==pattern(17u) && get64(sp-0x10u)==kReturn);
}
}
int runW570C02573(){const int b=::ga2test::counters().failures;for(bool guest:{false,true})one(guest);return ::ga2test::counters().failures-b;}
GA2T_REGISTER(runW570C02573);
}
GA2_END_DISC_NS
