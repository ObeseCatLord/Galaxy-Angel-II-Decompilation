// Wave 86: unit extension, texture selection and scene record gates.
#include "ga2gen.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, database=0x910000, header=0x920000, game=0x930000;
void boot371(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    seedDefaultHeap();
    seedNodePool();
    seedCgPool();
    env.prepare();
}
void indexGate371(bool guest)
{
    Env env; if(!env.ok) return;
    boot371(env);
    constexpr uint32_t tables[]{0x2bcf10,0x2d9410,0x2bea10,0x2e7490,0x2da4b8};
    constexpr uint32_t flags[]{0x2cca74,0x2e8fc4,0x2ce594,0x2f7078,0x2ea074};
    // An out-of-range named table is unavailable; the secondary flag decides.
    put32(tables[GA2_DISC],8);
    put32(flags[GA2_DISC],0);
    GA2T_CHECK(invoke<&C01238>(env,guest,kAddr_C01238,0ull,0ull)==0);
    put32(flags[GA2_DISC],1);
    GA2T_CHECK(invoke<&C01238>(env,guest,kAddr_C01238,0ull,0ull)==1);
    GA2T_CHECK(get32(tables[GA2_DISC])==8);
    // Enable the loader with a directory path. The file-size lookup rejects
    // the trailing separator before any file is opened.
    constexpr uint32_t formats[]{0x2ddb10,0x2fa5c0,0x2df6c0,0x308970,0x2fb8b8};
    constexpr uint32_t records[]{0x2cca74,0x2e8fc4,0x2ce594,0x2f7078,0x2ea074};
    tests::t44idx::setupLibc();
    std::memcpy(mem(formats[GA2_DISC]),"/",2);
    put32(tables[GA2_DISC],0xffffffffu);
    put32(records[GA2_DISC],0);
    GA2T_CHECK(invoke<&C01238>(env,guest,kAddr_C01238,0ull,0ull)==1);
    GA2T_CHECK(get32(records[GA2_DISC])!=0);
    GA2T_CHECK(get32(tables[GA2_DISC])==0xffffffffu);
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_FAMILY_IS(A)
void unit371(bool guest)
{
    Env env; if(!env.ok) return;
    boot371(env);
    env.ctx.vu0_vf[0]=_mm_set_ps(1.0f,0.0f,0.0f,0.0f);
    for(uint32_t i=0;i<4;++i) put32(object+0xa00+4*i,0x12345670u+i);
    for(uint32_t i=0;i<4;++i) put32(object+0xa80+4*i,0xdeadbeefu);
    invoke<&C06883>(env,guest,kAddr_C06883,gptr<void>(object));
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t table=0x2d5730, auxiliary=0x2d5770, descriptor=0x2d5788;
#else
    constexpr uint32_t table=0x2d7278, auxiliary=0x2d72b8, descriptor=0x2d72d0;
#endif
    GA2T_CHECK(get32(object+8)==table && get32(object+0x24)==descriptor);
    GA2T_CHECK(get32(object+0x2c)==auxiliary);
    GA2T_CHECK(get32(object+0x970)==0 && get32(object+0x974)==0);
    for(uint32_t i=0;i<8;++i) {
        const uint32_t p=object+0x980+16*i;
        GA2T_CHECK(get32(p)==0 && get32(p+4)==0 && get32(p+8)==0 && get32(p+12)==0x3f800000);
    }
    GA2T_CHECK(get32(object+0xa80)==0 && get32(object+0xa84)==0 &&
               get32(object+0xa88)==0 && get32(object+0xa8c)==0x3f800000);
    for(uint32_t i=0;i<4;++i) GA2T_CHECK(get32(object+0xa00+4*i)==0x12345670u+i);
    GA2T_CHECK(!guest || env.preserved());
}
void texture371(bool guest)
{
    Env env; if(!env.ok) return;
    boot371(env);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t dbSlot=0x2d4820, overrideWord=0x2cda28;
#else
    constexpr uint32_t dbSlot=0x2d6320, overrideWord=0x2cf548;
#endif
    put32(dbSlot,database);
    put32(database+8,header); // empty tree, header has no root
    put32(overrideWord,0);
    put32(object+0x58,7); put32(object+0x5c,12);
    put32(object+0x54,0x1234);
    GA2T_CHECK(invoke<&C07210>(env,guest,kAddr_C07210,gptr<void>(object),7,12)==1);
    GA2T_CHECK(invoke<&C07210>(env,guest,kAddr_C07210,gptr<void>(object),8,12)==0);
    GA2T_CHECK(get32(object+0x58)==7 && get32(object+0x5c)==12 && get32(object+0x54)==0x1234);
    put32(overrideWord,1);
    put32(object+0x58,42); put32(object+0x5c,212);
    GA2T_CHECK(invoke<&C07210>(env,guest,kAddr_C07210,gptr<void>(object),42,212)==1);
    GA2T_CHECK(invoke<&C07210>(env,guest,kAddr_C07210,gptr<void>(object),42,213)==0);
    put32(object+0x58,900); put32(object+0x5c,12);
    GA2T_CHECK(invoke<&C07210>(env,guest,kAddr_C07210,gptr<void>(object),42,212)==0);
    GA2T_CHECK(get32(object+0x58)==900 && get32(object+0x5c)==12);
    GA2T_CHECK(!guest || env.preserved());
}
#else
void claim371(bool guest)
{
    Env env; if(!env.ok) return;
    boot371(env);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t enabled=0x21c, index=0x760;
#else
    constexpr uint32_t enabled=0x210, index=0x680;
#endif
    constexpr uint32_t games[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
    put32(games[GA2_DISC],game);
    put32(object+enabled,0); put32(object+index,3);
    invoke<&C01942>(env,guest,kAddr_C01942,gptr<void>(object),0x123456789abcdef0ull);
    put32(object+enabled,1); put32(object+index,0xffffffff);
    invoke<&C01942>(env,guest,kAddr_C01942,gptr<void>(object),0x123456789abcdef0ull);
    // Valid selection reaches the game record owner, whose gate is clear.
    put32(object+index,3);
#if GA2_DISC_IS(EIGOU_1)
    put32(game+0xd80,0);
#else
    put32(game+0xb94,0);
#endif
    invoke<&C01942>(env,guest,kAddr_C01942,gptr<void>(object),0x123456789abcdef0ull);
    GA2T_CHECK(get32(object+index)==3 && get32(object+enabled)==1);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW371Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        indexGate371(guest);
#if GA2_FAMILY_IS(A)
        unit371(guest); texture371(guest);
#else
        claim371(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW371Functions);
}
GA2_END_DISC_NS
