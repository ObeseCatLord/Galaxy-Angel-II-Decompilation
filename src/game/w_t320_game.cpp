// t320: selection transfer and model emission.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t186.h"
#include "common/w_t114_frame.h"
#include <cstring>

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;
constexpr uint32_t root320[]={0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
constexpr uint32_t sys320[]={0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t state320=0x4f0, valid320=0x3ec, hp320=0x208, timer320=0x228,
 max320=0x224, flag320=0x22c, rate320=0x2f8, amount320=0x2e4, current320=0x5fc,
 mark320=0x400, clear320=0x590, spent320=0x754, received320=0x758, reset320=0x2b4,
 tick320=0x61c, scale320=0x2d8, alive320=0x764;
#else
constexpr uint32_t state320=0x450, valid320=0x3bc, hp320=0x204, timer320=0x21c,
 max320=0x218, flag320=0x220, rate320=0x2e4, amount320=0x2d0, current320=0x554,
 mark320=0x3d0, clear320=0x50c, spent320=0x674, received320=0x678, reset320=0x2a4,
 tick320=0x574, scale320=0x2c4, alive320=0x6a0;
#endif
uint64_t sx320(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
uint32_t sys() { return load<uint32_t>(sys320[GA2_DISC]); }
uint32_t slot(uint32_t index) { return load<uint32_t>(sys()+0x178u+index*4u); }
uint32_t manager() {
 return load<uint32_t>(load<uint32_t>(load<uint32_t>(root320[GA2_DISC])+0xcu)+load<uint32_t>(sys()+state320)*4u);
}
void refill(uint32_t p,int32_t amount,float scale) {
 if(!load<uint32_t>(p+flag320)) return;
 int32_t t=load<int32_t>(p+timer320), limit=load<int32_t>(p+max320);
 store<uint32_t>(p+timer320,t<limit ? static_cast<uint32_t>(t)+static_cast<uint32_t>(::ga2::cvtWS(static_cast<float>(amount)*scale)) : static_cast<uint32_t>(limit));
}
struct SaveFloat20 {
 uint32_t bits;
 explicit SaveFloat20(uint32_t addr) { std::memcpy(&bits,&::ga2::g_env.ctx->f[20],4); store<uint32_t>(addr,bits); }
 ~SaveFloat20() { std::memcpy(&::ga2::g_env.ctx->f[20],&bits,4); }
};
void save56(const ::ga2::GuestFrame &f) {
 for(unsigned i=0;i<7;++i) w114::save(f,0x10u+i*8u,16u+i);
 w114::save(f,0x48,31);
}
}

// orig mugen-1 0x16cd38, eigou-1 0x16fb48, eigou-2 0x16d858; cluster C01654
// Transfer the requested amount between the selected slots.
void Game_TransferSlotAmount_C01654(gptr<void> self,gptr<void> request) {
 ::ga2::GuestFrame frame(0x30);
 for(unsigned i=0;i<4;++i) w114::save(frame,i*8u,16u+i);
 w114::save(frame,0x20,31);
 const auto localSlot = [&](uint32_t index) {
  return load<uint32_t>(self.addr + 0x178u + index * 4u);
 };
 const uint32_t r=request.addr, p=localSlot(load<uint32_t>(r));
 if(p && load<uint32_t>(p+valid320)) {
 refill(p,load<int32_t>(self.addr+tick320),load<float>(p+rate320));
 const int32_t n=load<int32_t>(r+4);
 if(n>0) {
  int32_t a=::ga2::cvtWS(static_cast<float>(n)*load<float>(p+amount320));
  const uint32_t link=load<uint32_t>(p+0x168);
  if(a<=0) a=1;
  const uint32_t current=load<uint32_t>(self.addr+current320);
  if(!link) {
   if(static_cast<int32_t>(current)<=0) a=0;
   else {
    const uint32_t q=localSlot(current);
    if(q && (!load<uint32_t>(q+valid320) || load<int32_t>(q+hp320)<=0)) a=0;
   }
  }
  if(link==current) {
   const uint32_t q=localSlot(0);
   if(q && (!load<uint32_t>(q+valid320) || load<int32_t>(q+hp320)<=0)) a=0;
  }
#if GA2_DISC_IS(EIGOU_1)
  if(!load<uint32_t>(p+0x2cc)) a=0;
#endif
  store<uint32_t>(p+reset320,0);
  store<uint32_t>(p+hp320,load<uint32_t>(p+hp320)-static_cast<uint32_t>(a));
  store<uint32_t>(p+spent320,load<uint32_t>(p+spent320)+static_cast<uint32_t>(a));
  const uint32_t q=localSlot(load<uint32_t>(r+8));
#if GA2_DISC_IS(EIGOU_1)
  constexpr uint32_t mode=0x14;
#else
  constexpr uint32_t mode=10;
#endif
  if(q && load<uint32_t>(q+valid320) && load<uint32_t>(q+0x16c)!=mode) {
   store<uint32_t>(q+received320,load<uint32_t>(q+received320)+static_cast<uint32_t>(a));
  }
 }
 {
  const uint32_t idx=load<uint32_t>(r+8)*4u;
  store<uint32_t>(p+mark320+idx,1);
  store<uint32_t>(p+clear320+idx,0);
  if(load<uint32_t>(p+0x168)==load<uint32_t>(self.addr+current320) && load<uint32_t>(self.addr+state320)==2) {
   Game_C01740(self,::ga2::floatFromBits(0x3e23d70au));
   const bool flag=Game_IsWord16COneOrConst(gptr<void>(p))!=0;
   const int32_t sub=load<int32_t>(r+0x10);
   if(sub>=0 && sub<3) Game_QueueModelPair_C01837(gptr<void>(manager()),(flag?4:12)+(sub!=0),sx320(p+0x190));
  }
 }
 }
 const uint32_t q=localSlot(load<uint32_t>(r+8));
#if GA2_DISC_IS(EIGOU_1)
 constexpr uint32_t mode2=0x14;
#else
 constexpr uint32_t mode2=10;
#endif
 if(q && load<uint32_t>(q+valid320) && load<uint32_t>(q+0x16c)!=mode2)
  refill(q,load<int32_t>(r+0xc),load<float>(q+rate320));
}

// orig mugen-1 0x18b238, eigou-1 0x1908d0, eigou-2 0x18bd58; cluster C02155
// Transform the offset and create the shot and associated model.
void Game_EmitTransformedShot_C02155(gptr<void> self,gptr<void> input,gptr<void> params,gptr<void> other) {
 ::ga2::GuestFrame f(0x40);
 for(unsigned i=0;i<5;++i) w114::save(f,0x10u+i*8u,16u+i);
 w114::save(f,0x38,31);
 store<uint32_t>(f.addr(),0); store<uint32_t>(f.addr()+4,0);
 store<uint32_t>(f.addr()+8,load<uint32_t>(params.addr+0x14)); store<uint32_t>(f.addr()+12,0);
 const uint32_t m=load<uint32_t>(input.addr+4);
 vu::set(4,vu::lqc2(m)); vu::set(5,vu::lqc2(m+16)); vu::set(6,vu::lqc2(m+32));
 vu::set(7,vu::lqc2(m+48)); vu::set(8,vu::lqc2(f.addr()));
 auto acc=vu::mula<vu::XYZW>(vu::acc(),vu::reg(4),vu::bc<vu::x>(vu::reg(8)));
 acc=vu::madda<vu::XYZW>(acc,vu::reg(5),vu::bc<vu::y>(vu::reg(8)));
 acc=vu::madda<vu::XYZW>(acc,vu::reg(6),vu::bc<vu::z>(vu::reg(8)));
 vu::setAcc(acc);
 vu::set(9,vu::madd<vu::XYZW>(vu::reg(9),acc,vu::reg(7),vu::bc<vu::w>(vu::reg(8))));
 vu::sqc2(f.addr(),vu::reg(9));
 const float random=::ga2::fdivS(static_cast<float>(Common_RandomNext31()),::ga2::floatFromBits(0x4effffffu));
 const uint32_t flag=random<load<float>(input.addr+0xc);
 Game_CreateShotTask_C03009(params.addr,self.addr,other.addr,flag,load<float>(m+0x30),load<float>(m+0x34),load<float>(m+0x38),
   load<float>(f.addr()),load<float>(f.addr()+4),load<float>(f.addr()+8));
 Game_NewIndexedCloneSprite_C02404(0x2b,sx320(m),1,0,0.f,0.f,0.f);
 Game_QueueModelPair_C01837(gptr<void>(manager()),10,sx320(self.addr+0x190));
 Game_UpdateVoiceReference_C01873(gptr<void>(load<uint32_t>(params.addr+0x24)),sx320(self.addr+0x190));
}

// orig mugen-1 0x18b390, eigou-1 0x190a28, eigou-2 0x18beb0; cluster C02156
void Game_EmitDirectedShot_C02156(gptr<void> self,gptr<void> input,gptr<void> params,gptr<void> other) {
 ::ga2::GuestFrame f(0x50); save56(f);
 Game_RandomDirection_C01673(load<uint32_t>(sys320[GA2_DISC]),gptr<void>(f.addr()),self,other,::ga2::cvtWS(load<float>(input.addr+0xc)));
 const uint32_t m=load<uint32_t>(input.addr+4);
 Game_NewShotTask_C03015(gptr<const void>(params.addr),self,other.addr,gptr<const void>(m),gptr<const void>(f.addr()));
 Game_NewIndexedCloneSprite_C02404(load<uint32_t>(params.addr)==0x13?0x35:0x31,sx320(m),1,0,0.f,0.f,0.f);
 Game_QueueModelPair_C01837(gptr<void>(manager()),2,sx320(self.addr+0x190));
 Game_UpdateVoiceReference_C01873(gptr<void>(load<uint32_t>(params.addr+0x7c)),sx320(self.addr+0x190));
}

// orig mugen-1 0x18b4a8, eigou-1 0x190b40, eigou-2 0x18bfc8; cluster C02157
void Game_EmitDirectedObject_C02157(gptr<void> self,gptr<void> input,gptr<void> params,gptr<void> other) {
 ::ga2::GuestFrame f(0x60); save56(f); SaveFloat20 saved(f.addr()+0x50);
 ::ga2::g_env.ctx->f[20]=0.f;
 Game_RandomDirection_C01673(load<uint32_t>(sys320[GA2_DISC]),gptr<void>(f.addr()),self,other,::ga2::cvtWS(load<float>(input.addr+0xc)));
 const uint32_t m=load<uint32_t>(input.addr+4);
 Game_NewShotObject_C03022(params,self,other.addr,gptr<void>(m),gptr<const void>(f.addr()),0.f);
 Game_NewIndexedCloneSprite_C02404(0x2c,sx320(m),1,0,0.f,0.f,0.f);
 Game_QueueModelPair_C01837(gptr<void>(manager()),2,sx320(self.addr+0x190));
 Game_UpdateVoiceReference_C01873(gptr<void>(load<uint32_t>(params.addr+0x58)),sx320(self.addr+0x190));
}

namespace {
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t scanBase320=0x904, scanStride320=0x64, radius320=0x964;
constexpr uint32_t mode320=0x14;
#else
constexpr uint32_t scanBase320=0x804, scanStride320=0x50, radius320=0x85c;
constexpr uint32_t mode320=10;
#endif
void queue320(uint32_t candidate,uint32_t request) {
 const int32_t group=load<int32_t>(request+0x30);
 if(group>=0 && group<3)
  Game_QueueModelPair_C01837(gptr<void>(manager()),group==0?0x14:0x15,sx320(candidate+0x190));
}
void update320(uint32_t candidate,uint32_t request) {
 refill(candidate,load<int32_t>(request+0x28),load<float>(candidate+rate320));
}
}

// orig mugen-1 0x16c7a8, eigou-1 0x16f368, eigou-2 0x16d2c8; cluster C01653
// Search the state list or the handle table for the first intersected slot.
gptr<void> Game_FindIntersectedSlot_C01653(gptr<void> self,gptr<void> request) {
 ::ga2::GuestFrame f(
#if GA2_DISC_IS(EIGOU_1)
  0x80
#else
  0x70
#endif
 );
#if GA2_DISC_IS(EIGOU_1)
 for(unsigned i=0;i<8;++i) w114::save(f,0x30u+8u*i,16u+i);
 w114::save(f,0x70,31); SaveFloat20 saved(f.addr()+0x78);
#else
 for(unsigned i=0;i<6;++i) w114::save(f,0x30u+8u*i,16u+i);
 w114::save(f,0x60,31); SaveFloat20 saved(f.addr()+0x68);
#endif
 const uint32_t r=request.addr, selected=slot(load<uint32_t>(r+0x24));
 int32_t amount=::ga2::cvtWS(static_cast<float>(load<int32_t>(r+0x20))*load<float>(selected+scale320));
 store<uint32_t>(r+0x20,static_cast<uint32_t>(amount<2?2:amount));
 if(!load<uint32_t>(self.addr+alive320)) store<uint32_t>(r+0x20,0);
 const uint32_t state=load<uint32_t>(sys()+state320);
 if(state>=6 || state==4) return gptr<void>(0);
 const bool first=state==0 || state==1 || state==3;
 if(!first && load<uint32_t>(r+0x24)==load<uint32_t>(sys()+current320) && load<uint32_t>(r+0x38)) {
  uint32_t table=load<uint32_t>(kData_Ptr_RaHandleTables_t186);
  if(!table) {
   table=C00059(0x144c).addr;
   Common_InitRaHandleTables_C00077(gptr<void>(table));
   store<uint32_t>(kData_Ptr_RaHandleTables_t186,table);
  }
  uint32_t node=Common_ObjectOfLink(gptr<void>(table),0x8f).addr;
  while(node) {
   if(Game_GetWord_C02385(gptr<void>(node))==0) {
    const auto point=Game_GetAddressPlus70_C02383(gptr<void>(node));
    if(Common_PointNearSegment_C00065(Game_GetConstantFloat_C02384(),gptr<const void>(point.addr),
       gptr<const void>(r),gptr<const void>(r+0x10))) {
     Game_InitializeHalfScale_C02382(gptr<void>(node)); return gptr<void>(0);
    }
   }
   const uint32_t next=load<uint32_t>(node+0x1c);
   node=next?next-0x1c:0;
  }
  const uint32_t candidate=Game_GetEntryWord340(self);
  if(!candidate) return gptr<void>(0);
  const float radius=Game_GetFloatByState16C(gptr<void>(candidate))*load<float>(candidate+radius320);
  ::ga2::g_env.ctx->f[20]=radius;
  Game_ComputeObjectPoint(gptr<void>(candidate),gptr<void>(f.addr()+0x10));
  if(!Common_PointNearSegment_C00065(radius,gptr<const void>(f.addr()+0x10),gptr<const void>(r),gptr<const void>(r+0x10)))
   return gptr<void>(0);
#if GA2_DISC_IS(EIGOU_1)
  if(!Game_ProbeNearestHit_C02335(sx320(load<uint32_t>(candidate+0x764)),request)) return gptr<void>(0);
#else
  if(!Game_ProbeNearestHit_C02335(sx320(load<uint32_t>(candidate+0x684)),request)) return gptr<void>(0);
#endif
#if GA2_DISC_IS(EIGOU_1)
  if(load<uint32_t>(candidate+0x170)==0x3d && load<uint32_t>(r+0x3c)) {
   const uint32_t bit=load<uint32_t>(selected+0x170);
   if(bit-1u<15u) store<uint32_t>(self.addr+0xb80,load<uint32_t>(self.addr+0xb80)|(1u<<bit));
  }
  if(load<uint32_t>(r+0x24)==load<uint32_t>(sys()+current320)) store<uint32_t>(self.addr+0xb8c,0);
  refill(candidate,load<int32_t>(self.addr+0x620),load<float>(candidate+rate320));
  store<uint32_t>(r+0x40,load<uint32_t>(candidate+0x168));
  const uint32_t index=load<uint32_t>(r+0x24)*4u;
  store<uint32_t>(candidate+mark320+index,1); store<uint32_t>(candidate+clear320+index,0);
#else
  store<uint32_t>(r+0x3c,load<uint32_t>(candidate+0x168));
#endif
#if GA2_DISC_IS(EIGOU_1)
  if(load<uint32_t>(selected+valid320)) update320(selected,r);
#endif
  queue320(candidate,r); return gptr<void>(candidate);
 }
 const uint32_t list=sys()+scanBase320+load<uint32_t>(selected+0x174)*scanStride320;
 for(uint32_t cursor=list;load<int8_t>(cursor)>=0;++cursor) {
  const uint32_t candidate=slot(load<uint8_t>(cursor));
  if(!candidate || !load<uint32_t>(candidate+valid320)) continue;
  if(first ? load<int32_t>(candidate+hp320)<=0 : load<uint32_t>(candidate+0x16c)!=mode320) continue;
  float radius=Game_GetFloatByState16C(gptr<void>(candidate))*load<float>(candidate+radius320);
#if GA2_DISC_IS(EIGOU_1)
  if(load<uint32_t>(selected+0x170)==7 && load<uint32_t>(r+0x34))
   radius+=Game_GetFloatByState16C(gptr<void>(selected))*load<float>(selected+radius320);
#endif
  const uint32_t point=f.addr()+(first?0u:0x20u)+
#if GA2_DISC_IS(EIGOU_1)
   (first?0x10u:0u);
#else
   0u;
#endif
  ::ga2::g_env.ctx->f[20]=radius;
  Game_ComputeObjectPoint(gptr<void>(candidate),gptr<void>(point));
  if(!Common_PointNearSegment_C00065(radius,gptr<const void>(point),gptr<const void>(r),gptr<const void>(r+0x10))) continue;
#if GA2_DISC_IS(EIGOU_1)
  if(load<uint32_t>(candidate+0x170)==0x3d && load<uint32_t>(r+0x3c)) {
   const uint32_t bit=load<uint32_t>(selected+0x170);
   if(bit-1u<15u) store<uint32_t>(self.addr+0xb80,load<uint32_t>(self.addr+0xb80)|(1u<<bit));
  }
  if(load<uint32_t>(r+0x24)==load<uint32_t>(sys()+current320)) store<uint32_t>(self.addr+0xb8c,0);
  refill(candidate,load<int32_t>(self.addr+0x620),load<float>(candidate+rate320));
  store<uint32_t>(r+0x40,load<uint32_t>(candidate+0x168));
  const uint32_t index=load<uint32_t>(r+0x24)*4u;
  store<uint32_t>(candidate+mark320+index,1); store<uint32_t>(candidate+clear320+index,0);
  if(load<uint32_t>(candidate+0x2cc) ||
     (load<uint32_t>(candidate+0x170)==0x3d && load<uint32_t>(r+0x3c)))
   Game_ConsumeFirstPositiveNode_C02344(sx320(load<uint32_t>(candidate+0x764)),request);
#else
  store<uint32_t>(r+0x3c,load<uint32_t>(candidate+0x168));
  const uint32_t index=load<uint32_t>(r+0x24)*4u;
  store<uint32_t>(candidate+mark320+index,1); store<uint32_t>(candidate+clear320+index,0);
  if(first && load<uint32_t>(selected+valid320)) update320(selected,r);
  Game_ConsumeFirstPositiveNode_C02344(sx320(load<uint32_t>(candidate+0x684)),request);
#endif
  queue320(candidate,r); return gptr<void>(candidate);
 }
 return gptr<void>(0);
}

#endif
GA2_END_DISC_NS
