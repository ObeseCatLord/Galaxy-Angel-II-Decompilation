#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t frameworkSlots[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t gameSlots[]{0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t textOwnerOff=0xeccu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr uint32_t textOwnerOff=0xce0u;
#else
constexpr uint32_t textOwnerOff=0x828u;
#endif
uint32_t framework466()
{
    uint32_t bank=load<uint32_t>(frameworkSlots[GA2_DISC]);
    if(!bank) {
        bank=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(bank));
        store<uint32_t>(frameworkSlots[GA2_DISC],bank);
    }
    return bank;
}
}

// orig zettai 0x1bc4b0, mugen-1 0x1be7a8, mugen-2 0x1bdf50, eigou-1 0x1c42d0, eigou-2 0x1bf340; cluster C02797
// Route a stream command through framework children and reset the selected text entry when dispatch accepts it.
uint32_t C02797(gptr<void> command)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2);
    w114::save(frame,0x18u,w114::kS3);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x20u,w114::kRa);

    const auto children=Common_ElementAddr50(gptr<void>(framework466()),0);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const int32_t route=children.addr ? Common_AnyChildVfn10_C00347(children,0x800u) : 0;
#else
    const int32_t route=children.addr ? Common_DispatchKeyToObjects_C00361(children,0x26) : 0;
#endif
    if(route) {
        const int32_t offset=static_cast<int32_t>(Common_GetTableWord(gptr<uint32_t>(command.addr),0));
        Common_SeekStream(gptr<uint32_t>(command.addr),offset);
        return 0u;
    }

    const auto dispatchChildren=Common_ElementAddr50(gptr<void>(framework466()),0);
    if(!dispatchChildren.addr) return 0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const int32_t byte=Common_GetIndexedByte2(command,0u);
    const int32_t key=Game_GetIndexIfWord71C(gptr<void>(load<uint32_t>(gameSlots[GA2_DISC])),byte);
#else
#if GA2_DISC_IS(EIGOU_1)
    const int32_t key=Common_GetIndexedByte2B(command,0u);
#else
    const int32_t key=Common_GetIndexedByte2(command,0u);
#endif
#endif
    if(Common_DispatchKeyToObjects_C00361(dispatchChildren,key)) {
        uint32_t game=load<uint32_t>(gameSlots[GA2_DISC]);
        uint32_t textOwner=load<uint32_t>(game+textOwnerOff);
        if(!Game_C01895(gptr<void>(textOwner))) return 0u;
        game=load<uint32_t>(gameSlots[GA2_DISC]);
        textOwner=load<uint32_t>(game+textOwnerOff);
        Game_ResetTextEntriesOfChild_C01896(gptr<void>(textOwner));
    }
    Common_SetStreamWord10(gptr<uint32_t>(command.addr),0u);
    return 1u;
}
GA2_END_DISC_NS
