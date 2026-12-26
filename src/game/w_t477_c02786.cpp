#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t frameworkSlot=0x2f01e4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t frameworkSlot=0x2fe2e4u;
#else
constexpr uint32_t frameworkSlot=0x2f12a4u;
#endif
uint32_t ensureFramework()
{
    uint32_t framework=load<uint32_t>(frameworkSlot);
    if(!framework) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot,framework);
    }
    return framework;
}
}

// orig mugen-1 0x1bdfa0, eigou-1 0x1c3ac8, eigou-2 0x1beb38; cluster C02786
// Seek on a dispatched key, otherwise dispatch the stream's indexed byte and clear its current word on a miss.
int32_t C02786(gptr<uint32_t> stream)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,16u); w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u); w114::save(frame,0x18u,19u);
    w114::save(frame,0x20u,31u);
    const uint32_t streamAddr=stream.addr;

    const auto firstChild=Common_ElementAddr50(gptr<void>(ensureFramework()),0);
    if(firstChild.addr!=0u && Common_DispatchKeyToObjects_C00361(firstChild,0x26)!=0) {
        const uint32_t offset=Common_GetTableWord(stream,0);
        Common_SeekStream(stream,static_cast<int32_t>(offset));
        return 0;
    }

    const auto secondChild=Common_ElementAddr50(gptr<void>(ensureFramework()),0);
    if(secondChild.addr==0u)
        return 0;
#if GA2_DISC_IS(EIGOU_1)
    const int32_t key=Common_GetIndexedByte2B(gptr<void>(streamAddr),0u);
#else
    const int32_t key=Common_GetIndexedByte2(gptr<void>(streamAddr),0u);
#endif
    if(Common_DispatchKeyToObjects_C00361(secondChild,key)!=0)
        return 0;
    Common_SetStreamWord10(stream,0u);
    return 1;
}

GA2_END_DISC_NS
#endif
