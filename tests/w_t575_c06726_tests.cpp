#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf575=0x00980000u,kManager575=0x00981000u,kBlend575=0x00982000u;
constexpr uint32_t kOpenManager575[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kMode575=0x68u,kClear575=0x4cu,kResult575=0x19cu,kBlendSlot575=0x002b68f4u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kMode575=0x68u,kClear575=0x50u,kResult575=0x19cu,kBlendSlot575=0x002b83f4u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kMode575=0xa0u,kClear575=0x88u,kResult575=0x1d8u,kBlendSlot575=0x002d2df4u;
#else
constexpr uint32_t kMode575=0xa0u,kClear575=0x88u,kResult575=0x1d8u,kBlendSlot575=0x002d3e74u;
#endif
void case575(bool guest)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); t44idx::setupLibc();
    std::memset(mem(kSelf575),0,0x240u); std::memset(mem(kManager575),0,0x100u); std::memset(mem(kBlend575),0,0x30u);
    std::strcpy(reinterpret_cast<char *>(mem(kSelf575+(GA2_DISC_IS(ZETTAI)||GA2_DISC_IS(MUGEN_2)?0x9cu:0xd8u))),"scene.unsupported");
    put32(kSelf575+0x0cu,kManager575); put32(kSelf575+kMode575,0xfeedu); put32(kSelf575+kClear575,0xfaceu);
    put32(kSelf575+0x6cu,0xaaaaaaaa); put32(kSelf575+0xa4u,0xbbbbbbbb);
    put32(kOpenManager575[GA2_DISC],kManager575); put32(kBlendSlot575,kBlend575);
    invoke<&C06726>(e,guest,kAddr_C06726,gptr<void>(kSelf575));
    GA2T_CHECK(get32(kSelf575+kMode575)==(GA2_DISC_IS(MUGEN_2)?3u:2u));
    GA2T_CHECK(get32(kSelf575+kClear575)==0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    GA2T_CHECK(get32(kSelf575+0x6cu)==0u && get32(kSelf575+0xa4u)==0xbbbbbbbb);
#else
    GA2T_CHECK(get32(kSelf575+0xa4u)==0u && get32(kSelf575+0x6cu)==0xaaaaaaaa);
#endif
    GA2T_CHECK(get32(kSelf575+kResult575)==0u);
    GA2T_CHECK(get32(kBlend575)==1u && get32(kBlend575+4u)==1u);
    GA2T_CHECK(get32(kBlend575+8u)==0x80000000u);
    GA2T_CHECK(floatBitsOf(::ga2::load<float>(kBlend575+0x0cu))==floatBitsOf(0.5f));
    GA2T_CHECK(floatBitsOf(::ga2::load<float>(kBlend575+0x10u))==floatBitsOf(0.0f));
    GA2T_CHECK(get64(kStack-0x10u)==pattern(16u) && get64(kStack-8u)==kReturn);
    GA2T_CHECK(get(e.ctx,29u)==kStack && get(e.ctx,31u)==kReturn && e.preserved());
}
}
int runW575C06726(){const int before=::ga2test::counters().failures;case575(false);case575(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW575C06726);
}
GA2_END_DISC_NS
#endif
