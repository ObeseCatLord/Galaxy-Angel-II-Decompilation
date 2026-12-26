#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t kVtableWords[][3] = {
    {0x002d5d00u,0x002d5d40u,0x002d5d28u},
    {0x002f2518u,0x002f2558u,0x002f2540u},
    {0x002d7848u,0x002d7888u,0x002d7870u},
    {0x00300758u,0x00300798u,0x00300780u},
    {0x002f35d8u,0x002f3618u,0x002f3600u}
};
constexpr uint32_t kNames[][2] = {
    {0x002938a0u,0x00293918u},
    {0x002afd50u,0x002afdc8u},
    {0x002953b0u,0x00295428u},
    {0x002bdd98u,0x002bde10u},
    {0x002b0dd0u,0x002b0e48u}
};
constexpr uint32_t kCount = GA2_DISC == 3 ? 7u : 6u;
}

// orig zettai 0x1d4178, mugen-1 0x1ec3a8, mugen-2 0x1d5c18, eigou-1 0x1f6398, eigou-2 0x1ecf88; cluster C03369
// Construct the background manager, clear its fixed state, initialize shared resources, and register its two sorted nodes.
void C03369(gptr<void> self, uint32_t listHead)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kRa);
    const uint32_t s = self.addr;
    (void)Common_ConstructTaskBase_C00086(self,0x14u,0u);
    store<uint32_t>(s+0x24u,kVtableWords[GA2_DISC][1]);
    store<uint32_t>(s+0x2cu,kVtableWords[GA2_DISC][2]);
    store<uint32_t>(s+0x4cu,listHead);
    store<uint32_t>(s+0xa4u,kCount);
    store<uint32_t>(s+0xa8u,0xffffffffu);
    store<uint32_t>(s+0x48u,0u);
    store<uint32_t>(s+0x9cu,0u);
    store<uint32_t>(s+0xa0u,0xffffffffu);
    store<uint32_t>(s+0xc8u,0u);
    store<uint32_t>(s+0xccu,0u);
    store<uint32_t>(s+0xd0u,0u);
    store<uint32_t>(s+0x08u,kVtableWords[GA2_DISC][0]);
    for(uint32_t i=0;i<2u;++i) store<uint32_t>(s+0x50u+i*4u,0u);
    store<uint32_t>(s+0x90u,0u);
    store<uint32_t>(s+0x84u,0u); store<uint32_t>(s+0x80u,0u);
    for(uint32_t i=0;i<2u;++i) { store<uint32_t>(s+0x58u+i*8u,0u); store<uint32_t>(s+0x5cu+i*8u,0u); }
    const uint32_t z[]={0x68u,0x74u,0x70u,0x7cu,0x78u,0x8cu,0x88u,0x6cu};
    for(uint32_t off:z) store<uint32_t>(s+off,0u);
    for(uint32_t i=0;i<2u;++i) store<uint32_t>(s+0x94u+i*4u,0u);
    C03347();
    const gptr<void> first=Common_AllocSortedNode(gptr<void>(load<uint32_t>(s+0x4cu)),kNames[GA2_DISC][0],s,1u,0x320u);
    store<uint32_t>(s+0xccu,first.addr);
    const gptr<void> second=Common_AllocSortedNode(gptr<void>(load<uint32_t>(s+0x4cu)),kNames[GA2_DISC][1],s,1u,0x6a4u);
    store<uint32_t>(s+0xd0u,second.addr);
}
GA2_END_DISC_NS
