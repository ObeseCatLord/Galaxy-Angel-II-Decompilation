// t306: synthetic file, cache, bank and clump cases.
#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t172.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
    using namespace ::t115test;
    using ::ga2::gptr;
    constexpr uint32_t self=0x00900000u, path=0x00910000u, entry=0x00920000u,
        header=0x00930000u, data=0x00940000u, heap=0x00b00000u;
    constexpr uint32_t hook[]{0x2b64d0u,0x2d29d0u,0x2b7fd0u,0x2e0a50u,0x2d3a50u};
    constexpr uint32_t prefix[]{0x2d9670u,0x2f5e80u,0x2db1f0u,0x304100u,0x2f6f80u};
    constexpr uint32_t singleton[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};

    void files306(Env &env,bool guest)
    {
        clearArena();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        env.prepare();
        seedHeap(kData_Obj_DefaultHeap,heap,0x40000u);
        put32(hook[GA2_DISC],0u);
        put32(kData_Word_TextFd_t205,0xffffffffu);
        std::memset(mem(kData_NamedTables),0,0x140u);
        put32(kData_NamedTables+4u,header);
        put32(kData_NamedTables+8u,entry);
        put32(kData_NamedTables+0xcu,data);
        put32(kData_NamedTables+0x24u,1u);
        put32(header+4u,1u);
        put32(entry,path); put32(entry+4u,0u); put32(entry+8u,8u); put32(entry+0xcu,0u);
        std::memcpy(mem(path),"a",2u);
        std::memcpy(mem(data),"[S]\nK=V\n",8u);
        std::memcpy(mem(prefix[GA2_DISC]),"tag:",5u);
        std::memset(mem(self),0,0x40u);
        auto p=invoke<&C00190>(env,guest,kAddr_C00190,gptr<const char>(path),0ull,gptr<void>(kData_Obj_DefaultHeap));
        GA2T_CHECK(p!=0u);
        if(p) GA2T_CHECK(std::memcmp(mem(static_cast<uint32_t>(p)),"[S]\nK=V\n",8u)==0);
        GA2T_CHECK(invoke<&C00270>(env,guest,kAddr_C00270,gptr<void>(self),gptr<const char>(path))==1u);
        const uint32_t text=get32(self), lines=get32(self+4u);
        GA2T_CHECK(get32(self+8u)==2u && text && lines);
        if(text && lines) {
            GA2T_CHECK(get32(lines)==text && get32(lines+4u)==text+4u);
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(text)),"[S]")==0);
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(text+4u)),"K=V")==0);
        }
        std::memset(mem(self+0x20u),0,0x18u);
        const uint32_t parsed=self+0x20u;
        const auto result=invoke<&C00234>(env,guest,kAddr_C00234,gptr<void>(parsed),gptr<const char>(path),0ull);
        GA2T_CHECK((get32(parsed+4u)&1u)!=0u && get32(parsed+0xcu)!=0u);
        GA2T_CHECK(result==get32(get32(parsed+0xcu)+0x10u));
        std::memcpy(mem(path),"dir/",5u);
        GA2T_CHECK(invoke<&C00190>(env,guest,kAddr_C00190,gptr<const char>(path),0ull,gptr<void>(kData_Obj_DefaultHeap))==0u);
        GA2T_CHECK(!guest || env.preserved());
    }

    void cache306(Env &env,bool guest)
    {
        env.prepare();
        constexpr uint32_t node=entry, sentinel=self+0x78u, link=node+0x88u;
        std::memset(mem(self),0,0xa0u);
        std::memset(mem(node),0,0xc0u);
        std::memcpy(mem(path),"bank",5u);
        std::memcpy(mem(node),"bank",5u);
        put32(sentinel,link); put32(sentinel+4u,link);
        put32(link,sentinel); put32(link+4u,sentinel);
        put32(node+0x90u,1u); put32(node+0x94u,9u);
        // The ninth and tenth EE arguments occupy eight-byte stack slots.
        put32(kStack,23u); put32(kStack+8u,29u);
        auto r=invoke<&C00725>(env,guest,kAddr_C00725,gptr<void>(self),0ull,gptr<const char>(path),
            1ull,17ull,1u,0ull,static_cast<uint64_t>(stubAddress(0)),23u,29u);
        GA2T_CHECK(r==2u && get32(node+0x94u)==17u && get32(node+0x90u)==3u);
        GA2T_CHECK(get32(sentinel)==link && get32(sentinel+4u)==link);
        GA2T_CHECK(stubs().seen.size()==1u);
        if(!stubs().seen.empty()) {
            const auto &s=stubs().seen[0];
            GA2T_CHECK(s.a0==self && s.a1==node && s.a2==0u && s.a3==23u);
        }
        r=invoke<&C00725>(env,guest,kAddr_C00725,gptr<void>(self),1ull,gptr<const char>(path),
            0ull,31ull,0u,0ull,0ull,0u,0u);
        GA2T_CHECK(r==2u && get32(node+0x94u)==31u && get32(node+0x90u)==1u);
        r=invoke<&C00725>(env,guest,kAddr_C00725,gptr<void>(self),0ull,gptr<const char>(path),
            0ull,45ull,0u,1ull,0ull,0u,0u);
        GA2T_CHECK(r==2u && get32(node+0x94u)==31u && get32(node+0x90u)==1u);
        GA2T_CHECK(!guest || env.preserved());
    }

    void bank306(Env &env,bool guest)
    {
        env.prepare();
        std::memset(mem(self),0,0x10u);
        std::memset(mem(entry),0,0x120u);
        std::memcpy(mem(path),"bank",5u);
        std::memcpy(mem(entry+0x1cu),"bank",5u);
        put32(self+4u,entry); put32(self+8u,entry+0x11cu); put32(entry,1u);
        GA2T_CHECK(invoke<&C00799>(env,guest,kAddr_C00799,gptr<void>(self),0,gptr<const char>(path),1ull,0ull)==1u);
        GA2T_CHECK(invoke<&C00799>(env,guest,kAddr_C00799,gptr<void>(self),1,gptr<const char>(path),1ull,0ull)==0u);
        GA2T_CHECK(get32(entry)==1u && (!guest || env.preserved()));
    }

    void clone306(Env &env,bool guest)
    {
        env.prepare();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        constexpr uint32_t src=entry, dst=data, framework=0x00950000u, clump=0x00960000u;
        put32(singleton[GA2_DISC],framework);
        put32(framework+0x2cu,0x80000077u); put32(framework+0x30u,stubAddress(0));
        std::memset(mem(clump),0,0x40u);
        put32(src,0x11223344u); put32(src+4u,clump); put32(src+8u,0x55555555u);
        put32(dst+8u,0x12345678u);
        put32(kData_Word_AtomicStride_t172,0x40u);
        put32(kData_Word_ClumpExtra_t172,0u);
        *mem(kData_Str_ClumpErrorFormat_t172)=0;
        *mem(kData_Str_ClumpNoMemoryMessage_t172)=0;
        stubs().results[0]={0u}; // allocation failure in AxlClumpClone
        (void)invoke<&C00514>(env,guest,kAddr_C00514,gptr<void>(src),gptr<void>(dst));
        GA2T_CHECK(get32(dst)==0u && get32(dst+4u)==0u && get32(dst+8u)==0x12345678u);
        GA2T_CHECK(get32(src+4u)==clump && get32(singleton[GA2_DISC])==framework);
        GA2T_CHECK(stubs().seen.size()==1u);
        if(!stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].a0==sx(0x80000077u));
        GA2T_CHECK(!guest || env.preserved());
    }
}
int runW306Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        { Env e; if(e.ok) files306(e,guest); }
        { Env e; if(e.ok) cache306(e,guest); }
        { Env e; if(e.ok) bank306(e,guest); }
        { Env e; if(e.ok) clone306(e,guest); }
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW306Functions);
}
GA2_END_DISC_NS
