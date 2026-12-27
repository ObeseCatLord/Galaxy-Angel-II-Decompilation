// t302: synthetic cache entries and packed image rejection paths.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/data_addr_wave_t174.h"
#include "ga2/data_addr_wave_t17.h"
#include "ga2/data_addr_wave_t40.h"
#include "w_t181_support.h"
#include "runtime/ga2_abi.h"
#include <cstring>
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t181test;
constexpr uint32_t name=0x00940000u, entry=0x00941000u, header=0x00942000u,
                   data=0x00943000u, sorted=0x00944000u;
void reset302(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); stubs().reset();
    std::memcpy(mem(name),"entry",6u);
    put32(kData_FcacheEnabled_4e90e8,0u);
    put32(kData_PathTableBase,0u);
    std::memset(mem(kData_NamedTables),0,8u*0x28u);
    put32(kData_SortedNames_2b6518,0u);
}
void heap302()
{
    seedHeap(kData_Heap_t181,0x00b00000u,0x40000u);
    const uint32_t head=kData_Heap_t181+0x78u;
    put32(head,head); put32(head+4u,head); put32(kData_Heap_t181+0x80u,0u);
}
void named302()
{
    put32(kData_NamedTables+4u,header); put32(kData_NamedTables+8u,entry);
    put32(kData_NamedTables+0xcu,data); put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,1u);
    put32(entry,name); put32(entry+4u,0u); put32(entry+8u,8u); put32(entry+0xcu,0u);
    std::memcpy(mem(data),"ABCDEFGH",8u);
}
void cache302(Env &env,bool guest,bool cancel)
{
    reset302(env); heap302(); named302();
    stubs().results[0]={cancel?2u:1u,0u};
    const uint32_t heap=kData_Heap_t181;
    auto r=invoke<&Common_LoadCacheEntry_C00722>(env,guest,kAddr_Common_LoadCacheEntry_C00722,
        gptr<void>(heap),gptr<const char>(name),0ull,17u,0u,static_cast<uint64_t>(stubAddress(0)),23u,29u);
    GA2T_CHECK(stubs().seen.size()==(cancel?2u:1u));
    if(!stubs().seen.empty()) {
        const auto &s=stubs().seen[0];
        GA2T_CHECK(s.a0==heap && s.a2==1u && s.a3==23u);
        if(!cancel && r) GA2T_CHECK(s.a1==r);
    }
    if(cancel) {
        GA2T_CHECK(r==0u && get32(heap+0x80u)==0u);
        GA2T_CHECK(get32(heap+0x78u)==heap+0x78u);
    } else {
        GA2T_CHECK(r!=0u);
        if(r) {
            const uint32_t node=static_cast<uint32_t>(r);
            GA2T_CHECK(get32(node+0x90u)==4u && get32(node+0x94u)==17u);
            GA2T_CHECK(std::memcmp(mem(node+0xc0u),"ABCDEFGH",8u)==0);
            GA2T_CHECK(get32(node+0x80u)==8u && get32(heap+0x80u)==1u);
        }
    }
    GA2T_CHECK(env.preserved());
}
void missing302(Env &env,bool guest)
{
    reset302(env); heap302();
    const uint32_t heap=kData_Heap_t181;
    auto a=invoke<&Common_LoadResolvedCacheEntry_C00723>(env,guest,kAddr_Common_LoadResolvedCacheEntry_C00723,
        gptr<void>(heap),gptr<const char>(name),0ull,17u,0u,static_cast<uint64_t>(stubAddress(0)),23u,29u);
    GA2T_CHECK(a==0u && stubs().seen.size()==1u);
    if(!stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].a0==heap && stubs().seen[0].a1==0u &&
                                         stubs().seen[0].a2==4u && stubs().seen[0].a3==23u);
    // Named entry, but insufficient heap space for its record.
    named302(); put32(kData_Heap_t181+0x24u,0u); stubs().reset();
    auto b=invoke<&Common_LoadCacheEntry_C00722>(env,guest,kAddr_Common_LoadCacheEntry_C00722,
        gptr<void>(heap),gptr<const char>(name),0ull,17u,0u,static_cast<uint64_t>(stubAddress(0)),23u,29u);
    GA2T_CHECK(b==0u && stubs().seen.size()==1u);
    if(!stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].a2==3u);
    // A resolved descriptor with an exhausted heap reaches the allocation failure callback.
    put32(kData_SortedNames_2b6518,sorted); put32(kData_SortedNames_2b6518+4u,1u);
    put32(sorted,entry); put32(entry,name); put32(entry+4u,data);
    put32(entry+8u,0u); put32(entry+0xcu,8u); stubs().reset();
    auto c=invoke<&Common_LoadResolvedCacheEntry_C00723>(env,guest,kAddr_Common_LoadResolvedCacheEntry_C00723,
        gptr<void>(heap),gptr<const char>(name),0ull,17u,0u,static_cast<uint64_t>(stubAddress(0)),23u,29u);
    GA2T_CHECK(c==0u && stubs().seen.size()==1u);
    if(!stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].a2==3u && stubs().seen[0].a3==23u);
    GA2T_CHECK(env.preserved());
}
void resolved302(Env &env,bool guest,bool queued)
{
    reset302(env); heap302();
    const uint32_t heap=kData_Heap_t181;
    put32(kData_SortedNames_2b6518,sorted); put32(kData_SortedNames_2b6518+4u,1u);
    put32(sorted,entry); put32(entry,name); put32(entry+4u,data);
    put32(entry+8u,3u); put32(entry+0xcu,8u);
    std::memcpy(mem(data),queued?"file":"dir/",5u);
    constexpr uint32_t request=0x00945000u;
    std::memset(mem(request),0,0xc0u);
    put32(kData_NodeListFree_4e8898,1u); put32(kData_NodeListFree_4e8898+4u,request);
    put32(kData_NodeListUsed_4e8888,0u);
    auto r=invoke<&Common_LoadResolvedCacheEntry_C00723>(env,guest,kAddr_Common_LoadResolvedCacheEntry_C00723,
        gptr<void>(heap),gptr<const char>(name),queued?1ull:0ull,17u,1u,
        static_cast<uint64_t>(stubAddress(0)),23u,29u);
    if(queued) {
        GA2T_CHECK(r!=0u && stubs().seen.empty());
        if(r) {
            const uint32_t node=static_cast<uint32_t>(r);
            GA2T_CHECK(get32(node+0x90u)==3u && get32(node+0x98u)==0x10000u);
            GA2T_CHECK(get32(request+0x9cu)==3u && get32(request+0xa0u)==8u);
            GA2T_CHECK(get32(kData_NodeListUsed_4e8888)==1u);
        }
    } else {
        GA2T_CHECK(r==0u && get32(heap+0x80u)==0u);
        GA2T_CHECK(stubs().seen.size()==1u);
        if(!stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].a2==2u);
    }
    GA2T_CHECK(env.preserved());
}
void paths302(Env &env,bool guest)
{
    reset302(env);
    std::memcpy(mem(name),"dir/",5u);
    GA2T_CHECK(invoke<&C00152>(env,guest,kAddr_C00152,gptr<const char>(name))==UINT64_MAX);
    GA2T_CHECK(invoke<&C00182>(env,guest,kAddr_C00182,gptr<const char>(name))==0u);
    std::memcpy(mem(name),"entry",6u);
    put32(kData_FcacheEnabled_4e90e8,1u); put32(kData_FcacheHead_4e90ec,data);
    std::memcpy(mem(data),"entry",6u); put32(data+0x88u,0u);
    GA2T_CHECK(invoke<&C00152>(env,guest,kAddr_C00152,gptr<const char>(name))==1u);
    GA2T_CHECK(env.preserved());
}
// Zero-length reads exercise the cached handle's lifetime without issuing device I/O.
void retained302(Env &env,bool guest)
{
    for(uint32_t slot : {0u,15u}) {
        reset302(env); heap302();
        put32(kData_Obj_CacheHeap_t174,kData_Heap_t181);
        put32(kData_Obj_CacheHeap_t174+4u,0u); put32(kData_Obj_CacheHeap_t174+8u,0u);
        put32(kData_Word_TextFd_t205,0xffffffffu);
        put32(kData_GlobalObjectPtr,0u);
        put32(kData_Flag1CC,0xffffffffu); put32(kData_Flag1D0,0xffffffffu);
        constexpr uint32_t handle=0x20000u;
        const uint32_t record=kData_Table_MsNames_t237+slot*0x84u;
        std::memset(mem(kData_Table_MsNames_t237),0,16u*0x84u);
        std::memcpy(mem(record),"entry",6u); put32(record+0x80u,handle);
        put32(kData_MsFileBlock_7f6400+0x1a8u,data); put32(kData_MsFileBlock_7f6400+0x1acu,1u);
        put32(data+0x80u,1u); put32(data+0x84u,handle);
        put32(kData_PathTableBase,entry); put32(kData_PathTableCount,1u);
        put32(entry,0u); put32(entry+4u,name); put32(entry+8u,name);
        put32(entry+12u,0u); put32(entry+16u,0u); put32(entry+20u,0u);
        const auto file=gptr<const char>(name);
        GA2T_CHECK(invoke<&Common_ReadWholePath_C00150>(env,guest,kAddr_Common_ReadWholePath_C00150,
            file,gptr<void>(sorted),0ll)==0u);
        GA2T_CHECK(get32(data+0x80u)==1u && get32(data+0x84u)==handle);
        GA2T_CHECK(invoke<&Common_ReadPath_C00151>(env,guest,kAddr_Common_ReadPath_C00151,
            file,gptr<void>(sorted),0ll)==0u);
        GA2T_CHECK(get32(data+0x80u)==1u && get32(data+0x84u)==handle);
        GA2T_CHECK(invoke<&C00152>(env,guest,kAddr_C00152,file)==1u);
        GA2T_CHECK(get32(data+0x80u)==1u && get32(data+0x84u)==handle);
    }
}
void read302(Env &env,bool guest)
{
    reset302(env); named302(); heap302();
    put32(kData_Obj_CacheHeap_t174,kData_Heap_t181);
    put32(kData_Obj_CacheHeap_t174+4u,0u); put32(kData_Obj_CacheHeap_t174+8u,0u);
    GA2T_CHECK(invoke<&C00152>(env,guest,kAddr_C00152,gptr<const char>(name))==1u);
    const uint32_t block=get32(kData_Obj_CacheHeap_t174+4u);
    GA2T_CHECK(block!=0u);
    if(block) GA2T_CHECK(std::memcmp(mem(block+0xc0u),"ABCDEFGH",8u)==0 && get32(block+0x80u)==8u);
    GA2T_CHECK(env.preserved());
}
}
int runW302Common()
{
    const int before=::ga2test::counters().failures;
    const auto previous=::ga2::abi::g_checkpointService;
    struct Restore { decltype(::ga2::abi::g_checkpointService) old;
        ~Restore() { ::ga2::abi::g_checkpointService=old; } } restore{previous};
    ::ga2::abi::g_checkpointService=+[](PS2Runtime &,R5900Context *) { return true; };
    Env env; GA2T_CHECK(env.ok);
    if(!env.ok) return ::ga2test::counters().failures-before;
    for(bool guest : {false,true}) {
        cache302(env,guest,false); cache302(env,guest,true);
        missing302(env,guest); resolved302(env,guest,false); resolved302(env,guest,true);
        paths302(env,guest); read302(env,guest); retained302(env,guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW302Common);
}
GA2_END_DISC_NS
