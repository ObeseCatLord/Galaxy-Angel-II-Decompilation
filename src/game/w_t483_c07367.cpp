#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t managerRootSlot=0x002d3bc0u;
constexpr uint32_t gateGlobal=0x002d3e70u;
constexpr uint32_t sceneSlot=0x002f12a8u;

uint32_t currentManager()
{
    const uint32_t root=load<uint32_t>(managerRootSlot);
    return load<uint32_t>(root);
}
uint32_t managerEntry(uint32_t object, uint32_t offset)
{
    const uint32_t table=load<uint32_t>(object+0x34u);
    return table+offset;
}
uint64_t callTwoArgEntry(uint32_t offset, uint64_t a1)
{
    const uint32_t object=currentManager();
    const uint32_t entry=managerEntry(object,offset);
    const int32_t adjust=static_cast<int32_t>(load<int16_t>(entry));
    const uint32_t target=load<uint32_t>(entry+4u);
    return ::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t)>(target,
        gptr<void>(object+static_cast<uint32_t>(adjust)),a1,static_cast<uint64_t>(object));
}
void callThreeArgEntry(uint32_t offset, uint64_t a1, uint64_t a2)
{
    const uint32_t object=currentManager();
    const uint32_t entry=managerEntry(object,offset);
    const int32_t adjust=static_cast<int32_t>(load<int16_t>(entry));
    const uint32_t target=load<uint32_t>(entry+4u);
    (void)::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t,uint64_t)>(target,
        gptr<void>(object+static_cast<uint32_t>(adjust)),a1,a2,static_cast<uint64_t>(object));
}
}

// orig eigou-2 0x149c10; cluster C07367
// Gate the current manager, then invoke the appropriate adjusted vtable entry and clear the scene word on failure.
void C07367(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,16u); w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u); w114::save(frame,0x18u,31u);

    const uint32_t gate=load<uint32_t>(self.addr+0x10u);
    if((load<uint32_t>(gate)&1u)==0u)
        return;
    if(Common_WordTailNonNegative(gptr<void>(load<uint32_t>(gateGlobal)))!=0u)
        return;

    const uint64_t first=callTwoArgEntry(0x40u,1u);
    if(static_cast<int64_t>(first)>=0) {
        (void)callTwoArgEntry(0x28u,0u);
        return;
    }

    uint32_t scene=load<uint32_t>(sceneSlot);
    if(scene==0u) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot,scene);
    }
    const uint32_t node=load<uint32_t>(scene+0x1cu);
    store<uint32_t>(node+8u,0u);
    (void)callThreeArgEntry(0x10u,1u,1u);
}

GA2_END_DISC_NS
#endif
