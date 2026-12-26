#include "ga2gen.h"
#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_wave_t159.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
void pollCase(bool guest,uint32_t initial,uint32_t action,int pending,
              uint32_t finalState,uint32_t finalAction,uint32_t expected)
{
    Env e;
    GA2T_CHECK(e.ok);
    if(!e.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    constexpr uint32_t state=kData_State_2bca88, counters=kData_Words_2bcb60;
    auto &scheduler=e.scope.runtime.eeScheduler();
    const int sema=scheduler.createSemaphore(pending>0?1:0,4,0,0);
    const int owner=scheduler.createSemaphore(0,4,0,0);
    GA2T_CHECK(sema>0 && owner>0);
    put32(kData_Word_ResultPending_t159,pending<0?0u:0x55u);
    put32(kData_Word_ResultSema_t159,sema);
    put32(kData_Word_ResultSemaOwner_t159,owner);
    put32(kData_Word_ResultValue_t159,0xffffffffu);
    put32(state,initial);
    put32(state+8u,0u);
    put32(state+0x38u,action);
    put32(state-4u,9u);
    put32(kData_Block_2bcca0+0x1f0u,0u);
    put32(kData_Block_2bcca0+0x1dcu,0u);
    for(unsigned i=0;i<=80u;++i) put32(counters+4u*i,0x100u+i);
    const uint32_t result=invoke<&Common_PollMemoryCard_C00951>(e,guest,kAddr_Common_PollMemoryCard_C00951);
    GA2T_CHECK(result==expected && get32(state-4u)==expected);
    GA2T_CHECK(get32(state)==finalState && get32(state+0x38u)==finalAction);
    GA2T_CHECK(get32(kData_Word_ResultPending_t159)==(pending==0?0x55u:0u));
    GA2T_CHECK(scheduler.semaphore(owner)->count==(pending>0?1:0));
    for(unsigned i=0;i<=80u;++i)
        GA2T_CHECK(get32(counters+4u*i)==0x100u+i+(i==finalState && i<80u));
    GA2T_CHECK(get64(kStack-0x20u)==pattern(16u) && get64(kStack-0x18u)==pattern(17u));
    GA2T_CHECK(get64(kStack-0x10u)==kReturn && e.preserved());
}
}
int runW664C00951()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        pollCase(guest,3,0,-1,3,0,9);
        pollCase(guest,4,1,0,49,0,7);
        pollCase(guest,34,1,0,49,0,7);
        pollCase(guest,34,2,0,0,0,1);
        pollCase(guest,34,3,0,34,3,9);
        pollCase(guest,1,3,1,3,0,2);
        pollCase(guest,79,0,0,79,0,9);
        pollCase(guest,80,0,0,80,0,9);
        pollCase(guest,0xffffffffu,0,0,0xffffffffu,0,9);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW664C00951);
}
GA2_END_DISC_NS
