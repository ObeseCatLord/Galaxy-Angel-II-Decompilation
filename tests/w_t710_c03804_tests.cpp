#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entries[]={0x1ee090,0x207058,0x1efb48,0x213298,0x207cc0};
constexpr uint32_t slots[]={0x2d4810,0x2f0e64,0x2d6310,0x2feff4,0x2f1f24};
void checkCase(bool guest,int scenario){
    Env e;
    GA2T_CHECK(e.ok);
    if(!e.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    t181test::seedDefaultHeap();
    constexpr uint32_t words=0x980000,existing=0x981000;
    const uint32_t slot=slots[GA2_DISC];
    put32(slot,scenario==2?existing:0);
    put32(existing+0x74,0x71234567);
    put32(words,scenario==2?0x8000:0);
    put32(words+4,scenario==2?4:0xffffffffu);
    const uint64_t count=scenario==0?1:scenario==1?0x100000002ull:2;
    const auto sp=get(e.ctx,29);
    const auto result=invoke<&C03804>(e,guest,entries[GA2_DISC],gptr<void>(0),uint64_t(0),uint64_t(1),count,
                                      gptr<const int32_t>(scenario<2?0:words));
    GA2T_CHECK(result==(scenario<2?4u:0u));
    GA2T_CHECK(get(e.ctx,29)==sp&&e.preserved());
    GA2T_CHECK(get64(sp-0x10)==kReturn);
    for(unsigned i=0;i<4;++i)GA2T_CHECK(get64(sp-0x30+8*i)==pattern(16+i));
    GA2T_CHECK(get32(existing+0x74)==0x71234567);
    if(scenario==3){
        const auto created=get32(slot);
        GA2T_CHECK(created!=0u&&created!=existing);
        if(created)GA2T_CHECK(get32(created+0x74)==0xffffffffu&&get32(created+4)==0u);
    }else GA2T_CHECK(get32(slot)==(scenario==2?existing:0u));
}
}
int runW710C03804(){
    const int before=counters().failures;
    for(bool guest:{false,true})for(int scenario=0;scenario<4;++scenario)checkCase(guest,scenario);
    return counters().failures-before;
}
GA2T_REGISTER(runW710C03804);
}
GA2_END_DISC_NS
