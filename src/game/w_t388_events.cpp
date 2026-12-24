// Event resource selection and scene panel updates.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
constexpr uint32_t handleSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t eventSlots[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t eventSizes[]{0xf8,0x100,0xf8,0x138,0x100};
constexpr uint32_t listSlots[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
gptr<void> ptr388(uint32_t p) { return gptr<void>(p); }
uint64_t sx388(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
uint32_t eventTarget388()
{
    uint32_t handles=load<uint32_t>(handleSlots[GA2_DISC]);
    if (!handles) {
        handles=C00059(0x144c).addr; Common_InitRaHandleTables_C00077(ptr388(handles));
        store<uint32_t>(handleSlots[GA2_DISC],handles);
    }
    uint32_t event=load<uint32_t>(eventSlots[GA2_DISC]);
    if (!event) {
        event=C00059(eventSizes[GA2_DISC]).addr; AdvMode_CEventMode_CEventMode(ptr388(event));
        store<uint32_t>(eventSlots[GA2_DISC],event);
    }
    return HandleTable_GetValue(ptr388(handles),Game_GetTableWord14(ptr388(event),1));
}
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1f5e60, eigou-1 0x2002b0, eigou-2 0x1f6a40; cluster C03572
uint32_t C03572(gptr<void> self,uint32_t type,uint32_t key)
{
    ::ga2::GuestFrame f(0x30);
    for(unsigned i=0;i<5;++i) w114::save(f,8*i,16+i);
    w114::save(f,0x28,31);
    store<uint32_t>(self.addr+0x54,type); store<uint32_t>(self.addr+0x58,key);
    C03420(ptr388(eventTarget388()),GA2_DISC_IS(EIGOU_1)?5:3,
        sx388(load<uint32_t>(self.addr+0x54)),sx388(load<uint32_t>(self.addr+0x58)),0,10);
    Game_ApplyMatchingCgEntry_C03460(ptr388(eventTarget388()),ptr388(load<uint32_t>(self.addr+0x50)),sx388(load<uint32_t>(self.addr+0x54)));
    (void)Cg_SetBit30(ptr388(load<uint32_t>(self.addr+0x48)),ptr388(load<uint32_t>(self.addr+0x50)),1);
    return 1;
}
#endif
// orig zettai 0x1eb690, mugen-1 0x204018, mugen-2 0x1ed138, eigou-1 0x20ff28, eigou-2 0x204c80; cluster C03765
uint32_t C03765(gptr<void> self,uint64_t mode,gptr<void> entries,int64_t count,uint64_t flags)
{
    ::ga2::GuestFrame f(0x50);
    for(unsigned i=0;i<8;++i) w114::save(f,8*i,16+i);
    w114::save(f,0x40,31);
    const uint32_t target=eventTarget388();
    if (!mode) {
        Game_ClearListedKeyOfTwo(ptr388(load<uint32_t>(listSlots[GA2_DISC])));
        Game_LoadSlotPairs50(ptr388(target));
        if (count>0) {
            int64_t remaining=count;
            uint32_t e=entries.addr;
            do {
                const int32_t index=load<int32_t>(e), type=load<int32_t>(e+4);
                if (type<0) Game_ClearIndexedPair_C03455(ptr388(target),index);
                else Game_SetAdvResourceSlot_C03418(ptr388(target),index,static_cast<uint32_t>(type),load<uint32_t>(e+0xc),1);
                remaining=static_cast<int32_t>(static_cast<uint32_t>(remaining)-1u);
                e+=0x14;
            } while (remaining!=0);
        }
        Game_ClearListedMask2OfTwo(ptr388(load<uint32_t>(listSlots[GA2_DISC])));
        store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)|4u);
    }
    if (!(load<uint32_t>(self.addr+4)&4u)) return 1;
    if (Game_AllListedNodesStateOnePair(ptr388(load<uint32_t>(listSlots[GA2_DISC])),1)) {
        if (count>0) {
            int64_t remaining=count;
            uint32_t e=entries.addr;
            do {
            const int32_t index=load<int32_t>(e), type=load<int32_t>(e+4);
            if (type<0) Game_RetirePanelSlot_C03421(ptr388(target),static_cast<uint32_t>(index),flags);
            else {
#if GA2_FAMILY_IS(A)
                C07198(ptr388(target),index,type,sx388(load<uint32_t>(e+0xc)),flags,load<int32_t>(e+0x10));
#else
                C03420(ptr388(target),index,sx388(static_cast<uint32_t>(type)),sx388(load<uint32_t>(e+0xc)),flags,load<int32_t>(e+0x10));
#endif
                if (load<uint32_t>(self.addr+0xb0)==static_cast<uint32_t>(type) &&
                    load<uint32_t>(self.addr+0xb8)==load<uint32_t>(e+8))
                    store<uint32_t>(self.addr+0xb4,load<uint32_t>(e+0xc));
            }
            remaining=static_cast<int32_t>(static_cast<uint32_t>(remaining)-1u);
            e+=0x14;
            } while (remaining!=0);
        }
        store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)&~4u);
        (void)Cg_SetVisible(ptr388(load<uint32_t>(self.addr+0x34)),ptr388(load<uint32_t>(self.addr+0x38)),0);
        return 0;
    }
    if (Game_GetBit0Of16_6(self))
        (void)Cg_SetVisible(ptr388(load<uint32_t>(self.addr+0x34)),ptr388(load<uint32_t>(self.addr+0x38)),1);
    return 1;
}
GA2_END_DISC_NS
