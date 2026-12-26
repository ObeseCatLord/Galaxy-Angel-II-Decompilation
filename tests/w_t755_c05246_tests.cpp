#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kEntry[5]={0x24eac0u,0x2686c0u,0x250570u,0x275438u,0x269730u};
constexpr uint32_t kMpeg=0x00600000u,kDec=0x00602000u;
constexpr uint32_t kDescA=0x00604000u,kDescB=0x00604100u;
constexpr uint32_t kDescC=0x00604200u,kDescD=0x00604300u;

void seedEarlyExit()
{
    std::memset(mem(kMpeg),0,0x80u);
    std::memset(mem(kDec),0,0x900u);
    std::memset(mem(kDescA),0,0x100u);
    std::memset(mem(kDescB),0,0x100u);
    std::memset(mem(kDescC),0,0x100u);
    std::memset(mem(kDescD),0,0x100u);

    put32(kMpeg+0x40u,kDec);
    put32(kMpeg+0x08u,0x76543210u);
    put32(kDec+0x08u,1u);      // bypass decoder-start setup
    put32(kDec+0x878u,1u);     // return before IPU / DMA hardware paths
    put32(kDec+0x160u,0u);
    put32(kDec+0x184u,1u);     // _updateRefImage selects current image +0x1e0
    put32(kDec+0x1c8u,kDescA); put32(kDec+0x1ccu,kDescB);
    put32(kDec+0x1d8u,kDescC); put32(kDec+0x1dcu,kDescD);
    put32(kDec+0x1e8u,kDescA+0x80u); put32(kDec+0x1ecu,kDescB+0x80u);
    put32(kDec+0x1d0u,kDescC+0x80u); put32(kDec+0x1e0u,kDescD+0x80u);
    put32(kDec+0x1f0u,kDescA+0x80u);
}

void earlyExit(bool guest)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
    clearArena();
    e.prepare();
    seedEarlyExit();
    const uint32_t sp=get(e.ctx,29u);
    const uint64_t result=invoke<&_decodeOrSkipField>(
        e,guest,kEntry[GA2_DISC],gptr<void>(kMpeg),int32_t{0},int32_t{0});
    GA2T_CHECK(static_cast<int32_t>(result)==0);
    GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
    GA2T_CHECK(load<uint32_t>(kMpeg+0x08u)==0x76543210u);
    GA2T_CHECK(load<uint32_t>(kDec+0x130u)==0u);
    GA2T_CHECK(load<uint32_t>(kDec+0x878u)==1u);
}
}}

namespace tests {
int runW755C05246()
{
    const int before=::ga2test::counters().failures;
    earlyExit(false);
    earlyExit(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW755C05246);
}
GA2_END_DISC_NS
