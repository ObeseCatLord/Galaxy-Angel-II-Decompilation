// Synthetic scene byte, event flag and paired claim cases.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t scene=0x960000, object=0x970000, record=0x980000, args=0x990000;
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t resources[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
void setup361(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(scenes[GA2_DISC],scene);
    put32(scene+0x1c,object);
}
void byteQuery361(bool guest)
{
    Env env; if(!env.ok) return;
    setup361(env);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t bytes=0x8b3c;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t bytes=0x8b44;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t bytes=0x9d85;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t bytes=0xae98;
#else
    constexpr uint32_t bytes=0x9d89;
#endif
    auto query=[&](int64_t mode) {
        return invoke<&C03827>(env,guest,kAddr_C03827,uint64_t(0),uint64_t(0),uint64_t(0),mode,
            gptr<uint32_t>(args),gptr<uint32_t>(args+4));
    };
    put32(args+4,0xdeadbeef);
    GA2T_CHECK(query(0)==4 && get32(args+4)==0xdeadbeef);
    GA2T_CHECK(query(0x100000001ll)==4 && get32(args+4)==0xdeadbeef);
    for(uint32_t i=0;i<9;++i) {
        *static_cast<uint8_t *>(mem(object+bytes+i))=static_cast<uint8_t>(0x80+i);
        put32(args,i);
        GA2T_CHECK(query(1)==0 && get32(args+4)==0x80+i);
    }
    put32(args,9);
    GA2T_CHECK(query(1)==0 && get32(args+4)==0);
    put32(args,0xffffffffu);
    GA2T_CHECK(query(1)==0 && get32(args+4)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void resourceFlag361(bool guest)
{
    Env env; if(!env.ok) return;
    setup361(env);
    put32(resources[GA2_DISC],record);
    put32(record+0x130,args+0x20); put32(record+0x134,args+0x28);
    put32(args+0x20,42); put32(args+0x24,5);
    put32(args,42); put32(args+4,1);
    auto run=[&](int64_t mode) {
        return invoke<&C03846>(env,guest,kAddr_C03846,uint64_t(0),uint64_t(0),uint64_t(0),mode,gptr<uint32_t>(args));
    };
#if GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t word=0x14;
#else
    constexpr uint32_t word=GA2_DISC_IS(ZETTAI)?0x8:0x10;
#endif
    put32(object+word,1); // Keep an unrelated bit through set and clear.
    GA2T_CHECK(run(1)==4 && get32(object+word)==1);
    GA2T_CHECK(run(2)==0 && get32(object+word)==0x21);
    put32(args+4,0);
    GA2T_CHECK(run(2)==0 && get32(object+word)==1);
    put32(args,99); put32(args+4,1);
    GA2T_CHECK(run(2)==0 && get32(object+word)==1);
    GA2T_CHECK(!guest || env.preserved());
}
#if !GA2_FAMILY_IS(A)
void musicFlag361(bool guest)
{
    Env env; if(!env.ok) return;
    setup361(env);
    constexpr uint32_t bgm[]{0,0x2d2df0,0,0x2e0e70,0x2d3e70};
    put32(bgm[GA2_DISC],record); // Empty BGM table: the play request returns before starting a track.
    put32(args,33); put32(args+4,75); put32(args+8,0);
    auto run=[&](int64_t mode) {
        return invoke<&C03843>(env,guest,kAddr_C03843,uint64_t(0),uint64_t(0),uint64_t(0),mode,gptr<uint32_t>(args));
    };
    GA2T_CHECK(run(0)==4);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t word=0x8+0x98+4;
#else
#if GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t word=0xc+0x54+4;
#else
    constexpr uint32_t word=0x8+0x54+4;
#endif
#endif
    for(int64_t mode : {1ll,2ll,3ll}) {
        put32(object+word,0);
        GA2T_CHECK(run(mode)==0 && get32(object+word)==2);
    }
    GA2T_CHECK(run(4)==4);
    GA2T_CHECK(!guest || env.preserved());
}
void pairClaim361(bool guest)
{
    Env env; if(!env.ok) return;
    setup361(env);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t enabled=0xd80, gate=0xae9c, values=0xc70, owner=0x2f7074;
#else
    constexpr uint32_t enabled=0xb94, values=0xb04, owner=GA2_DISC_IS(MUGEN_1)?0x2e8fc0:0x2ea070;
    constexpr uint32_t gate=GA2_DISC_IS(MUGEN_1)?0x9d89:0x9d8d;
#endif
    put32(owner,record); // Empty claim table and empty scene entry list.
    auto run=[&](int64_t first,int64_t second) {
        invoke<&C01723>(env,guest,kAddr_C01723,gptr<void>(args),first,uint64_t(0x12345678),
            second,uint64_t(0xabcdef01));
    };
    run(0,1);
    GA2T_CHECK(get32(args+values)==0);
    put32(args+enabled,1);
    run(-1,1);
    GA2T_CHECK(get32(args+values)==0);
    run(0,1);
    GA2T_CHECK(get32(args+values)==0 && get32(args+values+4)==0);
    put32(args+values-4,0x11223344);
    put32(args+values+8,0x55667788);
    *static_cast<uint8_t *>(mem(object+gate))=1;
    run(0,1);
    GA2T_CHECK(get32(args+values)==0x12345678 && get32(args+values+4)==0xabcdef01);
    GA2T_CHECK(get32(args+values-4)==0x11223344 && get32(args+values+8)==0x55667788);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW361Scene()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        byteQuery361(guest); resourceFlag361(guest);
#if !GA2_FAMILY_IS(A)
        musicFlag361(guest); pairClaim361(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW361Scene);
}
GA2_END_DISC_NS
