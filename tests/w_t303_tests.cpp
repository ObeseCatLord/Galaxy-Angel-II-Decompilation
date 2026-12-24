// Synthetic gallery, file forwarding and pad command cases.
#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t obj=0x00900000u, out=0x00901000u, table=0x00903000u,
                           path=0x00904000u, block=0x00c00000u, pad=0x00906000u, number=0x00907000u;
        constexpr uint32_t heaps[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
        constexpr uint32_t bases[]{0x2d4780u,0x2f0dd0u,0x2d6280u,0x2fef60u,0x2f1e90u};
#if !GA2_FAMILY_IS(A)
        constexpr uint32_t pads[]{0u,0x2f0380u,0u,0x2fe480u,0x2f1440u};
        constexpr uint32_t slots[]{0x2b68d0u,0x2d2dd0u,0x2b83d0u,0x2e0e50u,0x2d3e50u};
#endif
        void prep303(Env &env)
        {
            env.prepare();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
            std::memset(mem(obj),0,0x10000);
        }
        void gallery303(bool guest)
        {
            Env env;
            if (!env.ok) return;
            prep303(env);
            ::t36test::seedHeap(heaps[GA2_DISC],block,0x20000);
            auto alloc=[&] { return static_cast<uint32_t>(invoke<&C00059>(env,guest,kAddr_C00059,uint64_t(0x200))); };
            const uint32_t p=alloc();
            GA2T_CHECK(p!=0);
            if (!p) return;
            std::memset(mem(p),0,0x200);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t heapOffset=0x124u;
#else
            constexpr uint32_t heapOffset=0x110u;
#endif
            put32(p+heapOffset+0x78,p+heapOffset+0x78);
            put32(p+heapOffset+0x7c,p+heapOffset+0x78);
            const uint64_t result=invoke<&COmakeGalleryPage_vfn_1>(env,guest,kAddr_COmakeGalleryPage_vfn_1,gptr<void>(p),uint64_t(2));
            GA2T_CHECK(result==bases[GA2_DISC] && get32(p+0x10)==bases[GA2_DISC]);
            // A second allocated object exercises the deleting tail call.
            const uint32_t q=alloc();
            GA2T_CHECK(q!=0);
            if (!q) return;
            std::memset(mem(q),0,0x200);
            put32(q+heapOffset+0x78,q+heapOffset+0x78);
            put32(q+heapOffset+0x7c,q+heapOffset+0x78);
            (void)invoke<&COmakeGalleryPage_vfn_1>(env,guest,kAddr_COmakeGalleryPage_vfn_1,gptr<void>(q),uint64_t(1));
            GA2T_CHECK(env.preserved());
        }
        void load303(bool guest)
        {
            Env env;
            if (!env.ok) return;
            prep303(env);
            std::memcpy(mem(path),"dir/",5);
            put32(out,obj); put32(obj+4,0x1111); put32(obj+8,0x2222);
            auto run=[&] { invoke<&C02833>(env,guest,kAddr_C02833,gptr<gptr<void>>(out),gptr<const char>(path)); };
            run();
            GA2T_CHECK(get32(obj+4)==0x1111 && get32(obj+8)==0x2222);
            std::memcpy(mem(path),"a.bin",6);
            ::t36test::seedHeap(heaps[GA2_DISC],block,0x20000);
            std::memset(mem(kData_NamedTables),0,8*0x28);
            put32(kData_PathTableBase,0);
            put32(kData_Word_TextFd_t205,0xffffffff);
            put32(kData_Hook_PathLoad_t216,0);
            put32(kData_List_FreeLoads_t216,1); put32(kData_List_FreeLoads_t216+4,table);
            put32(kData_List_FreeLoads_t216+8,table);
            put32(kData_List_DoneLoads_t216,0); put32(kData_Obj_FileQueue_t237,0);
            put32(kData_GlobalObjectPtr,0);
            put32(kData_Flag1CC,0x80000000); put32(kData_Flag1D0,0x80000000);
            put32(kData_NamedTables+4,table+0x100); put32(kData_NamedTables+8,table+0x200);
            put32(kData_NamedTables+0xc,table+0x300); put32(kData_NamedTables+0x24,1);
            put32(table+0x104,1); put32(table+0x200,path); put32(table+0x204,0);
            put32(table+0x208,4); put32(table+0x20c,0); put32(table+0x300,0x12345678);
            run();
            const uint32_t dst=get32(obj+4);
            GA2T_CHECK(dst!=0 && dst==get32(obj+8));
            if (dst) GA2T_CHECK(get32(dst)==0x12345678);
            GA2T_CHECK(get32(kData_List_DoneLoads_t216)==0 && get32(table+4)==6);
            GA2T_CHECK(get32(kData_List_FreeLoads_t216)==1 && get32(kData_List_FreeLoads_t216+4)==table);
        }
#if !GA2_FAMILY_IS(A)
        void movie303(bool guest)
        {
            Env env;
            if (!env.ok) return;
            prep303(env);
            put32(slots[GA2_DISC],0); // no open controller
            put32(pads[GA2_DISC],pad);
            put32(pad+4,0); put32(pad+8,1);
            auto run=[&](auto fn, uint32_t address, int64_t enabled, uint32_t ptr) {
                return fn(address,enabled,ptr);
            };
            auto a=[&](uint32_t address,int64_t enabled,uint32_t ptr) {
                if (address==kAddr_C03780)
                    return invoke<&C03780>(env,guest,address,uint64_t(0),uint64_t(0),uint64_t(0),enabled,gptr<int32_t>(ptr));
                if (address==kAddr_C03848)
                    return invoke<&C03848>(env,guest,address,uint64_t(0),uint64_t(0),uint64_t(0),enabled,gptr<int32_t>(ptr));
                return invoke<&C03850>(env,guest,address,uint64_t(0),uint64_t(0),uint64_t(0),enabled,gptr<int32_t>(ptr));
            };
            put32(number,1250);
            (void)run(a,kAddr_C03780,1,number);
            GA2T_CHECK(get32(pad+0x18)==floatBitsOf(1.25f));
            put32(number,6000);
            (void)run(a,kAddr_C03780,1,number);
            GA2T_CHECK(get32(pad+0x18)==floatBitsOf(5.f));
            put32(pad+0xc,7); put32(pad+0x10,42); put32(pad+0x14,43);
            (void)run(a,kAddr_C03780,0,0);
            GA2T_CHECK(get32(pad+0xc)==0 && get32(pad+0x10)==0 && get32(pad+0x14)==0);
            put32(number,375);
            (void)run(a,kAddr_C03848,1,number);
            GA2T_CHECK(get32(pad+0xc)==0 && get32(pad+0x10)==0 && get32(pad+0x14)==floatBitsOf(0.375f));
            (void)run(a,kAddr_C03848,-1,0);
            GA2T_CHECK(get32(pad+0x14)==floatBitsOf(0.25f));
            (void)run(a,kAddr_C03850,0,0);
            GA2T_CHECK(get32(pad+0xc)==255 && get32(pad+0x10)==floatBitsOf(0.25f) && get32(pad+0x14)==floatBitsOf(0.25f));
            put32(number,1500);
            (void)run(a,kAddr_C03850,1,number);
            GA2T_CHECK(get32(pad+0x10)==floatBitsOf(1.5f) && get32(pad+0x14)==floatBitsOf(1.5f));
            GA2T_CHECK(env.preserved());
            // Start without a pad object to exercise lazy allocation and initialization.
            ::t36test::seedHeap(heaps[GA2_DISC],block,0x20000);
            put32(pads[GA2_DISC],0);
            (void)run(a,kAddr_C03780,0,0);
            const uint32_t fresh=get32(pads[GA2_DISC]);
            GA2T_CHECK(fresh!=0);
            if (fresh) GA2T_CHECK(get32(fresh+0x1c)==floatBitsOf(1.f));
        }
#endif
    }
    int runW303Functions()
    {
        const int before=counters().failures;
        for (bool guest : {false,true})
        {
            gallery303(guest); load303(guest);
#if !GA2_FAMILY_IS(A)
            movie303(guest);
#endif
        }
        return counters().failures-before;
    }
    GA2T_REGISTER(runW303Functions);
}
GA2_END_DISC_NS
