// t280: synthetic task constructors, including clone exhaustion and both cost paths.
#include "ga2gen.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t131.h"
#include "w_t181_support.h"
#include "ga2/bits.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t181test;
    namespace
    {
        constexpr uint32_t kSystem=0x700000, kDesc=0x800000, kClump=0x801000, kFrames=0x802000,
            kMaterials=0x803000, kElements=0x804000, kAtomics=0x805000, kKeys=0x806000,
            kState196=0x807000, kMotion=0x808000, kObjects=0x810000, kAtoms=0x820000,
            kTable=0x809000, kRoot=0x920000, kSentinel=0x920100, kMatrix=0x930000,
            kHolder=0x931000, kOwnerList=0x931100, kSceneList=0x931200, kParams=0x932000,
            kOwner=0x933000, kVector=0x934000, kVoice=0x950000, kStatus=0x960000;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kDesc201=0x5b4, kPools201=0x5c0, kName201=0x44;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kDesc201=0x728, kPools201=0x734, kName201=0x44;
#else
        constexpr uint32_t kDesc201=0x664, kPools201=0x670, kName201=0x44;
#endif
        void seedWorld201()
        {
            seedDefaultHeap();
            // handle tables of the task base
            constexpr uint32_t kHandles = 0x00940000u, kSlots = 0x00942000u, kTags = 0x00942100u, kFree = 0x00942200u;
            std::memset(mem(kHandles), 0, 0x3000u);
            put32(kHandles + 4u, kSlots);
            put32(kHandles + 8u, kSlots + 0x10u);
            put32(kHandles + 0x14u, kTags);
            put32(kHandles + 0x18u, kTags + 0x10u);
            put32(kHandles + 0x20u, kFree);
            put32(kHandles + 0x24u, kFree);
            put32(kHandles + 0x28u, kFree + 0x10u);
            put32(kHandles + 0x2cu, kFree + 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kHandles);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            // the draw list
            put32(kData_Ptr_DrawRoot_t196, kRoot);
            put32(kRoot + 4u, kRoot + 0x40u);
            put32(kRoot + 0x40u + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
            put32(kData_Word_SlgObjCount_t196, 5u);
            // the game system and its model pools
            std::memset(mem(kSystem), 0, 0x800u);
            put32(kData_Ptr_GameSystem_t196, kSystem);
            put32(kSystem + 0x448u, 0xfeed0448u);
            put32(kData_Word_2cf7a4, 0x21u);
            put32(kData_Word_2cf78c, 0x31u);
            AxlFixedMemPool_Init(gptr<void>(kSystem + kPools201), kObjects, 4 * 0x400, 0x400);
            AxlFixedMemPool_Init(gptr<void>(kSystem + kPools201 + 0x18u), kAtoms, 4 * 0x800, 0x800);
            // one model
            put32(kDesc + 0xcu, kClump);
            put32(kDesc + 0x1cu, kMotion);
            put32(kMotion + 0x10u, 0x5f544d41u);
            put32(kMotion + 0x14u, 1u);
            put32(kClump + 4u, kFrames);
            put32(kClump + 8u, 1u);
            put32(kClump + 0x10u, kMaterials);
            put32(kClump + 0x14u, 1u);
            put32(kClump + 0x18u, kAtomics);
            put32(kClump + 0x1cu, 1u);
            put32(kClump + 0x20u, kState196);
            put32(kFrames, 1u);
            put32(kFrames + 0x1cu, 2u);
            put32(kMaterials, 0xaa01u);
            put32(kMaterials + 0x50u, kElements + 0x10u);
            put32(kMaterials + 0x54u, kElements + 0x10u);
            put32(kMaterials + 0x58u, 1u);
            put32(kElements + 0x10u, kMaterials + 0x50u);
            put32(kKeys, 1u);
            put32(kKeys + 4u, 0xaa01u);
            put32(kAtomics + 0x10u, kKeys);
            put32(kAtomics + 0x14u, kKeys + 4u);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kMatrix + 4u * i, 0x40000000u + i);
        }


        // the scene list the shot object's draw record joins
        void seedScene201()
        {
            std::memset(mem(kHolder), 0, 0x400u);
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kData_Word_C01905, kHolder);
            put32(kHolder + 4u, kOwnerList);
            put32(kOwnerList + 0x2cu, kSceneList);
            put32(kSceneList, kSceneList);
            put32(kSceneList + 4u, kSceneList);
        }


#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTaskNotify280=0x27e4a0;
        constexpr uint32_t kCosted280=0x1ada58, kVector280=0x1b68e0, kBurst280=0x198c38, kModelCost280=0x1baa20;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTaskNotify280=0x27ff60;
        constexpr uint32_t kCosted280=0x1af4f8, kVector280=0x1b8380, kBurst280=0x19a6d8, kModelCost280=0x1bc4c0;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kModelShot280=0x1d79e8, kRecorded280=0x1dd8d8, kMatrixShot280=0x1dfe78;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModelShot280=0x1df2b8, kRecorded280=0x1e52c0, kMatrixShot280=0x1e7990;
#else
        constexpr uint32_t kModelShot280=0x1d8580, kRecorded280=0x1de470, kMatrixShot280=0x1e0a10;
#endif
        void seed280()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            // C00081 invokes CTaskBase::vfn_3 through slot 3 when the burst queues itself.
            GA2T_CHECK(::ga2::g_env.runtime->registerFunction(
                kTaskNotify280,&::ga2::abi::callin<&CTaskBase_vfn_3,0u>));
            put32(kData_Vtbl_SlgObjA_t196+0x18,0);
            put32(kData_Vtbl_SlgObjA_t196+0x1c,kTaskNotify280);
#endif
            seedWorld201();
            seedScene201();
            put32(kData_Word_HeapFree_t195,0x200000);
            put32(kSystem+kDesc201,kTable);
            put32(kTable+kName201,kDesc);
            put32(kTable+4,kDesc);
            put32(kTable+0x114,kDesc);
            put32(kTable+0x118,kDesc);
            std::memset(mem(kOwner),0,0x1000);
            std::memset(mem(kParams),0,0x200);
            std::memset(mem(kVoice),0,0x1000);
            std::memset(mem(kStatus),0,0x1000);
            std::memset(mem(kVector),0,0x200);
            put32(kVector+0x180,0x12345678);
            put32(kParams+8,kMatrix);
            put32(kParams+0x58,28);
            put32(kParams+0x5c,29);
            put32(kOwner+0x280,0x3f800000);
            put32(kOwner+0x2cc,0x3f800000);
            put32(kOwner+0x2e0,0x3f800000);
            put32(kOwner+0x1dc,100);
            put32(kOwner+0x210,100);
            put32(kOwner+0x21c,100);
#if GA2_DISC_IS(ZETTAI)
            put32(0x2ccfac,kVoice); put32(0x2cca6c,kSystem);
#elif GA2_DISC_IS(MUGEN_2)
            put32(0x2ceacc,kVoice); put32(0x2ce58c,kSystem);
#elif GA2_DISC_IS(MUGEN_1)
            put32(0x2e952c,kVoice);
#elif GA2_DISC_IS(EIGOU_1)
            put32(0x2f75dc,kVoice);
#else
            put32(0x2ea5dc,kVoice);
#endif
            const auto handles=C00059(0x144c);
            Common_InitRaHandleTables_C00077(handles);
            put32(kData_Word_C00090_HandleTable_t131,handles.addr);
        }
        constexpr uint32_t kSavedF280[3]={0x80000000u,0x7fc12345u,0x3f123456u};
        void seedFloats280()
        {
            for(unsigned i=0;i<3;++i)
                ::ga2::g_env.ctx->f[20+i]=::ga2::floatFromBits(kSavedF280[i]);
        }
        void checkFloats280(unsigned count)
        {
            for(unsigned i=0;i<count;++i)
                GA2T_CHECK(::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20+i])==kSavedF280[i]);
        }
        void cases280()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            for(unsigned which=0;which<3;++which)
            {
                Fixture f;
                seed280();
                f.env.prepare();
                seedFloats280();
                f.env.ctx.vu0_vf[0]=_mm_set_ps(1.0f,0.0f,0.0f,0.0f);
                uint32_t o=0;
                if(which==0)
                {
                    // Distinguish the two owner layouts even when the rest of the fixture is zero.
                    put32(kOwner+0x780,0x3f000000u);
                    put32(kOwner+0x870,0x3f800000u);
                }
                if(which==0) o=static_cast<uint32_t>(invoke<&Game_NewModelShotTask_C03126>(f.env,true,kModelShot280,gptr<void>(kOwner),7u,gptr<void>(kParams),gptr<void>(kVector),9u,int64_t(0)));
                if(which==1) o=static_cast<uint32_t>(invoke<&Game_NewRecordedShotTask_C03158>(f.env,true,kRecorded280,gptr<void>(kOwner),7u,gptr<void>(kParams),gptr<void>(kVector),9u,int64_t(0)));
                if(which==2) o=static_cast<uint32_t>(invoke<&Game_NewRecordedMatrixShotTask_C03176>(f.env,true,kMatrixShot280,gptr<void>(kOwner),7u,gptr<void>(kParams),gptr<void>(kVector),9u,int64_t(0)));
                checkFloats280(1);
                GA2T_CHECK(o!=0 && get32(o+0x34)==0x8d);
                const uint32_t record=get32(o+(which==2?0xb8:0xbc));
                GA2T_CHECK(record!=0 && get32(record+0x28)==kOwner && get32(record+0x2c)==7);
                GA2T_CHECK(get32(o+0xb0)!=0);
                GA2T_CHECK(get32(get32(o+0x60)+0x24)==o);
                if(which==0)
                {
                    constexpr uint32_t first=GA2_DISC_IS(EIGOU_1) ? 0x3f800000u : 0x3f000000u;
                    GA2T_CHECK(get32(get32(o+0x64)+0x10)==first);
                    GA2T_CHECK(get32(o+0x70)==first);
                }
                if(which==2) GA2T_CHECK(get32(get32(o+0xb0)+0x228)==0x3f800000);
            }
#else
            for(unsigned flag=0;flag<2;++flag)
            {
                Fixture f;
                seed280();
                f.env.prepare();
                seedFloats280();
                f.env.ctx.vu0_vf[0]=_mm_set_ps(1.0f,0.0f,0.0f,0.0f);
                put32(kParams+0x28,3);
                put32(kParams+0x8c,7);
                const auto o=static_cast<uint32_t>(invoke<&Game_NewCostedShotTask_C07033>(f.env,true,kCosted280,gptr<void>(kOwner),7u,gptr<void>(kParams),gptr<void>(kVector),uint64_t(flag)));
                checkFloats280(1);
                GA2T_CHECK(get32(kOwner+0x1dc)==(flag?93u:97u));
                GA2T_CHECK(get32(o+0xe4)!=0 && get32(o+0xd8)==kOwner);
            }
            for(unsigned flag=0;flag<2;++flag)
            {
                Fixture f;
                seed280();
                f.env.prepare();
                seedFloats280();
                f.env.ctx.vu0_vf[0]=_mm_set_ps(1.0f,0.0f,0.0f,0.0f);
                put32(kParams+0x28,3); put32(kParams+0x8c,7);
                const auto o=static_cast<uint32_t>(invoke<&Game_NewVectorShotTask_C07093>(f.env,true,kVector280,gptr<void>(kOwner),7u,gptr<void>(kParams),gptr<void>(kVector),uint64_t(flag)));
                checkFloats280(1);
                GA2T_CHECK(get32(kOwner+0x1dc)==(flag?93u:97u));
                GA2T_CHECK(get32(o+0xe4)!=0 && get32(o+0x10c)==flag);
            }
            {
                Fixture f;
                seed280();
                f.env.prepare();
                seedFloats280();
                f.env.ctx.vu0_vf[0]=_mm_set_ps(1.0f,0.0f,0.0f,0.0f);
                put32(kParams+0x28,4);
                const auto o=static_cast<uint32_t>(invoke<&Game_NewModelCostTask_C07130>(f.env,true,kModelCost280,gptr<void>(kOwner),kVector,gptr<void>(kParams)));
                checkFloats280(1);
                GA2T_CHECK(get32(o+0x64)!=0 && get32(o+0x6c)==kVector);
                GA2T_CHECK(get32(kOwner+0x1dc)==96 && get32(kOwner+0x338)==1);
                GA2T_CHECK(get32(o+0xc0)==0x12345678);
            }
            for(unsigned extra=0;extra<2;++extra)
            {
                Fixture f;
                seed280();
                f.env.prepare();
                seedFloats280();
                f.env.ctx.vu0_vf[0]=_mm_set_ps(1.0f,0.0f,0.0f,0.0f);
                const auto o=static_cast<uint32_t>(invoke<&Game_NewModelBurstTask_C06996>(f.env,true,kBurst280,1.f,2.f,3.f,uint64_t(extra)));
                checkFloats280(3);
                GA2T_CHECK(get32(o+0x64)!=0 && (get32(o+0x68)!=0)==(extra!=0));
                GA2T_CHECK(get32(o+0x70)==0x3f800000 && get32(o+0x78)==0x40400000);
            }
            for(unsigned extra=0;extra<2;++extra)
            {
                Fixture f;
                seed280();
                f.env.prepare();
                seedFloats280();
                f.env.ctx.vu0_vf[0]=_mm_set_ps(1.0f,0.0f,0.0f,0.0f);
                // Exhaust the object pool: the task must be queued before any voice or update.
                put32(kSystem+kPools201+0xc,0);
                const auto o=static_cast<uint32_t>(invoke<&Game_NewModelBurstTask_C06996>(f.env,true,kBurst280,1.f,2.f,3.f,uint64_t(extra)));
                checkFloats280(3);
                GA2T_CHECK(o!=0 && get32(o+0x64)==0);
            }
#endif
        }
    }
    int runW280Create()
    {
        const int before=counters().failures;
        cases280();
        return counters().failures-before;
    }
    GA2T_REGISTER(runW280Create);
}
GA2_END_DISC_NS
