// t297: command timers, file allocation and request changes.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"
#include "w_t181_support.h"
#include "runtime/ga2_abi.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace t181test;
        constexpr uint32_t obj=0x00900000u, dma=0x00650000u;
        constexpr uint32_t tables[]={0x2b68d0u,0x2d2dd0u,0x2b83d0u,0x2e0e50u,0x2d3e50u};
        void reset297(Env &env)
        {
            clearArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            stubs().reset();
            env.prepare();
        }
        void putFloat297(uint32_t p,float f) { put32(p,floatBitsOf(f)); }
        bool isFloat297(uint32_t p,float f) { return get32(p)==floatBitsOf(f); }
        void pad297()
        {
            put32(tables[GA2_DISC],dma);
            put32(kData_SlotFlags_7fea00,1u);
            put32(kData_SlotValues_2cf9d0,1u);
            std::memset(mem(kData_PadPorts_t188),0,0x1c0u);
            put32(kData_PadPorts_t188,dma);
            std::memset(mem(dma),0,0x100u);
        }
        void seedMovie297()
        {
            put32(obj+4u,0u); put32(obj+8u,1u); put32(obj+0xcu,42u);
            putFloat297(obj+0x10u,3.f); putFloat297(obj+0x14u,3.f);
            putFloat297(obj+0x18u,1.f); putFloat297(obj+0x1cu,1.f);
        }
        void timers297(Env &env,bool guest)
        {
            reset297(env); pad297(); seedMovie297();
#if GA2_FAMILY_IS(A)
            auto step=[&](float dt) { (void)invoke<&Common_StepMovieCommands_C06690>(env,guest,kAddr_Common_StepMovieCommands_C06690,gptr<void>(obj),dt); };
#else
            auto step=[&](float dt) { (void)invoke<&Common_StepMovieCommandsAndInterval_C00486>(env,guest,kAddr_Common_StepMovieCommandsAndInterval_C00486,gptr<void>(obj),dt); };
#endif
            step(.5f);
            GA2T_CHECK(isFloat297(obj+0x18u,.5f) && isFloat297(obj+0x10u,2.5f) && isFloat297(obj+0x14u,2.5f));
            step(.5f);
            GA2T_CHECK(get32(obj+0xcu)==0u && isFloat297(obj+0x18u,0.f));
            GA2T_CHECK(isFloat297(obj+0x10u,0.f) && isFloat297(obj+0x14u,0.f));
            const uint32_t byte=kData_SlotBytes_7fea75-5u;
            GA2T_CHECK(*mem(byte)==0u && *mem(byte+1u)==0u);
            seedMovie297();
            put32(obj+8u,0u);
            step(5.f);
            GA2T_CHECK(isFloat297(obj+0x18u,1.f) && isFloat297(obj+0x10u,3.f) && get32(obj+0xcu)==42u);
            put32(obj+8u,1u); putFloat297(obj+0x18u,0.f);
            putFloat297(obj+0x10u,.25f); putFloat297(obj+0x14u,.25f);
#if !GA2_FAMILY_IS(A)
            putFloat297(obj+0x1cu,.25f);
#endif
            step(.5f);
            GA2T_CHECK(get32(obj+0xcu)==0u && isFloat297(obj+0x10u,0.f) && isFloat297(obj+0x14u,0.f));
#if !GA2_FAMILY_IS(A)
            GA2T_CHECK(isFloat297(obj+0x1cu,1.f));
#endif
            seedMovie297(); step(-.5f);
            GA2T_CHECK(isFloat297(obj+0x18u,1.5f) && isFloat297(obj+0x10u,3.5f));
            GA2T_CHECK(env.preserved());
        }
#if GA2_FAMILY_IS(A)
        void setters297(Env &env,bool guest)
        {
            reset297(env); pad297(); seedMovie297();
            auto first=[&](int64_t v) {
                (void)invoke<&Common_SetMovieCommand0_C06692>(env,guest,kAddr_Common_SetMovieCommand0_C06692,gptr<void>(obj),.25f,v);
            };
            auto second=[&](uint64_t v) {
                (void)invoke<&Common_SetMovieCommand1_C06693>(env,guest,kAddr_Common_SetMovieCommand1_C06693,gptr<void>(obj),.75f,v);
            };
            put32(obj+8u,0u); first(3); second(1u);
            GA2T_CHECK(get32(obj+0xcu)==42u && isFloat297(obj+0x10u,3.f) && isFloat297(obj+0x14u,3.f));
            put32(obj+8u,1u);
            first(258);
            GA2T_CHECK(get32(obj+0xcu)==258u && isFloat297(obj+0x10u,.25f) && isFloat297(obj+0x18u,5.f));
            GA2T_CHECK(*mem(kData_SlotBytes_7fea75-4u)==255u);
            putFloat297(obj+0x18u,2.f); first(-1);
            GA2T_CHECK(get32(obj+0xcu)==0xffffffffu && isFloat297(obj+0x18u,2.f));
            second(0x100000001ull);
            GA2T_CHECK(isFloat297(obj+0x14u,.75f) && isFloat297(obj+0x18u,2.f));
            GA2T_CHECK(*mem(kData_SlotBytes_7fea75-5u)==0u);
            second(1u);
            GA2T_CHECK(isFloat297(obj+0x18u,5.f) && *mem(kData_SlotBytes_7fea75-5u)==1u);
            GA2T_CHECK(env.preserved());
        }
#endif
        void request297(Env &env,bool guest,int64_t mode,uint32_t flags,uint64_t result,bool callback)
        {
            reset297(env); seedDefaultHeap();
            const uint32_t heap=kData_Heap_t181, head=heap+0x78u;
            const uint32_t req=heapTake(0xb0u);
            GA2T_CHECK(req!=0u);
            if(!req) return;
            std::memset(mem(req),0,0xb0u);
            const uint32_t link=req+0x88u;
            put32(head,link); put32(head+4u,link); put32(heap+0x80u,1u);
            put32(link,head); put32(link+4u,head);
            put32(req,0x1234u); put32(req+0x90u,flags); put32(req+0x94u,99u);
            put32(req+0x9cu,heap); put32(req+0xa0u,callback?stubAddress(0):0u);
            put32(req+0xa4u,0x80000001u); put32(req+0xa8u,0x12345678u);
            stubs().results[0]={result,0u};
            (void)invoke<&Common_ChangeFileRequest_C00720>(env,guest,kAddr_Common_ChangeFileRequest_C00720,mode,uint64_t{0},gptr<void>(req));
            const bool blocked=(flags&8u)!=0u;
            const bool called=!blocked && mode==0 && callback;
            const bool removed=!blocked && (mode==2 || mode==3 || (called && result==2u));
            if(removed) {
                GA2T_CHECK(get32(head)==head && get32(head+4u)==head && get32(heap+0x80u)==0u);
            } else {
                GA2T_CHECK(get32(head)==link && get32(heap+0x80u)==1u);
                uint32_t want=flags;
                if(!blocked && mode==0) {
                    want &= ~1u;
                    if(called) want=result==1u ? want|4u : want&~4u;
                }
                GA2T_CHECK(get32(req+0x90u)==want);
            }
            const size_t calls=(called?1u:0u)+(removed && callback?1u:0u);
            GA2T_CHECK(stubs().seen.size()==calls);
            if(called && !stubs().seen.empty()) {
                const auto &s=stubs().seen[0];
                GA2T_CHECK(s.a0==heap && s.a1==req && s.a2==1u && s.a3==0xffffffff80000001ull);
            }
            if(removed && callback && stubs().seen.size()==calls) {
                const auto &s=stubs().seen.back();
                GA2T_CHECK(s.a0==heap && s.a1==req && s.a2==2u);
            }
            GA2T_CHECK(env.preserved());
        }
        void file297(Env &env,bool guest,bool axo,bool missing)
        {
            reset297(env);
            constexpr uint32_t path=0x00940000u, entry=0x00941000u, header=0x00942000u, rec=0x00946000u;
            constexpr uint32_t msEnabled[]={0x2b64d8u,0x2d29d8u,0x2b7fd8u,0x2e0a58u,0x2d3a58u};
            std::memcpy(mem(path),"abc",4u);
            std::memcpy(mem(entry+0x100u),"abc",4u);
            std::memset(mem(kData_NamedTables),0,8u*0x28u);
            put32(kData_FcacheEnabled_4e90e8,0u); put32(kData_PathTableBase,0u);
            put32(msEnabled[GA2_DISC],0u);
            put32(kData_NamedTables+4u,header); put32(kData_NamedTables+8u,entry);
            put32(kData_NamedTables+0x24u,1u); put32(header+4u,1u);
            put32(entry,entry+0x100u); put32(entry+8u,123u);
            put32(kData_Hook_PathLoad_t216,stubAddress(0));
            stubs().results[0]={123u};
            put32(kData_Word_TextFd_t205,0xffffffffu);
            put32(kData_Word_DeferMissing_t216,0u); put32(kData_Ptr_FileStream_t237,0u);
            put32(kData_GlobalObjectPtr,0u); put32(kData_Flag1CC,0xffffffffu); put32(kData_Flag1D0,0xffffffffu);
            put32(kData_List_FreeLoads_t216,1u); put32(kData_List_FreeLoads_t216+4u,rec);
            put32(kData_List_FreeLoads_t216+8u,rec); put32(kData_List_DoneLoads_t216,0u);
            std::memset(mem(rec),0,0xc0u); put32(rec,0x8001abcdu);
            seedHeap(kData_Obj_LoadHeap_t216,kHeapBlock,kHeapSize);
            if(missing) std::memcpy(mem(path),"abc/",5u);
            uint32_t result=0u;
            if(axo) result=static_cast<uint32_t>(invoke<&Common_LoadAxoAllocated_C00511>(env,guest,kAddr_Common_LoadAxoAllocated_C00511,gptr<const char>(path)));
            else result=static_cast<uint32_t>(invoke<&Common_LoadFileAllocated_C00402>(env,guest,kAddr_Common_LoadFileAllocated_C00402,gptr<const char>(path)));
            if(missing) GA2T_CHECK(result==0u);
            else {
                GA2T_CHECK(result!=0u && (result&63u)==0u);
                GA2T_CHECK(get32(kData_List_DoneLoads_t216)==0u && get32(rec+4u)==6u);
                GA2T_CHECK(get32(kData_List_FreeLoads_t216)==1u && get32(kData_List_FreeLoads_t216+4u)==rec);
                GA2T_CHECK(get32(rec+0xa0u)==123u);
                GA2T_CHECK(stubs().seen.size()==1u);
                if(!stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].a1==result && stubs().seen[0].a2==123u);
            }
            GA2T_CHECK(env.preserved());
        }
    }
    int runW297Common()
    {
        const int before=::ga2test::counters().failures;
        const auto previous=::ga2::abi::g_checkpointService;
        struct Restore {
            decltype(::ga2::abi::g_checkpointService) old;
            ~Restore() { ::ga2::abi::g_checkpointService=old; }
        } restore{previous};
        ::ga2::abi::g_checkpointService=+[](PS2Runtime &,R5900Context *) { return true; };
        Env env; GA2T_CHECK(env.ok);
        if(!env.ok) return ::ga2test::counters().failures-before;
        for(bool guest : {false,true}) {
            timers297(env,guest);
#if GA2_FAMILY_IS(A)
            setters297(env,guest);
#endif
            request297(env,guest,0,1u,0u,true);
            request297(env,guest,0,5u,1u,true);
            request297(env,guest,0,1u,2u,true);
            request297(env,guest,0,5u,0u,false);
            request297(env,guest,0,9u,1u,true);
            request297(env,guest,1,1u,1u,true);
            request297(env,guest,2,3u,0u,true);
            request297(env,guest,3,3u,0u,false);
            request297(env,guest,-1,1u,0u,true);
            for(bool axo : {false,true}) {
                file297(env,guest,axo,false);
                file297(env,guest,axo,true);
            }
        }
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW297Common);
}
GA2_END_DISC_NS
