// Synthetic cache allocation and derived unit initialization for t364.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t heaps[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
constexpr uint32_t textureSlots[]{0x2cca70u,0x2e8fc0u,0x2ce590u,0x2f7074u,0x2ea070u};
constexpr uint32_t modelSlots[]{0x2ccfacu,0x2e952cu,0x2ceaccu,0x2f75dcu,0x2ea5dcu};
constexpr uint32_t happyMain[]{0x2d5588u,0x2f1d00u,0x2d70d0u,0x2fff00u,0x2f2dc0u};
constexpr uint32_t happyCrest[]{0x2d5510u,0x2f1c78u,0x2d7058u,0x2ffe68u,0x2f2d38u};
constexpr uint32_t happyExtra[]{0x2d5570u,0x2f1ce8u,0x2d70b8u,0x2ffee8u,0x2f2da8u};
constexpr uint32_t trickMain[]{0x2d5468u,0x2f1bc0u,0x2d6fb0u,0x2ffda0u,0x2f2c80u};
constexpr uint32_t trickCrest[]{0x2d53f0u,0x2f1b38u,0x2d6f38u,0x2ffd08u,0x2f2bf8u};
constexpr uint32_t trickExtra[]{0x2d5450u,0x2f1ba8u,0x2d6f98u,0x2ffd88u,0x2f2c68u};
constexpr uint32_t object=0x900000u, path=0x910000u, block=0xb00000u;
constexpr uint32_t unit=GA2_DISC_IS(EIGOU_1)?0xba0u:(GA2_FAMILY_IS(A)?0x9b0u:0xaa0u);
void boot(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void unitCase(bool guest,bool happy) {
    Env env; if(!env.ok) return;
    boot(env);
    std::memset(mem(object),0xa5,0x1000);
    if(happy)
        invoke<&C02073>(env,guest,kAddr_C02073,gptr<void>(object));
    else
        invoke<&C02050>(env,guest,kAddr_C02050,gptr<void>(object));
    GA2T_CHECK(get32(object+8)==(happy?happyCrest:trickCrest)[GA2_DISC]);
    GA2T_CHECK(get32(object+0x24)==(happy?happyMain:trickMain)[GA2_DISC]);
    GA2T_CHECK(get32(object+0x2c)==(happy?happyExtra:trickExtra)[GA2_DISC]);
    for(uint32_t offset:{4u,8u,12u})
        GA2T_CHECK(get32(object+unit+offset)==0);
    for(uint32_t offset:{16u,20u})
        GA2T_CHECK(get32(object+unit+offset)==(happy?0u:0xa5a5a5a5u));
    GA2T_CHECK(get32(object+unit)==0xa5a5a5a5u);
    GA2T_CHECK(!guest || env.preserved());
}
void cacheCase(bool guest,bool texture) {
    Env env; if(!env.ok) return;
    boot(env);
    ::t36test::seedHeap(heaps[GA2_DISC],block,0x4000u);
    t44idx::setupLibc();
    t157test::seedStdio();
    const char missing[]="__t364_missing_fixture__.idx";
    std::memcpy(mem(path),missing,sizeof(missing));
    const uint32_t slot=(texture?textureSlots:modelSlots)[GA2_DISC];
    put32(slot,0x12345678u);
    uint32_t result=0;
    if(texture)
        result=static_cast<uint32_t>(invoke<&C01732>(env,guest,kAddr_C01732,gptr<const char>(path)));
    else
        invoke<&C01869>(env,guest,kAddr_C01869,gptr<const char>(path));
    const uint32_t cache=get32(slot);
    GA2T_CHECK(cache>=block && cache<block+0x4000u);
    if(texture) {
        GA2T_CHECK(result==cache);
        if(cache>=block && cache<block+0x4000u) {
            GA2T_CHECK(get32(cache+0x150)!=0);
            for(uint32_t i=0;i<3;++i)
                GA2T_CHECK(get32(cache+0x1c+0x38*i)==(0x100u|i));
        }
    } else if(cache>=block && cache<block+0x4000u) {
        GA2T_CHECK(get32(cache+0x84)==0 && get32(cache+0x88)==0 && get32(cache+0x8c)==0);
        GA2T_CHECK(get32(cache+0x94)==0 && get32(cache+0x98)==0 && get32(cache+0x9c)==0);
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW364Resources() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        unitCase(guest,true); unitCase(guest,false);
        cacheCase(guest,true); cacheCase(guest,false);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW364Resources);
}
GA2_END_DISC_NS
