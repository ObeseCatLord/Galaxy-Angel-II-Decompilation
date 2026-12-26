#include "ga2gen.h"
#include "ga2/bits.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kSelf=0x00980000u;
constexpr uint32_t kRecords=0x00981000u;
constexpr uint32_t kObjectA=0x00982000u;
constexpr uint32_t kObjectB=0x00982100u;
constexpr uint32_t kObjectC=0x00982200u;
constexpr uint32_t kDescA=0x00983000u;
constexpr uint32_t kDescB=0x00983100u;
constexpr uint32_t kDescC=0x00983200u;
constexpr uint32_t kEntry[5]={0x202710u,0x21be00u,0x2041b8u,0x228ab8u,0x21ce70u};

void initCg(uint32_t object,uint32_t desc,uint16_t duration,uint16_t end)
{
    std::memset(mem(object),0,0x100u);
    std::memset(mem(desc),0,0x40u);
    put32(object+8u,4u);
    put32(object+0x28u,desc);
    put32(object+0x2cu,0u);
    put32(desc+0x0cu,duration);
    put16(desc+0x0eu,end);
    put32(desc+0x14u,0u);
}

void setup(Env &e)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    std::memset(mem(kSelf),0,0x200u);
    std::memset(mem(kRecords),0,0x40u);
    put32(kSelf+0x48u,0u);
    put32(kSelf+0x50u,1u);
    put32(kSelf+0x58u,kObjectA);
    put32(kSelf+0x60u,1u);
    put32(kSelf+0x68u,kObjectB);
    put32(kSelf+0x70u,0xffffc001u);
    put32(kSelf+0x78u,kObjectC);
    for(uint32_t i=3u;i<7u;++i) {
        put32(kSelf+0x50u+i*0x10u,0u);
        put32(kSelf+0x58u+i*0x10u,0u);
        put32(kSelf+0x54u+i*0x10u,0x12340000u+i);
    }
    put32(kSelf+0x50u+7u*0x10u,0xffffffffu);
    put32(kSelf+0x58u+7u*0x10u,0x0098f000u);
    put32(kSelf+0x54u+7u*0x10u,0xabcdef01u);
    initCg(kObjectA,kDescA,30u,60u);
    initCg(kObjectB,kDescB,45u,90u);
    initCg(kObjectC,kDescC,20u,40u);

    put32(kRecords,3u);
    put16(kRecords+4u,0u); put16(kRecords+6u,0x0002u);
    put16(kRecords+8u,static_cast<uint16_t>(-7)); put16(kRecords+10u,19u);
    put16(kRecords+12u,1u); put16(kRecords+14u,0x0003u);
    put16(kRecords+16u,55u); put16(kRecords+18u,static_cast<uint16_t>(-23));
    put16(kRecords+20u,2u); put16(kRecords+22u,0x8003u);
    put16(kRecords+24u,static_cast<uint16_t>(-11)); put16(kRecords+26u,27u);
}

void runBothBranches(bool guest)
{
    Env e;
    GA2T_CHECK(e.ok);
    if(!e.ok) return;
    setup(e);
    const uint32_t sp=get(e.ctx,29u);
    (void)invoke<&C04131>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),gptr<const int32_t>(kRecords));

    GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
    const uint32_t frame=sp-0x60u;
    GA2T_CHECK(get64(frame+0x20u)==pattern(16u)&&get64(frame+0x28u)==pattern(17u));
    GA2T_CHECK(get64(frame+0x30u)==pattern(18u)&&get64(frame+0x38u)==pattern(19u));
    GA2T_CHECK(get64(frame+0x40u)==pattern(20u)&&get64(frame+0x48u)==pattern(21u));
    GA2T_CHECK(get64(frame+0x50u)==pattern(22u)&&get64(frame+0x58u)==kReturn);

    GA2T_CHECK(load<uint32_t>(frame)==0u&&load<uint32_t>(frame+4u)==0u);
    GA2T_CHECK(load<uint32_t>(frame+8u)==0u);
    for(uint32_t i=3u;i<8u;++i) GA2T_CHECK(load<uint32_t>(frame+i*4u)==1u);

    GA2T_CHECK(load<uint32_t>(kSelf+0x4cu)==1u);
    GA2T_CHECK(load<uint32_t>(kSelf+0x5cu)==2u);
    GA2T_CHECK(load<uint16_t>(kSelf+0x54u)==static_cast<uint16_t>(-7));
    GA2T_CHECK(load<uint16_t>(kSelf+0x56u)==19u);
    GA2T_CHECK(load<uint16_t>(kSelf+0x64u)==55u);
    GA2T_CHECK(load<uint16_t>(kSelf+0x66u)==static_cast<uint16_t>(-23));

    GA2T_CHECK(load<uint32_t>(kObjectA+0x30u)==::ga2::bitsOfFloat(30.0f*::ga2::floatFromBits(0x3c888888u)));
    GA2T_CHECK(load<uint32_t>(kObjectA+0x38u)==::ga2::bitsOfFloat(-7.0f));
    GA2T_CHECK(load<uint32_t>(kObjectA+0x3cu)==::ga2::bitsOfFloat(19.0f));
    GA2T_CHECK(load<uint32_t>(kObjectB+0x30u)==::ga2::bitsOfFloat(90.0f*::ga2::floatFromBits(0x3c888888u)));
    GA2T_CHECK(load<uint32_t>(kObjectB+0x38u)==::ga2::bitsOfFloat(55.0f));
    GA2T_CHECK(load<uint32_t>(kObjectB+0x3cu)==::ga2::bitsOfFloat(-23.0f));
    GA2T_CHECK((load<uint32_t>(kObjectB+0x10u)&0x700u)==0x100u);
    GA2T_CHECK(load<uint32_t>(kSelf+0x6cu)==1u);
    GA2T_CHECK(load<uint32_t>(kSelf+0x70u)==0xffffc001u&&load<uint32_t>(kSelf+0x78u)==kObjectC);
    GA2T_CHECK(load<uint32_t>(kObjectC+0x30u)==::ga2::bitsOfFloat(40.0f*::ga2::floatFromBits(0x3c888888u)));
    GA2T_CHECK(load<uint32_t>(kObjectC+0x38u)==::ga2::bitsOfFloat(-11.0f));
    GA2T_CHECK(load<uint32_t>(kObjectC+0x3cu)==::ga2::bitsOfFloat(27.0f));
    GA2T_CHECK((load<uint32_t>(kObjectC+0x10u)&0x700u)==0x700u);

    for(uint32_t i=3u;i<7u;++i) {
        GA2T_CHECK(load<uint32_t>(kSelf+0x4cu+i*0x10u)==0u);
        GA2T_CHECK(load<int32_t>(kSelf+0x50u+i*0x10u)==-1);
        GA2T_CHECK(load<uint32_t>(kSelf+0x58u+i*0x10u)==0u);
    }
    GA2T_CHECK(load<int32_t>(kSelf+0x50u+7u*0x10u)==-1);
    GA2T_CHECK(load<uint32_t>(kSelf+0x58u+7u*0x10u)==0x0098f000u);
    GA2T_CHECK(load<uint32_t>(kSelf+0x54u+7u*0x10u)==0xabcdef01u);
}

void runNoRecords(bool guest)
{
    Env e;
    GA2T_CHECK(e.ok);
    if(!e.ok) return;
    setup(e);
    put32(kRecords,0u);
    put32(kSelf+0x58u,0u);put32(kSelf+0x68u,0u);put32(kSelf+0x78u,0u);
    put32(kSelf+0x70u,0u);
    const uint32_t sp=get(e.ctx,29u);
    (void)invoke<&C04131>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),gptr<const int32_t>(kRecords));
    GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
    for(uint32_t i=0u;i<7u;++i) {
        GA2T_CHECK(load<int32_t>(kSelf+0x50u+i*0x10u)==-1);
        GA2T_CHECK(load<uint32_t>(kSelf+0x58u+i*0x10u)==0u);
    }
    GA2T_CHECK(load<int32_t>(kSelf+0x50u+7u*0x10u)==-1);
    GA2T_CHECK(load<uint32_t>(kSelf+0x58u+7u*0x10u)==0x0098f000u);
}
}}

namespace tests {
int runW690C04131()
{
    const int before=::ga2test::counters().failures;
    runBothBranches(false);runBothBranches(true);
    runNoRecords(false);runNoRecords(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW690C04131);
}
GA2_END_DISC_NS
#endif
