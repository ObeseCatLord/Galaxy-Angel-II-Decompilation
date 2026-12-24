// Synthetic scene, frame, heap pair and pad update cases.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
    using namespace t181test;
    using ::ga2::gptr;
    constexpr uint32_t self=0x900000u, obj=0x910000u, table=0x920000u, sys=0x930000u;
    void setup316(Env &env)
    {
        clearArena();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        env.prepare();
        seedDefaultHeap();
    }
    void pair316(bool guest)
    {
        Env e; if(!e.ok) return;
        setup316(e);
        constexpr uint32_t slots[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
        put32(slots[GA2_DISC],0);
        invoke<&C03242>(e,guest,kAddr_C03242);
        GA2T_CHECK(get32(slots[GA2_DISC])==0);
        const uint32_t pair=C00059(8).addr;
        put32(pair,0); put32(pair+4,0);
        put32(slots[GA2_DISC],pair);
        const uint32_t used=get32(kData_Heap_t181+0x34);
        invoke<&C03242>(e,guest,kAddr_C03242);
        GA2T_CHECK(get32(slots[GA2_DISC])==0 && get32(kData_Heap_t181+0x34)<used);
        GA2T_CHECK(!guest || e.preserved());
    }
    void title316case(bool guest)
    {
        Env e; if(!e.ok) return;
        setup316(e);
        constexpr uint32_t framework[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
        constexpr uint32_t release[]{0x2b68e0,0x2d2de0,0x2b83e0,0x2e0e60,0x2d3e60};
        constexpr uint32_t scene[]{0x2d3c68,0x2f0268,0x2d5768,0x2fe368,0x2f1328};
        constexpr uint32_t word[]{0x48,0x84,0x4c,0x6c,0x84};
        std::memset(mem(self),0,0x240);
        std::memset(mem(obj),0,0x200);
        put32(framework[GA2_DISC],obj);
        put32(release[GA2_DISC],table);
        put32(table+4,0);
        constexpr uint32_t textures[]{0x3c,0x78,0x40,0x60,0x78};
        const uint32_t pair=self+textures[GA2_DISC];
        put32(pair,sys); put32(pair+4,sys); put32(sys+0x18,3);
        put32(self+word[GA2_DISC],0x1234);
        invoke<&CScene_Title_vfn_7>(e,guest,kAddr_CScene_Title_vfn_7,gptr<void>(self),0ull);
        GA2T_CHECK(get32(self+4)==scene[GA2_DISC]);
        GA2T_CHECK(get32(obj+0x1c)==0x1234);
        GA2T_CHECK(get32(sys+0x18)==1);
        GA2T_CHECK(get32(pair)==0 && get32(pair+4)==0);
        GA2T_CHECK(!guest || e.preserved());
    }
#if !GA2_FAMILY_IS(A)
    void pad316(bool guest)
    {
        Env e; if(!e.ok) return;
        setup316(e);
        constexpr uint32_t mgr[]{0,0x2f0380,0,0x2fe480,0x2f1440};
        constexpr uint32_t rows[]{0,0x504124,0,0x5129a4,0x5055a4};
        constexpr uint32_t idx=GA2_DISC_IS(EIGOU_1)?0x4f0:0x450;
        std::memset(mem(self),0,0x100);
        std::memset(mem(sys),0,0x500);
        std::memset(mem(obj),0,0x100);
        put32(kData_Ptr_GameSystem_t196,sys);
        put32(mgr[GA2_DISC],obj);
        put32(rows[GA2_DISC],table+0x100);
        put32(table+0x104,table);
        put32(table+4,floatBitsOf(2.f));
        put32(self+0x70,2);
        put32(self+0x74,1);
        invoke<&C01859>(e,guest,kAddr_C01859,gptr<void>(self),0.5f);
        GA2T_CHECK(get32(self+0x74)==0 && get32(self+0x68)==floatBitsOf(0.5f));
        put32(self+0x68,floatBitsOf(2.f));
        invoke<&C01859>(e,guest,kAddr_C01859,gptr<void>(self),0.25f);
        GA2T_CHECK(get32(self+0x6c)==1 && get32(self+0x74)==1 && get32(self+0x68)==floatBitsOf(0.25f));
        put32(self+0x3c,2);
        invoke<&C01859>(e,guest,kAddr_C01859,gptr<void>(self),1.f);
        GA2T_CHECK(get32(self+0x68)==floatBitsOf(0.25f));
        (void)idx;
        GA2T_CHECK(!guest || e.preserved());
    }
#endif
    void frame316(bool guest)
    {
        Env e; if(!e.ok) return;
        setup316(e);
        constexpr uint32_t fade[]{0x2b68f4,0x2d2df4,0x2b83f4,0x2e0e74,0x2d3e74};
        constexpr uint32_t bgWord[]{0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
        constexpr uint32_t timedWord[]{0x2b68e0,0x2d2de0,0x2b83e0,0x2e0e60,0x2d3e60};
        constexpr uint32_t movieWord[]{0x2d3d80,0x2f0380,0x2d5880,0x2fe480,0x2f1440};
        constexpr uint32_t handleWord[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
        std::memset(mem(obj),0,0xe000);
        std::memset(mem(sys),0,0x2000);
        std::memset(mem(self),0,0x100);
        put32(fade[GA2_DISC],sys);
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t bgOff=0x7810;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t bgOff=0x8350;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t bgOff=0xd850;
#else
        constexpr uint32_t bgOff=0xab50;
#endif
        put32(obj+bgOff+0x30,0xffffffff);
        put32(bgWord[GA2_DISC],obj); put32(timedWord[GA2_DISC],sys+0x1000);
        put32(self,obj+0xe000); put32(obj+0xe000+0x34,table);
        put32(table+0x48,static_cast<uint16_t>(-8)); put32(table+0x4c,stubAddress(0));
        put32(kData_Ptr_2badf0_t119,sys+0x1100);
        put32(kData_Word_VoiceManager_t227,sys+0x1200);
        put32(kData_Word_VoiceReportLeft_t227,1); put32(kData_Word_VoiceReportRight_t227,2);
        put32(kData_Obj_SoundList_t222,sys+0x1400); put32(kData_Obj_SoundList_t222+4,sys+0x1400);
        put32(sys+0x1400,sys+0x1400);
        put32(kData_Word_ScreamIndex_t200,0);
        put32(kData_Ptr_ScreamSend_t200,sys+0x1500); put32(kData_Ptr_ScreamSend_t200+4,sys+0x1600);
        put32(kData_Word_ScreamFree_t200,0xff0); put32(kData_Word_ScreamFree_t200+4,0xff0);
        put32(kData_Ptr_ScreamRecords_t200,obj+0xd000); put32(kData_Ptr_ScreamRecords_t200+4,obj+0xd100);
        put32(kData_Word_ScreamHold_t200,1); put32(kData_Word_ScreamPending_t200,0);
        put32(kData_Word_ScreamQuiet_t200,1); put32(kData_Word_ScreamLoadPending_t190,0);
        put32(movieWord[GA2_DISC],0); put32(handleWord[GA2_DISC],0);
        const auto r=invoke<&CGalaxyAngel2_vfn_2>(e,guest,kAddr_CGalaxyAngel2_vfn_2,gptr<void>(self),0.25f);
        GA2T_CHECK(r==1 && stubs().seen.size()==1);
        if(!stubs().seen.empty()) {
            GA2T_CHECK(stubs().seen[0].a0==obj+0xdff8 && stubs().seen[0].a1==obj+0xe000);
            GA2T_CHECK(stubs().seen[0].f12==floatBitsOf(0.25f));
        }
        GA2T_CHECK(!guest || e.preserved());
    }
#if GA2_DISC_IS(EIGOU_1)
    void index316(bool guest)
    {
        Env e; if(!e.ok) return;
        setup316(e);
        std::memset(mem(self),0,0x100);
        std::memcpy(mem(obj),"dir/",5);
        std::memcpy(mem(0x308558),"sec%d",6);
        std::memcpy(mem(0x308560),"last",5);
        std::memcpy(mem(0x3083b8),"key",4);
        invoke<&C01115>(e,guest,kAddr_C01115,gptr<void>(self),gptr<const char>(obj));
        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(self+8)),"dir/")==0);
        GA2T_CHECK(get32(self+0x28)==0 && get32(self+0x34)==0 && get32(self+0x5c)==0);
        GA2T_CHECK(!guest || e.preserved());
    }
#endif
}
int runW316Game()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        pair316(guest); title316case(guest); frame316(guest);
#if !GA2_FAMILY_IS(A)
        pad316(guest);
#endif
#if GA2_DISC_IS(EIGOU_1)
        index316(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW316Game);
}
GA2_END_DISC_NS
