// Synthetic slot selection and emission cases for t320.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t206.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t181_support.h"
#include "w_t209_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace tests {
using namespace t181test;
using ::ga2::gptr;
namespace {
constexpr uint32_t sys=0x900000, owner=0x902000, req=0x904000, target=0x906000,
 input=0x908000, params=0x90a000, other=0x90c000, matrix=0x90e000, models=0x920000,
 descs=0x921000, motions=0x925000, clump=0x929000, modes=0x92a000,
 atoms=0xc14000, objects=0xc10000, draw=0x930000, sentinel=0x931000;
constexpr uint32_t sysSlot[]={0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t queues[]={0x2ccb30,0x2e9080,0x2ce650,0x2f7130,0x2ea130};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t st=0x4f0, cur=0x5fc, valid=0x3ec, hp=0x208, scale=0x2d8,
 rate=0x2f8, timer=0x228, limit=0x224, flag=0x22c, tick=0x61c, alive=0x764,
 spent=0x754, received=0x758, reset=0x2b4, modelTable=0x728, pools=0x734;
#else
constexpr uint32_t st=0x450, cur=0x554, valid=0x3bc, hp=0x204, scale=0x2c4,
 rate=0x2e4, timer=0x21c, limit=0x218, flag=0x220, tick=0x574, alive=0x6a0,
 spent=0x674, received=0x678, reset=0x2a4, modelTable=0x664, pools=0x670;
#endif
void setup320(Env &env) {
 clearArena(); stubs().reset();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
 put32(sysSlot[GA2_DISC],sys);
 put32(sys+0x178,owner); put32(sys+0x17c,target);
}
void selection320(bool guest) {
 Env env; if(!env.ok) return;
 for(int32_t n : {0,1,8}) {
  setup320(env);
  put32(owner+valid,1); put32(owner+hp,30); put32(owner+reset,9);
  put32(owner+0x168,7); put32(owner+0x2d0,floatBitsOf(0.5f));
#if GA2_DISC_IS(EIGOU_1)
  put32(owner+0x2cc,1); // The eigou-1 transfer requires this word.
  put32(owner+0x2e4,floatBitsOf(0.5f));
  put32(owner+0x2d0,0);
  put32(owner+0x2e4,floatBitsOf(0.5f));
#endif
  put32(target+valid,1); put32(target+0x16c,1);
  put32(req,0); put32(req+4,static_cast<uint32_t>(n)); put32(req+8,1);
  invoke<&Game_TransferSlotAmount_C01654>(env,guest,kAddr_Game_TransferSlotAmount_C01654,
   gptr<void>(sys),gptr<void>(req));
  if(n) {
   const uint32_t amount=n==1?1u:4u;
   GA2T_CHECK(get32(owner+hp)==30u-amount && get32(owner+spent)==amount);
   GA2T_CHECK(get32(target+received)==amount && get32(owner+reset)==0);
#if GA2_DISC_IS(EIGOU_1)
   GA2T_CHECK(get32(owner+0x404)==1);
#else
   GA2T_CHECK(get32(owner+0x3d4)==1);
#endif
  } else {
   GA2T_CHECK(get32(owner+hp)==30 && get32(owner+reset)==9);
#if GA2_DISC_IS(EIGOU_1)
   GA2T_CHECK(get32(owner+0x404)==1 && get32(owner+0x594)==0);
#else
   GA2T_CHECK(get32(owner+0x3d4)==1 && get32(owner+0x510)==0);
#endif
  }
  GA2T_CHECK(!guest || env.preserved());
 }
#if GA2_DISC_IS(EIGOU_1)
 // The transfer flag can suppress damage while still clearing the reset word.
 setup320(env);
 put32(owner+valid,1); put32(owner+hp,30); put32(owner+reset,9);
 put32(owner+0x168,7); put32(owner+0x2e4,floatBitsOf(0.5f));
 put32(target+valid,1); put32(target+0x16c,1);
 put32(req,0); put32(req+4,8); put32(req+8,1);
 invoke<&Game_TransferSlotAmount_C01654>(env,guest,kAddr_Game_TransferSlotAmount_C01654,
  gptr<void>(sys),gptr<void>(req));
 GA2T_CHECK(get32(owner+hp)==30 && get32(owner+spent)==0 && get32(owner+reset)==0);
 GA2T_CHECK(!guest || env.preserved());
#endif
 // A linked slot matching the current handle suppresses damage when slot zero is invalid.
 setup320(env);
 put32(sys+0x178,target); put32(sys+0x180,owner);
 put32(sys+cur,7); put32(owner+valid,1); put32(owner+hp,30);
 put32(owner+0x168,7); put32(owner+0x2d0,floatBitsOf(1.f));
#if GA2_DISC_IS(EIGOU_1)
 put32(owner+0x2e4,floatBitsOf(1.f));
#endif
 put32(req,2); put32(req+4,4); put32(req+8,0);
 invoke<&Game_TransferSlotAmount_C01654>(env,guest,kAddr_Game_TransferSlotAmount_C01654,
  gptr<void>(sys),gptr<void>(req));
 GA2T_CHECK(get32(owner+hp)==30 && get32(owner+spent)==0 && (!guest || env.preserved()));
 // Exercise an empty list and a list containing an invalid slot before its terminator.
 for(uint32_t list : {0xffu,0xff01u}) {
  setup320(env); put32(owner+scale,floatBitsOf(1.f)); put32(owner+alive,1);
  put32(req+0x20,5); put32(req+0x24,0);
#if GA2_DISC_IS(EIGOU_1)
  put32(sys+0x904,list);
#else
  put32(sys+0x804,list);
#endif
  const auto result=invoke<&Game_FindIntersectedSlot_C01653>(env,guest,kAddr_Game_FindIntersectedSlot_C01653,
   gptr<void>(owner),gptr<void>(req));
  GA2T_CHECK(result==0 && get32(req+0x20)==5 && (!guest || env.preserved()));
 }
 for(uint32_t state : {4u,6u}) {
  setup320(env); put32(sys+st,state); put32(owner+scale,floatBitsOf(1.f));
  put32(owner+alive,1); put32(req+0x20,5); put32(req+0x24,0);
  const auto result=invoke<&Game_FindIntersectedSlot_C01653>(env,guest,kAddr_Game_FindIntersectedSlot_C01653,
   gptr<void>(owner),gptr<void>(req));
  GA2T_CHECK(result==0 && get32(req+0x20)==5 && (!guest || env.preserved()));
 }
}
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t bank=0x2f75dc;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t bank=0x2e952c;
#else
constexpr uint32_t bank=0x2ea5dc;
#endif
void emission320(Env &env) {
 setup320(env); seedNodePool(); seedDefaultHeap();
 put32(kData_Ptr_HandleTables_t105,0);
 put32(kData_Word_NoSlotHandle_t175,0x0badc0de);
 put32(kData_ObjCounter_t199,5); put32(kData_ListOwner_t199,draw);
 put32(draw+4,draw+0x100); put32(draw+0x12c,sentinel);
 put32(sentinel,sentinel); put32(sentinel+4,sentinel);
 put32(kData_Ptr_SceneHolder_t195,draw); put32(kData_Word_ObjSerial_t195,0x100);
 put32(draw+8,draw+0x200);
 put32(kData_Word_HeapFree_t195,0x200000);
 put32(sys+modelTable,models);
 for(uint32_t k=0;k<0x40;++k) {
  uint32_t d=descs+0x40*k,m=motions+0x20*k;
  put32(models+4*k,d); put32(d+0xc,clump); put32(d+0x1c,m);
  put32(m+0x10,0x5f544d41); put32(m+0x14,1);
 }
 put32(kData_Word_2cf7a4,0x21); put32(kData_Word_2cf78c,0x31);
 put32(clump+4,modes); put32(clump+8,1); put32(clump+0x10,modes+0x100);
 put32(clump+0x18,modes+0x200); put32(clump+0x20,modes+0x300); put32(modes,1);
 AxlFixedMemPool_Init(gptr<void>(sys+pools),objects,0x1000,0x400);
 AxlFixedMemPool_Init(gptr<void>(sys+pools+0x18),atoms,0x2000,0x800);
 for(uint32_t k=0;k<16;++k) put32(matrix+4*k,k%5==0?0x3f800000:0);
 put32(input+4,matrix); put32(input+0xc,floatBitsOf(0.5f));
 put32(owner+0x190,floatBitsOf(1.f)); put32(other+0x194,floatBitsOf(2.f));
 put32(params+0x14,floatBitsOf(3.f)); put32(params+0x1c,floatBitsOf(1.f));
 put32(params+0x24,0); put32(params+0x58,0); put32(params+0x74,0);
 put32(bank+0x94,0); put32(bank+0x98,0);
 put32(kData_RandomIndex,0);
 for(uint32_t i=0;i<521;++i) put32(kData_RandomState+4*i,0x1234567u*(i+1u));
 for(uint32_t i=0;i<6*16*2;++i) put32(queues[GA2_DISC]+4*i,0);
}
// A hit on the current slot uses the scene selected through the root's array.
void impact320(bool guest) {
 Env env; if(!env.ok) return;
 constexpr uint32_t roots[]={0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
 constexpr uint32_t pending[]={0x2ccb18,0x2e9068,0x2ce638,0x2f7118,0x2ea118};
 constexpr uint32_t root=0x940000, scenes=0x941000, scene=0x942000, records=0x943000;
 emission320(env);
 put32(sys+st,2); put32(sys+cur,1); put32(target+0x168,1); put32(target+valid,1);
 put32(sys+(GA2_DISC_IS(EIGOU_1)?0xd8c:0xba0),other);
 put32(req,1); put32(req+4,0); put32(req+8,0); put32(req+0x10,1);
 put32(roots[GA2_DISC],root); put32(root+0xc,scenes); put32(scenes+8,scene);
 put32(scene+0x90,floatBitsOf(3.f)); put32(scene+0x94,floatBitsOf(4.f));
 put32(pending[GA2_DISC],0); put32(pending[GA2_DISC]+4,0);
 // Only the vibration table admits the target at distance five.
 put32(kData_Ptr_SlgModelTable_t206-4,records+0x200);
 put32(kData_Ptr_SlgModelTable_t206,records);
 put32(records+0x14,records+0x100); put32(records+0x18,records+0x114);
 put32(records+0x108,floatBitsOf(6.f));
 for(unsigned group : {5u,13u}) put32(queues[GA2_DISC]+(group*6+2)*8+4,1);
 invoke<&Game_TransferSlotAmount_C01654>(env,guest,kAddr_Game_TransferSlotAmount_C01654,
  gptr<void>(sys),gptr<void>(req));
 GA2T_CHECK(env.ctx.vu0_q==5.f);
 GA2T_CHECK(get32(pending[GA2_DISC])==0 && get32(pending[GA2_DISC]+4)!=0);
 GA2T_CHECK(!guest || env.preserved());
}
void emissions320(bool guest) {
 Env env; if(!env.ok) return;
 emission320(env);
 invoke<&Game_EmitTransformedShot_C02155>(env,guest,kAddr_Game_EmitTransformedShot_C02155,
  gptr<void>(owner),gptr<void>(input),gptr<void>(params),gptr<void>(other));
 GA2T_CHECK(get32(kData_ObjCounter_t199)>5 && (!guest || env.preserved()));
 emission320(env);
 invoke<&Game_EmitDirectedShot_C02156>(env,guest,kAddr_Game_EmitDirectedShot_C02156,
  gptr<void>(owner),gptr<void>(input),gptr<void>(params),gptr<void>(other));
 GA2T_CHECK(get32(kData_ObjCounter_t199)>5 && (!guest || env.preserved()));
 emission320(env);
 invoke<&Game_EmitDirectedObject_C02157>(env,guest,kAddr_Game_EmitDirectedObject_C02157,
  gptr<void>(owner),gptr<void>(input),gptr<void>(params),gptr<void>(other));
 GA2T_CHECK(get32(kData_Word_ObjSerial_t195)>0x100 && (!guest || env.preserved()));
 // Locate the new shot by shooter and owner, independently of heap placement.
 uint32_t shots=0;
 for(uint32_t p=kHeapBlock;p+0x160<=kHeapBlock+kHeapSize;p+=4) {
  if(get32(p+0xdc)!=owner || get32(p+0xe4)!=params) continue;
  GA2T_CHECK(get32(p+0xe0)==other);
  ++shots;
 }
 GA2T_CHECK(shots==1);
}
}
int runW320Functions() {
 const int before=::ga2test::counters().failures;
 for(bool guest : {false,true}) { selection320(guest); emissions320(guest); impact320(guest); }
 return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW320Functions);
}
#endif

#if GA2_FAMILY_IS(A)
namespace tests {
using namespace t115test;
using ::ga2::gptr;
namespace {
void range320(bool guest) {
 ::t115test::Env env; if(!env.ok) return;
 constexpr uint32_t self=0x940000, target=0x942000, records=0x944000, table=0x946000, sys=0x948000;
 constexpr uint32_t sysSlot[]={0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
 for(int scenario : {0,1,2}) {
  ::t115test::clearArena();
#ifdef runNative
  ::origcheck::readOnlyData();
#endif
  env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
  put32(sysSlot[GA2_DISC],sys); put32(sys+0x800,table);
  put32(self+0x2fc,target); put32(target+0x168,10); put32(target+0x680,0);
  put32(self+0x350,floatBitsOf(0.f)); put32(self+0x34c,floatBitsOf(100.f));
  put32(self+0x180,floatBitsOf(3.f));
  put32(self+0x358,records); put32(self+0x35c,records+(scenario?0x14:0));
  put32(records+8,0); put32(records+0x10,floatBitsOf(2.f));
  put32(table+4,0); // A timer with no attached object does not emit.
  if(scenario==2) put32(self+0x350,floatBitsOf(4.f)); // Outside the range.
  invoke<&Game_UpdateRangeEmitters_C06897>(env,guest,kAddr_Game_UpdateRangeEmitters_C06897,0.5f,gptr<void>(self));
  GA2T_CHECK(get32(records+0x10)==floatBitsOf(scenario==1?1.5f:2.f));
  GA2T_CHECK(!guest || env.preserved());
 }
}

// The shot path uses the real model pools, heap and draw list (as in t202).
void seedRangeShot320(uint32_t sys) {
 constexpr uint32_t queues[]={0x2ccb30,0x2e9080,0x2ce650,0x2f7130,0x2ea130};
 constexpr uint32_t models=0x920000, descs=0x921000, motions=0x925000,
  clump=0x929000, modes=0x92a000, draw=0x930000, sentinel=0x931000,
  objects=0xc10000, atoms=0xc14000, managers=0x932000;
 t181test::seedNodePool(); t209test::seedBase();
 put32(kData_Ptr_HandleTables_t105,0);
 put32(kData_Word_NoSlotHandle_t175,0x0badc0de);
 put32(kData_ObjCounter_t199,5);
 put32(kData_ListOwner_t199,draw);
 put32(draw+4,draw+0x100); put32(draw+0x12c,sentinel);
 put32(sentinel,sentinel); put32(sentinel+4,sentinel);
 put32(kData_Ptr_SceneHolder_t195,draw);
 put32(kData_Word_ObjSerial_t195,0x100);
 put32(kData_Word_HeapFree_t195,0x200000);
 // C01837's table is independent of the scene holder and model table.
 put32(draw+0xc,managers); put32(managers,sys);
 for(uint32_t i=0;i<6*16*2;++i) put32(queues[GA2_DISC]+4*i,0);
 put32(sys+0x5b4,models);
 for(uint32_t k=0;k<0x40;++k) {
  uint32_t d=descs+0x40*k,m=motions+0x20*k;
  put32(models+4*k,d); put32(d+0xc,clump); put32(d+0x1c,m);
  put32(m+0x10,0x5f544d41); put32(m+0x14,1);
 }
 put32(kData_Word_2cf7a4,0x21); put32(kData_Word_2cf78c,0x31);
 put32(clump+4,modes); put32(clump+8,1); put32(clump+0x10,modes+0x100);
 put32(clump+0x18,modes+0x200); put32(clump+0x20,modes+0x300); put32(modes,1);
 AxlFixedMemPool_Init(gptr<void>(sys+0x5c0),objects,0x1000,0x400);
 AxlFixedMemPool_Init(gptr<void>(sys+0x5d8),atoms,0x2000,0x800);
}

// Exercise every dispatch mode, including a real shot allocation for mode 3.
void rangeModes320(bool guest) {
 ::t115test::Env env; if(!env.ok) return;
 constexpr uint32_t self=0x940000, target=0x942000, record=0x944000,
  sys=0x948000, bank=0x94a000, matrix=0x94c000;
 constexpr uint32_t sysSlot[]={0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
 for(uint32_t mode=0;mode<=8;++mode) {
  ::t115test::clearArena();
#ifdef runNative
  ::origcheck::readOnlyData();
#endif
  env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
  put32(sysSlot[GA2_DISC],sys); put32(sys+0x800,bank);
  put32(self+0x2fc,target); put32(target+0x168,10);
  put32(target+0x188,floatBitsOf(10.f));
  put32(self+0x350,floatBitsOf(0.f)); put32(self+0x34c,floatBitsOf(100.f));
  put32(self+0x358,record); put32(self+0x35c,record+0x14);
  if(mode==3) { seedRangeShot320(sys); put32(sysSlot[GA2_DISC],sys); }
  put32(record+4,matrix); put32(record+0x10,floatBitsOf(mode<4?0.f:2.f));
  for(uint32_t i=0;i<16;++i) put32(matrix+4*i,i%5==0?floatBitsOf(1.f):0);
  if(mode==2) put32(matrix+0x28,floatBitsOf(-1.f));
  put32(bank+4,mode);
  // Modes 1 and 2 face away from the target. Mode 3 constructs a shot.
  // Aimed modes: zero angle and an identity matrix admit the target.
  put32(bank+8,floatBitsOf(mode==6||mode==7?3.f:0.f));
  put32(bank+0xc,floatBitsOf(mode<4?2.f:mode<6?0.f:100.f));
  put32(bank+0x10,floatBitsOf(mode==4 || mode==5?100.f:0.f));
  put32(bank+0x14,floatBitsOf(mode<4?-1.f:0.f));
  put32(bank+0x1c,floatBitsOf(0.f));
  put32(kData_RandomIndex,0);
  for(uint32_t i=0;i<521;++i) put32(kData_RandomState+4*i,0x1234567u*(i+1u));
  invoke<&Game_UpdateRangeEmitters_C06897>(env,guest,kAddr_Game_UpdateRangeEmitters_C06897,
   0.5f,gptr<void>(self));
  const float expected=mode==0?-0.5f:mode==8?2.f:1.5f;
  if(mode==3) GA2T_CHECK(get32(kData_ObjCounter_t199)>5);
  if(mode==1 || mode==2) GA2T_CHECK(get32(kData_RandomIndex)==(mode==1?3u:1u));
  GA2T_CHECK(get32(record+0x10)==floatBitsOf(expected));
  GA2T_CHECK(!guest || env.preserved());
 }
}
// The list is a sequence of 0x14-byte records, each with its own bank index.
void rangeTraversal320(bool guest) {
 ::t115test::Env env; if(!env.ok) return;
 constexpr uint32_t self=0x940000, target=0x942000, records=0x944000,
  sys=0x948000, banks=0x94a000;
 constexpr uint32_t sysSlot[]={0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
 ::t115test::clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
 put32(sysSlot[GA2_DISC],sys); put32(sys+0x800,banks);
 put32(self+0x2fc,target); put32(target+0x168,10);
 put32(target+0x188,floatBitsOf(10.f));
 put32(self+0x350,floatBitsOf(0.f)); put32(self+0x34c,floatBitsOf(100.f));
 put32(self+0x358,records); put32(self+0x35c,records+3*0x14);
 put32(banks+4,8); put32(banks+0x7c+4,0); put32(banks+2*0x7c+4,1);
 for(uint32_t i=0;i<3;++i) {
  put32(records+0x14*i+8,(i+2)%3);
  put32(records+0x14*i+0x10,floatBitsOf(2.f+static_cast<float>(i)));
 }
 // Mode 1 has no attached matrix; its timer still advances.
 invoke<&Game_UpdateRangeEmitters_C06897>(env,guest,kAddr_Game_UpdateRangeEmitters_C06897,
  0.5f,gptr<void>(self));
 GA2T_CHECK(get32(records+0x10)==floatBitsOf(1.5f));
 GA2T_CHECK(get32(records+0x14+0x10)==floatBitsOf(3.f));
 GA2T_CHECK(get32(records+2*0x14+0x10)==floatBitsOf(3.5f));
 GA2T_CHECK(!guest || env.preserved());
}

}
int runW320Range() {
 const int before=::ga2test::counters().failures;
 for(bool guest : {false,true}) { range320(guest); rangeModes320(guest); rangeTraversal320(guest); }
 return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW320Range);
}
#endif

GA2_END_DISC_NS
