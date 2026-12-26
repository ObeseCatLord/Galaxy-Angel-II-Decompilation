#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t owner=0x900000u,path=0x910000u;
void runCase(bool guest,uint32_t length)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(owner),0,0x80u);
    std::memset(mem(path),static_cast<int>('a'),length+1u);
    *mem(path+length)=0;
    const uint32_t entrySp=static_cast<uint32_t>(get(env.ctx,29u));
    const uint64_t s0=pattern(16u),s1=pattern(17u),s2=pattern(18u),s3=pattern(19u),ra=kReturn;
    const uint64_t key=0x1234567889abcdefull;
    const uint64_t result=invoke<&Game_LoadTextureAndOpenObject_C03383>(
        env,guest,kAddr_Game_LoadTextureAndOpenObject_C03383,gptr<void>(owner),gptr<const char>(path),0x12345678u,key);
    GA2T_CHECK(result==0u);
    GA2T_CHECK(get(env.ctx,29u)==entrySp);
    GA2T_CHECK(get64(entrySp-0x30u)==s0 && get64(entrySp-0x28u)==s1);
    GA2T_CHECK(get64(entrySp-0x20u)==s2 && get64(entrySp-0x18u)==s3 && get64(entrySp-0x10u)==ra);
    GA2T_CHECK(env.preserved());
}
void cases(bool guest) { runCase(guest,0x80u); runCase(guest,0x100u); }
}
int runW546C03383(){ const int before=::ga2test::counters().failures; for(bool guest:{false,true}) cases(guest); return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW546C03383);
}
#endif
GA2_END_DISC_NS
