#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t framework310=0x2f01e4u, handles310=0x2d29c0u, event310=0x2f0e68u;
#else
constexpr uint32_t framework310=0x2f12a4u, handles310=0x2d3a40u, event310=0x2f1f28u;
#endif
uint32_t framework()
{
    uint32_t p=load<uint32_t>(framework310);
    if (!p) {
        p=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(p));
        store<uint32_t>(framework310,p);
    }
    return p;
}
}
// orig mugen-1 0x205308, eigou-2 0x205f70; cluster C07316
// Move the selected event item, recolor the range and accept it on the third key.
uint32_t Game_ChangeEventSelection_C07316(gptr<void> self, uint64_t unused, int64_t direction,
                                        int64_t count, gptr<int32_t> range, gptr<int32_t> out)
{
    (void)unused;
    ::ga2::GuestFrame f(0x50u);
    for (unsigned i=0;i<9;++i) w114::save(f,8u*i,i==8?30u:16u+i);
    w114::save(f,0x48u,31u);
    if (count<3) return 4u;
    const int32_t key=load<int32_t>(range.addr), first=load<int32_t>(range.addr+4u),
                  last=load<int32_t>(range.addr+8u);
    auto selected=[&](){return load<int32_t>(self.addr+0xf8u);};
    auto set=[&](int32_t n){store<int32_t>(self.addr+0xf8u,n);};
    if (!direction) set(first);
    auto dispatch=[](int32_t keyIndex) {
        return Common_DispatchKeyToObjects_C00361(Common_ElementAddr50(gptr<void>(framework()),0),keyIndex);
    };
    if (dispatch(3)) {
        const int32_t n=static_cast<int32_t>(static_cast<uint32_t>(selected())-1u);
        set(n<first?last:n);
        (void)Common_C00842(0);
    } else if (dispatch(4)) {
        const int32_t n=static_cast<int32_t>(static_cast<uint32_t>(selected())+1u);
        set(last<n?first:n);
        (void)Common_C00842(0);
    }
    uint32_t handles=load<uint32_t>(handles310);
    if (!handles) {
        handles=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handles));
        store<uint32_t>(handles310,handles);
    }
    uint32_t event=load<uint32_t>(event310);
    if (!event) {
        event=C00059(0x100u).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(event310,event);
    }
    const uint32_t handle=Game_GetTableWord14(gptr<void>(event),3u);
    const uint32_t value=HandleTable_GetValue(gptr<void>(handles),handle);
    const uint32_t obj=Game_QueryEntry_C04146(gptr<void>(value),static_cast<uint64_t>(static_cast<int64_t>(key)));
    if (first<=last) {
        int32_t i=first;
        for (;;) {
            const uint32_t mgr=load<uint32_t>(self.addr+0x34u);
            const uint32_t part=Cg_FindPart(gptr<void>(mgr),gptr<void>(obj),i).addr;
            (void)Cg_SetColor(gptr<void>(load<uint32_t>(self.addr+0x34u)),gptr<void>(part),255u,255u,255u,0u);
            if (i==selected())
                (void)Cg_SetColor(gptr<void>(load<uint32_t>(self.addr+0x34u)),gptr<void>(part),255u,255u,255u,255u);
            if (i==last) break;
            ++i;
        }
    }
    if (dispatch(5)) {
        store<int32_t>(out.addr,selected());
        (void)Common_C00842(1);
        return 0u;
    }
    return 1u;
}
GA2_END_DISC_NS
#endif
