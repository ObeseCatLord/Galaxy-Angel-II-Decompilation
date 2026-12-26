#include "ga2gen.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t205.h"
#include <cstring>
#include <string>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
constexpr uint32_t slots665[]={0,0x2d9498,0,0x2e7538,0x2da53c};
constexpr uint32_t format665[]={0,0x2fb928,0,0x309cd8,0x2fcd40};
void sample665(bool guest, bool heart, int count)
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t44idx::setupLibc();
    strtodenv::seedDivisionTables();

    t157test::seedStdio();
    seedDefaultHeap();
    constexpr uint32_t obj=0xa00000,child=0xa20000,data=0xa30000,path=0xa40000,texture=0xa60000;
    constexpr uint32_t ids=0xa70000, extra=ids+0x80, overrides=ids+0x100;
    const auto text=[](uint32_t at,const char *s){std::memcpy(mem(at),s,std::strlen(s)+1);};
    const uint32_t cache=kData_NamedTables;
    std::memset(mem(cache),0,0x140);
    put32(cache,child); put32(child,path); put32(cache+0x10,1);
    put32(cache+4,child+0x100); put32(cache+8,child+0x200);
    put32(cache+0xc,data); put32(cache+0x24,1); put32(child+0x104,1);
    std::string contents="[BASE]\n#0=tile\n#1=tile\n";
    if(heart) contents+="[HEART]\n#0=tile\n#1=tile\n#2=tile\n#3=tile\n#4=tile\n";
    contents+="[S2_0]\n#0=tile\n#2=tile\nALT=tile\n[S2_1]\n#1=tile\n[S5_3]\n#0=tile\nALT=tile\n[GROUP]\n#8=unused\n";
    text(data,contents.c_str());
    text(path,"index"); text(data+0x400,"index");
    put32(child+0x200,data+0x400); put32(child+0x204,0);
    put32(child+0x208,static_cast<uint32_t>(contents.size())); put32(child+0x20c,0);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    text(format665[GA2_DISC],"S%d_%d");
    put32(format665[GA2_DISC]+16u,0x3f800000u);
    const char *labels[]={"common/","GROUP","BASE","HEART","ALT"};
    for(unsigned i=0;i<5;++i) {
        uint32_t str=path+0x40u*(i+1);
        text(str,labels[i]); put32(slots665[GA2_DISC]+4*i,str);
    }
    put32(kData_NodeList_7fb700,texture+0x1c); put32(texture+0x1c,kData_NodeList_7fb700);
    text(texture+0x34,"tile"); put32(texture+0x18,4);
    put32(ids,2u); put32(ids+4,9u);
    put32(extra,3u); put32(extra+4,7u); put32(overrides,5u); put32(overrides+4,6u);
    std::memset(mem(obj),0,0x400);
    std::memset(mem(obj+0x364),0xcc,0x6c);
    invoke<&Game_LoadGroupReferences_C01472>(env,guest,kAddr_Game_LoadGroupReferences_C01472,
        gptr<void>(obj),gptr<void>(0xa80000u),17u,gptr<const int32_t>(ids),gptr<const int32_t>(extra),
        count,gptr<const char>(path),gptr<const int32_t>(overrides));
    GA2T_CHECK(get32(obj+0x48)==0xa80000u && get32(obj+0x4c)==17u);
    GA2T_CHECK(get32(obj+0x50)==static_cast<uint32_t>(count));
    GA2T_CHECK(get32(obj+0x198)==6u && get32(obj+0x19c)==(count?3u:0u));
    GA2T_CHECK(get32(obj+0x194)==(count?0u:0xffffffffu));
    GA2T_CHECK(get32(obj+0x1a8)==0u);
    for(unsigned i=0;i<10;++i) {
        const uint32_t expected=(!count || i>=2)?0xffffffffu:(i==0?2u:(GA2_DISC_IS(EIGOU_1)?9u:1u));
        GA2T_CHECK(get32(obj+0x54+4*i)==expected);
        for(uint32_t off:{0x7cu,0xa4u,0x144u,0x16cu}) GA2T_CHECK(get32(obj+off+4*i)==0u);
        for(uint32_t off:{0xccu,0xf4u,0x11cu}) GA2T_CHECK(get32(obj+off+4*i)==0x3f800000u);
    }
    for(unsigned i=0;i<20;++i) {
        const uint32_t p=get32(obj+0x364+4*i);
        const bool present=count && (i==0 || (heart && i==1));
        GA2T_CHECK((p!=0u)==present);
        if(p && present && p>=kHeapBlock && p<kHeapBlock+kHeapSize) {
            for(unsigned k=0;k<5;++k) {
                const bool occupied=i==1?k==1:(k==0 || k==4 || (heart && k==2));
                GA2T_CHECK(get32(p+4*k)==(occupied?texture:0u));
            }
        } else if(present) GA2T_CHECK(false);
    }
    for(unsigned i=0;i<7;++i) GA2T_CHECK(get32(obj+0x3b4+4*i)==((i<2 || heart)?texture:0u));
    GA2T_CHECK(get64(kStack-0x50)==pattern(16u) && get64(kStack-8)==kReturn);
    GA2T_CHECK(env.preserved());
}
}
int runW665C01472()
{
    int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        sample665(guest,false,0);
        sample665(guest,false,2);
        sample665(guest,true,2);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW665C01472);
}
GA2_END_DISC_NS
#endif
