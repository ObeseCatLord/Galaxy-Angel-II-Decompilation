#include "ga2gen.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t206.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w317
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        constexpr uint32_t obj=0x00900000, sys=0x00910000, fw=0x00920000, elems=0x00921000,
            keys=0x00923000, child=0x00924000, vt=0x00925000, bgm=0x00930000,
            root=0x00940000, table=0x00941000, handles=0x00950000, owner=0x00952000,
            rows=0x00953000;
        constexpr uint32_t frameworkSlot[]={0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
        constexpr uint32_t bgmSlot[]={0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
        constexpr uint32_t rootSlot[]={0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
        constexpr uint32_t sentinel[]={0x7eb3a0,0x508ee8,0x7ed020,0x517768,0x50a368};
        void setup(Env &env)
        {
            env.prepare();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            std::memset(mem(obj),0,0x60000);
            put32(frameworkSlot[GA2_DISC],fw); put32(fw+0x24,elems);
            put32(elems+0x48,keys); put32(elems+0x50+0x48,keys);
            put32(bgmSlot[GA2_DISC],bgm); put32(rootSlot[GA2_DISC],root+0x80); put32(root+0x80,root);
            put32(kData_Ptr_GameSystem_t196,sys);
        }
        void scene(bool guest)
        {
            Env e; if (!e.ok) return; setup(e);
            auto run=[&] { invoke<&CScene_GameOver_vfn_2>(e,guest,kAddr_CScene_GameOver_vfn_2,gptr<void>(obj),0.25f); };
            run(); GA2T_CHECK(get32(obj+8)==0);
            put32(obj+0xc,root); put32(root,root);
            put32(obj+0x14,child); put32(child+8,4); put32(child+0x10,4);
            put32(obj+8,1); run(); GA2T_CHECK(get32(obj+8)==2);
            run(); GA2T_CHECK(get32(obj+8)==2);
            put32(elems,child); put32(child,vt); put16(vt+0x10,0); put32(vt+0x14,stubAddress(0));
            put32(keys+5*4,1); stubs().results[0]={1};
            run(); GA2T_CHECK(get32(obj+8)==3);
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t tail=0x7840, stop=0x7864;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t tail=0x8380, stop=0x83a4;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t tail=0xd880, stop=0xd8a4;
#else
            constexpr uint32_t tail=0xab80, stop=0xaba4;
#endif
            GA2T_CHECK(get32(bgm+stop)==0xffffffffu);
            put32(bgm+tail,0x80000000); run(); GA2T_CHECK(get32(obj+8)==4);
            put32(root+0x34,table); put16(table+0x10,0xfff8); put32(table+0x14,stubAddress(1));
            run(); GA2T_CHECK(get32(obj+8)==0 && stubs().served[1]==1);
            if (!stubs().seen.empty())
                GA2T_CHECK(stubs().seen.back().a0==root-8 && stubs().seen.back().a1==1 && stubs().seen.back().a2==0);
            GA2T_CHECK(e.preserved());
        }
        void omake(bool guest)
        {
            Env e; if (!e.ok) return; setup(e);
            put32(kData_Ptr_RaHandleTables_t186,handles);
            put32(sentinel[GA2_DISC],0x12345678);
            put32(obj+8,0x12345678); put32(obj+0xc,0x12345678);
            put32(kData_Word_FontRefs_t173,2); put32(obj+0x14,0xabcdef);
            const auto ret=invoke<&CScene_Omake_vfn_7>(e,guest,kAddr_CScene_Omake_vfn_7,gptr<void>(obj),uint64_t(0));
            GA2T_CHECK(ret==0 && get32(fw+0x1c)==0xabcdef);
            GA2T_CHECK(get32(kData_Word_FontRefs_t173)==1 && get32(obj+8)==0x12345678);
            GA2T_CHECK(e.preserved());
        }
        void menu(bool guest)
        {
            Env e; if (!e.ok) return; setup(e);
            auto run=[&] { invoke<&AdvMode_CVarMenu_vfn_2>(e,guest,kAddr_AdvMode_CVarMenu_vfn_2,gptr<void>(obj)); };
            run(); GA2T_CHECK(stubs().seen.empty());
            put32(obj+0x48,1); put32(obj+0x4c,2); put32(obj+0x58,rows); put32(obj+0x5c,rows+96);
            put32(obj+8,table); put16(table+0x28,0); put32(table+0x2c,stubAddress(1));
            put32(elems+0x50,child); put32(child,vt); put16(vt+0x30,0); put32(vt+0x34,stubAddress(0));
            put16(vt+0x10,0); put32(vt+0x14,stubAddress(0));
            put32(rows+0x20+4,0xffffffffu);
            stubs().results[0]={0,1,0,1,1};
            run();
            GA2T_CHECK(get32(obj+0x50)==1 && get32(obj+0x4c)==1 && stubs().served[1]==1);
            GA2T_CHECK(stubs().seen.size()>=6);
            if (stubs().seen.size()>=6) {
                GA2T_CHECK(stubs().seen[0].a1==0x1000 && stubs().seen[1].a1==0x4000);
                GA2T_CHECK(stubs().seen[2].a1==0x2000 && stubs().seen[3].a1==0x8000 && stubs().seen[4].a1==0x40);
            }
            GA2T_CHECK(e.preserved());
        }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void slg(bool guest)
        {
            Env e; if (!e.ok) return; setup(e);
            auto step=[&] { invoke<&Game_StepSlgModel_C06830>(e,guest,kAddr_Game_StepSlgModel_C06830,0.25f,gptr<void>(obj)); };
            put32(obj+0x3c,2); step(); GA2T_CHECK(get32(obj+0x68)==0);
            put32(obj+0x3c,0); put32(kData_Ptr_SlgModelTable_t206,table);
            put32(table+4,rows); put32(rows+4,floatBitsOf(1.f));
            put32(obj+0x70,2); step(); GA2T_CHECK(get32(obj+0x68)==floatBitsOf(0.25f));
            put32(obj+0x68,floatBitsOf(1.f)); step();
            GA2T_CHECK(get32(obj+0x6c)==1 && get32(obj+0x74)==1 && get32(obj+0x68)==floatBitsOf(0.25f));
            put32(obj+0x78,1); put32(obj+0x64,0);
            invoke<&Game_StepSlgModelCg_C07169>(e,guest,kAddr_Game_StepSlgModelCg_C07169,0.25f,gptr<void>(obj));
            GA2T_CHECK(get32(obj+0x64)==0);
            put32(obj+0x78,0); put32(obj+0x68,floatBitsOf(2.f)); put32(sys+0x7c4,owner);
            auto cg=[&] { invoke<&Game_StepSlgModelCg_C07169>(e,guest,kAddr_Game_StepSlgModelCg_C07169,0.25f,gptr<void>(obj)); };
            cg(); GA2T_CHECK(get32(obj+0x64)==floatBitsOf(0.25f));
            put32(obj+0x64,floatBitsOf(1.75f)); cg();
            GA2T_CHECK(get32(obj+0x64)==floatBitsOf(2.f) && e.preserved());
        }
#endif
    }
    int runW317Scene()
    {
        const int before=::ga2test::counters().failures;
        for (bool guest : {false,true}) w317::scene(guest);
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW317Scene);
    int runW317Omake()
    {
        const int before=::ga2test::counters().failures;
        for (bool guest : {false,true}) w317::omake(guest);
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW317Omake);
    int runW317Menu()
    {
        const int before=::ga2test::counters().failures;
        for (bool guest : {false,true}) w317::menu(guest);
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW317Menu);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    int runW317Slg()
    {
        const int before=::ga2test::counters().failures;
        for (bool guest : {false,true}) w317::slg(guest);
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW317Slg);
#endif
}
GA2_END_DISC_NS
