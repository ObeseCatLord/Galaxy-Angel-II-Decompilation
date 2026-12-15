#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/field.h"
#include "ga2/abi.h"
#include "test_support.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::ga2test;
using ::ga2::field;
using ::ga2::gptr;
namespace
{
constexpr uint32_t self=0x00900000u, inner=0x00901000u, block=0x00902000u;
constexpr uint32_t game=0x00a00000u, state=0x00b00000u;
uint32_t stateOffset()
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
 return 0xce0u;
#elif GA2_DISC_IS(EIGOU_1)
 return 0xeccu;
#else
 return 0;
#endif
}
uint32_t bitRoot()
{
#if GA2_DISC_IS(ZETTAI)
 return 0x002b68f0u;
#elif GA2_DISC_IS(MUGEN_1)
 return 0x002d2df0u;
#elif GA2_DISC_IS(MUGEN_2)
 return 0x002b83f0u;
#elif GA2_DISC_IS(EIGOU_1)
 return 0x002e0e70u;
#else
 return 0x002d3e70u;
#endif
}
uint32_t bitOffset()
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
 return 0xabb8u;
#elif GA2_DISC_IS(MUGEN_2)
 return 0x83b8u;
#elif GA2_DISC_IS(EIGOU_1)
 return 0xd8b8u;
#else
 return 0x7878u;
#endif
}
int runM6Calls()
{
 const auto before=counters().failures;
 auto *oldCtx=::ga2::g_env.ctx; auto *oldRdram=::ga2::g_env.rdram; auto *oldRuntime=::ga2::g_env.runtime;
 installArena();
 ::ga2::g_env.ctx=nullptr; ::ga2::g_env.runtime=nullptr;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
 ::ga2::store<uint32_t>(kData_GamePtr_2cca6c,game);
 ::ga2::store<uint32_t>(game+stateOffset(),state);
 ::ga2::store<uint32_t>(self,inner);
 ::ga2::store<uint32_t>(inner+8u,block);
 for (int8_t b : {int8_t(-128),int8_t(-1),int8_t(0),int8_t(1),int8_t(127)})
 {
   ::ga2::store<uint8_t>(block+2u,uint8_t(b));
   field<uint32_t>(gptr<void>(state),0x174u)=0xffffffffu;
   field<uint32_t>(gptr<void>(state),0x178u)=0u;
   field<uint32_t>(gptr<void>(state),0x17cu)=1u;
   field<uint32_t>(gptr<void>(state),0x180u)=1u;
   GA2T_CHECK(Game_StoreIndexedByte2AtSceneState_C02898(gptr<void>(self))==0u);
   GA2T_CHECK(field<int32_t>(gptr<void>(state),0x178u)==int32_t(b));
   GA2T_CHECK(field<uint32_t>(gptr<void>(state),0x174u)==1u);
   GA2T_CHECK(field<uint32_t>(gptr<void>(state),0x17cu)==0u && field<uint32_t>(gptr<void>(state),0x180u)==0u);
 }
#endif
#if GA2_DISC_IS(EIGOU_1)
 ::ga2::store<uint32_t>(self+4u,0x00a01000u);
 ::ga2::store<uint32_t>(self+0x14u,0x00a02000u);
 ::ga2::store<uint32_t>(self+0x18u,0x00a02100u);
 ::ga2::store<uint32_t>(0x00a02008u,4u); ::ga2::store<uint32_t>(0x00a02010u,0x20000004u);
 ::ga2::store<uint32_t>(0x00a02108u,4u); ::ga2::store<uint32_t>(0x00a02110u,0u);
 GA2T_CHECK(COmakeChapterSelectPage_HasFlag4_C01176(gptr<void>(self))==1u);
 GA2T_CHECK(COmakeChapterSelectPage_IsNotVisible_C01175(gptr<void>(self))==0u);
 ::ga2::store<uint32_t>(0x00a02010u,0u);
 GA2T_CHECK(COmakeChapterSelectPage_HasFlag4_C01176(gptr<void>(self))==0u);
 GA2T_CHECK(COmakeChapterSelectPage_IsNotVisible_C01175(gptr<void>(self))==1u);
#endif
 ::ga2::store<uint32_t>(kData_GamePtr_2cca6c,game);
 ::ga2::store<uint32_t>(bitRoot(),state);
 field<uint32_t>(gptr<void>(state),bitOffset())=0;
 GA2T_CHECK(Game_C03844(gptr<void>(self),0,0,0)==0u);
 field<uint32_t>(gptr<void>(state),bitOffset())=4;
#if GA2_DISC_IS(ZETTAI)
 field<uint32_t>(gptr<void>(state),bitOffset())=4;
#else
 field<uint32_t>(gptr<void>(state),bitOffset())=4;
#endif
 GA2T_CHECK(Game_C03844(gptr<void>(self),0,0,0)==1u);
 field<uint32_t>(gptr<void>(state),bitOffset())=12;
 GA2T_CHECK(Game_C03844(gptr<void>(self),0,0,0)==0u);
 GA2T_CHECK(Game_C03844(gptr<void>(self),0,0,1)==4u);
 GA2T_CHECK(Game_C03844(gptr<void>(self),0,0,0x100000000ull)==4u);

 // Direct-entry context checks cover the wrapper epilogues and branch results.
 auto enter=[](uint32_t pc) -> R5900Context & {
   auto &c=installContext(); c.pc=pc; c.branch_pc=0x123456u;
   ::ga2::abi::setScalarReg(c.r[29],0x00f00000u);
   ::ga2::abi::setScalarReg(c.r[31],0x00123400u);
   for (unsigned r=1;r<32;++r) if(r!=29 && r!=31) ::ga2::abi::setScalarReg(c.r[r],0xfeed000000000000ull+r);
   return c;
 };
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
 {
   auto &c=enter(kAddr_Game_StoreIndexedByte2AtSceneState_C02898);
   ::ga2::abi::setScalarReg(c.r[4],self);
   ::ga2::store<uint32_t>(kData_GamePtr_2cca6c,game); ::ga2::store<uint32_t>(game+stateOffset(),state);
   ::ga2::store<uint32_t>(self,inner); ::ga2::store<uint32_t>(inner+8u,block); ::ga2::store<uint8_t>(block+2u,0x80u);
   GA2T_CHECK(Game_StoreIndexedByte2AtSceneState_C02898(gptr<void>(self))==0u);
   GA2T_CHECK(field<int32_t>(gptr<void>(state),0x178u)==-128);
   GA2T_CHECK(uint32_t(_mm_cvtsi128_si32(c.r[29]))==0x00f00000u && c.pc==0x00123400u);
   GA2T_CHECK(c.branch_pc==kAddr_Game_StoreIndexedByte2AtSceneState_C02898+0x48u);
 }
#endif
 {
   auto &c=enter(kAddr_Game_C03844); ::ga2::store<uint32_t>(bitRoot(),state);
   field<uint32_t>(gptr<void>(state),bitOffset())=4u;
   ::ga2::abi::setScalarReg(c.r[7],0u);
   GA2T_CHECK(Game_C03844(gptr<void>(self),0,0,0)==1u);
   GA2T_CHECK(uint32_t(_mm_cvtsi128_si32(c.r[29]))==0x00f00000u && c.pc==0x00123400u);
   GA2T_CHECK(c.branch_pc==kAddr_Game_C03844+0x48u && uint32_t(_mm_cvtsi128_si32(c.r[2]))==1u);
 }
#if GA2_DISC_IS(EIGOU_1)
 {
   auto &c=enter(kAddr_COmakeChapterSelectPage_HasFlag4_C01176);
   ::ga2::store<uint32_t>(self+4u,0x00a01000u); ::ga2::store<uint32_t>(self+0x14u,0x00a02000u);
   ::ga2::store<uint32_t>(0x00a02008u,4u); ::ga2::store<uint32_t>(0x00a02010u,4u);
   ::ga2::abi::setScalarReg(c.r[4],self);
   GA2T_CHECK(COmakeChapterSelectPage_HasFlag4_C01176(gptr<void>(self))==1u);
   GA2T_CHECK(c.pc==0x00123400u && c.branch_pc==kAddr_COmakeChapterSelectPage_HasFlag4_C01176+0x1cu);
 }
 {
   auto &c=enter(kAddr_COmakeChapterSelectPage_IsNotVisible_C01175);
   ::ga2::store<uint32_t>(self+4u,0x00a01000u); ::ga2::store<uint32_t>(self+0x14u,0x00a02000u); ::ga2::store<uint32_t>(self+0x18u,0x00a02100u);
   ::ga2::store<uint32_t>(0x00a02010u,0x20000000u); ::ga2::store<uint32_t>(0x00a02110u,0u);
   ::ga2::abi::setScalarReg(c.r[4],self);
   GA2T_CHECK(COmakeChapterSelectPage_IsNotVisible_C01175(gptr<void>(self))==0u);
   GA2T_CHECK(c.pc==0x00123400u && c.branch_pc==kAddr_COmakeChapterSelectPage_IsNotVisible_C01175+0x4cu);
   ::ga2::store<uint32_t>(0x00a02010u,0u);
   auto &d=enter(kAddr_COmakeChapterSelectPage_IsNotVisible_C01175); ::ga2::abi::setScalarReg(d.r[4],self);
   GA2T_CHECK(COmakeChapterSelectPage_IsNotVisible_C01175(gptr<void>(self))==1u);
 }
#endif
 ::ga2::g_env.ctx=oldCtx; ::ga2::g_env.rdram=oldRdram; ::ga2::g_env.runtime=oldRuntime;
 return counters().failures-before;
}
}
GA2T_REGISTER(runM6Calls);
}
GA2_END_DISC_NS
