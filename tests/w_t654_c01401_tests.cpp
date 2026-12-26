#include "ga2gen.h"
#include "ga2/bits.h"
#include "w_t115_support.h"
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t framework=0x00970000u,elements=0x00971000u,input=0x00971050u,state=0x00972000u,child=0x00973000u,table=0x00974000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t entry=0x001547b0u,frameworkSlot=0x002d3be4u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry=0x001586c8u,frameworkSlot=0x002f01e4u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t entry=0x001550a8u,frameworkSlot=0x002d56e4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry=0x0015a690u,frameworkSlot=0x002fe2e4u;
#else
constexpr uint32_t entry=0x00159538u,frameworkSlot=0x002f12a4u;
#endif
void setup(Env &e){
 clearArena();e.prepare();stubs().reset();
 put32(frameworkSlot,framework);put32(framework+0x24u,elements);
 std::memset(mem(elements),0,0x60u);std::memset(mem(state),0,0x80u);
 const uint32_t head=0x00975000u;put32(state,head);put32(head,head);
 put32(state+0x10u,0u);put32(state+0x14u,0xffffffffu);put32(state+0x18u,1u);
}
void checkFrame(Env &e){
 GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn);
 GA2T_CHECK(get64(kStack-0x40u+0x00u)==pattern(16u));
 GA2T_CHECK(get64(kStack-0x40u+0x08u)==pattern(17u));
 GA2T_CHECK(get64(kStack-0x40u+0x10u)==pattern(18u));
 GA2T_CHECK(get64(kStack-0x40u+0x18u)==kReturn);
 GA2T_CHECK(get32(kStack-0x40u+0x20u)==0x3f000014u); // swc1 f20
 GA2T_CHECK(get32(kStack-0x40u+0x28u)==0x3f000015u); // swc1 f21
 GA2T_CHECK(get32(kStack-0x40u+0x30u)==0x3f000016u); // swc1 f22
 GA2T_CHECK(get32(kStack-0x40u+0x38u)==0x3f000017u); // swc1 f23
 GA2T_CHECK(e.preserved()&&floatBitsOf(e.ctx.f[23])==0x3f000017u);
}
void runToggle(bool guest){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;setup(e);
 put32(input,child);vtableSlot(child,table,8u,0,stubAddress(0));vtableSlot(child,table,0x10u,0,stubAddress(1));
 // C00347(0x800) misses twice; its 0x100 query hits and toggles state+0x24.
 // Slot-8 hit selects the listing's two 0x800 checks before the 0x100 toggle.
 stubs().results[0]={1u};stubs().results[1]={0u,0u,1u};
 invoke<&C01401>(e,guest,entry,gptr<void>(state),0.25f);
 GA2T_CHECK(get32(state+0x24u)==1u&&get32(state+0x14u)==0xffffffffu);
 GA2T_CHECK(stubs().seen.size()==4u);
 GA2T_CHECK(stubs().seen[0].stub==0u&&stubs().seen[0].a1==0x100u);
 GA2T_CHECK(stubs().seen[1].a1==0x800u&&stubs().seen[2].a1==0x800u&&stubs().seen[3].a1==0x100u);
 checkFrame(e);
}
void runStep(bool guest){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;setup(e);
 put32(input,child);vtableSlot(child,table,8u,0,stubAddress(0));vtableSlot(child,table,0x10u,0,stubAddress(1));
 vtableSlot(child,table,0x28u,0,stubAddress(2));vtableSlot(child,table,0x30u,0,stubAddress(3));
 put32(state+0x10u,3u);put32(state+0x14u,0xffffffffu);put32(state+0x18u,1u);put32(state+0x1cu,1u);
 stubs().results[0]={0u};stubs().results[1]={0u,0u,0u,0u,0u,0u,0u};stubs().results[2]={0u};stubs().results[3]={0u,1u};
 invoke<&C01401>(e,guest,entry,gptr<void>(state),0.5f);
 GA2T_CHECK(get32(state+0x18u)==2u&&get32(state+0x1cu)==1u);
 bool sawBack=false,sawForward=false;
 for(const auto &s:stubs().seen)if(s.stub==3u){sawBack|=s.a1==0x1000u;sawForward|=s.a1==0x4000u;}
 GA2T_CHECK(sawBack&&sawForward);
 checkFrame(e);
}
}
int runW654C01401(){const int before=::ga2test::counters().failures;runToggle(false);runToggle(true);runStep(false);runStep(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW654C01401);
}
GA2_END_DISC_NS
#endif
