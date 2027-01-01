// Synthetic guest and typed cases for the offset shot and unit operations.
#include "ga2gen.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t167.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t obj=0x940000u, target=0x941000u, link=0x942000u, vt=0x943000u,
    matrix=0x944000u, game=0x950000u, table=0x951000u, desc=0x952000u,
    clump=0x953000u, frames=0x954000u, record=0x955000u, entries=0x956000u,
    root=0x957000u, owner=0x958000u, sentinel=0x959000u, bank=0x95a000u,
    handles=0x700000u, slots=0x702000u, tags=0x702100u, freeSlots=0x702200u,
    models=0x960000u, atoms=0x970000u, shot=0x980000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t rootWord=0x2b6640u, bankWord=0x2ccfacu, gameWord=0x2cca6cu, pools=0x5c0u, tbl=0x5b4u, limit=0x2cd914u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t rootWord=0x2d2b40u, bankWord=0x2e952cu, gameWord=0x2e8fbcu, pools=0x670u, tbl=0x664u, limit=0x2e9f14u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t rootWord=0x2b8140u, bankWord=0x2ceaccu, gameWord=0x2ce58cu, pools=0x5c0u, tbl=0x5b4u, limit=0x2cf434u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t rootWord=0x2e0bc0u, bankWord=0x2f75dcu, gameWord=0x2f7070u, pools=0x734u, tbl=0x728u, limit=0x2f8004u;
#else
constexpr uint32_t rootWord=0x2d3bc0u, bankWord=0x2ea5dcu, gameWord=0x2ea06cu, pools=0x670u, tbl=0x664u, limit=0x2eafc4u;
#endif
void seed(Env &env)
{
    stubs().reset();
    seedDefaultHeap();
    std::memset(mem(obj),0,0x6000u);
    std::memset(mem(game),0,0x1000u);
    std::memset(mem(desc),0,0x8000u);
    std::memset(mem(root),0,0x4000u);
    std::memset(mem(bank),0,0x1000u);
    std::memset(mem(handles),0,0x3000u);
    std::memset(mem(shot),0,0x1000u);
    put32(handles+4,slots); put32(handles+8,slots+0x40);
    put32(handles+0x14,tags); put32(handles+0x18,tags+0x40);
    put32(handles+0x20,freeSlots); put32(handles+0x24,freeSlots);
    put32(handles+0x28,freeSlots+0x40); put32(handles+0x2c,freeSlots+0x80);
    for(unsigned i=0;i<16;++i) put32(freeSlots+4*i,i);
    put32(kData_Ptr_HandleTables_t105,handles);
    put32(kData_Word_C00090_HandleTable_t131,handles);
    put32(rootWord,root); put32(root+4,owner); put32(owner+0x2c,sentinel);
    put32(sentinel,sentinel); put32(sentinel+4,sentinel);
    put32(gameWord,game); put32(bankWord,bank); put32(game+tbl,table);
    for(unsigned i=0;i<128;++i) put32(table+4*i,desc);
    put32(desc+0xc,clump);
    put32(game+pools+0xc,8); put32(game+pools+0x10,models);
    for(unsigned i=0;i<8;++i) put32(models+i*0x400,i==7?0:models+(i+1)*0x400);
    for(unsigned i=0;i<16;++i) put32(matrix+4*i,i%5==0?0x3f800000u:0u);
    env.prepare();
    ::ga2::g_env.ctx=&env.ctx;
}
// The model and draw pools used by the constructors reached after the timer.
void seedModels(Env &env)
{
    seed(env);
    constexpr uint32_t motion=0x990000u, materials=0x991000u, elements=0x992000u,
        keys=0x993000u, state=0x994000u;
    std::memset(mem(models),0,0x14000u);
    std::memset(mem(motion),0,0x5000u);
    AxlFixedMemPool_Init(gptr<void>(game+pools),models,0x1000,0x400);
    AxlFixedMemPool_Init(gptr<void>(game+pools+0x18u),atoms,0x2000,0x800);
    put32(desc+0x1c,motion);
    put32(motion+0x10,0x5f544d41); put32(motion+0x14,1);
    put32(clump+4,frames); put32(clump+8,1);
    put32(clump+0x10,materials); put32(clump+0x14,1);
    put32(clump+0x18,atoms+0x4000); put32(clump+0x1c,1); put32(clump+0x20,state);
    put32(frames,1); put32(frames+0x1c,2);
    put32(materials,0xaa01); put32(materials+0x50,elements+0x10);
    put32(materials+0x54,elements+0x10); put32(materials+0x58,1);
    put32(elements+0x10,materials+0x50); put32(keys,1); put32(keys+4,0xaa01);
    put32(atoms+0x4010,keys); put32(atoms+0x4014,keys+4);
    put32(kData_Word_HeapFree_t195,0x200000);
    put32(kData_Word_C01905,root);
    put32(kData_Word_NoSlotHandle_t175,0x0badc0de);
#if GA2_FAMILY_IS(A)
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t notify=0x27e4a0u;
#else
    constexpr uint32_t notify=0x27ff60u;
#endif
    GA2T_CHECK(::ga2::g_env.runtime->registerFunction(notify,&::ga2::abi::callin<&CTaskBase_vfn_3,0u>));
    put32(kData_Vtbl_SlgObjA_t196+0x18,0);
    put32(kData_Vtbl_SlgObjA_t196+0x1c,notify);
#endif
}
void cases292()
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    for(bool guest : {false,true})
    {
        seed(env);
        auto request=[&](float dt,uint32_t value) {
            invoke<&Game_RequestOffsetState_C02031>(env,guest,kAddr_Game_RequestOffsetState_C02031,dt,gptr<void>(obj),value);
            GA2T_CHECK(!guest || env.preserved());
        };
        put32(obj+0x48,0); request(2.f,7);
        GA2T_CHECK(get32(obj+0x64)==0);
        for(uint32_t state : {1u,2u})
        {
            put32(obj+0x48,state); put32(obj+0x50,1);
            request(2.f,7);
            GA2T_CHECK(get32(obj+0x48)==4 && get32(obj+0x64)==7 && get32(obj+0xfc)==0x40000000u);
        }
        seed(env);
        put32(obj+0x48,1); put32(obj+0x50,0); put32(obj+0x5c,shot);
        request(1.f,9);
        GA2T_CHECK(get32(obj+0x48)==5 && get32(obj+0x64)==9);

        seed(env);
        put32(obj+0xfc,0x40800000u);
        invoke<&Game_StartOffsetShot_C02017>(env,guest,kAddr_Game_StartOffsetShot_C02017,1.f,gptr<void>(obj));
        GA2T_CHECK(get32(obj+0xfc)==0x40400000u);
        GA2T_CHECK(!guest || env.preserved());

        // Expiration initializes the frame, creates the two effects and charges the owner.
        seedModels(env);
        constexpr uint32_t userClump=0x995000u, userFrame=0x996000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t modelOffset=0x764u, debit=0x21cu, cost=0x2f7624u, total=0x2f7758u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t modelOffset=0x684u, debit=0x210u, cost=0x2e9574u, total=0x2e96a8u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t modelOffset=0x684u, debit=0x210u, cost=0x2ea624u, total=0x2ea758u;
#elif GA2_DISC_IS(ZETTAI)
        constexpr uint32_t modelOffset=0x624u, debit=0x1dcu, cost=0x2ccfecu, total=0x2cd120u;
#else
        constexpr uint32_t modelOffset=0x624u, debit=0x1dcu, cost=0x2ceb0cu, total=0x2cec40u;
#endif
        std::memset(mem(userClump),0,0x2000);
        put32(obj+0x54,target); put32(target+modelOffset,link);
        put32(link,vt); put16(vt+0xa8,0); put32(vt+0xac,stubAddress(0));
        put32(userClump+4,userFrame); put32(userClump+8,1);
        put32(userFrame+4,77); put32(kData_UserFrameId_t167,77);
        for(unsigned i=0;i<16;++i) put32(userFrame+0x70+4*i,i%5==0?0x3f800000u:0u);
        put32(userFrame+0xa0,floatBitsOf(14.0f));
        stubs().results[0].push_back(userClump);
        put32(obj+0x58,shot); put32(obj+0x5c,shot);
        put32(target+debit,100); put32(cost,7); put32(total,20);
        invoke<&Game_StartOffsetShot_C02017>(env,guest,kAddr_Game_StartOffsetShot_C02017,1.f,gptr<void>(obj));
        GA2T_CHECK(stubs().served[0]==1 && stubs().seen[0].a0==link);
        GA2T_CHECK(get32(obj+0x48)==5 && get32(shot+0xd0)==1);
        GA2T_CHECK(get32(obj+0xa0)==floatBitsOf(14.0f));
        for(unsigned i=0;i<16;i+=4)
        {
            GA2T_CHECK(get32(obj+0xb0+i)==get32(userFrame+0xa0+i));
            GA2T_CHECK(get32(obj+0xc0+i)==get32(obj+0x90+i));
        }
        GA2T_CHECK(get32(target+debit)==93 && get32(total)==27 && (!guest || env.preserved()));

        seed(env);
        put32(obj+0x68,0x3f800000u);
        invoke<&Game_StepRandomBurst_C02424>(env,guest,kAddr_Game_StepRandomBurst_C02424,0.5f,gptr<void>(obj));
        GA2T_CHECK(get32(obj+0x68)==0x3fc00000u && (!guest || env.preserved()));

        seed(env);
        put32(game+pools+0xc,0); put32(game+pools+0x24,0);
        put32(obj+0x60,link); put32(link,vt); put16(vt+0x78,0x10);
        put32(vt+0x7c,stubAddress(0)); put32(link+0x30,0x40000000u);
        for(unsigned i=0;i<3;++i) stubs().results[0].push_back(link);
        // Zero random draws select the low edge of a burst centered at (2,0,0).
        put32(kData_RandomIndex,0);
        for(unsigned i=1;i<=3;++i) put32(kData_RandomState+4*i,0);
        put32(obj+0x68,0x40000000u);
        invoke<&Game_StepRandomBurst_C02424>(env,guest,kAddr_Game_StepRandomBurst_C02424,0.5f,gptr<void>(obj));
        GA2T_CHECK(stubs().served[0]==3 && stubs().seen[0].a0==link+0x10);
        GA2T_CHECK(get32(kStack-0x50)==floatBitsOf(1.5f) &&
                   get32(kStack-0x4c)==floatBitsOf(-0.5f) &&
                   get32(kStack-0x48)==floatBitsOf(-0.5f));
        GA2T_CHECK(get32(obj+0x68)!=0x40000000u && (!guest || env.preserved()));

        seed(env);
        for(unsigned i=0;i<16;++i) put32(obj+0x60+4*i,i%5==0?0x3f800000u:0u);
        put32(limit,0x42c80000u);
        invoke<&Game_UpdateTurningModel_C03044>(env,guest,kAddr_Game_UpdateTurningModel_C03044,0.f,gptr<void>(obj));
        GA2T_CHECK(get32(obj+0xac)==0 && (!guest || env.preserved()));
        put32(obj+0x48,target); put32(obj+0x50,link);
#if GA2_FAMILY_IS(A)
        constexpr uint32_t valid=0x364u, hp=0x1d0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t valid=0x3ecu, hp=0x208u;
#else
        constexpr uint32_t valid=0x3bcu, hp=0x204u;
#endif
        put32(target+valid,1); put32(target+hp,10);
        put32(obj+0xacu,floatBitsOf(0.5f));
        put32(obj+0xc0u,floatBitsOf(2.0f));
        put32(link+0xa0,0x41200000u); put32(link+0xac,0x3f800000u);
        invoke<&Game_UpdateTurningModel_C03044>(env,guest,kAddr_Game_UpdateTurningModel_C03044,0.25f,gptr<void>(obj));
        GA2T_CHECK(get32(obj+0xac)==floatBitsOf(0.75f) && (!guest || env.preserved()));
        const float posX=floatOf(get32(obj+0x90));
        GA2T_CHECK(posX>2.05999f && posX<2.06001f);
#if GA2_FAMILY_IS(A)
        seed(env);
        put32(obj+0x48,1); put32(obj+0x54,target); put32(obj+0x58,shot);
        put32(target+0x364,1); put32(target+0x1d0,10);
        invoke<&Game_FinishOffsetShot_C06873>(env,guest,kAddr_Game_FinishOffsetShot_C06873,gptr<void>(obj));
        GA2T_CHECK(get32(obj+0x48)==1);
        put32(target+0x1d0,0);
        invoke<&Game_FinishOffsetShot_C06873>(env,guest,kAddr_Game_FinishOffsetShot_C06873,gptr<void>(obj));
        GA2T_CHECK(get32(obj+0x48)==3 && get32(shot+0xd0)==0 && (!guest || env.preserved()));
#else
        seed(env);
        put32(obj+0x0c,0x3f800000u);
        const uint32_t pair=static_cast<uint32_t>(invoke<&Game_CreateIndexedPair_C03068>(
            env,guest,kAddr_Game_CreateIndexedPair_C03068,gptr<void>(obj),uint64_t{target},gptr<void>(matrix)));
        GA2T_CHECK(pair!=0);
        if(pair) GA2T_CHECK(get32(pair+0x80)==target && get32(pair+0x88)==matrix);
        GA2T_CHECK(!guest || env.preserved());
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        seed(env);
        put32(obj,link); put32(link+8,vt); put32(game+0x178+0x46*4,target);
        auto dispatch=[&](unsigned mode) {
            *static_cast<uint8_t *>(mem(vt+2))=static_cast<uint8_t>(mode);
            return invoke<&Game_DispatchUnitOperation_C07302>(
                env,guest,kAddr_Game_DispatchUnitOperation_C07302,gptr<void>(obj),gptr<void>(shot));
        };
        GA2T_CHECK(dispatch(3)==0 && get32(target+0x338)==1);
        GA2T_CHECK(dispatch(2)==0 && get32(target+0x338)==0);
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t handleWord=0x2d29c0u, emptyWord=0x5092e8u;
#else
        constexpr uint32_t handleWord=0x2d3a40u, emptyWord=0x50a768u;
#endif
        // Zero handles do not resolve; both slots still receive the empty value.
        put32(handleWord,handles); put32(emptyWord,0x1234);
        put32(shot+0xb0,0); put32(shot+0xb4,0);
        GA2T_CHECK(dispatch(4)==0 && get32(shot+0xb0)==0x1234 && get32(shot+0xb4)==0x1234);
        put32(game+0x178+0x46*4,0);
        GA2T_CHECK(dispatch(3)==0 && dispatch(255)==0 && (!guest || env.preserved()));
#endif
#if GA2_DISC_IS(EIGOU_1)
        seed(env);
        // A valid current record and clump with user frame 300.
        put32(obj+0x76c,record); put32(record+0x44,entries); put32(record+0x24,entries+4);
        put32(entries,0); put32(entries+4,desc); put32(desc,0); put32(desc+4,clump);
        put32(clump+4,frames); put32(clump+8,1); put32(frames+4,300);
        put32(gameWord,game); put32(game+0xea4,owner);
        invoke<&CUnitFriend_vfn_8>(env,guest,kAddr_CUnitFriend_vfn_8,gptr<void>(obj));
        GA2T_CHECK(get32(obj+0x398)==1 && (!guest || env.preserved()));
#endif
    }
}
}
int runW292Functions()
{
    const int before=counters().failures;
    const ::ga2::Env saved=::ga2::g_env;
    cases292(); ::ga2::g_env=saved;
    return counters().failures-before;
}
GA2T_REGISTER(runW292Functions);
}
GA2_END_DISC_NS
