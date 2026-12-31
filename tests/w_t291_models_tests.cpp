// Synthetic t291 entry and typed calls. Objects and callback tables live in guest RAM.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t103.h"
#include "w_t181_support.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t131.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t181test;
constexpr uint32_t self=0x00900000u, other=0x00902000u, obj=0x00904000u,
    global=0x00906000u, manager=0x00908000u, table=0x00909000u,
    slot=0x0090a000u, vt=0x0090b000u, config=0x0090c000u;
void seed291(Env &e)
{
    std::memset(mem(self),0,0xe000u);
    put32(kData_Ptr_GameGlobal_t175,global);
    put32(kData_Ptr_2b6640_t106,manager);
    put32(manager+0xcu,table); put32(table,slot);
    put32(kData_Word_2b64c0_t103,0u);
    put32(global+0xea4u,config);
    put32(self,vt); put32(self+8u,vt);
    put32(vt+0x1cu,stubAddress(0)); put16(vt+0x18u,0xfffcu);
    put32(vt+0x2cu,stubAddress(1)); put16(vt+0x28u,0xfff8u);
    e.prepare(); stubs().reset();
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace rotfixture291
{
constexpr uint32_t obj=0x00940000u, matrix=0x00941000u, source=0x00942000u;
constexpr uint32_t game=0x00950000u, table=0x00951000u, desc=0x00952000u, clump=0x00953000u;
constexpr uint32_t root=0x00954000u, owner=0x00955000u, sentinel=0x00956000u;
constexpr uint32_t handles=0x00700000u, slots=0x00702000u, tags=0x00702100u, freeSlots=0x00702200u;
constexpr uint32_t models=0x00960000u, bank=0x00970000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t rootWord=0x2b6640u, bankWord=0x2ccfacu, pools=0x5c0u, tbl=0x5b4u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t rootWord=0x2d2b40u, bankWord=0x2e952cu, pools=0x670u, tbl=0x664u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t rootWord=0x2b8140u, bankWord=0x2ceaccu, pools=0x5c0u, tbl=0x5b4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t rootWord=0x2e0bc0u, bankWord=0x2f75dcu, pools=0x734u, tbl=0x728u;
#else
constexpr uint32_t rootWord=0x2d3bc0u, bankWord=0x2ea5dcu, pools=0x670u, tbl=0x664u;
#endif
void seed(Env &env)
{
    seedDefaultHeap();
    std::memset(mem(obj),0,0x3000u);
    std::memset(mem(source),0,0x1000u);
    std::memset(mem(desc),0,0x2000u);
    std::memset(mem(root),0,0x3000u);
    std::memset(mem(bank),0,0x1000u);
    std::memset(mem(game),0,0x8000u);
    std::memset(mem(models),0,0x4000u);
    std::memset(mem(handles),0,0x3000u);
    put32(handles+4u,slots); put32(handles+8u,slots+0x40u);
    put32(handles+0x14u,tags); put32(handles+0x18u,tags+0x40u);
    put32(handles+0x20u,freeSlots); put32(handles+0x24u,freeSlots);
    put32(handles+0x28u,freeSlots+0x40u); put32(handles+0x2cu,freeSlots+0x80u);
    for(uint32_t i=0;i<16u;++i) put32(freeSlots+4u*i,i);
    put32(kData_Ptr_HandleTables_t105,handles);
    put32(kData_Word_C00090_HandleTable_t131,handles);
    put32(rootWord,root); put32(root+4u,owner); put32(owner+0x2cu,sentinel);
    put32(sentinel,sentinel); put32(sentinel+4u,sentinel);
    put32(kData_GamePtr_2cca6c,game); put32(bankWord,bank);
    put32(game+tbl,table);
    for(uint32_t i=0;i<0x80u;++i) put32(table+4u*i,desc);
    put32(desc+0xcu,clump);
    put32(game+pools+0xcu,8u); put32(game+pools+0x10u,models);
    for(uint32_t i=0;i<8u;++i) put32(models+i*0x200u, i==7u?0u:models+(i+1u)*0x200u);
    for(uint32_t i=0;i<16u;++i) put32(matrix+4u*i,i%5u==0u?0x3f800000u:0u);
    env.prepare();
}
}
#endif
void cases291()
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok) return;
    for(bool guest : {false,true})
    {
#if GA2_DISC_IS(EIGOU_1)
        for(uint64_t active : {0ull,1ull})
        {
            seed291(e);
            invoke<&Game_MoveModelSlot_C01649>(e,guest,kAddr_Game_MoveModelSlot_C01649,gptr<void>(self),int32_t{2},active);
            GA2T_CHECK(get32(self+0x180u)==0u && get32(self+0x314u)==0u);
            GA2T_CHECK(e.preserved());
        }
        seed291(e);
        put32(self+0x180u,0u); put32(self+0x314u,obj);
        // Reject an empty active source without touching the occupied destination.
        invoke<&Game_MoveModelSlot_C01649>(e,guest,kAddr_Game_MoveModelSlot_C01649,gptr<void>(self),int32_t{2},uint64_t{0});
        GA2T_CHECK(get32(self+0x314u)==obj);
#elif GA2_FAMILY_IS(A)
        seed291(e);
        put32(self+4u+0x170u+8u,obj);
        invoke<&Game_MoveModelSlot_C06805>(e,guest,kAddr_Game_MoveModelSlot_C06805,gptr<void>(self),int32_t{2},uint64_t{0});
        GA2T_CHECK(get32(self+4u+0x2b0u+8u)==obj && get32(self+4u+0x170u+8u)==0u && get32(obj+0x178u)==0u);
        GA2T_CHECK(e.preserved());
        invoke<&Game_MoveModelSlot_C06805>(e,guest,kAddr_Game_MoveModelSlot_C06805,gptr<void>(self),int32_t{2},uint64_t{0});
        GA2T_CHECK(get32(self+4u+0x2b0u+8u)==obj);
#else
        seed291(e);
        put32(self+0x178u+8u,obj);
        invoke<&Game_MoveModelSlot_C07291>(e,guest,kAddr_Game_MoveModelSlot_C07291,gptr<void>(self),int32_t{2},uint64_t{0});
        GA2T_CHECK(get32(self+0x2bcu+8u)==obj && get32(self+0x178u+8u)==0u && get32(obj+0x180u)==0u);
        GA2T_CHECK(e.preserved());
        invoke<&Game_MoveModelSlot_C07291>(e,guest,kAddr_Game_MoveModelSlot_C07291,gptr<void>(self),int32_t{2},uint64_t{0});
        GA2T_CHECK(get32(self+0x2bcu+8u)==obj);
#endif
        for(uint64_t mode : {1ull,2ull,5ull,6ull,7ull,0x100000000ull})
        {
            seed291(e);
            put32(slot+0x150u,9u);
            invoke<&Game_DispatchModelState_C02562>(e,guest,kAddr_Game_DispatchModelState_C02562,gptr<void>(self),gptr<void>(other),mode);
            GA2T_CHECK(get32(slot+0x150u)==(mode==1u ? 0u : 9u));
            invoke<&Game_DispatchModelUpdate_C02698>(e,guest,kAddr_Game_DispatchModelUpdate_C02698,gptr<void>(self),gptr<void>(other),mode);
            GA2T_CHECK(get32(self+0x20u)==0u && stubs().seen.empty());
        }
        for(uint64_t mode : {0ull,3ull})
        {
            seed291(e);
#if GA2_FAMILY_IS(A)
            constexpr uint32_t sel=0xa4u;
#else
            constexpr uint32_t sel=0x194u;
#endif
            put32(other+sel,0u); put32(other+0x54u,3u);
            put32(slot+0x150u,9u);
            invoke<&Game_DispatchModelState_C02562>(e,guest,kAddr_Game_DispatchModelState_C02562,gptr<void>(self),gptr<void>(other),mode);
            GA2T_CHECK(get32(slot+0x150u)==0u);
            invoke<&Game_DispatchModelUpdate_C02698>(e,guest,kAddr_Game_DispatchModelUpdate_C02698,gptr<void>(self),gptr<void>(other),mode);
            GA2T_CHECK(stubs().seen.empty() && e.preserved());
            // A matching object exercises state setup and the signed virtual adjustment.
            put32(global+0x174u+3u*4u,obj); put32(obj+0x16cu,3u);
#if !GA2_FAMILY_IS(A)
            put32(global+0x178u+3u*4u,obj);
#endif
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t current=0x5c4u, index=0x4f0u;
#elif GA2_FAMILY_IS(A)
            constexpr uint32_t current=0x514u, index=0x448u;
#else
            constexpr uint32_t current=0x524u, index=0x450u;
#endif
            put32(global+current,other+0x1000u); put32(global+index,0u);
            invoke<&Game_DispatchModelState_C02562>(e,guest,kAddr_Game_DispatchModelState_C02562,
                gptr<void>(self),gptr<void>(other),mode);
            GA2T_CHECK(get32(self+0x20u)==obj && get32(self+0x24u)==1u && get32(slot+0x150u)==2u);
            invoke<&Game_DispatchModelUpdate_C02698>(e,guest,kAddr_Game_DispatchModelUpdate_C02698,gptr<void>(self),gptr<void>(other),mode);
            GA2T_CHECK(get32(other+0x1028u)==obj && get32(other+0x1024u)==1u);
            GA2T_CHECK(stubs().seen.size()==1u);
            if(!stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].stub==0u && stubs().seen[0].a0==sx(self-4u) && stubs().seen[0].f12==0u);
        }
        {
            seed291(e);
#if GA2_FAMILY_IS(A)
            constexpr uint32_t selected=0xa4u, current=0x514u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t selected=0x194u, current=0x5c4u;
#else
            constexpr uint32_t selected=0x194u, current=0x524u;
#endif
            invoke<&Game_DispatchModelState_C02562>(e,guest,kAddr_Game_DispatchModelState_C02562,
                gptr<void>(self),gptr<void>(other),uint64_t{4});
            GA2T_CHECK(get32(other+selected)==0xffffffffu && get32(self+selected)==0u);
            put32(global+current,slot); put32(slot+0x28u,obj);
            invoke<&Game_DispatchModelUpdate_C02698>(e,guest,kAddr_Game_DispatchModelUpdate_C02698,
                gptr<void>(self),gptr<void>(other),uint64_t{4});
            GA2T_CHECK(get32(other+selected)==0xffffffffu && get32(self+selected)==0u && e.preserved());
        }
        for(uint64_t mode : {0ull,3ull,1ull,2ull,6ull,7ull})
        {
            seed291(e);
#if GA2_FAMILY_IS(A)
            put32(other+0xa4u,0xffffffffu);
#else
            put32(other+0x194u,0xffffffffu);
#endif
            invoke<&Game_DispatchRaState_C03947>(e,guest,kAddr_Game_DispatchRaState_C03947,gptr<void>(self),gptr<void>(other),mode);
            GA2T_CHECK(get32(self+0x68u)==0u && stubs().seen.empty() && e.preserved());
        }
        for(uint64_t mode : {0ull,3ull,5ull})
        {
            seed291(e);
            constexpr uint32_t handles=0x0090d000u, slots=0x0090e000u, tags=0x0090e100u;
            std::memset(mem(handles),0,0x200u);
            std::memset(mem(slots),0,0x200u);
            put32(kData_Word_2b64c0_t103,handles);
            put32(handles+4u,slots); put32(handles+8u,slots+12u); put32(handles+0x14u,tags);
            put32(slots+4u,slot); put32(slots+8u,obj);
            put32(self+0x24u,1u); put32(self+0x28u,1u); put32(self+0x68u,1u);
            put32(slot+0x74u,3u); put32(slot+0x30u,2u);
#if GA2_FAMILY_IS(A)
            put32(other+0xa4u,0u);
#else
            put32(other+0x194u,0u);
#endif
            put32(other+0x54u,3u);
            invoke<&Game_DispatchRaState_C03947>(e,guest,kAddr_Game_DispatchRaState_C03947,
                gptr<void>(self),gptr<void>(other),mode);
            if(mode==5u) {
                GA2T_CHECK(get32(slot+0x78u)==1u && get32(obj+0x88u)==0u);
            } else {
                GA2T_CHECK(get32(slot+0x88u)==2u && get32(obj+0x88u)==0u && get32(slot+0x124u)==1u);
            }
            GA2T_CHECK(e.preserved());
        }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        {
            rotfixture291::seed(e);
            put32(rotfixture291::source+4u,9000u); put32(rotfixture291::source+0x24u,0x3f800000u);
            put32(rotfixture291::source+0x2cu,2u);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t matrixOff=0x870u, rowOff=0xb64u, timeOff=0x21cu, rateOff=0x2e0u;
#else
            constexpr uint32_t matrixOff=0x780u, rowOff=0xa64u, timeOff=0x210u, rateOff=0x2ccu;
#endif
            for(uint32_t i=0;i<16u;++i) put32(rotfixture291::obj+matrixOff+4u*i,i%5u==0u?0x3f800000u:0u);
            put32(rotfixture291::obj+rowOff,rotfixture291::matrix); put32(rotfixture291::obj+timeOff,10u); put32(rotfixture291::obj+rateOff,0x3f800000u);
            invoke<&Game_CreateRotatedParamTask_C02248>(e,guest,kAddr_Game_CreateRotatedParamTask_C02248,
                gptr<void>(rotfixture291::source),gptr<void>(rotfixture291::obj));
            GA2T_CHECK(get32(rotfixture291::obj+timeOff)==8u && e.preserved());
        }
#endif
#if GA2_DISC_IS(EIGOU_1)
        seed291(e);
        put32(self+0x354u,7u); put32(self+0x35cu,8u); put32(self+0x720u,9u);
        invoke<&Game_StepModelCollision_C02114>(e,guest,kAddr_Game_StepModelCollision_C02114,gptr<void>(self),0.25f);
        GA2T_CHECK(get32(self+0x360u)==self && get32(self+0x354u)==0u && get32(self+0x35cu)==0u && get32(self+0x720u)==0u);
        GA2T_CHECK(e.preserved());
        seed291(e);
        put32(self+0x360u,obj); put32(self+0x398u,0u);
        put32(obj+0x184u,1u); put32(obj+0x3ecu,1u); put32(obj+0x208u,1u);
        put32(self+0x224u,1u);
        invoke<&Game_StepModelCollision_C02114>(e,guest,kAddr_Game_StepModelCollision_C02114,gptr<void>(self),0.5f);
        GA2T_CHECK(get32(self+0x354u)==2u && stubs().seen.empty() && e.preserved());
        seed291(e);
        put32(self+0x360u,obj); put32(self+0x398u,1u); put32(self+0x224u,1u);
        put32(obj+0x184u,1u); put32(obj+0x3ecu,1u); put32(obj+0x208u,1u);
        put32(obj+0x16cu,0x14u);
        invoke<&Game_StepModelCollision_C02114>(e,guest,kAddr_Game_StepModelCollision_C02114,gptr<void>(self),0.75f);
        GA2T_CHECK(stubs().seen.size()==1u && e.preserved());
        if(!stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].stub==1u && stubs().seen[0].a0==sx(self-8u) && stubs().seen[0].f12==floatBitsOf(0.75f));
#endif
    }
}
}
int runW291Models()
{
    const int before=counters().failures;
    const ::ga2::Env saved=::ga2::g_env;
    cases291(); ::ga2::g_env=saved;
    return counters().failures-before;
}
GA2T_REGISTER(runW291Models);
}
GA2_END_DISC_NS
