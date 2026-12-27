#include "ga2/data_addr_n4_a.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t1.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>
GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {namespace {using namespace ::t115test;using ::ga2::gptr;constexpr uint32_t self=0x00980000u,source=0x00990000u,manager=0x009a0000u;constexpr uint32_t entry[5]={0u,0x001e0658u,0u,0x001ea548u,0x001e11f0u};constexpr uint32_t readerSlot[5]={0u,0x005093f4u,0u,0x00517c84u,0x0050a874u};constexpr uint32_t c00546Slot[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
::origcheck::readOnlyData();
#endif
e.prepare();t44idx::setupLibc();t157test::seedStdio();stubs().reset();std::memset(mem(self),0,0x1600u);std::memset(mem(source),0,0x200u);
constexpr uint32_t section[]={0u,0x301948u,0u,0x30ffb8u,0x302d78u};
constexpr uint32_t group[]={0u,0x3018c8u,0u,0x30ff38u,0x302cf8u};
const uint32_t a=section[GA2_DISC];
std::memcpy(mem(a),"FIRST",6);std::memcpy(mem(group[GA2_DISC]),"GROUP",6);
std::memcpy(mem(a+8u),"MAIN",5);std::memcpy(mem(a+24u),"LEFT",5);
t44idx::putText(a+48u,"GAUGE_FILENAME");
t44idx::buildTable({{"FIRST",{{"MAIN","model.zzz"}}},{"GROUP",{{"LEFT","a.zzz"},{"GAUGE_FILENAME","gauge.bin"}}}});
// Use a cached texture so every successful lookup creates a distinct child.
constexpr uint32_t suffix[]={0u,0x2f6af0u,0u,0x304d70u,0x2f7bf0u};
constexpr uint32_t texture=0x009b0000u, pool=0x009c0000u;
t44idx::putText(suffix[GA2_DISC],".bin");
t44idx::putText(texture+0x34u,"gauge");
put32(texture+0x18u,1u);
put32(kData_NodeList_7fb700,texture+0x1cu);
put32(texture+0x1cu,kData_NodeList_7fb700);
put32(texture+0x20u,kData_NodeList_7fb700);
put16(texture+0x54u,640u);
put16(texture+0x56u,480u);
put32(manager,manager); put32(manager+4u,manager);
AxlFixedMemPool_Init(gptr<void>(c00546Slot[GA2_DISC]+8u),pool,0x180u,0x80u);
put32(readerSlot[GA2_DISC],t44idx::kReader);put32(c00546Slot[GA2_DISC],manager);put32(self+0x48u,manager);if(GA2_DISC==3u)put32(source+0x178u,0u);const int32_t index=GA2_DISC==3u?99:0;const uint32_t selected=GA2_DISC==3u?0u:static_cast<uint32_t>(index);const uint32_t countSlot=self+8u+selected*4u+0x13f0u;put32(countSlot,0u);const uint32_t sp=get(e.ctx,29u);invoke<&C03189>(e,guest,entry[GA2_DISC],gptr<void>(self),gptr<void>(source),index);const uint32_t record=selected*0x27u;GA2T_CHECK(get32(countSlot)==1u);GA2T_CHECK(get32(self+8u+record*0x20u+0x70u)==source);GA2T_CHECK(get32(self+8u+record*0x20u+0x74u)==0u);for(unsigned i=0;i<3u;++i){GA2T_CHECK(get32(self+0x80u+(record*8u+i)*4u)==0u);
    const uint32_t child=get32(self+0x8cu+(record*8u+i)*4u);
    GA2T_CHECK(child>=pool && child<pool+0x180u);
    if(child>=pool && child<pool+0x180u) GA2T_CHECK(get32(child+0x28u)==texture);
}
GA2T_CHECK(get32(texture+0x18u)==4u);
GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());const uint32_t frame=sp-0x60u;GA2T_CHECK(get64(frame+0x10u)==pattern(16u)&&get64(frame+0x18u)==pattern(17u)&&get64(frame+0x20u)==pattern(18u)&&get64(frame+0x28u)==pattern(19u)&&get64(frame+0x30u)==pattern(20u)&&get64(frame+0x38u)==pattern(21u)&&get64(frame+0x40u)==pattern(22u)&&get64(frame+0x48u)==pattern(23u)&&get64(frame+0x50u)==pattern(30u)&&get64(frame+0x58u)==kReturn);}
}int runW658C03189(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}GA2T_REGISTER(runW658C03189);}
#endif
GA2_END_DISC_NS
