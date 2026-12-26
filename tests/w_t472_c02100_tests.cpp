#include "ga2gen.h"
#include "ga2/vu0.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t65.h"
#include "w_t181_support.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, owner=0x910000u, target=0x920000u;
constexpr uint32_t holder=0x601000u, sceneOwner=0x602000u, sentinel=0x603000u, manager=0x640000u;
constexpr uint32_t cloneTable=0x652000u, descriptor=0x800000u, clump=0x801000u, motion=0x808000u;
constexpr uint32_t objects=0x810000u, atoms=0x820000u, matrix=0x930000u;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t elapsedOff=0xba4u, ownerOff=0xbacu, targetOff=0x360u;
constexpr uint32_t validOff=0x3ecu, healthOff=0x208u, remainingOff=0x21cu;
constexpr uint32_t createdOff=0xba8u, limitAddr=0x2f7800u, stateOff=0xba0u;
#else
constexpr uint32_t elapsedOff=0xaa4u, ownerOff=0xaacu, targetOff=0x340u;
constexpr uint32_t validOff=0x3bcu, healthOff=0x204u, remainingOff=0x210u;
constexpr uint32_t createdOff=0xaa8u, stateOff=0xaa0u;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t limitAddr=0x2e9750u;
#else
constexpr uint32_t limitAddr=0x2ea800u;
#endif
#endif
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(self+ownerOff,owner); put32(owner+4u,7u); put32(owner+0x1cu,4u);
    put32(self+elapsedOff,floatBitsOf(2.0f)); put32(self+createdOff,0u);
    put32(self+remainingOff,5u); put32(self+targetOff,target);
#if GA2_DISC_IS(EIGOU_1)
    put32(target+0x184u,1u);
#endif
    put32(target+validOff,1u); put32(target+healthOff,9u);
#if GA2_DISC_IS(EIGOU_1)
    put32(self+0xbb0u,0x930000u);
#else
    put32(self+0xab0u,0x930000u);
#endif
    put32(limitAddr,floatBitsOf(100.0f));
#if GA2_DISC_IS(EIGOU_1)
    put32(self+0x760u,0xffffffffu);
#else
    put32(self+0x680u,0xffffffffu);
#endif
}
void seedCloneFixture(Env &env)
{
    env.ctx.vu0_vf[0]=_mm_set_ps(1.0f,0.0f,0.0f,0.0f);
    constexpr uint32_t pool=0x700000u, slots=0x702000u, tags=0x702100u, free=0x702200u;
    put32(pool+4u,slots); put32(pool+8u,slots+0x10u);
    put32(pool+0x14u,tags); put32(pool+0x18u,tags+0x10u);
    put32(pool+0x20u,free); put32(pool+0x24u,free); put32(pool+0x28u,free+0x10u); put32(pool+0x2cu,free+0x20u);
    for(uint32_t i=0;i<4u;++i) put32(free+4u*i,i);
    put32(kData_Ptr_HandleTables_t105,pool);
    put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);
    t181test::seedDefaultHeap();
    put32(kData_Ptr_SceneHolder_t195,holder); put32(kData_Word_C01905,holder);
    put32(holder+4u,sceneOwner); put32(sceneOwner+0x2cu,sentinel);
    put32(sentinel,sentinel); put32(sentinel+4u,sentinel);
    put32(kData_Word_ObjSerial_t195,0x100u);
    put32(kData_Ptr_ObjMgr_t195,manager);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t pools=0x734u, index=0x4f0u, gameTableOffset=0x728u;
#else
    constexpr uint32_t pools=0x670u, index=0x450u, gameTableOffset=0x664u;
#endif
    put32(manager+index,0x2bu);
    put32(kData_Word_2cf7a4,0x21u); put32(kData_Word_2cf78c,0x31u);
    AxlFixedMemPool_Init(gptr<void>(manager+pools),objects,0x800u,0x400u);
    AxlFixedMemPool_Init(gptr<void>(manager+pools+0x18u),atoms,0x2000u,0x800u);
    put32(kData_Ptr_Game_t200,manager); put32(manager+gameTableOffset,cloneTable);
    put32(cloneTable+0x2cu,descriptor);
    put32(descriptor+0xcu,clump); put32(descriptor+0x1cu,motion);
    put32(motion+0x10u,0x5f544d41u); put32(motion+0x14u,1u);
    for(uint32_t i=0;i<16u;++i) put32(matrix+0x70u+4u*i,i%5u==0u?0x3f800000u:0u);
}
void frameAndContext(Env &env)
{
    GA2T_CHECK(get64(kStack-0x20u)==pattern(16));
    GA2T_CHECK(get64(kStack-0x18u)==pattern(17));
    GA2T_CHECK(get64(kStack-0x10u)==kReturn);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20])==0x3f000014u);
    GA2T_CHECK(env.preserved());
}
void inactive(bool guest)
{
    Env env; if(!env.ok) return; setup(env);
    put32(owner+4u,6u);
    const float dt=0.25f;
    invoke<&C02100>(env,guest,kAddr_C02100,gptr<void>(self),dt);
    GA2T_CHECK(get32(self+elapsedOff)==floatBitsOf(2.25f));
    GA2T_CHECK(get32(self+stateOff)==0u);
    frameAndContext(env);
}
void invalidLink(bool guest)
{
    Env env; if(!env.ok) return; setup(env);
    put32(self+targetOff,0u);
    invoke<&C02100>(env,guest,kAddr_C02100,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+elapsedOff)==floatBitsOf(0.0f));
    GA2T_CHECK(get32(self+stateOff)==3u);
    frameAndContext(env);
}
void invalidHealthOrRemain(bool guest)
{
    Env env; if(!env.ok) return; setup(env);
    put32(target+healthOff,0u);
    invoke<&C02100>(env,guest,kAddr_C02100,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+elapsedOff)==floatBitsOf(0.0f) && get32(self+stateOff)==3u);
    setup(env); put32(target+validOff,0u);
    invoke<&C02100>(env,guest,kAddr_C02100,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+elapsedOff)==floatBitsOf(0.0f) && get32(self+stateOff)==3u);
    setup(env); put32(self+remainingOff,3u);
    invoke<&C02100>(env,guest,kAddr_C02100,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+elapsedOff)==floatBitsOf(0.0f) && get32(self+stateOff)==3u);
    frameAndContext(env);
}
#if GA2_DISC_IS(EIGOU_1)
void invalidEigouLink(bool guest)
{
    Env env; if(!env.ok) return; setup(env);
    put32(target+0x184u,0u);
    invoke<&C02100>(env,guest,kAddr_C02100,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+elapsedOff)==floatBitsOf(0.0f) && get32(self+stateOff)==3u);
    frameAndContext(env);
}
#endif
void belowCreateLimit(bool guest)
{
    Env env; if(!env.ok) return; setup(env);
    invoke<&C02100>(env,guest,kAddr_C02100,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+elapsedOff)==floatBitsOf(2.25f));
    GA2T_CHECK(get32(self+createdOff)==0u && get32(self+stateOff)==0u);
    frameAndContext(env);
}
void alreadyCreated(bool guest)
{
    Env env; if(!env.ok) return; setup(env);
    seedCloneFixture(env);
    put32(self+createdOff+8u,matrix);
    put32(self+remainingOff,4u); // the already-created branch enters the terminal sequence
    put32(self+createdOff,1u); put32(self+elapsedOff,floatBitsOf(200.0f));
    invoke<&C02100>(env,guest,kAddr_C02100,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+elapsedOff)==floatBitsOf(0.0f));
    GA2T_CHECK(get32(self+createdOff)==1u && get32(self+stateOff)==3u);
    GA2T_CHECK(get32(kData_Word_ObjSerial_t195)==0x101u);
    frameAndContext(env);
}
}
int runW472C02100()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        inactive(guest); invalidLink(guest); invalidHealthOrRemain(guest);
#if GA2_DISC_IS(EIGOU_1)
        invalidEigouLink(guest);
#endif
        belowCreateLimit(guest); alreadyCreated(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW472C02100);
}
#endif
GA2_END_DISC_NS
