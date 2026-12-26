// Load an AXO animation and append its handles and optional motion resource.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t managerSlots[]{0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t frameworkSlots[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t resourceLists[]{0x590u,0x640u,0x590u,0x704u,0x640u};
constexpr uint32_t animationLists[]{0x5b0u,0x660u,0x5b0u,0x724u,0x660u};
constexpr uint32_t motionLists[]{0x5a0u,0x650u,0x5a0u,0x714u,0x650u};
uint32_t ensureFramework() {
    uint32_t p=load<uint32_t>(frameworkSlots[GA2_DISC]);
    if(p==0u) { p=C00059(0xc8u).addr; CFramework_Init_C00296(gptr<void>(p)); store<uint32_t>(frameworkSlots[GA2_DISC],p); }
    return p;
}
void append(uint32_t list,uint32_t value,const ::ga2::GuestFrame &frame,uint32_t local,uint32_t fullCallee) {
    const uint32_t position=load<uint32_t>(list+8u), end=load<uint32_t>(list+0xcu);
    store<uint32_t>(frame.addr()+local,value);
    if(position==end) {
        const auto valuePtr=frame.ptr<const uint32_t>(local);
        if(fullCallee==0u) C06328(gptr<void>(list),gptr<void>(position),valuePtr);
        else if(fullCallee==1u) C06329(gptr<void>(list),gptr<void>(position),valuePtr);
        else C06330(gptr<void>(list),gptr<void>(position),valuePtr);
    } else {
        if(position!=0u) store<uint32_t>(position,value);
        store<uint32_t>(list+8u,position+4u);
    }
}
}

// orig zettai 0x1637d0, mugen-1 0x16db98, mugen-2 0x165270, eigou-1 0x1709a8, eigou-2 0x16e6b8; cluster C01663
void C01663(gptr<void> self,uint64_t axoPath,uint64_t motionPath)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x10u,16u); w114::save(frame,0x18u,17u); w114::save(frame,0x20u,18u);
    w114::save(frame,0x28u,19u); w114::save(frame,0x30u,20u); w114::save(frame,0x38u,31u);
#else
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame,0x10u,16u); w114::save(frame,0x18u,17u); w114::save(frame,0x20u,18u);
    w114::save(frame,0x28u,19u); w114::save(frame,0x30u,20u); w114::save(frame,0x38u,21u); w114::save(frame,0x40u,31u);
#endif
    store<uint32_t>(frame.addr(),0u); store<uint32_t>(frame.addr()+4u,0u); store<uint32_t>(frame.addr()+8u,0u);
    constexpr uint32_t resourceSlot=GA2_DISC_IS(EIGOU_1)?4u:0u;
    constexpr uint32_t animationSlot=4u-resourceSlot;
#if GA2_DISC_IS(EIGOU_1)
    // Both null-motion branches land on append code, with all three local handles zero.
    if(motionPath==0u) {
        append(self.addr+resourceLists[GA2_DISC],0u,frame,resourceSlot,0u);
        append(self.addr+animationLists[GA2_DISC],0u,frame,animationSlot,1u);
        append(self.addr+motionLists[GA2_DISC],0u,frame,8u,2u);
        return;
    }
#endif
    uint32_t manager=load<uint32_t>(load<uint32_t>(managerSlots[GA2_DISC])+4u);
    const uint32_t axo=Common_LoadAxoByKeyTail_C00430(gptr<void>(manager),axoPath).addr;
    store<uint32_t>(frame.addr()+resourceSlot,axo);
    const uint32_t clump=load<uint32_t>(axo+4u);
    const uint32_t anim=AxlAnimCreate(gptr<void>(clump),ensureFramework()+0x2cu).addr;
    store<uint32_t>(frame.addr()+animationSlot,anim);
    append(self.addr+resourceLists[GA2_DISC],axo,frame,resourceSlot,0u);
    append(self.addr+animationLists[GA2_DISC],anim,frame,animationSlot,1u);
    if(motionPath!=0u) {
        manager=load<uint32_t>(load<uint32_t>(managerSlots[GA2_DISC])+4u);
        const uint32_t motion=Common_LoadModelResource_C00432(gptr<void>(manager),motionPath).addr;
        store<uint32_t>(frame.addr()+8u,motion);
        AxlAnimSetMotionData(gptr<void>(anim),gptr<void>(load<uint32_t>(motion)));
        append(self.addr+motionLists[GA2_DISC],motion,frame,8u,2u);
    }
}
GA2_END_DISC_NS
