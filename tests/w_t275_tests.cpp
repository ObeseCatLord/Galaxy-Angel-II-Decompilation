// Synthetic selection and model task cases for t275.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t131.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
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
void cases275()
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    seed(env);
    auto select=[&](int64_t id) {
        invoke<&Game_FindGroupReference_C01496>(env,true,kAddr_Game_FindGroupReference_C01496,gptr<void>(obj),id);
    };
#if GA2_FAMILY_IS(A)
    constexpr uint32_t selected=0xa4u;
#else
    constexpr uint32_t selected=0x194u;
#endif
    put32(obj+0x50u,3u); put32(obj+0x54u,10u); put32(obj+0x58u,20u); put32(obj+0x5cu,20u);
    #if GA2_FAMILY_IS(A)
    put32(obj+0xacu,2u);
    std::memset(mem(source),0,0x1000);
    for(uint32_t i=0;i<3;++i) put32(obj+0x10cu+8*i,source);
#else
    put32(obj+0x19cu,2u);
#endif
    select(20); GA2T_CHECK(get32(obj+selected)==1u);
#if GA2_FAMILY_IS(A)
    put32(obj+0xacu,0u);
#else
    put32(obj+0x19cu,0u);
#endif
    select(99); GA2T_CHECK(get32(obj+selected)==0xffffffffu);
    select(-1); GA2T_CHECK(get32(obj+selected)==0xffffffffu);
    seed(env);
    put32(obj+0x5cu,source);
    invoke<&Game_CreateOffsetShot_C02027>(env,true,kAddr_Game_CreateOffsetShot_C02027,gptr<void>(obj));
    GA2T_CHECK(get32(obj+0x5cu)==source);
    put32(obj+0x5cu,0u);
    invoke<&Game_CreateOffsetShot_C02027>(env,true,kAddr_Game_CreateOffsetShot_C02027,gptr<void>(obj));
    const uint32_t shot=get32(obj+0x5cu);
    GA2T_CHECK(shot!=0u);
    if(shot) {
        constexpr uint32_t scale=GA2_FAMILY_IS(A)?0x218u:0x228u;
        GA2T_CHECK(get32(shot+scale)==0x3f800000u);
    }
    seed(env);
    const uint32_t a=static_cast<uint32_t>(invoke<&Game_CreateIndexedModelTask_C02445>(
        env,true,kAddr_Game_CreateIndexedModelTask_C02445,gptr<void>(matrix),int64_t{2}));
    GA2T_CHECK(a!=0u);
    if(a) {
        GA2T_CHECK(get32(a+0x64u)==models);
        GA2T_CHECK(get32(a+0x70u)==0x3f800000u);
        GA2T_CHECK(get32(get32(a+0x60u)+0x24u)==a);
    }
    const uint32_t b=static_cast<uint32_t>(invoke<&Game_CreateFixedModelTask_C02498>(
        env,true,kAddr_Game_CreateFixedModelTask_C02498,gptr<void>(matrix)));
    GA2T_CHECK(b!=0u && get32(b+0x68u)==matrix);
#if GA2_FAMILY_IS(A)
    const uint32_t c=static_cast<uint32_t>(invoke<&Game_CreateModelTask_C07010>(
        env,true,kAddr_Game_CreateModelTask_C07010,gptr<void>(matrix),int64_t{1},gptr<void>(0)));
    GA2T_CHECK(c!=0u && get32(c+0x80u)==0u);
    GA2T_CHECK(get32(c+0x84u)==1u);
    GA2T_CHECK(get32(c+0x7cu)==0x3f800000u);
    seed(env);
    put32(source+0x364u,1u);
    put32(source+0x180u,0x40000000u);
    put32(source+0x18cu,0x40800000u);
    const uint32_t task=static_cast<uint32_t>(invoke<&Game_CreateModelTask_C07010>(
        env,true,kAddr_Game_CreateModelTask_C07010,gptr<void>(matrix),int64_t{5},gptr<void>(source)));
    GA2T_CHECK(task!=0u && get32(task+0x80u)==source);
    GA2T_CHECK(get32(task+0x7cu)==0x3f800000u);
    const uint32_t model=get32(task+0x64u);
    GA2T_CHECK(model!=0u && get32(model+0x40u)==0x40400000u);
    GA2T_CHECK(get32(model+0x4cu)==0x40800000u);
    put32(
#if GA2_DISC_IS(ZETTAI)
        0x2cd3a8u
#else
        0x2ceec8u
#endif
        ,100u);
    GA2T_CHECK((invoke<&Game_CreateModelTask_C07010>(env,true,kAddr_Game_CreateModelTask_C07010,
        gptr<void>(matrix),int64_t{1},gptr<void>(source)))==0u);
#else
    seed(env);
    put32(obj+0x0cu,0x3f800000u);
    constexpr uint32_t timerOffset=GA2_DISC_IS(EIGOU_1) ? 0x21cu : 0x210u;
    put32(obj+0x1cu,7u);
    put32(source+timerOffset,31u);
    put32(matrix+0x30u,0x40000000u);
    const uint32_t c=static_cast<uint32_t>(invoke<&Game_CreateTransformedTask_C03066>(
        env,true,kAddr_Game_CreateTransformedTask_C03066,gptr<void>(obj),uint64_t{source},
        gptr<void>(matrix),int64_t{0},int64_t{1}));
    GA2T_CHECK(c!=0u);
    GA2T_CHECK(get32(source+timerOffset)==24u);
    if(c) {
        GA2T_CHECK(get32(c+0x80u)==source && get32(c+0x88u)==matrix);
        GA2T_CHECK(get32(get32(c+0x8cu))==1u && get32(get32(c+0x90u))==0u);
    }
    seed(env);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t factor=0x2e0u, time=0x21cu;
#else
    constexpr uint32_t factor=0x2ccu, time=0x210u;
#endif
    put32(source+0x2cu,2u); put32(obj+factor,0x3f800000u);
    put32(obj+time,10u);
    for(unsigned i=0;i<6;++i) env.ctx.f[12+i]=static_cast<float>(i+1);
    const uint32_t e=static_cast<uint32_t>(invoke<&Game_CreateParamTask_C02238>(
        env,true,kAddr_Game_CreateParamTask_C02238,gptr<void>(obj),gptr<void>(source),uint64_t{0}));
    GA2T_CHECK(e!=0u && get32(obj+time)==8u);
    if(e) {
        for(unsigned i=0;i<3;++i) {
            GA2T_CHECK(get32(e+0x64u+4*i)==floatBitsOf(static_cast<float>(i+1)));
            GA2T_CHECK(get32(e+0x70u+4*i)==floatBitsOf(static_cast<float>(i+1)));
            GA2T_CHECK(get32(e+0x7cu+4*i)==floatBitsOf(static_cast<float>(i+4)));
        }
        GA2T_CHECK(get32(e+0x8cu)==obj && get32(e+0x90u)==source);
    }
#if GA2_DISC_IS(EIGOU_1)
    seed(env);
    const uint32_t f=static_cast<uint32_t>(invoke<&Game_CreatePairTask_C03184>(
        env,true,kAddr_Game_CreatePairTask_C03184,gptr<void>(obj),gptr<void>(matrix),int64_t{source}));
    GA2T_CHECK(f!=0u);
    if(f) GA2T_CHECK(get32(f+0xa0u)==2u && get32(matrix+0x398u)==1u);
#endif
#endif
}
}
int runW275Functions()
{
    const int before=counters().failures;
    const ::ga2::Env saved=::ga2::g_env;
    cases275(); ::ga2::g_env=saved;
    return counters().failures-before;
}
GA2T_REGISTER(runW275Functions);
}
GA2_END_DISC_NS
