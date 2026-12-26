#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if !GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct Config691 { uint32_t listedSlot, handleTableSlot, eventModeSlot, eventModeBytes; };
#if GA2_DISC_IS(ZETTAI)
constexpr Config691 k691{0x2cd9a8u,0x2b64c0u,0x2d4814u,0xf8u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Config691 k691{0x2e9fd0u,0x2d29c0u,0x2f0e68u,0xf8u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Config691 k691{0x2cf4c8u,0x2b7fc0u,0x2d6314u,0xf8u};
#else
constexpr Config691 k691{0x2eb080u,0x2d3a40u,0x2f1f28u,0x100u};
#endif

gptr<void> handleTable691()
{
    uint32_t table=load<uint32_t>(k691.handleTableSlot);
    if(table==0u){table=C00059(0x144cu).addr;Common_InitRaHandleTables_C00077(gptr<void>(table));store<uint32_t>(k691.handleTableSlot,table);}
    return gptr<void>(table);
}
gptr<void> eventMode691()
{
    uint32_t event=load<uint32_t>(k691.eventModeSlot);
    if(event==0u){event=C00059(k691.eventModeBytes).addr;AdvMode_CEventMode_CEventMode(gptr<void>(event));store<uint32_t>(k691.eventModeSlot,event);}
    return gptr<void>(event);
}
uint64_t sx691(uint32_t value){return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));}
uint32_t thumbnailHandle691()
{
    const auto table=handleTable691();
    const auto event=eventMode691();
    return HandleTable_GetValue(table,Game_GetTableWord14(event,3u));
}
}

// orig zettai 0x1ec2e8, mugen-1 0x2050a8, mugen-2 0x1edd90, eigou-2 0x205d10; cluster C07219
// Clear or update the two listed objects for one of the five supported event slots.
uint32_t C07219(gptr<void> self, uint64_t unused, int64_t mode, int64_t index, gptr<const uint32_t> params)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x60u);
    for(unsigned i=0;i<8u;++i)w114::save(frame,0x10u+i*8u,16u+i);
    w114::save(frame,0x50u,30u);
    w114::save(frame,0x58u,w114::kRa);
    const uint32_t s=self.addr;

    if(static_cast<uint32_t>(index)-2u>=4u)
        return 4u;

    const uint32_t rawName=load<uint32_t>(params.addr);
    const uint32_t rawUser=load<uint32_t>(params.addr+4u);
    const uint64_t nameArg=sx691(rawName), userArg=sx691(rawUser);
    uint32_t rawFlag=0u, stack0=0u, stack4=0u;
    store<uint32_t>(frame.addr(),0u);
    store<uint32_t>(frame.addr()+4u,0u);
    if(index>=3){rawFlag=load<uint32_t>(params.addr+8u);}
    const uint32_t force=rawFlag!=0u?1u:0u;
    if(index>=4){stack0=load<uint32_t>(params.addr+0x0cu);store<uint32_t>(frame.addr(),stack0);}
    if(index>=5){stack4=load<uint32_t>(params.addr+0x10u);store<uint32_t>(frame.addr()+4u,stack4);}

    if(mode==0){
        store<uint32_t>(s+4u,load<uint32_t>(s+4u)|4u);
        Game_ClearListedKeyOfTwo(gptr<void>(load<uint32_t>(k691.listedSlot)));
        Game_RequestThumbnail_C04138(gptr<void>(thumbnailHandle691()),nameArg,userArg,1u);
        Game_ClearListedMask2OfTwo(gptr<void>(load<uint32_t>(k691.listedSlot)));
    }

    if(Game_AllListedNodesStateOnePair(gptr<void>(load<uint32_t>(k691.listedSlot)),1)==0u){
        if(Game_GetBit0Of16_6(self)!=0u)
            (void)Cg_SetVisible(gptr<void>(load<uint32_t>(s+0x34u)),gptr<void>(load<uint32_t>(s+0x38u)),1);
        return 1u;
    }

    const uint32_t handle=thumbnailHandle691();
    C04128(gptr<void>(handle),nameArg,rawUser,force,stack0,stack4);
    store<uint32_t>(s+4u,load<uint32_t>(s+4u)&~4u);
    (void)Cg_SetVisible(gptr<void>(load<uint32_t>(s+0x34u)),gptr<void>(load<uint32_t>(s+0x38u)),0);
    return 0u;
}
GA2_END_DISC_NS
#endif
