#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t119.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t self=0x00950000u, root=0x00951000u, owner=0x00952000u, head=owner+0x100u, path=0x00953000u, sub=0x00954000u;
constexpr uint32_t entries[]{0x17da90u,0x188418u,0x17f530u,0x18d400u,0x188f38u};
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
constexpr uint32_t slot=0x970u, subSlot=0x624u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t slot=0xb50u, subSlot=0x764u;
#else
constexpr uint32_t slot=0xa50u, subSlot=0x684u;
#endif
void one(bool guest) {
 Env e; GA2T_CHECK(e.ok); if(!e.ok)return; clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare(); stubs().reset(); t36test::seedHeap(kData_Heap_Default,0xa00000u,0x18000u); t44idx::setupLibc(); t157test::seedStdio();
 std::memset(mem(self),0,0x1000u); std::memset(mem(owner),0,0x50u); std::strcpy(reinterpret_cast<char*>(mem(path)),"synthetic/");
 put32(kData_Ptr_2b6640_t119,root); put32(root+4u,owner);
 put32(owner+0x2cu,head); put32(head,head); put32(head+4u,head); put32(self+slot,0u);
 const uint32_t sp=get(e.ctx,29u);
 invoke<&C02136>(e,guest,entries[GA2_DISC],gptr<void>(self),gptr<const char>(path));
 const uint32_t model=get32(self+slot); GA2T_CHECK(model!=0u);
 const uint32_t payload=C00059(0x20u).addr;
 put32(self+slot,0x12345678u); put32(self+subSlot,payload); put32(payload,sub); put32(sub+0x18u,0u); put32(sub+0x1cu,stubAddress(0));
 invoke<&C02136>(e,guest,entries[GA2_DISC],gptr<void>(self),gptr<const char>(path));
 const uint32_t next=get32(self+slot); GA2T_CHECK(next!=0u);
 GA2T_CHECK(stubs().seen.size()==1u && stubs().seen[0].a0==payload);
 GA2T_CHECK(get32(self+subSlot)==0u);
 GA2T_CHECK(get32(next+0xdcu)==1u && get32(next+0xd0u)==0u && get32(next+0x64u)==0u && get32(next+0x68u)==0u);
 GA2T_CHECK(get(e.ctx,29u)==sp && get(e.ctx,31u)==kReturn && e.preserved());
 GA2T_CHECK(get64(sp-0x20u)==pattern(16u) && get64(sp-0x18u)==pattern(17u) && get64(sp-0x10u)==kReturn);
}
}
int runW569C02136(){const int b=::ga2test::counters().failures;for(bool guest:{false,true})one(guest);return ::ga2test::counters().failures-b;}
GA2T_REGISTER(runW569C02136);
}
GA2_END_DISC_NS
