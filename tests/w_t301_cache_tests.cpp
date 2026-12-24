// Synthetic cache and movie command cases for t301.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t139.h"
#include "ga2/data_addr_wave_t131.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t roots301[]={0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
        constexpr uint32_t managers301[]={0x2d3d80,0x2f0380,0x2d5880,0x2fe480,0x2f1440};
        constexpr uint32_t root301=0x00900000, table301=0x00901000, sys301=0x00902000,
                           pair301=0x00903000, heapA301=0x00904000, heapB301=0x00905000,
                           value301=0x00906000, block301=0x00b00000;
        void setup301(Env &env)
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            env.prepare();
            std::memset(mem(root301),0,0x8000);
            ::t36test::seedHeap(kData_Heap_t181,block301,0x10000);
        }
        void cache301(bool guest)
        {
            Env env;
            if (!env.ok) return;
            setup301(env);
            put32(managers301[GA2_DISC],0);
            constexpr uint32_t slots[]={0x2b68d0,0x2d2dd0,0x2b83d0,0x2e0e50,0x2d3e50};
            put32(slots[GA2_DISC],0);
            put32(roots301[GA2_DISC],root301);
            put32(root301+0xc,table301);
            put32(kData_Ptr_GameSystem_t196,sys301);
            put32(sys301+0x448,2); put32(sys301+0x450,2); put32(sys301+0x4f0,2);
            put32(table301+8,0x12345678);
            put32(kData_Word_C01845_First_t139,0);
            put32(kData_Word_C01845_Second_t139,0);
#if GA2_FAMILY_IS(A)
            invoke<&Game_QueueVibrationTableEntry_C06832>(env,guest,kAddr_Game_QueueVibrationTableEntry_C06832,int64_t(0x1234));
#else
            invoke<&Game_QueuePadTableEntry_C01861>(env,guest,kAddr_Game_QueuePadTableEntry_C01861,int64_t(0x1234));
#endif
            const uint32_t manager=get32(managers301[GA2_DISC]);
            GA2T_CHECK(manager!=0 && get32(manager+8)==0);
            put32(manager+0xc,77); put32(manager+0x10,99); put32(manager+0x14,55);
#if GA2_FAMILY_IS(A)
            invoke<&Game_QueueVibrationTableEntry_C06832>(env,guest,kAddr_Game_QueueVibrationTableEntry_C06832,int64_t(0x1234));
#else
            invoke<&Game_QueuePadTableEntry_C01861>(env,guest,kAddr_Game_QueuePadTableEntry_C01861,int64_t(0x1234));
#endif
            // The initialized manager has no open pad slot; both reset commands still clear its values.
            put32(manager+8,1);
#if GA2_FAMILY_IS(A)
            invoke<&Game_QueueVibrationTableEntry_C06832>(env,guest,kAddr_Game_QueueVibrationTableEntry_C06832,int64_t(0x1234));
#else
            invoke<&Game_QueuePadTableEntry_C01861>(env,guest,kAddr_Game_QueuePadTableEntry_C01861,int64_t(0x1234));
#endif
            GA2T_CHECK(get32(managers301[GA2_DISC])==manager);
            GA2T_CHECK(get32(manager+0xc)==0 && get32(manager+0x10)==0 && get32(manager+0x14)==0);
            // A matching target clears the global after the real queue helper looks up an empty handle.
            constexpr uint32_t handles=0x00a00000, first=0x00a10000, gen=0x00a11000, node=0x00a12000;
            std::memset(mem(handles),0,0x1450);
            std::memset(mem(first),0,0x40); std::memset(mem(gen),0,0x40);
            std::memset(mem(node),0,0x40);
            put32(handles+4,first); put32(handles+8,first+32); put32(handles+0x14,gen);
            put32(kData_Word_C00090_HandleTable_t131,handles);
            put32(kData_Word_C01845_First_t139,node);
#if GA2_FAMILY_IS(A)
            invoke<&Game_QueueVibrationTableEntry_C06832>(env,guest,kAddr_Game_QueueVibrationTableEntry_C06832,int64_t(node));
#else
            invoke<&Game_QueuePadTableEntry_C01861>(env,guest,kAddr_Game_QueuePadTableEntry_C01861,int64_t(node));
#endif
            GA2T_CHECK(get32(kData_Word_C01845_First_t139)==0);
            GA2T_CHECK(env.preserved());
        }
        void cleanup301(bool guest)
        {
            Env env;
            if (!env.ok) return;
            setup301(env);
            put32(pair301,0); put32(pair301+4,0);
            invoke<&Game_ReleaseHeapPair_C03244>(env,guest,kAddr_Game_ReleaseHeapPair_C03244,gptr<void>(pair301),uint64_t(0));
            const uint32_t a=C00059(0x90).addr, b=C00059(0x90).addr;
            for (uint32_t h : {a,b}) { put32(h+0x78,h+0x78); put32(h+0x74,0); }
            put32(pair301,a); put32(pair301+4,b);
            const uint32_t used=get32(kData_Heap_t181+0x34);
            invoke<&Game_ReleaseHeapPair_C03244>(env,guest,kAddr_Game_ReleaseHeapPair_C03244,gptr<void>(pair301),uint64_t(0));
            GA2T_CHECK(get32(kData_Heap_t181+0x34)<used);
            const uint32_t allocated=C00059(8).addr;
            put32(allocated,0); put32(allocated+4,0);
            const uint32_t used2=get32(kData_Heap_t181+0x34);
            invoke<&Game_ReleaseHeapPair_C03244>(env,guest,kAddr_Game_ReleaseHeapPair_C03244,gptr<void>(allocated),uint64_t(1));
            GA2T_CHECK(get32(kData_Heap_t181+0x34)<used2);
            GA2T_CHECK(env.preserved());
        }
#if !GA2_FAMILY_IS(A)
        void movie301(bool guest)
        {
            Env env;
            if (!env.ok) return;
            setup301(env);
            put32(managers301[GA2_DISC],0);
            constexpr uint32_t slots[]={0x2b68d0,0x2d2dd0,0x2b83d0,0x2e0e50,0x2d3e50};
            put32(slots[GA2_DISC],0);
            auto run=[&](int64_t select,uint32_t ptr) {
                return invoke<&Game_SetMoviePadValue_C03849>(env,guest,kAddr_Game_SetMoviePadValue_C03849,
                    uint64_t(0x123),uint64_t(0x456),uint64_t(0x789),select,gptr<const int32_t>(ptr));
            };
            put32(value301,1250);
            GA2T_CHECK(run(0,0)==0);
            const uint32_t m=get32(managers301[GA2_DISC]);
            GA2T_CHECK(m!=0);
            put32(m+8,1); put32(m+4,0); // no open pad slot
            GA2T_CHECK(run(int64_t(0x100000000ll),value301)==0);
            GA2T_CHECK(get32(m+0x10)==floatBitsOf(1.25f) && get32(m+0xc)==255);
            GA2T_CHECK(get32(m+0x14)==0 && get32(m+0x18)==floatBitsOf(5.f));
            GA2T_CHECK(run(-1,0)==0);
            GA2T_CHECK(get32(m+0x10)==floatBitsOf(0.25f));
            GA2T_CHECK(env.preserved());
        }
#endif
    }
    int runW301Cache()
    {
        const int before=counters().failures;
        for (bool guest : {false,true}) {
            cache301(guest); cleanup301(guest);
#if !GA2_FAMILY_IS(A)
            movie301(guest);
#endif
        }
        return counters().failures-before;
    }
    GA2T_REGISTER(runW301Cache);
}
GA2_END_DISC_NS
