#include "ga2gen.h"
#include "w_t752_diagnostics.h"
#include "ga2/data_addr_wave_t202.h"
#include "w_t115_support.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
int runW752C05295()
{
    using namespace ::t115test;
    const int before = ::ga2test::counters().failures;
    constexpr uint32_t dec=0x600000u, owner=0x602000u, callbacks=0x603000u;
    for (bool guest : {false,true})
    for (uint32_t picture : {1u,3u})
    for (uint32_t code : {0x100u,0x1b0u,0x1ffu})
    {
        Env e;
        GA2T_CHECK(e.ok);
        if (!e.ok) return ::ga2test::counters().failures-before;
        clearArena();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        e.prepare();
        tests::MpegDiagnostics752 diagnostics(e.scope.runtime);
        t157test::seedStdio();
        std::memset(mem(dec),0,0x1000u);
        // Cached non-slice start code. The first error reports the header,
        // then the picture-level error uses the same owner's callback.
        put32(dec+0xcu,1u);
        put32(dec+0x13cu,8u);
        put32(dec+0x140u,6u);
        put32(dec+0x184u,picture);
        put32(dec+0x12cu,0x55u);
        put32(dec+0x820u,0x1234u);
        put32(dec+0x824u,0x5678u);
        put32(dec+0x848u,code);
        put32(dec+0x84cu,32u);
        put32(dec+0x868u,owner);
        put32(owner+0x40u,callbacks);
        put32(callbacks+0xcu,stubAddress(0));
        put32(callbacks+0x10u,0x5678u);
        put32(callbacks+0x14u,0x123450u);
        std::memcpy(mem(kData_StrSliceRange_t202),"r %d",5u);
        stubs().results[0]={123u,456u};
        const auto result=invoke<&_sceMpegPictureData0>(e,guest,kAddr__sceMpegPictureData0,::ga2::gptr<void>(dec));
        GA2T_CHECK(result==0u);
        GA2T_CHECK(get32(dec+0x820u)==0u && get32(dec+0x824u)==0u);
        GA2T_CHECK(get32(dec+0x12cu)==0u);
        GA2T_CHECK(get32(dec+0x848u)==0u && get32(dec+0x84cu)==32u);
        GA2T_CHECK(stubs().seen.size()==2u);
        for (const auto &call:stubs().seen)
            GA2T_CHECK(call.a0==owner && call.a2==0x5678u && call.gp==0x123450u);
        GA2T_CHECK(get(e.ctx,29u)==kStack && get(e.ctx,31u)==kReturn && e.preserved());
        for(uint32_t i=0;i<7u;++i)
            GA2T_CHECK(get64(kStack-0x80u+16u*i)==pattern(16u+i));
        GA2T_CHECK(get64(kStack-0x10u)==kReturn);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW752C05295);
}
GA2_END_DISC_NS
