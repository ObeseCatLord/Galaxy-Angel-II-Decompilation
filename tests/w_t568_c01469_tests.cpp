#include "ga2gen.h"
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
constexpr uint32_t self=0x00950000u, root=0x00951000u, owner=0x00952000u, head=owner+0x100u, path=0x00953000u;
constexpr uint32_t entries[]{0x1565c0u,0x15c250u,0x158058u,0x15e2b8u,0x15cc80u};
void one(bool guest) {
 Env e; GA2T_CHECK(e.ok); if(!e.ok)return; clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare(); stubs().reset(); t36test::seedHeap(kData_Heap_Default,0xa00000u,0x18000u); t44idx::setupLibc(); t157test::seedStdio();
 std::memset(mem(self),0,0x200u); std::memset(mem(owner),0,0x50u); std::strcpy(reinterpret_cast<char*>(mem(path)),"synthetic/");
 put32(kData_Ptr_2b6640_t119,root); put32(root+4u,owner);
 put32(owner+0x2cu,head); put32(head,head); put32(head+4u,head);
 const uint32_t sp=get(e.ctx,29u);
 invoke<&C01469>(e,guest,entries[GA2_DISC],gptr<void>(self),gptr<const char>(path));
 const uint32_t first=get32(self+0x160u); GA2T_CHECK(first!=0u);
 constexpr uint32_t releaseTable=0x954000u;
 put32(first+0x1cu,releaseTable); put32(releaseTable+8u,0u); put32(releaseTable+12u,stubAddress(0));
 invoke<&C01469>(e,guest,entries[GA2_DISC],gptr<void>(self),gptr<const char>(path));
 const uint32_t second=get32(self+0x160u); GA2T_CHECK(second!=0u);
 GA2T_CHECK(stubs().seen.size()==1u && stubs().seen[0].a0==first && stubs().seen[0].a1==3u);
 GA2T_CHECK(get(e.ctx,29u)==sp && get(e.ctx,31u)==kReturn && e.preserved());
 GA2T_CHECK(get64(sp-0x20u)==pattern(16u) && get64(sp-0x18u)==pattern(17u) && get64(sp-0x10u)==kReturn);
 GA2T_CHECK(get32(head)!=head && get32(head+4u)!=head);
}
}
int runW568C01469(){const int b=::ga2test::counters().failures;for(bool guest:{false,true})one(guest);return ::ga2test::counters().failures-b;}
GA2T_REGISTER(runW568C01469);
}
GA2_END_DISC_NS
