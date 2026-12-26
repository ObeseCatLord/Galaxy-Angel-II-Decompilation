#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t206.h"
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
constexpr uint32_t handles=0x00954000u, slots=0x00955000u, tags=0x00955100u, freeList=0x00955200u;
constexpr uint32_t entries[]{0x179f50u,0x184c48u,0x17b9f0u,0x188b68u,0x185768u};
constexpr uint32_t base[]{0x9b0u,0xaa0u,0x9b0u,0xba0u,0xaa0u};
void one(bool guest) {
 Env e; GA2T_CHECK(e.ok); if(!e.ok)return; clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare(); t36test::seedHeap(kData_Heap_Default,0xa00000u,0x30000u); t44idx::setupLibc(); t157test::seedStdio();
 std::memset(mem(self),0,0x1200u); std::memset(mem(owner),0,0x50u); std::strcpy(reinterpret_cast<char*>(mem(path)),"synthetic/");
 put32(kData_ObjPtr_2b6640,root); put32(root+4u,owner); constexpr uint32_t head=owner+0x100u; put32(owner+0x2cu,head); put32(head,head); put32(head+4u,head);
 put32(kData_Ptr_HandleTables_t105,handles); put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);
 put32(handles+4u,slots); put32(handles+8u,slots+0x10u); put32(handles+0x14u,tags); put32(handles+0x18u,tags+0x10u);
 put32(handles+0x20u,freeList); put32(handles+0x24u,freeList); put32(handles+0x28u,freeList+0x10u); put32(handles+0x2cu,freeList+0x20u);
 for(uint32_t i=0;i<4u;++i)put32(freeList+i*4u,i);
 const uint32_t sp=get(e.ctx,29u); constexpr uint32_t arg2=0x13579bdfu,index=3u;
 invoke<&C02064>(e,guest,entries[GA2_DISC],gptr<void>(self),gptr<const char>(path),arg2,index);
 const uint32_t object=get32(self+base[GA2_DISC]+index*4u); GA2T_CHECK(object!=0u);
 GA2T_CHECK(get32(object+0x34u)==0x82u && get32(object+0x48u)==self && get32(object+0x50u)==arg2);
 GA2T_CHECK(get32(object+0xb0u)==index && get32(object+0x54u)!=0u);
 const uint32_t resource=get32(object+0x54u);
 GA2T_CHECK(get32(resource+0xdcu)==1u && get32(resource+0xd0u)==0u);
 GA2T_CHECK(get(e.ctx,29u)==sp && get(e.ctx,31u)==kReturn && e.preserved());
 GA2T_CHECK(get64(sp-0x40u)==pattern(16u) && get64(sp-0x38u)==pattern(17u) && get64(sp-0x30u)==pattern(18u));
 GA2T_CHECK(get64(sp-0x28u)==pattern(19u) && get64(sp-0x20u)==pattern(20u) && get64(sp-0x18u)==pattern(21u) && get64(sp-0x10u)==kReturn);
}
}
int runW571C02064(){const int b=::ga2test::counters().failures;for(bool guest:{false,true})one(guest);return ::ga2test::counters().failures-b;}
GA2T_REGISTER(runW571C02064);
}
GA2_END_DISC_NS
