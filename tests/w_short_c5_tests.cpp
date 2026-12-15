#include "ga2gen.h"
#include "test_support.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::ga2test;
namespace {
uint64_t reg(const R5900Context &c,unsigned n){return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[n]));}
uint64_t sx(uint32_t x){return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x)));}
void set(R5900Context &c,unsigned n,uint64_t x){::ga2::abi::setScalarReg(c.r[n],x);}
void w(uint32_t p,uint32_t x){::ga2::store<uint32_t>(p,x);}
uint32_t rd(uint32_t p){return ::ga2::load<uint32_t>(p);}
R5900Context &at(uint32_t pc){auto &c=installContext();c.pc=pc;c.branch_pc=0xdeadbeefu;c.in_delay_slot=true;set(c,31,0x001fffc0u);c.hi=0x123456789abcdef0ull;c.lo=0xfedcba9876543210ull;return c;}
void checkRet(const R5900Context&c,uint32_t pc,uint32_t off){GA2T_CHECK(c.pc==0x001fffc0u);GA2T_CHECK(!c.in_delay_slot);GA2T_CHECK(c.hi==0x123456789abcdef0ull&&c.lo==0xfedcba9876543210ull);if(off!=~0u)GA2T_CHECK(c.branch_pc==pc+off);}
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t ix=0x830b80u, clearG=0x2cf958u, clearN=0x2cf940u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t ix=0x54e6c0u, clearG=0x2ebf58u, clearN=0x2ebf40u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t ix=0x832800u, clearG=0x2d1458u, clearN=0x2d1440u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t ix=0x55cf40u, clearG=0x2fa058u, clearN=0x2fa040u;
#else
constexpr uint32_t ix=0x54fb40u, clearG=0x2ed018u, clearN=0x2ed000u;
#endif
}
int runShortC5Tests(){
 const int before=counters().failures;installArena();
        const auto previous = ::ga2::g_env;
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, ::ga2test::installContext());
        ::ga2::g_env.runtime = &runtime;
 constexpr uint32_t src=0x00110000u,dst=0x00112000u;
 w(src,0x81234567u);w(src+4,0xfedcba98u);
 R5900Context &a=at(kAddr_Game_AddressPlus160_C06433);set(a,4,0x00100000u);GA2T_CHECK(Game_AddressPlus160_C06433(0x00100000)==0x00100160);GA2T_CHECK(reg(a,2)==sx(0x00100160));checkRet(a,kAddr_Game_AddressPlus160_C06433,0);
 R5900Context &copy=at(kAddr_Game_CopyWordsCount_C06451);set(copy,4,dst);set(copy,5,2);set(copy,6,src);GA2T_CHECK(Game_CopyWordsCount_C06451(::ga2::gptr<uint32_t>(dst),2,::ga2::gptr<const uint32_t>(src)).addr==dst+8);GA2T_CHECK(rd(dst)==0x81234567u&&rd(dst+4)==0x81234567u);checkRet(copy,kAddr_Game_CopyWordsCount_C06451,0x24u);
 R5900Context &fill=at(kAddr_Game_FillWordsUntil_C06450);set(fill,4,dst);set(fill,5,dst+8);set(fill,6,src);Game_FillWordsUntil_C06450(::ga2::gptr<uint32_t>(dst),::ga2::gptr<uint32_t>(dst+8),::ga2::gptr<const uint32_t>(src));GA2T_CHECK(rd(dst)==0x81234567u&&rd(dst+4)==0x81234567u);checkRet(fill,kAddr_Game_FillWordsUntil_C06450,~0u);
 R5900Context &fill2=at(kAddr_Game_FillWordsUntil_C06565);set(fill2,4,dst);set(fill2,5,dst+8);set(fill2,6,src);Game_FillWordsUntil_C06565(::ga2::gptr<uint32_t>(dst),::ga2::gptr<uint32_t>(dst+8),::ga2::gptr<const uint32_t>(src));GA2T_CHECK(rd(dst+4)==0x81234567u);checkRet(fill2,kAddr_Game_FillWordsUntil_C06565,~0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
 constexpr uint32_t object=0x00113000u;R5900Context &st=at(kAddr_Game_StoreWord7DC_C07277);set(st,4,object);set(st,5,0xaabbccddu);set(st,2,0x1234567800000002ull);Game_StoreWord7DC_C07277(::ga2::gptr<void>(object),0xaabbccddu);GA2T_CHECK(rd(object+0x7dcu)==0xaabbccddu&&reg(st,2)==0x1234567800000002ull);checkRet(st,kAddr_Game_StoreWord7DC_C07277,0);
#endif
 R5900Context &cl=at(kAddr_Game_ClearRecordPair_C04997);Game_ClearRecordPair_C04997();GA2T_CHECK(rd(clearG)==0);for(unsigned i=0;i<6;i++)GA2T_CHECK(rd(clearN+4*i)==0);GA2T_CHECK(reg(cl,2)==sx(0xffffffffu)&&reg(cl,3)==sx(clearN+24));checkRet(cl,kAddr_Game_ClearRecordPair_C04997,0x2cu);
 ::ga2::store<uint64_t>(src,0x1122334455667788ull);::ga2::store<uint64_t>(src+8,0x8877665544332211ull);
 R5900Context &dc=at(kAddr_Game_CopyDoublewordsCount_C06625);set(dc,4,dst);set(dc,5,2);set(dc,6,src);Game_CopyDoublewordsCount_C06625(::ga2::gptr<void>(dst),2,::ga2::gptr<const void>(src));GA2T_CHECK(::ga2::load<uint64_t>(dst)==0x1122334455667788ull&&::ga2::load<uint64_t>(dst+8)==0x1122334455667788ull);GA2T_CHECK(reg(dc,2)==sx(dst+16));checkRet(dc,kAddr_Game_CopyDoublewordsCount_C06625,~0u);
 constexpr uint32_t list=0x00120000u;
 w(list,12);w(list+4,1);w(list+8,1);w(list+16,12);w(list+20,1);w(list+24,1);w(list+32,0);
 R5900Context &cnt=at(kAddr_Game_CountQualifiedList_C05561);set(cnt,4,list);GA2T_CHECK(Game_CountQualifiedList_C05561(::ga2::gptr<const void>(list))==2);GA2T_CHECK(reg(cnt,2)==2);checkRet(cnt,kAddr_Game_CountQualifiedList_C05561,0x38u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
 R5900Context &plus=at(kAddr_Game_AddressPlus2C_C06128);set(plus,4,0x00123400);GA2T_CHECK(Game_AddressPlus2C_C06128(0x00123400)==0x0012342c);GA2T_CHECK(reg(plus,2)==sx(0x0012342c));checkRet(plus,kAddr_Game_AddressPlus2C_C06128,0);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
 ::ga2::store<uint64_t>(src,0x0102030405060708ull);::ga2::store<uint64_t>(src+8,0x1112131415161718ull);
 R5900Context &until=at(kAddr_Game_Copy16Until_C07271);set(until,4,dst);set(until,5,dst+16);set(until,6,src);Game_Copy16Until_C07271(::ga2::gptr<void>(dst),::ga2::gptr<void>(dst+16),::ga2::gptr<const void>(src));GA2T_CHECK(::ga2::load<uint64_t>(dst)==0x0102030405060708ull&&::ga2::load<uint64_t>(dst+8)==0x1112131415161718ull);checkRet(until,kAddr_Game_Copy16Until_C07271,~0u);
#endif
 w(ix,0xdeadbeefu);R5900Context &index=at(kAddr_Game_LoadIndexedWord_C05851);set(index,4,0);GA2T_CHECK(static_cast<uint32_t>(Game_LoadIndexedWord_C05851(0))==0xdeadbeefu);GA2T_CHECK(reg(index,4)==sx(ix));checkRet(index,kAddr_Game_LoadIndexedWord_C05851,0x10u);
 constexpr uint32_t tree=0x00130000u,sentinel=tree+0x100u,root=tree+0x200u,keyp=tree+0x400u,out=tree+0x500u;
 w(tree+4,sentinel);w(sentinel+4,root);w(root+8,0);w(root+12,0);w(root+16,30);w(keyp,30);
 R5900Context &pred=at(kAddr_Game_StoreUnsignedPredecessor_C06117);set(pred,4,out);set(pred,5,tree);set(pred,6,keyp);GA2T_CHECK(Game_StoreUnsignedPredecessor_C06117(::ga2::gptr<void>(out),::ga2::gptr<void>(tree),::ga2::gptr<const uint32_t>(keyp)).addr==out);GA2T_CHECK(rd(out)==sentinel);checkRet(pred,kAddr_Game_StoreUnsignedPredecessor_C06117,~0u);
 R5900Context &lower=at(kAddr_Game_StoreSignedLowerBound_C06488);set(lower,4,out);set(lower,5,tree);set(lower,6,keyp);GA2T_CHECK(Game_StoreSignedLowerBound_C06488(::ga2::gptr<void>(out),::ga2::gptr<void>(tree),::ga2::gptr<const int32_t>(keyp)).addr==out);GA2T_CHECK(rd(out)==root);checkRet(lower,kAddr_Game_StoreSignedLowerBound_C06488,~0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
 R5900Context &copy16=at(kAddr_Game_Copy16Count_C07273);set(copy16,4,dst);set(copy16,5,1);set(copy16,6,src);Game_Copy16Count_C07273(::ga2::gptr<void>(dst),1,::ga2::gptr<const void>(src));GA2T_CHECK(::ga2::load<uint64_t>(dst)==0x0102030405060708ull);checkRet(copy16,kAddr_Game_Copy16Count_C07273,~0u);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
 ::ga2::store<uint64_t>(src,0x0102030405060708ull);
 R5900Context &copy20=at(kAddr_Game_Copy20Count_C06229);set(copy20,4,dst);set(copy20,5,1);set(copy20,6,src);Game_Copy20Count_C06229(::ga2::gptr<void>(dst),1,::ga2::gptr<const void>(src));GA2T_CHECK(::ga2::load<uint64_t>(dst)==0x0102030405060708ull);checkRet(copy20,kAddr_Game_Copy20Count_C06229,~0u);
#endif
 // C05563 cases: empty, null start, miss, later match, and exclusive endpoint.
 w(list,0);R5900Context &empty=at(kAddr_Game_FindListRange_C05563);set(empty,4,list);set(empty,5,110);GA2T_CHECK(Game_FindListRange_C05563(::ga2::gptr<void>(list),110).addr==0);checkRet(empty,kAddr_Game_FindListRange_C05563,~0u);
 w(list,12);w(list+4,1);w(list+8,0);w(list+12,20);w(list+16,12);w(list+20,1);w(list+24,100);w(list+28,20);w(list+32,0);
 R5900Context &nullStart=at(kAddr_Game_FindListRange_C05563);set(nullStart,4,list);set(nullStart,5,10);GA2T_CHECK(Game_FindListRange_C05563(::ga2::gptr<void>(list),110).addr==0);
 w(list+8,50);w(list+12,10);R5900Context &miss=at(kAddr_Game_FindListRange_C05563);set(miss,4,list);set(miss,5,130);GA2T_CHECK(Game_FindListRange_C05563(::ga2::gptr<void>(list),130).addr==0);
 w(list+8,50);w(list+12,10);R5900Context &second=at(kAddr_Game_FindListRange_C05563);set(second,4,list);set(second,5,110);GA2T_CHECK(Game_FindListRange_C05563(::ga2::gptr<void>(list),110).addr==list+16);GA2T_CHECK(reg(second,3)==1u&&second.branch_pc==kAddr_Game_FindListRange_C05563+0x30u);
 R5900Context &endpoint=at(kAddr_Game_FindListRange_C05563);set(endpoint,4,list);set(endpoint,5,60);GA2T_CHECK(Game_FindListRange_C05563(::ga2::gptr<void>(list),60).addr==0);
 ::ga2::g_env = previous;
        return counters().failures - before;
}
GA2T_REGISTER(runShortC5Tests);
}
GA2_END_DISC_NS
