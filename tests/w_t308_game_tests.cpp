// Synthetic path, event and model cases for t308.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t198.h"
#include "w_t181_support.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t obj=0x00900000, str=0x00902000, cursor=0x00903000, node=0x00904000,
                   fw=0x00905000, elem=0x00906000, keys=0x00907000, root=0x00908000,
                   list=0x00909000, vec=0x0090a000, handles=0x00910000, block=0x00c00000;
constexpr uint32_t framework[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t pathfmt[]{0x2dda88,0x2fa538,0x2df638,0x3088e8,0x2fb830};
constexpr uint32_t cache[]{0x2bcf08,0x2d9408,0x2bea08,0x2e7488,0x2da4b0};
constexpr uint32_t tables[]{0x4e90f8,0x506c78,0x4ead78,0x5154f8,0x5080f8};
void prep(Env &e) {
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    std::memset(mem(obj),0,0x12000);
}
void paths(bool guest) {
    Env e; if(!e.ok) return; prep(e);
    put32(kData_NodeList_7fb700,node+0x1c);
    put32(node+0x1c,kData_NodeList_7fb700);
    std::memcpy(mem(node+0x34),"abc",4); std::memcpy(mem(str),"abc",4);
    put32(node+0x18,4); put32(cursor,0x123456);
    auto run=[&] { return invoke<&C01114>(e,guest,kAddr_C01114,gptr<const char>(str),gptr<const char>(0),gptr<uint32_t>(cursor)); };
    GA2T_CHECK(run()==node && get32(node+0x18)==5 && get32(cursor)==0x123456);
    std::memset(mem(str),'x',128); *mem(str+128)=0;
    GA2T_CHECK(run()==0 && get32(cursor)==0x123456);
    GA2T_CHECK(!guest || e.preserved());
}
void cachePath(bool guest) {
    Env e; if(!e.ok) return; prep(e);
    t157test::seedStdio();
    // A matching cached descriptor avoids file IO.
    char saved[16]; std::memcpy(saved,mem(pathfmt[GA2_DISC]),sizeof(saved));
    std::memcpy(mem(pathfmt[GA2_DISC]),"%s%s",5);
    std::memcpy(mem(str),"abc",4); std::memcpy(mem(str+0x40),"def",4);
    std::memcpy(mem(str+0x80),"abcdef",7);
    put32(node,str+0x80);
    std::memset(mem(tables[GA2_DISC]),0,320);
    put32(tables[GA2_DISC],node); put32(tables[GA2_DISC]+0x10,1);
    put32(cache[GA2_DISC],0xffffffff);
    invoke<&C01246>(e,guest,kAddr_C01246, uint64_t(str),uint64_t(str+0x40));
    GA2T_CHECK(get32(cache[GA2_DISC])==0 && get32(tables[GA2_DISC]+0x10)==2);
    std::memcpy(mem(pathfmt[GA2_DISC]),saved,sizeof(saved));
    GA2T_CHECK(!guest || e.preserved());
}
void event(bool guest) {
    Env e; if(!e.ok) return; prep(e);
    constexpr uint32_t h[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    put32(h[GA2_DISC],handles);
    put32(framework[GA2_DISC],fw); put32(fw+0x24,elem); put32(elem+0x48,keys);
    put32(handles+4,root); put32(handles+8,root+4); put32(handles+0x14,root+0x40);
    put32(root+0x40,1); put32(root,node); put32(obj+0x18,0x10000);
    put32(cursor,0);
    GA2T_CHECK(invoke<&C03768>(e,guest,kAddr_C03768,gptr<void>(obj),0ull,0ull,0ull,gptr<uint32_t>(cursor))==0);
    GA2T_CHECK(invoke<&C03768>(e,guest,kAddr_C03768,gptr<void>(obj),0ull,0ull,1ull,gptr<uint32_t>(cursor))==0);
    put32(obj+0x18,0);
    GA2T_CHECK(invoke<&C03768>(e,guest,kAddr_C03768,gptr<void>(obj),0ull,1ull,0ull,gptr<uint32_t>(cursor))==0);
#if GA2_DISC_IS(EIGOU_1)
    put32(obj+0x7c+4,0); put32(obj+0x7c+8,0);
    GA2T_CHECK(invoke<&C03798>(e,guest,kAddr_C03798,gptr<void>(obj),0ull,1ull,0ull,gptr<uint32_t>(cursor))==0);
    put32(obj+0x7c+8,1);
    GA2T_CHECK(invoke<&C03798>(e,guest,kAddr_C03798,gptr<void>(obj),0ull,1ull,0ull,gptr<uint32_t>(cursor))==1);
    invoke<&C01281>(e,guest,kAddr_C01281,gptr<void>(obj));
    GA2T_CHECK(get32(obj+0x1b0)==0 && get32(obj+0x1ac)==0);
#endif
    GA2T_CHECK(!guest || e.preserved());
}
void seedObjects(Env &e) {
    (void)e;
    std::memset(mem(block),0,0x40020);
    seedHeap(kData_Heap_t181,block,0x40000);
    const uint32_t t=C00059(0x144c).addr;
    Common_InitRaHandleTables_C00077(gptr<void>(t));
    put32(kData_Ptr_HandleTables_t105,t);
    put32(kData_Word_NoSlotHandle_t175,0xffffffff);
}
void ctor(bool guest) {
    Env e; if(!e.ok) return; prep(e); seedObjects(e);
    put32(kData_Ptr_DrawRoot_t196,root); put32(root+4,list);
    put32(list+0x2c,vec); put32(vec,vec); put32(vec+4,vec);
    put32(root+0xc,keys); put32(keys,vec+0x100);
#if GA2_FAMILY_IS(A)
    put32(kData_Ptr_GameSystem_t196,fw); put32(fw+0x448,0);
#else
    put32(kData_Ptr_GameSystem_t196,fw);
    put32(fw+(GA2_DISC_IS(EIGOU_1)?0x4f0:0x450),0);
#endif
    put32(framework[GA2_DISC],fw+0x800);
    put32(fw+0x808,0);
    put32(obj+0x100,0x3f800000); put32(vec+0x100,0x3f800000);
    put32(vec+0x104,0x40000000); put32(vec+0x108,0x40400000);
    put32(kData_Word_ObjSerial_t198,24u);
#if GA2_FAMILY_IS(A)
    uint32_t o=static_cast<uint32_t>(invoke<&C06983>(e,guest,kAddr_C06983,42u));
#else
    uint32_t o=static_cast<uint32_t>(invoke<&C02408>(e,guest,kAddr_C02408,42u));
#endif
    GA2T_CHECK(get32(kData_Word_ObjSerial_t198)==25u);
    GA2T_CHECK(o!=0 && get32(o+0xa8)==42 && get32(o+0xac)==0x3f000000);
    if(o) {
        uint32_t r=get32(o+0x60);
        GA2T_CHECK(get32(r+0x24)==o && get32(r+0x18)==1);
        GA2T_CHECK(get32(o+0x94)==0x3f800000 && get32(o+0x9c)==0x40400000);
    }
    GA2T_CHECK(!guest || e.preserved());
}
void task(bool guest) {
    Env e; if(!e.ok) return; prep(e); seedObjects(e);
    put32(framework[GA2_DISC],fw); put32(fw+0x2c,fw+0x100);
    put32(fw+0x30,stubAddress(0));
    stubs().results[0]={block+0x50000};
    invoke<&C03415>(e,guest,kAddr_C03415,gptr<void>(obj),77u);
    GA2T_CHECK(get32(obj+0x4c)==77 && get32(obj+0x48)==0);
    GA2T_CHECK(stubs().seen.size()==1);
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW308Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) {
        paths(guest); cachePath(guest); event(guest); ctor(guest); task(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW308Functions);
}
GA2_END_DISC_NS
