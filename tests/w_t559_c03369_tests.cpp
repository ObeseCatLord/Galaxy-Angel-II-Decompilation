#include "ga2gen.h"
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_n6_b.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x009d0000u, head=0x009d1000u, handles=0x009d2000u, slots=0x009d3000u, tags=0x009d3100u, freeList=0x009d3200u, pool=0x00a10000u;
constexpr uint32_t kResourceCount[]{0x2cd9c4u,0x2e9ff4u,0x2cf4e4u,0x2f80e4u,0x2eb0a4u};
constexpr uint32_t kWords[][3]={{0x2d5d00u,0x2d5d40u,0x2d5d28u},{0x2f2518u,0x2f2558u,0x2f2540u},{0x2d7848u,0x2d7888u,0x2d7870u},{0x300758u,0x300798u,0x300780u},{0x2f35d8u,0x2f3618u,0x2f3600u}};
constexpr uint32_t kStrings[][2]={{0x2938a0u,0x293918u},{0x2afd50u,0x2afdc8u},{0x2953b0u,0x295428u},{0x2bdd98u,0x2bde10u},{0x2b0dd0u,0x2b0e48u}};
void one(bool guest) {
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); seedHeap(kData_Heap_C00077,0x00b00000u,0x40000u);
    put32(handles+4u,slots); put32(handles+8u,slots+0x10u); put32(handles+0x14u,tags); put32(handles+0x18u,tags+0x10u);
    put32(handles+0x20u,freeList); put32(handles+0x24u,freeList); put32(handles+0x28u,freeList+0x10u); put32(handles+0x2cu,freeList+0x20u);
    for(uint32_t i=0;i<4u;++i)put32(freeList+i*4u,i);
    put32(kData_Ptr_HandleTables_t105,handles); put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);
    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690),pool,0x200u,0x100u);
    put32(head,head); put32(head+4u,head);
    put32(kResourceCount[GA2_DISC],1u); // C03347's documented initialized-resource fast return.
    std::memset(mem(self),0xcd,0x100u);
    const uint32_t sp=get(e.ctx,29u);
    invoke<&C03369>(e,guest,kAddr_C03369,gptr<void>(self),head);
    GA2T_CHECK(get(e.ctx,29u)==sp); GA2T_CHECK(e.preserved());
    GA2T_CHECK(get32(self+0x34u)==0x14u && get32(self+0x4cu)==head);
    GA2T_CHECK(get32(self+0x08u)==kWords[GA2_DISC][0] && get32(self+0x24u)==kWords[GA2_DISC][1] && get32(self+0x2cu)==kWords[GA2_DISC][2]);
    GA2T_CHECK(get32(self+0xa4u)==(GA2_DISC_IS(EIGOU_1)?7u:6u) && get32(self+0xa8u)==0xffffffffu);
    GA2T_CHECK(get32(self+0x48u)==0u && get32(self+0x9cu)==0u && get32(self+0xa0u)==0xffffffffu);
    for(uint32_t off: {0x50u,0x54u,0x58u,0x5cu,0x60u,0x64u,0x68u,0x6cu,0x70u,0x74u,0x78u,0x7cu,0x80u,0x84u,0x88u,0x8cu,0x90u,0x94u,0x98u}) GA2T_CHECK(get32(self+off)==0u);
    const uint32_t first=get32(self+0xccu), second=get32(self+0xd0u);
    GA2T_CHECK(first!=0u && second!=0u && first!=second);
    GA2T_CHECK(get32(first+0x78u)==kStrings[GA2_DISC][0] && get32(first+0x7cu)==self && get32(first+0x0cu)==0x320u);
    GA2T_CHECK(get32(second+0x78u)==kStrings[GA2_DISC][1] && get32(second+0x7cu)==self && get32(second+0x0cu)==0x6a4u);
    GA2T_CHECK(get32(head)==first && get32(first)==second && get32(second)==head);
}
}
int runW559C03369(){const int before=::ga2test::counters().failures;one(false);one(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW559C03369);
}
GA2_END_DISC_NS
