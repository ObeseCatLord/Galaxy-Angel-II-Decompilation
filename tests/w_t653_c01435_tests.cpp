#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2gen.h"
#include "w_t181_support.h"
#include "w_t157_support.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/bits.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00960000u,framework=0x00970000u,elements=0x00971000u,state=0x00972000u;
constexpr uint32_t cacheChild=0x00a20000u,cachePath=0x00a40000u,cacheData=0x00a30000u;
void putText(uint32_t at,const std::string &s){std::memcpy(mem(at),s.c_str(),s.size()+1u);}
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry=0x0015a1f8u,pre=0x2fb750u,section=0x2fb770u,baseKey=0x2fb7c8u,key0=0x2fb780u,key1=0x2fb798u,key2=0x2fb7a8u,key3=0x2fb7b8u,stateSlot=0x2d947cu,frameworkSlot=0x2f01e4u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t entry=0x00156b80u,pre=0x2e0760u,section=0x2e0780u,baseKey=0x2e07c0u,key0=0x2e0790u,key1=0x2e07a0u,key2=0x2e07b0u,key3=0u,stateSlot=0x2bea7cu,frameworkSlot=0x2d56e4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry=0x0015c1f0u,pre=0x309b00u,section=0x309b20u,baseKey=0x309b78u,key0=0x309b30u,key1=0x309b48u,key2=0x309b58u,key3=0x309b68u,stateSlot=0x2e751cu,frameworkSlot=0x2fe2e4u;
#else
constexpr uint32_t entry=0x0015b098u,pre=0x2fcb70u,section=0x2fcb90u,baseKey=0x2fcbe8u,key0=0x2fcba0u,key1=0x2fcbb8u,key2=0x2fcbc8u,key3=0x2fcbd8u,stateSlot=0x2da524u,frameworkSlot=0x2f12a4u;
#endif
#if GA2_DISC_IS(MUGEN_2)
constexpr uint32_t indexCount=6u;
#else
constexpr uint32_t indexCount=12u;
#endif
void run(bool guest,uint64_t variant){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();t44idx::setupLibc();strtodenv::seedDivisionTables();t181test::seedDefaultHeap();t157test::seedStdio();
 t44idx::putText(section,"IMG");t44idx::putText(baseKey,"BASE");
 t44idx::putText(key0,"A");t44idx::putText(key1,"B");t44idx::putText(key2,"C");
 if(key3)t44idx::putText(key3,"D");
 put32(kData_Word_TextFd_t205,0xffffffffu);
 const std::string sec(reinterpret_cast<const char*>(mem(section)));
 const std::string bkey(reinterpret_cast<const char*>(mem(baseKey)));
 const std::string k0(reinterpret_cast<const char*>(mem(key0)));
 const std::string k1(reinterpret_cast<const char*>(mem(key1)));
 const std::string k2(reinterpret_cast<const char*>(mem(key2)));
 std::string contents="["+sec+"]\n"+bkey+"=synthetic/\n"+k0+"=caption-a\n"+k1+"=caption-b\n"+k2+"=caption-c\n";
#if !GA2_DISC_IS(MUGEN_2)
 const std::string k3(reinterpret_cast<const char*>(mem(key3)));
 contents+=k3+"=caption-d\n";
#endif
 for(uint32_t i=0;i<indexCount;++i)contents+="#"+std::to_string(i)+"=synthetic/path_"+std::to_string(i)+".bin\n";
 // C00234 opens this path through the game's NamedTables cache before parsing the local CIdxRead.
 t44idx::putText(pre,"index");t44idx::putText(pre+8u,"index");
 const uint32_t cache=kData_NamedTables;
 std::memset(mem(cache),0,0x140u);
 put32(cache,cacheChild);put32(cache+4u,cacheChild+0x100u);put32(cache+8u,cacheChild+0x200u);
 put32(cache+0x0cu,cacheData);put32(cache+0x10u,1u);put32(cache+0x24u,1u);
 put32(cacheChild,cachePath);put32(cacheChild+0x104u,1u);
 putText(cachePath,"index");putText(cacheData,contents);putText(cacheData+0x400u,"index");
 put32(cacheChild+0x200u,cacheData+0x400u);put32(cacheChild+0x204u,0u);
 put32(cacheChild+0x208u,static_cast<uint32_t>(contents.size()));put32(cacheChild+0x20cu,0u);
 // The task constructor opens a second index for its own two textures.
 constexpr uint32_t idx[]{0x2deca0u,0x2fb9b8u,0x2e0948u,0x309d68u,0x2fcdd0u};
 constexpr uint32_t strings[]{0x2bcfa4u,0x2d94bcu,0x2beac0u,0x2e755cu,0x2da560u};
 constexpr uint32_t path=0x9e0000u,second=0x950000u;
 const std::string parts="[BASE]\nBASEDIR=base\n[PARTS]\n#0=one\n#1=two\n";
 putText(idx[GA2_DISC],"scene");putText(cacheData+0x800u,parts);put32(cacheChild+0x104u,2u);
 put32(cacheChild+0x210u,idx[GA2_DISC]);put32(cacheChild+0x214u,0x800u);
 put32(cacheChild+0x218u,static_cast<uint32_t>(parts.size()));put32(cacheChild+0x21cu,0u);

    put32(strings[GA2_DISC],path); put32(strings[GA2_DISC]+4u,path+0x10u);
    put32(strings[GA2_DISC]+8u,path+0x20u);
    putText(path,"BASE"); putText(path+0x10u,"BASEDIR"); putText(path+0x20u,"PARTS");
    put32(kData_NodeList_7fb700,second+0x1cu);
    put32(second+0x1cu,second+0x100u+0x1cu);
    put32(second+0x100u+0x1cu,kData_NodeList_7fb700);
    putText(second+0x34u,"one"); putText(second+0x134u,"two");
    put32(second+0x18u,4u); put32(second+0x118u,7u);
    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690),0xb40000u,0x400,0x118);
    put32(kData_Word_FontRefs_t173,1u);
 put32(state,state);put32(state+4u,state);
 constexpr uint32_t blends[]={0u,0x2d2df4u,0x2b83f4u,0x2e0e74u,0x2d3e74u};
 put32(blends[GA2_DISC],0x00990000u);
 put32(stateSlot,state);put32(frameworkSlot,framework);put32(framework+0x24u,elements);
 std::memset(mem(self),0,0x180u);std::memset(mem(framework),0,0x80u);put32(framework+0x24u,elements);
 put32(self+0x44u,0u);put32(self+0x48u,0xdeadbeefu);put32(self+0x64u,0xdeadbeefu);put32(self+0x4cu,0x12345678u);
 invoke<&C01435>(e,guest,entry,gptr<void>(self),variant);
#if GA2_DISC_IS(MUGEN_2)
 GA2T_CHECK(get32(self+0x48u)==0u&&get32(self+0x60u)==0x61u&&get32(self+0x64u)==0xdeadbeefu);
#else
 GA2T_CHECK(get32(self+0x64u)==0u&&get32(self+0x60u)==0u);
#endif
 GA2T_CHECK(get32(self+8u)!=0u&&get32(self+0x0cu)==4u&&get32(self+0x10u)==4u);
 GA2T_CHECK(get32(self+0x14u)==0xffffffffu&&get32(self+0x18u)==0xffffffffu&&get32(self+0x20u)==0xffffffffu);
#if GA2_DISC_IS(MUGEN_2)
 GA2T_CHECK(std::string(reinterpret_cast<const char*>(mem(self+0x58u)))=="caption-a");
 GA2T_CHECK(std::string(reinterpret_cast<const char*>(mem(self+0x98u)))=="caption-b");
 GA2T_CHECK(std::string(reinterpret_cast<const char*>(mem(self+0xd8u)))=="caption-c");
#else
 GA2T_CHECK(std::string(reinterpret_cast<const char*>(mem(self+0x6cu)))=="caption-a");
 GA2T_CHECK(std::string(reinterpret_cast<const char*>(mem(self+0xacu)))=="caption-b");
 GA2T_CHECK(std::string(reinterpret_cast<const char*>(mem(self+0xecu)))=="caption-c");
 GA2T_CHECK(std::string(reinterpret_cast<const char*>(mem(self+0x12cu)))=="caption-d");
#endif
 GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn&&e.preserved());
 for(unsigned i=0;i<6u;++i)GA2T_CHECK(get64(kStack-0x70u+0x30u+8u*i)==pattern(16u+i));
 GA2T_CHECK(get64(kStack-0x10u)==kReturn);
#if GA2_DISC_IS(MUGEN_2)
 GA2T_CHECK(get32(self+0x4cu)==(variant==1u?0u:1u));
#else
 // The ninth texture slot replaces the initial marker on the twelve-texture discs.
 GA2T_CHECK(get32(self+0x4cu)==0u);
#endif
}
}
int runW653C01435(){const int before=::ga2test::counters().failures;
#if GA2_DISC_IS(MUGEN_2)
 run(false,1u);run(true,1u);run(false,0x100000001ull);run(true,0x100000001ull);
#else
 run(false,0u);run(true,0u);
#endif
 return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW653C01435);
}
#endif
GA2_END_DISC_NS
