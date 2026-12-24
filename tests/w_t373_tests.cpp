// Synthetic index, panel and transition cases for t373.
#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using t181test::seedHeap;
using t181test::seedDefaultHeap;
using ::ga2::gptr;
constexpr uint32_t self=0xa00000, framework=0xa10000, handles=0xa20000,
    slots=0xa24000, tags=0xa25000, freeList=0xa26000, pool=0xa30000,
    db=0xa40000, entry=0xa50000, text=0xa60000, name=0xa70000, vector=0xa80000;
constexpr uint32_t frameworkSlots[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t handleSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t resourceSlots[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t interfaceSlots[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
void boot(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void stringAt(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1); }
void construct373(bool guest) {
    Env e; if(!e.ok) return;
    boot(e);
    put32(handles+4,slots); put32(handles+8,slots+0x10);
    put32(handles+0x14,tags); put32(handles+0x18,tags+0x10);
    put32(handles+0x20,freeList); put32(handles+0x24,freeList);
    put32(handles+0x28,freeList+0x10); put32(handles+0x2c,freeList+0x20);
    for(unsigned i=0;i<4;++i) put32(freeList+4*i,i);
    put32(handleSlots[GA2_DISC],handles);
    put32(frameworkSlots[GA2_DISC],framework);
    put32(framework+0x2c,0); put32(framework+0x30,stubAddress(0));
    stubs().results[0]={pool};
    invoke<&C04134>(e,guest,kAddr_C04134,gptr<void>(self),0x1122334455667788ull);
    constexpr uint32_t first[]{0x2d6520,0x2f2d38,0x2d8068,0x300f78,0x2f3df8};
    GA2T_CHECK(get32(self+0x48)==0x55667788 && get32(self+0x34)==0x17);
    GA2T_CHECK(get32(self+8)==first[GA2_DISC]);
    GA2T_CHECK(get32(self+0x24)==first[GA2_DISC]+0x40 && get32(self+0x2c)==first[GA2_DISC]+0x28);
    GA2T_CHECK(get32(self+0xcc)==self+0xcc && get32(self+0xd0)==self+0xcc);
    // The pool has eight entries. Each sentinel is at +0x10 from the entry base.
    for (unsigned i=0;i<8;++i) {
        const uint32_t base=self+0x40+0x10*i;
        GA2T_CHECK(get32(base+0x10)==0xffffffffu);
        GA2T_CHECK(get32(base+0xc)==0 && get32(base+0x18)==0);
    }
    GA2T_CHECK(!guest || e.preserved());
}
void index373(bool guest,bool sectionExists,bool quoted=false) {
    Env e; if(!e.ok) return;
    boot(e);
    t44idx::setupLibc(); strtodenv::seedDivisionTables(); t157test::seedStdio();
    constexpr uint32_t heaps[]{0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
    seedHeap(heaps[GA2_DISC],0xb00000,0x40000);
    seedDefaultHeap();
    constexpr uint32_t keys[]{0x2cd97c,0x2e9fa0,0x2cf49c,0x2f8090,0x2eb050};
    put32(keys[GA2_DISC],name); stringAt(name,"TITLE");
    stringAt(text,"index"); stringAt(text+0x40,sectionExists?"Main":"Absent");
    // Unquoted values end at a blank. Quotes keep the embedded spaces.
    const char *contents=quoted
        ? "[Main]\nTITLE=\"An indexed name longer than thirty characters\"\n#0=First\n#1=Second\n"
        : "[Main]\nTITLE=An indexed name longer than thirty characters\n#0=First\n#1=Second\n";
    std::memcpy(mem(db),contents,std::strlen(contents)+1);
    put32(kData_NamedTables+4,entry+0x100); put32(kData_NamedTables+8,entry+0x200);
    put32(kData_NamedTables+0xc,db); put32(kData_NamedTables+0x24,1);
    put32(entry+0x104,1); put32(entry+0x200,text);
    put32(entry+0x204,0); put32(entry+0x208,static_cast<uint32_t>(std::strlen(contents))); put32(entry+0x20c,0);
    put32(kData_Word_TextFd_t205,0xffffffff);
    const auto result=invoke<&C03212>(e,guest,kAddr_C03212,gptr<void>(self),
        gptr<const char>(text),gptr<const char>(0),uint64_t(text+0x40));
    GA2T_CHECK(result==(sectionExists?1u:0u));
    if(sectionExists) {
        const uint32_t size=quoted?30u:2u;
        GA2T_CHECK(get32(self+0x20)%0x10000==size);
        GA2T_CHECK(*mem(self+size)==0 && std::memcmp(mem(self),"An indexed name longer than thirty characters",size)==0);
        GA2T_CHECK(get32(self+0x2c)!=0 && get32(self+0x30)==get32(self+0x2c)+0x50);
    }
    std::memset(mem(text+0x100), 'x', 256); *mem(text+0x200)=0;
    const uint32_t before=get32(self+0x20);
    GA2T_CHECK(invoke<&C03212>(e,guest,kAddr_C03212,gptr<void>(self),
        gptr<const char>(text+0x100),gptr<const char>(text+0x40),uint64_t(text+0x40))==0);
    GA2T_CHECK(get32(self+0x20)==before);
    GA2T_CHECK(!guest || e.preserved());
}
void transition373(bool guest) {
    Env e; if(!e.ok) return;
    boot(e);
    put32(resourceSlots[GA2_DISC],db);
    put32(interfaceSlots[GA2_DISC],entry);
    put32(entry+8,0x10001); put32(handleSlots[GA2_DISC],handles);
    put32(handles+4,slots); put32(handles+8,slots+8); put32(handles+0x14,tags);
    put32(tags+4,1); put32(slots+4,pool); put32(pool+0x70,0xffffffff);
    invoke<&C03393>(e,guest,kAddr_C03393,gptr<void>(self),0ull);
    GA2T_CHECK(get32(self+0xa0)==0xffffffff && get32(self+0x9c)==1);
    GA2T_CHECK(get32(self+0x68)==0 && get32(self+0x6c)==0);
    GA2T_CHECK(!guest || e.preserved());
}
#if GA2_DISC_IS(EIGOU_1)
void effect373(bool guest) {
    Env e; if(!e.ok) return;
    boot(e);
    put32(kData_Ptr_ResourceDb_C04209_t166,db);
    put32(db+8,entry); // empty integer map header
    put32(self+0xc,7); put32(self+0x1c,0x3f812345); put32(self+0x20,0x3f654321);
    put32(0x2f80f8,0x3e123456); put32(0x2f80fc,0x3e234567);
    invoke<&C03411>(e,guest,kAddr_C03411,gptr<void>(self),int64_t(0),int64_t(7));
    GA2T_CHECK(get32(self+0xc)==7 && get32(self+0x34)==0x3f800000);
    GA2T_CHECK(get32(self+0x2c)==0x3e123456 && get32(self+0x54)==0x3f812345);
    GA2T_CHECK(get32(self+0x58)==0x3f654321 && get32(self+0x44)==6);
    put32(self+0x10,vector); put32(vector,1); put32(vector+0xac,99);
    invoke<&C03411>(e,guest,kAddr_C03411,gptr<void>(self),int64_t(1),int64_t(0x2000001));
    GA2T_CHECK(get32(self+0x14)==vector && get32(self+0x10)==0);
    GA2T_CHECK((get32(vector)&1)==0 && get32(vector+0xac)==0);
    GA2T_CHECK(get32(self+0xc)==0x2000001 && get32(self+0x34)==0x3f333333);
    GA2T_CHECK(get32(self+0x2c)==0x3e234567 && get32(self+0x3c)==0);
    GA2T_CHECK(!guest || e.preserved());
}
#endif
}
int runW373Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        construct373(guest); index373(guest,true); index373(guest,true,true); index373(guest,false); transition373(guest);
#if GA2_DISC_IS(EIGOU_1)
        effect373(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW373Functions);
}
GA2_END_DISC_NS
