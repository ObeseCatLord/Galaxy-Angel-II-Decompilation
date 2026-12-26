#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t44_idx_env.h"
#include "w_strtod_env.h"
#include <string>
#include "ga2gen.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/data_addr_n4_a.h"
#include "w_t181_support.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr; using ::ga2::types::CIdxRead;
constexpr uint32_t self=0x00950000u,reader=0x00951000u,data=0x00952000u,sections=0x00953000u,keys=0x00954000u,strings=0x00955000u,rect=0x00956000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t entry=0x13fa38u,section=0x2dd750u,key=0x2dd6d8u,key2=0x2dd758u,pathCount=14u,frameSize=0x40u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry=0x141c78u,section=0x2fa1c0u,key=0x2fa148u,key2=0x2fa1c8u,pathCount=14u,frameSize=0x40u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t entry=0x1405e8u,section=0x2df300u,key=0x2df2d8u,key2=0x2df308u,pathCount=2u,frameSize=0x40u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry=0x141888u,section=0x3083c0u,key=0x3083b8u,key2=0x3083c8u,pathCount=1u,frameSize=0x90u;
#else
constexpr uint32_t entry=0x142aa8u,section=0x2fb4b0u,key=0x2fb478u,key2=0x2fb4b8u,pathCount=3u,frameSize=0x40u;
#endif
uint32_t hash(const char*s){uint32_t h=0;while(*s)h=h*0x25u+static_cast<uint8_t>(*s++);return h;}
void txt(uint32_t p,const char*s){std::strcpy(reinterpret_cast<char*>(mem(p)),s);}
void setup(Env&e){clearArena();e.prepare();t181test::seedDefaultHeap();
 constexpr uint32_t frameworkSlots[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
 put32(frameworkSlots[GA2_DISC],0x9c0000u);
 put32(0x9c0024u,0x9c1000u);
 constexpr uint32_t node=0x00bc0000u;put32(kData_NodeList_7fb700,node+0x1cu);put32(node+0x1cu,kData_NodeList_7fb700);put32(node+0x18u,4u);*mem(node+0x34u)=0u;constexpr uint32_t managers[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};put32(managers[GA2_DISC],0x00970000u);
 AxlFixedMemPool_Init(gptr<void>(managers[GA2_DISC]+8u),0xbd0000u,0x800u,0x80u);
 txt(section,"S");txt(key,"SUFFIX");txt(key2,"FIRST");txt(strings,"");std::memset(mem(self),0,0x100u);put32(self+4u,0x00970000u);put32(0x00970000u,0x00970000u);put32(0x00970004u,0x00970000u);
#if GA2_DISC_IS(EIGOU_1)
 put32(self+0x1cu,rect);put32(rect+8u,0u);put32(rect+0x3cu,floatBitsOf(3.0f));put32(rect+0x40u,floatBitsOf(-2.0f));put32(rect+0x4cu,floatBitsOf(10.0f));put32(rect+0x50u,floatBitsOf(8.0f));
#endif
 t44idx::setupLibc();strtodenv::seedDivisionTables();
 constexpr uint32_t cacheChild=0xc20000u,cacheData=0xc30000u;
 const auto putText=[](uint32_t a,const std::string &v){std::memcpy(mem(a),v.c_str(),v.size()+1u);};
 const uint32_t cache=kData_NamedTables;
 std::memset(mem(cache),0,0x140u);
 put32(cache+4u,cacheChild+0x100u);put32(cache+8u,cacheChild+0x200u);
 put32(cache+0xcu,cacheData);put32(cache+0x24u,1u);
 constexpr uint32_t idxParts[]{0x2deca0u,0x2fb9b8u,0x2e0948u,0x309d68u,0x2fcdd0u};
 constexpr uint32_t stringsParts[]{0x2bcfa4u,0x2d94bcu,0x2beac0u,0x2e755cu,0x2da560u};
 constexpr uint32_t partsPath=0x9e0000u;
 const std::string partFile="[BASE]\nBASEDIR=base\n[PARTS]\n#0=atlas.zzz\n#1=atlas.zzz\n";
 putText(idxParts[GA2_DISC],"parts");putText(cacheData+0x1800u,partFile);
 constexpr uint32_t slot=cacheChild+0x200u;
 put32(cacheChild+0x104u,1u);
 put32(slot,idxParts[GA2_DISC]);put32(slot+4u,0x1800u);
 put32(slot+8u,static_cast<uint32_t>(partFile.size()));put32(slot+12u,0u);
 put32(stringsParts[GA2_DISC],partsPath);put32(stringsParts[GA2_DISC]+4u,partsPath+0x10u);
 put32(stringsParts[GA2_DISC]+8u,partsPath+0x20u);
 putText(partsPath,"BASE");putText(partsPath+0x10u,"BASEDIR");putText(partsPath+0x20u,"PARTS");
 put32(kData_Word_FontRefs_t173,1u);

 constexpr uint32_t atlas=0xbc0100u;
 put32(node+0x1cu,atlas+0x1cu);put32(atlas+0x1cu,kData_NodeList_7fb700);
 put32(atlas+0x18u,4u);txt(atlas+0x34u,"atlas");
  put32(sections,hash("S"));put32(sections+4u,section);put32(sections+8u,0u);uint32_t n=0;auto add=[&](uint32_t k,int32_t id){const uint32_t p=keys+n*0x14u;put32(p,hash(reinterpret_cast<const char*>(mem(k))));put32(p+4u,static_cast<uint32_t>(id));put32(p+8u,k);put32(p+0xcu,strings);put32(p+0x10u,0u);++n;};add(key,-1);add(key2,-1);
#if GA2_DISC_IS(EIGOU_1)
 txt(0x3083d0u,"THIRD");add(0x3083d0u,-1);
#endif
 for(uint32_t i=0;i<pathCount;++i)add(key,static_cast<int32_t>(i));put32(data,1u);put32(data+4u,strings);put32(data+8u,sections);put32(data+0xcu,keys);put32(data+0x10u,1u);put32(data+0x14u,n);put32(reader+4u,1u);put32(reader+0xcu,data);}
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;setup(e);const uint32_t sp=get(e.ctx,29u);const uint32_t savedF20=floatBitsOf(e.ctx.f[20]);invoke<&C01161>(e,guest,entry,gptr<void>(self),0x12345678u,0x00970000u,gptr<CIdxRead>(reader));GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());GA2T_CHECK(get32(self)==0x12345678u&&get32(self+4u)==0x00970000u&&get32(self+8u)==0u&&get32(self+0xcu)==0u);GA2T_CHECK(get32(self+0x10u)==(GA2_DISC_IS(ZETTAI)?0x2d46f0u:GA2_DISC_IS(MUGEN_1)?0x2f0d40u:GA2_DISC_IS(MUGEN_2)?0x2d61f0u:GA2_DISC_IS(EIGOU_1)?0x2feed0u:0x2f1e00u));GA2T_CHECK(get32(self+0x14u)==0u);
#if GA2_DISC_IS(ZETTAI)
 for(uint32_t i=0;i<7u;++i){GA2T_CHECK(get32(self+0x18u+i*4u)==0u);GA2T_CHECK(get32(self+0x38u+i*8u)==0u);GA2T_CHECK(get32(self+0x3cu+i*8u)==0x00bc0000u);GA2T_CHECK(get32(self+0x70u+i*4u)==0u);}GA2T_CHECK(get32(self+0x34u)==0u&&get32(self+0x8cu)==0u);
#elif GA2_DISC_IS(MUGEN_2)
 GA2T_CHECK(get32(self+0x18u)==0u&&get32(self+0x1cu)==0u&&get32(self+0x24u)==0x00bc0000u&&get32(self+0x2cu)==0x00bc0000u&&get32(self+0x30u)==0u);
#elif GA2_DISC_IS(MUGEN_1)
 for(uint32_t i=0;i<7u;++i){GA2T_CHECK(get32(self+0x18u+i*4u)==0u);GA2T_CHECK(get32(self+0x38u+i*8u)==0u);GA2T_CHECK(get32(self+0x3cu+i*8u)==0x00bc0000u);GA2T_CHECK(get32(self+0x70u+i*4u)==0u);}GA2T_CHECK(get32(self+0x34u)==0u&&get32(self+0x8cu)==0u&&get32(self+0x94u)==0xffffffffu);GA2T_CHECK(get32(self+0x90u)!=0u);
#elif GA2_DISC_IS(EIGOU_1)
 GA2T_CHECK(get32(self+0x18u)==0u&&get32(self+0x30u)==0u&&get32(self+0x70u)==0x00bc0000u);for(uint32_t i=0;i<5u;++i)GA2T_CHECK(get32(self+0x34u+i*4u)==0u);GA2T_CHECK(get32(self+0x1cu)==0u);GA2T_CHECK(get32(self+0x48u)==0u&&get32(self+0x4cu)==0u&&get32(self+0x74u)==0u&&get32(self+0x7cu)==0xffffffffu&&get32(self+0x78u)!=0u);GA2T_CHECK(get(e.ctx,29u)==sp&&floatBitsOf(e.ctx.f[20])==savedF20);
#else
 for(uint32_t i=0;i<3u;++i){GA2T_CHECK(get32(self+0x18u+i*4u)==0u);GA2T_CHECK(get32(self+0x24u+i*8u)==0u);GA2T_CHECK(get32(self+0x28u+i*8u)==0x00bc0000u);}GA2T_CHECK(get32(self+0x3cu)==0u&&get32(self+0x40u)!=0u&&get32(self+0x44u)==0xffffffffu);
#endif
 const uint32_t frame=sp-frameSize;
#if GA2_DISC_IS(EIGOU_1)
 GA2T_CHECK(get64(frame+0x30u)==pattern(16u)&&get64(frame+0x38u)==pattern(17u)&&get64(frame+0x40u)==pattern(18u)&&get64(frame+0x48u)==pattern(19u)&&get64(frame+0x50u)==pattern(20u)&&get64(frame+0x58u)==pattern(21u)&&get64(frame+0x60u)==pattern(22u)&&get64(frame+0x68u)==pattern(23u)&&get64(frame+0x70u)==pattern(30u)&&get64(frame+0x78u)==kReturn&&get32(frame+0x80u)==savedF20);
#elif GA2_DISC_IS(MUGEN_2)
 for(unsigned i=0;i<6;++i)GA2T_CHECK(get64(frame+8*i)==pattern(16+i));
 GA2T_CHECK(get64(frame+0x30u)==kReturn);
#else
 GA2T_CHECK(get64(frame)==pattern(16u)&&get64(frame+0x08u)==pattern(17u)&&get64(frame+0x10u)==pattern(18u)&&get64(frame+0x18u)==pattern(19u)&&get64(frame+0x20u)==pattern(20u)&&get64(frame+0x28u)==pattern(21u)&&get64(frame+0x30u)==pattern(22u)&&get64(frame+0x38u)==kReturn);
#endif
}
}
int runW672C01161(){const int b=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-b;}GA2T_REGISTER(runW672C01161);
}
GA2_END_DISC_NS
#endif
