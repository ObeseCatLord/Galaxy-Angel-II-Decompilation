// Synthetic scene transition, claim dispatch and flag command coverage.
#include "ga2gen.h"
#include "ga2/data_addr_n5_c.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, peer=0x910000, owner=0x920000, scene=0x930000,
    child=0x940000, next=0x950000, table=0x960000, args=0x970000;
constexpr uint32_t roots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};

void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void transition(Env &env,bool guest)
{
    setup(env);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t position=0x180, link=0x2fc, remaining=0x1dc;
    constexpr uint32_t state=0x2f8, oldState=0x2f4, special=0x5ec, trigger=0x1f4;
    constexpr uint32_t clear=0x1a8, threshold=0x550;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t position=0x190, link=0x360, remaining=0x21c;
    constexpr uint32_t state=0x35c, oldState=0x354, special=0x720, trigger=0x238;
    constexpr uint32_t clear=0x1b8, threshold=0x608;
#else
    constexpr uint32_t position=0x190, link=0x340, remaining=0x210;
    constexpr uint32_t state=0x33c, oldState=0x334, special=0x648, trigger=0x22c;
    constexpr uint32_t clear=0x1b8, threshold=0x560;
#endif
    put32(roots[GA2_DISC],owner);
    put32(owner+threshold,floatBitsOf(5.f));
    put32(self+link,peer);
    put32(self+state,3); put32(self+oldState,9); put32(self+special,7);
    put32(self+clear,42); put32(peer+position,floatBitsOf(10.f));
    auto run=[&] {
        invoke<&C01960>(env,guest,kAddr_C01960,gptr<void>(self),0.25f);
    };
    run(); // Outside the squared distance threshold.
    GA2T_CHECK(get32(self+state)==3 && get32(self+clear)==42 && get32(self+link)==peer);
    put32(peer+position,floatBitsOf(3.f));
    run(); // Within range, state 3 without a trigger.
    GA2T_CHECK(get32(self+state)==0 && get32(self+oldState)==4);
    GA2T_CHECK(get32(self+special)==7 && get32(self+link)==peer && get32(self+clear)==0);
    put32(self+state,1); put32(self+clear,42);
    run(); // Reset the transition and point the link back to self.
    GA2T_CHECK(get32(self+state)==0 && get32(self+oldState)==0 && get32(self+special)==0);
    GA2T_CHECK(get32(self+link)==self && get32(self+clear)==0 && get32(self+trigger)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#if !GA2_FAMILY_IS(A)
void claims(Env &env,bool guest)
{
    setup(env);
    constexpr uint32_t scenes[]{0,0x2f01e8,0,0x2fe2e8,0x2f12a8};
    constexpr uint32_t enabled=GA2_DISC_IS(EIGOU_1)?0xd80:0xb94;
    constexpr uint32_t saved=GA2_DISC_IS(EIGOU_1)?0xc70:0xb04;
    constexpr uint32_t index=GA2_DISC_IS(EIGOU_1)?0x760:0x680;
    constexpr uint32_t gate=GA2_DISC_IS(EIGOU_1)?0xae9c:GA2_DISC_IS(MUGEN_1)?0x9d89:0x9d8d;
    constexpr uint32_t childOffset=GA2_DISC_IS(EIGOU_1)?0x3ec:0x3bc;
    constexpr uint32_t count=GA2_DISC_IS(EIGOU_1)?0x208:0x204;
    constexpr uint32_t type=GA2_DISC_IS(EIGOU_1)?0x5fc:0x554;
    constexpr uint32_t mode=GA2_DISC_IS(EIGOU_1)?0x4f0:0x450;
    put32(roots[GA2_DISC],owner); put32(owner+type,1); put32(owner+mode,2);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,child); *mem(child+gate)=1;
    put32(kData_FindTablePtr,table);
    put32(self+0x28,peer); put32(self+0x2c,next);
    put32(owner+enabled,1);
    put32(peer+index,0); put32(next+index,1);
    put32(peer+childOffset,1); put32(next+childOffset,1);
    put32(peer+count,2); put32(next+count,2);
    put32(peer+0x200,100); put32(next+0x200,0);
    auto first=[&] { invoke<&C03078>(env,guest,kAddr_C03078,gptr<void>(self)); };
    auto second=[&] { invoke<&C03079>(env,guest,kAddr_C03079,gptr<void>(self)); };
    put32(peer+0x168,1);
    first(); second();
    GA2T_CHECK(get32(owner+saved)==0 && get32(owner+saved+4)==0);
    put32(peer+0x168,0);
    second();
    GA2T_CHECK(get32(owner+saved)==0x12 && get32(owner+saved+4)==0xe);
    put32(owner+saved,0); put32(owner+saved+4,0);
    first();
    GA2T_CHECK(get32(owner+saved)==0x11 && get32(owner+saved+4)==0xc);
    // Two is exactly floor(9 * 30 / 100), and below floor(10 * 30 / 100).
    put32(next+0x200,9); first();
    GA2T_CHECK(get32(owner+saved+4)==0xc);
    put32(next+0x200,10); first();
    GA2T_CHECK(get32(owner+saved+4)==0xd);
    put32(owner+saved,0); put32(owner+saved+4,0);
    put32(next+count,0); second();
    GA2T_CHECK(get32(owner+saved)==0 && get32(owner+saved+4)==0);
    first();
    GA2T_CHECK(get32(owner+saved)==0x11 && get32(owner+saved+4)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void flags(Env &env,bool guest)
{
    setup(env);
    constexpr uint32_t scenes[]{0,0x2f01e8,0,0x2fe2e8,0x2f12a8};
    constexpr uint32_t limit=GA2_DISC_IS(EIGOU_1)?0xad:0x89;
    constexpr uint32_t offset=GA2_DISC_IS(EIGOU_2)?0xc:0x8;
    constexpr uint32_t base=GA2_DISC_IS(EIGOU_1)?0x98:0x54;
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,child);
    auto run=[&](uint64_t count) {
        return invoke<&C03851>(env,guest,kAddr_C03851,0ull,0ull,0ull,count,gptr<uint32_t>(args));
    };
    put32(args,limit-1); put32(args+4,0xffffffff);
    GA2T_CHECK(run(0x100000002ull)==4 && run(1)==4);
    const uint32_t word=child+offset+base+((limit-1)>>5)*4;
    const uint32_t mask=1u<<((limit-1)&31);
    GA2T_CHECK(run(2)==0 && get32(word)==mask);
    put32(args+4,0); GA2T_CHECK(run(2)==0 && get32(word)==0);
    put32(args,limit); put32(args+4,7); GA2T_CHECK(run(2)==0 && get32(word)==0);
    put32(args,0xffffffff); GA2T_CHECK(run(2)==0 && get32(word)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW357Functions()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) {
        { Env env; if(env.ok) transition(env,guest); }
#if !GA2_FAMILY_IS(A)
        { Env env; if(env.ok) claims(env,guest); }
        { Env env; if(env.ok) flags(env,guest); }
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW357Functions);
}
GA2_END_DISC_NS
