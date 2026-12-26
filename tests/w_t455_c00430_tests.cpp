#include "ga2gen.h"
#include "w_t181_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests { namespace {
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t entry455[]={0x00117fd8u,0x001180f0u,0x00118058u,0x001180f0u,0x001180f0u};
constexpr uint32_t self455=0x00940000u,head455=0x00943000u,node455=0x00944000u,path455=0x00947000u,object455=0x00948000u;
void seed455(const char *key)
{
    std::memset(mem(self455),0,0x100u); std::memset(mem(head455),0,0x100u); std::memset(mem(node455),0,0x100u);
    put32(self455+0xcu,1u); put32(self455+8u,head455);
    put32(head455+4u,node455); put32(head455+8u,node455); put32(head455+0xcu,node455);
    put32(node455,1u); put32(node455+4u,head455); put32(node455+0x58u,object455);
    const size_t raw=std::strlen(key); const size_t n=raw<64u?raw:64u; std::memcpy(mem(node455+0x10u),key,n); *mem(node455+0x51u)=static_cast<uint8_t>(n);
}
void forward455(bool guest,const char *key,uint64_t pathArg)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    clearArena(); env.prepare(); seed455(key);
    if(pathArg!=0u) std::strcpy(reinterpret_cast<char *>(mem(path455)),key);
    const uint64_t result=t115test::invoke<&Common_LoadAxoByKeyTail_C00430>(env,guest,entry455[GA2_DISC],gptr<void>(self455),pathArg);
    GA2T_CHECK(result==object455);
    GA2T_CHECK(get32(self455+8u)==head455);
    GA2T_CHECK(t115test::get(env.ctx,29u)==kStack);
    GA2T_CHECK(get64(kStack-0x30u)==t115test::get(env.ctx,16u));
    GA2T_CHECK(get64(kStack-0x10u)==kReturn);
    GA2T_CHECK(env.preserved());
}
void upperPath455(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    clearArena(); env.prepare(); seed455("upper-bits.axo");
    std::strcpy(reinterpret_cast<char *>(mem(path455)),"upper-bits.axo");
    const uint64_t tagged=(uint64_t{1}<<32)|path455;
    const uint64_t result=t115test::invoke<&Common_LoadAxoByKeyTail_C00430>(env,guest,entry455[GA2_DISC],gptr<void>(self455),tagged);
    GA2T_CHECK(result==object455 && get32(self455+8u)==head455);
    GA2T_CHECK(t115test::get(env.ctx,29u)==kStack && get64(kStack-0x30u)==t115test::get(env.ctx,16u));
    GA2T_CHECK(get64(kStack-0x10u)==kReturn);
    GA2T_CHECK(env.preserved());
}
}
int runW455C00430(){const int before=::ga2test::counters().failures;for(bool guest:{false,true}){forward455(guest,"cached.axo",path455);forward455(guest,"",0u);forward455(guest,"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdefignored",path455);upperPath455(guest);}return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW455C00430);
}
#endif
GA2_END_DISC_NS
