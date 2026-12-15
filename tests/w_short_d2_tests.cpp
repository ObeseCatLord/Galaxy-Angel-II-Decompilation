// Art-free differential-independent checks for D2 leaves.
#include "ga2gen.h"
#include "ga2/field.h"
#include "ga2/abi.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"
#include <cstdint>
#include <array>

GA2_BEGIN_DISC_NS
namespace tests { using ::ga2::field; using ::ga2::gptr; using namespace ::ga2test;
namespace {
void runBody() {
 auto before=counters().failures;
 auto *oldArena=::ga2::g_arena; auto *oldRdram=::ga2::g_env.rdram;
 auto *oldCtx=::ga2::g_env.ctx; auto *oldRuntime=::ga2::g_env.runtime;
 PS2Runtime runtime;
 const bool initialized=runtime.memory().initialize(); GA2T_CHECK(initialized);
 if(!initialized) return;
 auto *ram=runtime.memory().getRDRAM();
 R5900Context seed{}; runtime.eeScheduler().reset(ram,seed);
 runtime.eeScheduler().bindMainContextForSyscall(seed,ram);
 auto *active=runtime.eeScheduler().currentContext(); GA2T_CHECK(active!=nullptr);
 if(!active) return;
 ::ga2::g_arena=ram; ::ga2::g_env.rdram=ram; ::ga2::g_env.ctx=active; ::ga2::g_env.runtime=&runtime;
 struct Restore { uint8_t *arena,*rdram; R5900Context *ctx; PS2Runtime *runtime; ~Restore(){::ga2::g_arena=arena;::ga2::g_env.rdram=rdram;::ga2::g_env.ctx=ctx;::ga2::g_env.runtime=runtime;} } restore{oldArena,oldRdram,oldCtx,oldRuntime};
 auto &ctx=*active;
 constexpr uint32_t obj=0x00800000u, lhs=0x00810000u, rhs=0x00811000u;
 // C01159: both pair rotation and the conditional FPU store.
 field<uint32_t>(gptr<void>(obj),0x28)=0x11112222; field<uint32_t>(gptr<void>(obj),0x2c)=0x33334444;
 field<uint32_t>(gptr<void>(obj),0x38)=0x12345678; ctx.f[0]=4.25f;
#if GA2_DISC_IS(EIGOU_1)
 field<uint32_t>(gptr<void>(obj),0x40)=0x11112222; field<uint32_t>(gptr<void>(obj),0x44)=0x33334444;
 field<uint32_t>(gptr<void>(obj),0x50)=0x12345678;
 ::ga2::abi::setScalarReg(ctx.r[4],obj); ::ga2::abi::setScalarReg(ctx.r[5],0xaabbccdd); ::ga2::abi::setScalarReg(ctx.r[6],0x55667788); ::ga2::abi::setScalarReg(ctx.r[7],0); ::ga2::abi::setScalarReg(ctx.r[31],0x00100200);
 ctx.pc=kAddr_Game_C01159; Game_C01159(gptr<void>(obj),0xaabbccdd,0x55667788,0);
 GA2T_CHECK(ctx.branch_pc==kAddr_Game_C01159+0x30u); GA2T_CHECK(ctx.pc==0x00100200u);
 GA2T_CHECK(field<uint32_t>(gptr<void>(obj),0x48)==0x11112222);
 GA2T_CHECK(field<uint32_t>(gptr<void>(obj),0x40)==0xaabbccdd); GA2T_CHECK(field<uint32_t>(gptr<void>(obj),0x44)==0x55667788);
 GA2T_CHECK(field<uint32_t>(gptr<void>(obj),0x4c)==0x33334444);
 GA2T_CHECK(field<uint32_t>(gptr<void>(obj),0x50)==0); GA2T_CHECK(ctx.f[0]==4.25f);
#else
 ::ga2::abi::setScalarReg(ctx.r[4],obj); ::ga2::abi::setScalarReg(ctx.r[5],0xaabbccdd); ::ga2::abi::setScalarReg(ctx.r[6],0x55667788); ::ga2::abi::setScalarReg(ctx.r[7],0); ::ga2::abi::setScalarReg(ctx.r[31],0x00100200);
 ctx.pc=kAddr_Game_C01159; Game_C01159(gptr<void>(obj),0xaabbccdd,0x55667788,0);
 GA2T_CHECK(field<uint32_t>(gptr<void>(obj),0x30)==0x11112222);
 GA2T_CHECK(field<uint32_t>(gptr<void>(obj),0x28)==0xaabbccdd); GA2T_CHECK(field<uint32_t>(gptr<void>(obj),0x2c)==0x55667788);
 GA2T_CHECK(field<uint32_t>(gptr<void>(obj),0x34)==0x33334444);
 GA2T_CHECK(field<uint32_t>(gptr<void>(obj),0x38)==0); GA2T_CHECK(ctx.f[0]==4.25f);
#endif
 GA2T_CHECK(ctx.branch_pc==kAddr_Game_C01159+0x30u); GA2T_CHECK(ctx.pc==0x00100200u);
 ::ga2::abi::setScalarReg(ctx.r[4],obj); ::ga2::abi::setScalarReg(ctx.r[5],1); ::ga2::abi::setScalarReg(ctx.r[6],2); ::ga2::abi::setScalarReg(ctx.r[7],1); ::ga2::abi::setScalarReg(ctx.r[31],0x00100200);
 ctx.pc=kAddr_Game_C01159; Game_C01159(gptr<void>(obj),1,2,1);
 GA2T_CHECK(ctx.branch_pc==kAddr_Game_C01159+0x24u); GA2T_CHECK(ctx.pc==0x00100200u);
#if GA2_DISC_IS(EIGOU_1)
 GA2T_CHECK(field<uint32_t>(gptr<void>(obj),0x50)==0xbf800000u);
#else
 GA2T_CHECK(field<uint32_t>(gptr<void>(obj),0x38)==0xbf800000u);
#endif
 // C01570: equal, first-byte mismatch, and final-byte mismatch; the E discs
 // additionally compare bytes 9 and 10 before bytes 2 through 8.
 for(unsigned i=0;i<11;i++){field<uint8_t>(gptr<void>(lhs),i)=uint8_t(i+1);field<uint8_t>(gptr<void>(rhs),i)=uint8_t(i+1);}
 ctx.r[10]=_mm_set_epi64x(0x778899aabbccddeeLL,0x1122334455667788LL);
 ctx.pc=kAddr_Game_C01570; GA2T_CHECK(Game_C01570(gptr<const char>(lhs),gptr<const char>(rhs))==0);
 GA2T_CHECK(ctx.branch_pc==kAddr_Game_C01570+(GA2_DISC_IS(EIGOU_1)||GA2_DISC_IS(EIGOU_2)?0xb0u:0x90u));
 GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[10])==0x1122334455667788LL);
 field<uint8_t>(gptr<void>(rhs),0)=99; ctx.pc=kAddr_Game_C01570;
 GA2T_CHECK(Game_C01570(gptr<const char>(lhs),gptr<const char>(rhs))==1);
 field<uint8_t>(gptr<void>(rhs),0)=1; field<uint8_t>(gptr<void>(rhs),8)=99;
 ctx.pc=kAddr_Game_C01570; GA2T_CHECK(Game_C01570(gptr<const char>(lhs),gptr<const char>(rhs))==1);
 // C02638 clears all four independent words.
 ctx.pc=kAddr_Game_C02638; Game_C02638();
 GA2T_CHECK(ctx.branch_pc==kAddr_Game_C02638+0x20u);
#if GA2_DISC_IS(ZETTAI)
 GA2T_CHECK(field<uint32_t>(gptr<void>(0x2cd428),0)==1); GA2T_CHECK(field<uint32_t>(gptr<void>(0x2cd420),0)==0); GA2T_CHECK(field<uint32_t>(gptr<void>(0x2cd424),0)==0); GA2T_CHECK(field<uint32_t>(gptr<void>(0x7eb6b4),0)==0);
#elif GA2_DISC_IS(MUGEN_1)
 GA2T_CHECK(field<uint32_t>(gptr<void>(0x2e9948),0)==1); GA2T_CHECK(field<uint32_t>(gptr<void>(0x2e9940),0)==0); GA2T_CHECK(field<uint32_t>(gptr<void>(0x2e9944),0)==0); GA2T_CHECK(field<uint32_t>(gptr<void>(0x509224),0)==0);
#elif GA2_DISC_IS(MUGEN_2)
 GA2T_CHECK(field<uint32_t>(gptr<void>(0x2cef48),0)==1); GA2T_CHECK(field<uint32_t>(gptr<void>(0x2cef40),0)==0); GA2T_CHECK(field<uint32_t>(gptr<void>(0x2cef44),0)==0); GA2T_CHECK(field<uint32_t>(gptr<void>(0x7ed344),0)==0);
#elif GA2_DISC_IS(EIGOU_1)
 GA2T_CHECK(field<uint32_t>(gptr<void>(0x2f79f8),0)==1); GA2T_CHECK(field<uint32_t>(gptr<void>(0x2f79f0),0)==0); GA2T_CHECK(field<uint32_t>(gptr<void>(0x2f79f4),0)==0); GA2T_CHECK(field<uint32_t>(gptr<void>(0x517aac),0)==0);
#else
 GA2T_CHECK(field<uint32_t>(gptr<void>(0x2ea9f8),0)==1); GA2T_CHECK(field<uint32_t>(gptr<void>(0x2ea9f0),0)==0); GA2T_CHECK(field<uint32_t>(gptr<void>(0x2ea9f4),0)==0); GA2T_CHECK(field<uint32_t>(gptr<void>(0x50a6a4),0)==0);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
 // C02388/C02390 globals -> root -> disc-specific owner -> returned slot.
 constexpr uint32_t root=0x00820000u, owner88=0x00821000u, owner90=0x00822000u;
#if GA2_DISC_IS(MUGEN_1)
 constexpr uint32_t global=0x002e8fbcu, root88=0x634u, root90=0x664u;
#elif GA2_DISC_IS(EIGOU_1)
 constexpr uint32_t global=0x002f7070u, root88=0x6f8u, root90=0x728u;
#else
 constexpr uint32_t global=0x002ea06cu, root88=0x634u, root90=0x664u;
#endif
 field<uint32_t>(gptr<void>(global),0)=root;
 field<uint32_t>(gptr<void>(root),root88)=owner88; field<uint32_t>(gptr<void>(root),root90)=owner90;
 for(uint32_t off : {0x4u,0x9cu,0xa0u,0xa4u}) field<uint32_t>(gptr<void>(owner88),off)=off==4u?0x81220004u:0x11220000u+off;
 for(uint32_t off : {0x180u,0x188u,0x190u,0x198u}) field<uint32_t>(gptr<void>(owner90),off)=off==0x180u?0x83440180u:0x33440000u+off;
 ::ga2::abi::setScalarReg(ctx.r[8],static_cast<int64_t>(0x12345678abcdef01ull));
 for(int32_t mode : {1,0,2,3,4,-1}) {
   const uint32_t off88=mode==1?4u:mode==2?0xa0u:mode==3?0xa4u:0x9cu;
   ctx.pc=kAddr_Game_C02388; ::ga2::abi::setScalarReg(ctx.r[4],static_cast<uint64_t>(static_cast<int64_t>(mode)));
   const uint32_t expected88=off88==4u?0x81220004u:0x11220000u+off88;
   GA2T_CHECK(static_cast<uint32_t>(Game_C02388(mode))==expected88);
   GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2])==static_cast<int64_t>(static_cast<int32_t>(expected88)));
   GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[8])==static_cast<int64_t>(0x12345678abcdef01ull));
   GA2T_CHECK(ctx.branch_pc==kAddr_Game_C02388+(mode==1?0x4cu:mode==2?0x60u:mode==3?0x70u:0x34u));
   GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[3]))==root);
   GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[4]))==owner88);
   const uint32_t off90=mode==1?0x180u:mode==2?0x190u:mode==3?0x198u:0x188u;
   ctx.pc=kAddr_Game_C02390; ::ga2::abi::setScalarReg(ctx.r[4],static_cast<uint64_t>(static_cast<int64_t>(mode)));
   const uint32_t expected90=off90==0x180u?0x83440180u:0x33440000u+off90;
   GA2T_CHECK(static_cast<uint32_t>(Game_C02390(mode))==expected90);
   GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2])==static_cast<int64_t>(static_cast<int32_t>(expected90)));
   GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[8])==static_cast<int64_t>(0x12345678abcdef01ull));
   GA2T_CHECK(ctx.branch_pc==kAddr_Game_C02390+(mode==1?0x4cu:mode==2?0x60u:mode==3?0x70u:0x34u));
   GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[3]))==root);
   GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[4]))==owner90);
 }
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
 // C06847: equality arm, upper-half arm and zero arm.
 field<int32_t>(gptr<void>(obj),0x1e4)=8; field<int32_t>(gptr<void>(obj),0x1e8)=8; field<uint32_t>(gptr<void>(obj),0x28c)=0x12345678;
 ctx.pc=kAddr_Game_C06847; GA2T_CHECK(Game_C06847(gptr<void>(obj))==0x12345678);
 field<int32_t>(gptr<void>(obj),0x1e8)=4; field<uint32_t>(gptr<void>(obj),0x288)=0x87654321;
 ctx.pc=kAddr_Game_C06847; GA2T_CHECK(Game_C06847(gptr<void>(obj))==0x87654321);
 field<int32_t>(gptr<void>(obj),0x1e8)=3; ctx.pc=kAddr_Game_C06847; GA2T_CHECK(Game_C06847(gptr<void>(obj))==0);
 field<int32_t>(gptr<void>(obj),0x1e4)=-3; field<int32_t>(gptr<void>(obj),0x1e8)=0; field<uint32_t>(gptr<void>(obj),0x288)=0x13579bdf; ctx.pc=kAddr_Game_C06847; GA2T_CHECK(Game_C06847(gptr<void>(obj))==0x13579bdf);
#endif
 GA2T_CHECK(counters().failures==before);
}}
int runWShortD2() { auto n=counters().failures; runBody(); return counters().failures-n; }
GA2T_REGISTER(runWShortD2);
}
GA2_END_DISC_NS
