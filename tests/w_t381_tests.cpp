// Synthetic queued BGM command cases.
#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
#if GA2_DISC_IS(EIGOU_1)
using namespace ::t115test;
using ::ga2::gptr;
void queued381(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
    constexpr uint32_t obj=0xa00000, args=0xa10000;
    for (uint32_t i=0;i<5;++i) put32(args+4*i, 17+13*i);
    auto run=[&](uint64_t flag,int64_t count) {
        env.prepare();
        return invoke<&C03761>(env,guest,kAddr_C03761,gptr<void>(obj),uint64_t(0),flag,count,gptr<uint32_t>(args));
    };
    put32(obj+0x130,1); put32(obj+0xd8,0xdeadbeef);
    GA2T_CHECK(run(0,0)==4 && get32(obj+0xd8)==0xdeadbeef);
    GA2T_CHECK(run(0,6)==4 && get32(obj+0xd8)==0xdeadbeef);
    GA2T_CHECK(run(0,0x100000001ll)==4 && get32(obj+0xd8)==0xdeadbeef);
    GA2T_CHECK(run(0x100000000ull,1)==0 && get32(obj+0xd8)==0xdeadbeef);
    GA2T_CHECK(run(0,-1)==0 && get32(obj+0xdc)==500 && get32(obj+0xe8)==1);
    for(int64_t n=1;n<=5;++n) {
        put32(obj+0x130,1);
        GA2T_CHECK(run(0,n)==0);
        GA2T_CHECK(get32(obj+0x130)==2 && get32(obj+0xd8)==17);
        GA2T_CHECK(get32(obj+0xdc)==(n>=2?30u:500u));
        GA2T_CHECK(get32(obj+0xe0)==(n>=3?43u:0u));
        GA2T_CHECK(get32(obj+0xe4)==(n>=4?56u:100u));
        GA2T_CHECK(get32(obj+0xe8)==(n>=5?69u:1u));
        GA2T_CHECK(!guest || env.preserved());
    }
}
#endif
#if GA2_FAMILY_IS(A)
void crest381(bool guest)
{
    using namespace ::t115test;
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    constexpr uint32_t obj=0x900000;
    constexpr uint32_t heap=GA2_DISC_IS(ZETTAI)?0x2b6420:0x2b7f20;
    seedHeap(heap,0xb00000,0x40000);
    invoke<&C06861>(env,guest,kAddr_C06861,::ga2::gptr<void>(obj));
    GA2T_CHECK(get32(obj+8)==(GA2_DISC_IS(ZETTAI)?0x2d5278u:0x2d6dc0u));
    GA2T_CHECK(get32(obj+0x2c)==(GA2_DISC_IS(ZETTAI)?0x2d52d8u:0x2d6e20u));
    GA2T_CHECK(get32(obj+0x24)==(GA2_DISC_IS(ZETTAI)?0x2d52f0u:0x2d6e38u));
    GA2T_CHECK(get32(obj+0xab4)==1 && get32(obj+0xaec)==1);
    GA2T_CHECK(get32(obj+0xa98)==0x3f733333 && get32(obj+0xa90)==0x3f800000 && get32(obj+0xa94)==0x42340000);
    for(uint32_t off : {0x9d0u,0x9e0u,0x9f0u,0xa00u}) {
        GA2T_CHECK(get32(obj+off)==0 && get32(obj+off+4)==0 && get32(obj+off+8)==0 && get32(obj+off+12)==0x3f800000);
    }
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW381Tests()
{
    const int before=::ga2test::counters().failures;
#if GA2_DISC_IS(EIGOU_1)
    queued381(false); queued381(true);
#endif
#if GA2_FAMILY_IS(A)
    crest381(false); crest381(true);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW381Tests);
}
GA2_END_DISC_NS
