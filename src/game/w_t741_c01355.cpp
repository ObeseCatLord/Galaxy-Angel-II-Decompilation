#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
struct C01355Data {
    uint32_t sceneSlot, stateOff, selectedOff, stateCompareOff;
    uint32_t pageFlagOff, pageValueOff, pageState, pageFirst, pageSecond;
    uint32_t ownerSlot, updateListSlot, recordIndexOff, recordTableOff, frameBytes;
    uint32_t entry, selectedEntry, managerReturnEntry, managerNoEntry, managerDoneEntry;
};
constexpr C01355Data kC01355[5]={
    {0x2bcf40u,0xcf0u,0x148u,0xcf4u,0xd08u,0xd00u,0x2bcf30u,0x2bcf34u,0x2bcf38u,0x2b6640u,0x2bcf3cu,0x1f0u,0x124u,0x40u,0x1532e0u,0x159318u,0x151840u,0x1514c8u,0x120560u},
    {0x2d9444u,0xe2cu,0x1e4u,0xe30u,0xe44u,0xe3cu,0x2d9434u,0x2d9438u,0x2d943cu,0x2d2b40u,0x2d9440u,0x1f4u,0x128u,0x40u,0x157148u,0x15f728u,0x155590u,0x155228u,0x120778u},
    {0x2bea40u,0xcf0u,0x148u,0xcf4u,0xd08u,0xd00u,0x2bea30u,0x2bea34u,0x2bea38u,0x2b8140u,0x2bea3cu,0x1f0u,0x124u,0x40u,0x153bd0u,0x15adb0u,0x1520f0u,0x151d78u,0x1205e0u},
    {0x2e74e0u,0x1098u,0x1b0u,0x109cu,0x10b4u,0x10a8u,0x2e74d0u,0x2e74d4u,0x2e74d8u,0x2e0bc0u,0x2e74dcu,0x254u,0x158u,0x40u,0x159138u,0x1617a8u,0x157540u,0x157260u,0x120778u},
    {0x2da4ecu,0xe30u,0x1e8u,0xe34u,0xe48u,0xe40u,0x2da4dcu,0x2da4e0u,0x2da4e4u,0x2d3bc0u,0x2da4e8u,0x1f4u,0x128u,0x30u,0x157fe0u,0x160158u,0x1561b8u,0x155e98u,0x120778u}
};
uint32_t selectedVisible(uint32_t selector)
{
    return Game_TestVisibleOfSelectedRecord(gptr<void>(selector));
}
uint64_t invokeMethod(uint32_t managerSlot,uint32_t entryOff,uint32_t a1,uint32_t a2,uint32_t argc)
{
    const uint32_t manager=load<uint32_t>(managerSlot);
    const uint32_t object=load<uint32_t>(manager);
    const uint32_t entry=load<uint32_t>(object+0x34u)+entryOff;
    const int32_t adjust=load<int16_t>(entry);
    const uint32_t function=load<uint32_t>(entry+4u);
    const gptr<void> receiver(object+static_cast<uint32_t>(adjust));
    if(argc==1u) return ::ga2::call<uint64_t(gptr<void>,uint32_t)>(function,receiver,a1);
    if(argc==2u) return ::ga2::call<uint64_t(gptr<void>,uint32_t,uint32_t)>(function,receiver,a1,a2);
    return ::ga2::call<uint64_t(gptr<void>)>(function,receiver);
}
void setupPaging(const C01355Data &d,uint32_t scene,const ::ga2::GuestFrame &frame)
{
    if(load<uint32_t>(scene+d.pageFlagOff)!=0u) {
        const int32_t count=load<int32_t>(scene+d.pageValueOff);
        const int32_t quotient=count/4+1;
        const int32_t remainder=count%4+1;
        store<int32_t>(frame.addr(),quotient);
        store<int32_t>(frame.addr()+4u,remainder);
        store<uint32_t>(d.pageState,2u);
        store<int32_t>(d.pageFirst,quotient);
        store<int32_t>(d.pageSecond,remainder);
    } else {
        store<uint32_t>(d.pageState,1u);
    }
}

}
// orig zettai 0x1532e0, mugen-1 0x157148, mugen-2 0x153bd0, eigou-1 0x159138, eigou-2 0x157fe0; cluster C01355
// Update the Save/Load scene, dispatch its state-dependent vtable callbacks, and update its Cg list.
void CScene_SaveLoad_vfn_2_C01355(gptr<void>,float dt)
{
    const auto &d=kC01355[GA2_DISC];
    ::ga2::GuestFrame frame(d.frameBytes);
    if(d.frameBytes==0x30u) {
        w114::save(frame,0x10u,w114::kS0); w114::save(frame,0x18u,w114::kS1);
        w114::save(frame,0x20u,w114::kRa);
        store<uint32_t>(frame.addr()+0x28u,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    } else {
        w114::save(frame,0x10u,w114::kS0); w114::save(frame,0x18u,w114::kS1);
        w114::save(frame,0x20u,w114::kS2); w114::save(frame,0x28u,w114::kRa);
        store<uint32_t>(frame.addr()+0x30u,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    }
    C01349(gptr<void>(load<uint32_t>(d.sceneSlot)));
    const uint32_t scene=load<uint32_t>(d.sceneSlot);
    const int32_t state=load<int32_t>(scene+d.stateOff);

    if(state==3) {
        const uint32_t selector=load<uint32_t>(scene+d.selectedOff);
        if(selectedVisible(selector)==0u) {
            const uint64_t result=invokeMethod(d.ownerSlot,0x38u,1u,0u,1u);
            if(result!=0u) {
                (void)invokeMethod(d.ownerSlot,0x28u,0u,0u,1u);
            } else {
                const int32_t current=load<int32_t>(load<uint32_t>(d.sceneSlot)+d.stateCompareOff);
#if GA2_DISC_IS(EIGOU_1)
                if(current==state) (void)invokeMethod(d.ownerSlot,0x10u,1u,0u,2u);
                else if(current==5) (void)invokeMethod(d.ownerSlot,0x10u,10u,3u,2u);
#elif GA2_DISC_IS(EIGOU_2)
                if(current==4) (void)invokeMethod(d.ownerSlot,0x10u,1u,0u,2u);
#else
                if(current==state) (void)invokeMethod(d.ownerSlot,0x10u,1u,0u,2u);
#endif
            }
        }
        Cg_UpdateAll(dt,gptr<void>(load<uint32_t>(d.updateListSlot)));
        return;
    } else if(state!=2) {
        Cg_UpdateAll(dt,gptr<void>(load<uint32_t>(d.updateListSlot)));
        return;
    }

    const uint32_t selector=load<uint32_t>(scene+d.selectedOff);
    if(selectedVisible(selector)!=0u) {
        Cg_UpdateAll(dt,gptr<void>(load<uint32_t>(d.updateListSlot)));
        return;
    }
    C01347(gptr<void>(load<uint32_t>(d.sceneSlot)));
    setupPaging(d,load<uint32_t>(d.sceneSlot),frame);

    const uint64_t result=invokeMethod(d.ownerSlot,0x40u,1u,0u,1u);
    if(result==2u) {
        (void)invokeMethod(d.ownerSlot,0x28u,0u,0u,1u);
    } else {
        (void)invokeMethod(d.ownerSlot,0x10u,2u,
#if GA2_DISC_IS(EIGOU_2)
            3u,
#else
            2u,
#endif
            2u);
    }
    Cg_UpdateAll(dt,gptr<void>(load<uint32_t>(d.updateListSlot)));
}
GA2_END_DISC_NS
