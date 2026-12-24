// Synthetic unit construction and scene flag / staff roll cases.
#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t unit=0x900000, scene=0x920000, settings=0x940000,
    index=0x950000, output=0x951000, table=0x960000, slots=0x970000,
    generations=0x980000, node=0x990000, heapBlock=0xb00000;
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t heaps[]{0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
void setup363(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void unit363(bool guest)
{
    Env env; if(!env.ok) return;
    setup363(env);
    seedHeap(heaps[GA2_DISC],heapBlock,0x40000);
    constexpr uint32_t mainTables[]{0x2d5480,0x2f1bd8,0x2d6fc8,0x2ffdb8,0x2f2c98};
    constexpr uint32_t second[]{0x2d54f8,0x2f1c60,0x2d7040,0x2ffe50,0x2f2d20};
    constexpr uint32_t third[]{0x2d54e0,0x2f1c48,0x2d7028,0x2ffe38,0x2f2d08};
#if GA2_FAMILY_IS(A)
    constexpr uint32_t tail=0x9b0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t tail=0xba0;
#else
    constexpr uint32_t tail=0xaa0;
#endif
    put32(unit+tail,0xfeed); put32(unit+tail+4,0xbeef);
    invoke<&CUnitOCKungFu_CUnitOCKungFu>(env,guest,kAddr_CUnitOCKungFu_CUnitOCKungFu,gptr<void>(unit));
    GA2T_CHECK(get32(unit+8)==mainTables[GA2_DISC]);
    GA2T_CHECK(get32(unit+0x24)==second[GA2_DISC] && get32(unit+0x2c)==third[GA2_DISC]);
    GA2T_CHECK(get32(unit+tail)==0 && get32(unit+tail+4)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#if !GA2_FAMILY_IS(A)
void flag363(bool guest)
{
    Env env; if(!env.ok) return;
    setup363(env);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,settings);
    constexpr uint32_t word=GA2_DISC_IS(EIGOU_2)?0x10:0xc;
    put32(settings+word,0x80000005);
    auto run=[&](int64_t enabled) {
        return static_cast<uint32_t>(invoke<&Game_TestSceneFlag_C03824>(
            env,guest,kAddr_Game_TestSceneFlag_C03824,0ull,0ull,0ull,enabled,
            gptr<int32_t>(index),gptr<uint32_t>(output)));
    };
    put32(index,1); put32(output,0xfeed);
    GA2T_CHECK(run(0)==4 && get32(output)==0xfeed);
    GA2T_CHECK(run(2)==4 && get32(output)==0xfeed);
    GA2T_CHECK(run(1)==0 && get32(output)==1);
    put32(index,2); GA2T_CHECK(run(1)==0 && get32(output)==0);
    put32(index,0); GA2T_CHECK(run(1)==0 && get32(output)==1);
    put32(index,33); GA2T_CHECK(run(1)==0 && get32(output)==1);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
void staff363(bool guest)
{
    Env env; if(!env.ok) return;
    setup363(env);
    put32(handles[GA2_DISC],table);
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(generations+4,0); put32(slots+4,node); put32(unit+0x2c,1);
    auto run=[&](int64_t mode,int64_t enabled) {
        return static_cast<uint32_t>(invoke<&Game_CheckStaffRollNode_C03840>(
            env,guest,kAddr_Game_CheckStaffRollNode_C03840,gptr<void>(unit),0ull,mode,enabled,gptr<int32_t>(index)));
    };
    put32(index,1);
    GA2T_CHECK(run(2,0)==4);
    put32(node+0x48,0); put32(node+0x60,0);
    GA2T_CHECK(run(2,1)==1);
    put32(node+0x48,1);
    GA2T_CHECK(run(2,1)==0);
    // Mode two is a no-op for C04208; selection two skips the state query.
    put32(index,2); put32(node+0x48,0);
    GA2T_CHECK(run(0,1)==0);
    put32(unit+0x2c,0);
    GA2T_CHECK(run(2,1)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void staffLazy363(bool guest)
{
    Env env; if(!env.ok) return;
    setup363(env);
    seedHeap(heaps[GA2_DISC],heapBlock,0x40000);
    put32(index,2);
    const uint32_t result=static_cast<uint32_t>(invoke<&Game_CheckStaffRollNode_C03840>(
        env,guest,kAddr_Game_CheckStaffRollNode_C03840,gptr<void>(unit),0ull,
        int64_t(2),int64_t(1),gptr<int32_t>(index)));
    const uint32_t created=get32(handles[GA2_DISC]);
    GA2T_CHECK(result==0 && created!=0);
    if(created) {
        GA2T_CHECK(get32(created+4)!=0 && get32(created+0x14)!=0 && get32(created+0x24)!=0);
        GA2T_CHECK(get32(created+0x30)==0);
    }
    GA2T_CHECK(!guest || env.preserved());
}
void clear363(bool guest)
{
    Env env; if(!env.ok) return;
    setup363(env);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,settings);
    constexpr uint32_t offsets[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
    constexpr uint32_t first=GA2_FAMILY_IS(A)?0x19:0x1e, end=GA2_FAMILY_IS(A)?0x1e:0x24;
    const uint32_t words=settings+offsets[GA2_DISC];
    for(uint32_t i=first-1;i<=end;++i) put32(words+4*i,0x81000000u+i);
    invoke<&Game_ClearSceneMaterialWords_C03961>(env,guest,kAddr_Game_ClearSceneMaterialWords_C03961);
    GA2T_CHECK(get32(words+4*(first-1))==0x81000000u+first-1);
    for(uint32_t i=first;i<end;++i) GA2T_CHECK(get32(words+4*i)==0);
    GA2T_CHECK(get32(words+4*end)==0x81000000u+end);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW363Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        unit363(guest);
#if !GA2_FAMILY_IS(A)
        flag363(guest);
#endif
        staff363(guest);
        staffLazy363(guest);
        clear363(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW363Functions);
}
GA2_END_DISC_NS
