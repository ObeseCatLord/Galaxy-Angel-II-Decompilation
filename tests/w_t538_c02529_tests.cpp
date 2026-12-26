#include "ga2gen.h"
#include "w_t181_support.h"
#include "ga2/data_addr_n5_b.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t owner=0x900000u, scene=0x910000u, sceneData=0x920000u, game=0x930000u;
constexpr uint32_t header=0x940000u, node=0x950000u, displayOwner=0x960000u;
constexpr uint32_t scenes[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t games[]{0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
constexpr uint32_t handles[]{0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t managers[]{0x660u,0xb00u,0x660u,0xc6cu,0xb00u};
void setup(Env &e,unsigned mapCase) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); seedDefaultHeap();
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,sceneData);
    put32(games[GA2_DISC],game); put32(game+managers[GA2_DISC],0x970000u); put32(0x970000u+0x180u,5u);
    put32(kData_RandomIndex,0u); put32(kData_RandomState+4u,37u);
    put32(game+(GA2_DISC_IS(EIGOU_1)?0x4f0u:GA2_FAMILY_IS(A)?0x448u:0x450u),3u);
    put32(handles[GA2_DISC],0x980000u);
    put32(owner+0x160u,0u); put32(owner+0x164u,header); put32(owner+0x168u,mapCase?node:0u);
    put32(node+8u,0u); put32(node+0xcu,0u); put32(node+0x10u,mapCase==2u?18u:17u); put32(node+0x14u,0u);
    put32(header+4u,mapCase?node:0u); put32(header+8u,0u); put32(header+0xcu,0u);
}
void one(bool guest,unsigned mapCase) {
    Env e; if(!e.ok)return; setup(e,mapCase);
    const uint32_t sp=static_cast<uint32_t>(get(e.ctx,29u));
    const uint64_t key=0x1122334455667788ull;
    const uint64_t out=invoke<&C02529>(e,guest,kAddr_C02529,gptr<void>(owner),uint64_t(displayOwner),17u,0x112233440000002aull,key);
    const uint32_t display=static_cast<uint32_t>(out);
    GA2T_CHECK(display>=kHeapBlock && display<kHeapBlock+0x40000u);
    if(display>=kHeapBlock && display<kHeapBlock+0x40000u) {
        GA2T_CHECK(get32(display+0x84u)==42u);
        GA2T_CHECK(get32(display+0x90u)==displayOwner);
        GA2T_CHECK(get32(display+0x94u)==static_cast<uint32_t>(key));
    }
    GA2T_CHECK(get(e.ctx,29u)==sp && e.preserved());
}
}
int runW538C02529(){ const int before=::ga2test::counters().failures; for(bool guest:{false,true}) { one(guest,1u); one(guest,0u); one(guest,2u); } return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW538C02529);
}
GA2_END_DISC_NS
