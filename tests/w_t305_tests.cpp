// t305: bank publication, frame service and flyer dispatch.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t237.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        constexpr uint32_t obj=0x900000, child=0x901000, target=0x902000,
                           model=0x903000, table=0x904000, clockword=0x905000, heapblock=0xb00000;
        constexpr uint32_t heaps[]{0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
        constexpr uint32_t slots[]{0x2b694c,0x2d2e4c,0x2b844c,0x2e0ecc,0x2d3ecc};
        constexpr uint32_t rows[]{0x2cd0c0,0x2e9648,0x2cebe0,0x2f76f8,0x2ea6f8};
        void init305(Env &env)
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            env.prepare();
            env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
            std::memset(mem(obj),0,0x6000);
        }
        void bank305(bool guest)
        {
            Env env; if(!env.ok) return;
            init305(env);
            ::t36test::seedHeap(heaps[GA2_DISC],heapblock,0x20000);
            put32(slots[GA2_DISC],0);
            (void)invoke<&C00801>(env,guest,kAddr_C00801,uint64_t(2));
            const uint32_t bank=get32(slots[GA2_DISC]);
            GA2T_CHECK(bank!=0);
            if(bank)
            {
                const uint32_t begin=get32(bank+4);
                GA2T_CHECK(begin!=0 && get32(bank+8)==begin+0x238);
                if(begin) for(unsigned i=0;i<2;++i)
                {
                    GA2T_CHECK(get32(begin+i*0x11c)==0);
                    GA2T_CHECK(get32(begin+i*0x11c+0xf0u)==2u);
                    GA2T_CHECK(get32(begin+i*0x11c+0xf8u)==((slots[GA2_DISC]+0x8000u)&0xffff0000u));
                    GA2T_CHECK(get32(begin+i*0x11c+0x10)==0xffffffffu);
                }
            }
            (void)invoke<&C00801>(env,guest,kAddr_C00801,uint64_t(0));
            GA2T_CHECK(get32(slots[GA2_DISC])!=0);
            GA2T_CHECK(env.preserved());
        }
        void frame305(bool guest)
        {
            Env env; if(!env.ok) return;
            init305(env);
            put32(kData_StateBlock_7f8d20+0x94,0);
            const uint32_t timer=kData_StateBlock_7f8d20+0x98;
            put32(timer+4,clockword); put32(timer+0x18,0xffffffffu);
            put32(clockword,0xfedcba98u);
            put32(kData_State_AxlMs_t201+0x1d4,3);
            put32(kData_Word_SoundLockOwner_t165,0xffffffffu);
            put32(kData_V2cdc18_C04239_t160,1);
            put32(kData_Word_RpcPending_t159,0);
            std::memset(mem(kData_SlotFlags_7fea00),0,0x1a0);
            put32(kData_Ptr_FileStream_t237,0);
            put32(obj+4,child); put32(child+0x14,table);
            put16(table+0x10,0xfff8); put32(table+0x14,stubAddress(0));
            const float scale=0.5f;
            put32(obj+8,floatBitsOf(scale));
            for(uint32_t n : {0u,7u,0xffffffffu})
            {
                put32(obj+0x18,n); put32(obj+0x1c,0xffffffffu);
                const auto before=stubs().seen.size();
                const uint64_t ret=invoke<&C00303>(env,guest,kAddr_C00303,gptr<void>(obj));
                GA2T_CHECK(ret==1 && get64(obj+0x10)==0xfedcba98ull);
                GA2T_CHECK(stubs().seen.size()==before+1);
                if(stubs().seen.size()>before)
                {
                    const auto &seen=stubs().seen.back();
                    const float value=(n&0x80000000u) ? float((n>>1)|(n&1))*2.f : float(n);
                    GA2T_CHECK(uint32_t(seen.a0)==child-8);
                    GA2T_CHECK(seen.f12==floatBitsOf(value*scale));
                }
            }
            put32(obj+0x18,100); put32(obj+0x1c,3);
            const auto before=stubs().seen.size();
            (void)invoke<&C00303>(env,guest,kAddr_C00303,gptr<void>(obj));
            if(stubs().seen.size()>before) GA2T_CHECK(stubs().seen.back().f12==floatBitsOf(1.5f));
            GA2T_CHECK(env.preserved());
        }
        void flyer305(bool guest)
        {
            Env env; if(!env.ok) return;
            init305(env);
            const uint32_t row=rows[GA2_DISC];
            auto run=[&] { (void)invoke<&COCTrickFlyer_vfn_2>(env,guest,kAddr_COCTrickFlyer_vfn_2,gptr<void>(obj),0.25f); };
            put32(obj+0x48,3); run();
            GA2T_CHECK(stubs().seen.empty());
            put32(obj+0x48,1); put32(obj+0x54,target); run();
            GA2T_CHECK(stubs().seen.empty());
            put32(target+0x160,1);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            put32(target+0x364,1); put32(target+0x1d0,1);
#else
#if GA2_DISC_IS(EIGOU_1)
            put32(target+0x3ec,1); put32(target+0x208,1);
#else
            put32(target+0x3bc,1); put32(target+0x204,1);
#endif
#endif
            put16(row+8,0); put16(row+10,0xffff); put32(row+12,stubAddress(0));
            run();
            GA2T_CHECK(stubs().seen.size()==1);
            if(!stubs().seen.empty())
            {
                GA2T_CHECK(uint32_t(stubs().seen.back().a0)==obj);
                GA2T_CHECK(stubs().seen.back().f12==floatBitsOf(0.25f));
            }
            GA2T_CHECK(env.preserved());
            // Virtual entry: member offset and the entry's signed adjustment are independent.
            put16(row+8,0x20); put16(row+10,1); put16(row+12,0x100);
            put32(obj+0x100,table); put64(table,(uint64_t(stubAddress(1))<<32)|0x10);
            run();
            GA2T_CHECK(stubs().seen.size()==2);
            if(stubs().seen.size()>=2) GA2T_CHECK(uint32_t(stubs().seen.back().a0)==obj+0x30);
            GA2T_CHECK(env.preserved());
            // State two also executes normalization and model update.
            put32(obj+0x48,2);
            put16(row+16,0); put16(row+18,0xffff); put32(row+20,stubAddress(0));
            put32(obj+0x58,model);
            put32(model+0x24,table+0x100); put32(model+0x44,table+0x100);
            put32(table+0x100,0);
            for(unsigned i=0;i<3;++i)
            {
                put32(obj+0x70+0x10*i,floatBitsOf(3.f));
                put32(obj+0x74+0x10*i,floatBitsOf(4.f));
                put32(obj+0x78+0x10*i,0);
                put32(obj+0x7c+0x10*i,floatBitsOf(9.f));
            }
            run();
            GA2T_CHECK(get32(obj+0x70)==floatBitsOf(0.6f));
            GA2T_CHECK(get32(obj+0x7c)==0 && get32(obj+0x8c)==0 && get32(obj+0x9c)==0);
            GA2T_CHECK(get32(model+0x90)==get32(obj+0x70));
            GA2T_CHECK(env.preserved());
        }
    }
    int runW305()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest : {false,true}) { bank305(guest); frame305(guest); flyer305(guest); }
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW305);
}
GA2_END_DISC_NS
