#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>

#if !GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00950000u,listed=0x00951000u,ownerA=0x00952000u,ownerB=0x00953000u,node=0x00954000u;
constexpr uint32_t table=0x00955000u,slots=0x00956000u,generations=0x00957000u,event=0x00958000u,handleObj=0x00959000u,params=0x0095a000u,visibleObj=0x0095b000u,manager=0x0095c000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t entry=0x1ec2e8u,listedSlot=0x2cd9a8u,handleSlot=0x2b64c0u,eventSlot=0x2d4814u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry=0x2050a8u,listedSlot=0x2e9fd0u,handleSlot=0x2d29c0u,eventSlot=0x2f0e68u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t entry=0x1edd90u,listedSlot=0x2cf4c8u,handleSlot=0x2b7fc0u,eventSlot=0x2d6314u;
#else
constexpr uint32_t entry=0x205d10u,listedSlot=0x2eb080u,handleSlot=0x2d3a40u,eventSlot=0x2f1f28u;
#endif
void setup(Env&e,bool listedStateOne){
 clearArena();e.prepare();
 std::memset(mem(self),0,0x100u);std::memset(mem(ownerA),0,0x100u);std::memset(mem(ownerB),0,0x100u);std::memset(mem(visibleObj),0,0x100u);
 put32(self+4u,0x00010000u);put16(self+6u,1u);put32(self+0x34u,manager);put32(self+0x38u,visibleObj);
 put32(visibleObj+8u,0u);put32(visibleObj+0x10u,0x20000000u);
 put32(listed,ownerA);put32(listed+4u,ownerB);put32(ownerA+0x78u,ownerA+0x78u);put32(ownerB+0x78u,ownerB+0x78u);
 if(!listedStateOne){const uint32_t head=ownerA+0x78u,link=node+0x88u;put32(head,link);put32(link,head);put32(node+0x90u,4u);put32(node+0x94u,1u);}
 put32(listedSlot,listed);put32(handleSlot,table);put32(eventSlot,event);
 put32(table+4u,slots);put32(table+8u,slots+4u);put32(table+0x14u,generations);put32(generations,1u);put32(slots,handleObj);put32(event+0x20u,0x00010000u);
 put32(handleObj+0xd4u,0u);for(uint32_t i=0;i<5u;++i)put32(params+i*4u,0x101u+i);
 put32(params,8u);put32(params+4u,0x12345678u);
}
void checkFrame(uint32_t sp,int64_t index){
 const uint32_t frame=sp-0x60u;
 for(unsigned i=0;i<8u;++i)GA2T_CHECK(get64(frame+0x10u+8u*i)==pattern(16u+i));
 GA2T_CHECK(get64(frame+0x50u)==pattern(30u)&&get64(frame+0x58u)==kReturn);
 const uint32_t expected0=index>=4?0x104u:0u,expected4=index>=5?0x105u:0u;
 GA2T_CHECK(get32(frame)==expected0&&get32(frame+4u)==expected4);
}
void run(bool guest){
 for(unsigned which=0;which<4u;++which){
  Env e;GA2T_CHECK(e.ok);if(!e.ok)return;const bool falseList=which==0u;setup(e,!falseList);const uint32_t sp=get(e.ctx,29u);
  const int64_t mode=falseList?1:(which==3u?0:1);const int64_t index=which==0u?3:(which==1u?2:(which==2u?4:5));
  const uint32_t result=static_cast<uint32_t>(invoke<&C07219>(e,guest,entry,gptr<void>(self),0xfeedfacecafebeefull,mode,index,gptr<const uint32_t>(params)));
  GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());checkFrame(sp,index);
  if(falseList){GA2T_CHECK(result==1u&&(get32(visibleObj+0x10u)&0x20000000u)!=0u);GA2T_CHECK(get32(self+4u)==0x00010000u);}
  else{GA2T_CHECK(result==0u&&(get32(visibleObj+0x10u)&0x20000000u)==0u);GA2T_CHECK(get32(self+4u)==0x00010000u);}
 }
 {
  Env e;GA2T_CHECK(e.ok);if(!e.ok)return;setup(e,true);put32(self+4u,0x00010024u);const uint32_t sp=get(e.ctx,29u);
  const uint32_t result=static_cast<uint32_t>(invoke<&C07219>(e,guest,entry,gptr<void>(self),0u,1,1,gptr<const uint32_t>(params)));
  GA2T_CHECK(result==4u&&get32(self+4u)==0x00010024u&&get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
  checkFrame(sp,1);
 }
}
}
int runW691C07219(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW691C07219);
}
GA2_END_DISC_NS
#endif
