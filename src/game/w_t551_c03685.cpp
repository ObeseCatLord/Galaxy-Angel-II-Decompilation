// Replace the scene AXO, indexing valid atomic keys and retaining the remaining atomics.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t managerSlots[]{0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
}

// orig zettai 0x1e5320, mugen-1 0x1fda00, mugen-2 0x1e6dc8, eigou-1 0x208238, eigou-2 0x1fe5e0; cluster C03685
uint64_t C03685(gptr<void> self, uint64_t path)
{
    ::ga2::GuestFrame frame(0x50u);
    for(unsigned i=0;i<8u;++i) w114::save(frame,8u*i,16u+i);
    w114::save(frame,0x40u,31u);
    uint32_t manager=load<uint32_t>(load<uint32_t>(managerSlots[GA2_DISC])+4u);
    const uint32_t oldObjectBits=load<uint32_t>(self.addr+0x10u);
    const uint64_t oldObject=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(oldObjectBits)));
    Common_RemoveTreeEntryByObjectWrapper_C00431(gptr<void>(manager),oldObject);
    manager=load<uint32_t>(load<uint32_t>(managerSlots[GA2_DISC])+4u);
    const uint32_t axo=Common_LoadAxoByKeyTail_C00430(gptr<void>(manager),path).addr;
    store<uint32_t>(self.addr+0x10u,axo);
    if(axo==0u) return 0u;
    const uint32_t clump=load<uint32_t>(axo+4u);
    const uint32_t atomCount=load<uint32_t>(clump+0x1cu);
    uint32_t tailCount=0u;
    for(uint64_t i=0u;i<static_cast<uint64_t>(atomCount);++i) {
        const uint32_t atomic=AxlClumpGetAtomic(clump,i).addr;
        const int32_t key=load<int32_t>(load<uint32_t>(atomic+0x10u)+4u);
        if(key<0) {
            if(tailCount<0x40u) store<uint32_t>(self.addr+0x214u+4u*tailCount,atomic);
            ++tailCount;
            continue;
        }
        const int32_t row=key/10, column=key%10;
        if(row<0x10 && column<8) {
            const uint32_t cell=static_cast<uint32_t>(row*8+column);
            store<uint32_t>(self.addr+0x14u+4u*cell,atomic);
        } else {
            if(tailCount<0x40u) store<uint32_t>(self.addr+0x214u+4u*tailCount,atomic);
            ++tailCount;
        }
    }
    store<uint32_t>(self.addr+0x314u,tailCount<0x41u?tailCount:0x40u);
    return 1u;
}
GA2_END_DISC_NS
