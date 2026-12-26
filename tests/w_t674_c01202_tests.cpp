#include "w_t44_idx_env.h"
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/types/CIdxRead.h"
#include "w_t115_support.h"
#include "w_t36_support.h"
#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;using ::ga2::gptr;using ::ga2::types::CIdxRead;
constexpr uint32_t self=0x00950000u,reader=0x00951000u,data=0x00952000u,sections=0x00953000u,keys=0x00954000u,texts=0x00956000u;
constexpr uint32_t entry=0x14b4a8u,sectionA=0x308670u,baseKey=0x3083b8u,keyA=0x308678u,keyB=0x308680u,keyC=0x308688u,sectionB=0x308690u,limitKey=0x308450u,defaults=0x308698u,managerSlot=0x2e0c08u;
uint32_t hash(const char*s){uint32_t h=0;while(*s)h=h*0x25u+static_cast<uint8_t>(*s++);return h;}void txt(uint32_t p,const char*s){std::strcpy(reinterpret_cast<char*>(mem(p)),s);}
void put8(uint32_t p,uint8_t v){*mem(p)=v;}uint8_t get8(uint32_t p){return *mem(p);}
void addKey(uint32_t i,uint32_t key,int32_t id,uint32_t value){const uint32_t p=keys+i*0x14u;put32(p,hash(reinterpret_cast<const char*>(mem(key))));put32(p+4u,static_cast<uint32_t>(id));put32(p+8u,key);put32(p+0xcu,value);put32(p+0x10u,static_cast<uint32_t>(std::strlen(reinterpret_cast<const char*>(mem(value)))));}
void setup(Env&e){clearArena();e.prepare();t44idx::setupLibc();strtodenv::seedDivisionTables();t36test::seedHeap(kData_Heap_Default,0x00a00000u,0x20000u);put32(managerSlot,0x00970000u);std::memset(mem(self),0xa5,0x100u);put32(self+4u,0x00970000u);
 txt(sectionA,"LOAD");txt(sectionB,"RECORDS");txt(baseKey,"BASE");txt(keyA,"A");txt(keyB,"B");txt(keyC,"C");txt(limitKey,"LIMIT");
 const uint32_t empty=texts,alpha=texts+8u,boss=texts+0x20u,v37=texts+0x40u;txt(empty,"");txt(alpha,"alpha");txt(boss,"boss");txt(v37,"37");
 put32(sections,hash("LOAD"));put32(sections+4u,sectionA);put32(sections+8u,0u);put32(sections+0xcu,hash("RECORDS"));put32(sections+0x10u,sectionB);put32(sections+0x14u,4u);
 uint32_t n=0;addKey(n++,baseKey,-1,empty);addKey(n++,keyA,-1,empty);addKey(n++,keyB,-1,empty);addKey(n++,keyC,-1,empty);
 addKey(n++,limitKey,-1,v37);const uint32_t v0=texts+0x60u,v2=texts+0x68u,v10=texts+0x70u,v12=texts+0x78u,v20=texts+0x80u,v22=texts+0x88u;txt(v0,"11");txt(v2,"201");txt(v10,"22");txt(v12,"202");txt(v20,"33");txt(v22,"203");
 addKey(n++,baseKey,0,v0);addKey(n++,baseKey,1,alpha);addKey(n++,baseKey,2,v2);addKey(n++,baseKey,10,v10);addKey(n++,baseKey,11,empty);addKey(n++,baseKey,12,v12);addKey(n++,baseKey,20,v20);addKey(n++,baseKey,21,boss);addKey(n++,baseKey,22,v22);
 put32(data,1u);put32(data+4u,texts);put32(data+8u,sections);put32(data+0xcu,keys);put32(data+0x10u,2u);put32(data+0x14u,n);put32(reader+4u,1u);put32(reader+8u,0u);put32(reader+0xcu,data);
 put64(defaults,0x1122334455667788ull);put32(defaults+8u,0x99aabbccu);put16(defaults+0xcu,0xddeeu);put8(defaults+0xeu,0x7fu);
}
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;setup(e);const uint32_t sp=get(e.ctx,29u);invoke<&C01202>(e,guest,entry,gptr<void>(self),0x11223344u,0x00970000u,gptr<CIdxRead>(reader));GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());GA2T_CHECK(get32(self)==0x11223344u&&get32(self+4u)==0x00970000u&&get32(self+8u)==0u&&get32(self+0xcu)==0u&&get32(self+0x10u)==0x2fedb0u&&get32(self+0x5cu)==1u);
 GA2T_CHECK(get32(self+0x14u)==0u&&get32(self+0x18u)==0u&&get32(self+0x1cu)==0u);for(uint32_t i=0;i<9u;++i)GA2T_CHECK(get32(self+0x20u+i*4u)==0u);GA2T_CHECK(get32(self+0x44u)==0xffffffffu&&get32(self+0x48u)==0u&&get32(self+0x4cu)==0u&&get32(self+0x50u)==3u&&get32(self+0x54u)==200u);
 const uint32_t records=get32(self+0x58u);GA2T_CHECK(records!=0u);if(records){GA2T_CHECK(get32(records)==11u&&std::strcmp(reinterpret_cast<const char*>(mem(records+4u)),"alpha")==0&&get32(records+0x44u)==201u);GA2T_CHECK(get32(records+0x48u)==22u&&get64(records+0x4cu)==0x1122334455667788ull&&get32(records+0x54u)==0x99aabbccu&&get16(records+0x58u)==0xddeeu&&get8(records+0x5au)==0x7fu&&get32(records+0x8cu)==202u);GA2T_CHECK(get32(records+0x90u)==33u&&std::strcmp(reinterpret_cast<const char*>(mem(records+0x94u)),"boss")==0&&get32(records+0xd4u)==203u);}
 for(unsigned i=0;i<8u;++i)GA2T_CHECK(get64(sp-0x50u+i*8u)==pattern(16u+i));
 GA2T_CHECK(get64(sp-0x10u)==kReturn);
 GA2T_CHECK(get(e.ctx,2u)==~uint64_t{0});}
}
int runW674C01202(){const int b=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-b;}GA2T_REGISTER(runW674C01202);
}
GA2_END_DISC_NS
#endif
