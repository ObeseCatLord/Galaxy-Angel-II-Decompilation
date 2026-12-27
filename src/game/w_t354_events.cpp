// Scene reference selection and event-mode resource transitions.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t handles354[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t events354[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};

uint32_t eventObject354(uint32_t index)
{
    const uint32_t handleSlot=handles354[GA2_DISC];
    uint32_t handles=load<uint32_t>(handleSlot);
    if (!handles) {
        handles=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handles));
        store<uint32_t>(handleSlot,handles);
    }
    const uint32_t eventSlot=events354[GA2_DISC];
    uint32_t event=load<uint32_t>(eventSlot);
    if (!event) {
        constexpr uint32_t size=GA2_DISC_IS(EIGOU_1)?0x138u:GA2_FAMILY_IS(A)?0xf8u:0x100u;
        event=C00059(size).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(eventSlot,event);
    }
    const uint32_t handle=Game_GetTableWord14(gptr<void>(event),index);
    return HandleTable_GetValue(gptr<void>(handles),handle);
}
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x147908, mugen-2 0x1481b0; cluster C06757
// Mark the selected scene row and replace its reference before updating the totals.
void C06757(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    const int32_t count=load<int32_t>(self.addr+0x40);
    if (count>0) {
        const uint32_t rows=load<uint32_t>(self.addr+0x58);
        for (int32_t i=0;i<count;++i)
            store<uint32_t>(rows+static_cast<uint32_t>(i)*0x7cu,
                            load<uint32_t>(self.addr+0x3c)==static_cast<uint32_t>(i)?1u:0u);
    }
    const uint32_t index=load<uint32_t>(self.addr+0x3c);
    const uint32_t value=load<uint32_t>(load<uint32_t>(self.addr+0x64)+index*0x9cu+0x98u);
    (void)Common_ReplaceReference_C00617(load<uint32_t>(self.addr+4),load<uint32_t>(self.addr+0x1c),value);
    Game_UpdateSceneWordTotal_C06745(self);
}
#endif

// orig zettai 0x1e99d8, mugen-1 0x2021b8, mugen-2 0x1eb480, eigou-1 0x20d738, eigou-2 0x202e20; cluster C03750
// Apply a packed resource selection to the event object's requested slot.
void C03750(gptr<void> self,int32_t slot,int64_t packed,uint32_t word)
{
    ::ga2::GuestFrame frame(0x50);
    for (unsigned i=0;i<8;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x40,30); w114::save(frame,0x48,31);
    const uint32_t raw=static_cast<uint32_t>(packed);
    const uint32_t object=eventObject354(1);
    if (packed<0) {
        Game_ClearIndexedPair_C03455(gptr<void>(object),slot);
        return;
    }
    const uint32_t suffix=load<int32_t>(self.addr+0x40)>0?3u:2u;
    Game_SetAdvResourceSlot_C03418(gptr<void>(object),slot,raw&0xffffu,word,suffix);
    if (load<uint32_t>(self.addr+0xb0)==(raw&0xffffu) &&
        load<uint32_t>(self.addr+0xb8)==((raw>>16)&0xffu))
        store<uint32_t>(self.addr+0xb4,word);
}

// orig zettai 0x1eb348, mugen-1 0x203b88, mugen-2 0x1ecdf0, eigou-1 0x20f690, eigou-2 0x2047f0; cluster C03760
// Dispatch the command record supplied in t0 when the argument count permits it.
uint32_t C03760(uint64_t unused0,uint64_t unused1,uint64_t unused2,int32_t count,gptr<uint32_t> args)
{
    (void)unused0; (void)unused1; (void)unused2;
    ::ga2::GuestFrame frame(0x40);
    for (unsigned i=0;i<6;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x30,31);
    if (count<2) return 4;
    const uint32_t slot=load<uint32_t>(args.addr);
    const int32_t index=load<int32_t>(args.addr+4);
    const uint32_t key=count>2?load<uint32_t>(args.addr+8):0x3e9u;
    const gptr<void> object(eventObject354(0));
    if (index<0) Game_DeleteBgModelAt_C03399(object,slot);
    else Game_SetBackgroundModel_C03397(object,slot,index,key);
    return 0;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1eec00, eigou-2 0x1ef7e0; cluster C07314
// Replace the current effect or update its transition bits when the resource key is unchanged.
void C07314(gptr<void> self,uint64_t key,int64_t force)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    const uint32_t previous=load<uint32_t>(self.addr+0x0c);
    const uint64_t previousRegister=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(previous)));
    if (force) {
        const uint32_t pending=load<uint32_t>(self.addr+0x14);
        if (pending) {
            Game_DestroyPanel_C03311(gptr<void>(pending),3);
            store<uint32_t>(self.addr+0x14,0);
        }
        if (previousRegister==key) return;
        store<uint32_t>(self.addr+0x0c,static_cast<uint32_t>(key));
        const uint32_t current=load<uint32_t>(self.addr+0x10);
        if (current) Game_DestroyPanel_C03311(gptr<void>(current),3);
        const auto effect=Game_CreateAdvEffect_C03407(load<uint32_t>(self.addr+8),key);
        store<uint32_t>(self.addr+0x10,effect.addr);
        return;
    }
    if (previousRegister==key) return;
    if ((key&0x10000u) || ((previous^key)&0xffffu)) {
        const uint32_t pending=load<uint32_t>(self.addr+0x14);
        if (pending) Game_DestroyPanel_C03311(gptr<void>(pending),3);
        store<uint32_t>(self.addr+0x0c,static_cast<uint32_t>(key));
        const uint32_t current=load<uint32_t>(self.addr+0x10);
        store<uint32_t>(self.addr+0x14,current);
        const auto effect=Game_CreateAdvEffect_C03407(load<uint32_t>(self.addr+8),key);
        store<uint32_t>(self.addr+0x38,0);
        store<uint32_t>(self.addr+0x10,effect.addr);
        store<uint32_t>(self.addr+0x4c,0x3f199999u);
        if (current) Game_SetBit0ClearWordA0(gptr<void>(current),0);
        return;
    }
    const gptr<void> current(load<uint32_t>(self.addr+0x10));
    const int64_t bit4=(key&0x20000u)?0:((key&0x40000u)?1:0);
    const int64_t bit1=(key&0x20000u)?1:0;
    Game_SetBit4OfWord0AndTimer(current,bit4,0);
    Game_SetBit1OfWord0AndTimer(current,bit1,0);
    if (static_cast<int64_t>(key)>0x7ffff)
        Game_SetFlagAndPickIndexByMask_C03321(current,static_cast<uint32_t>(key));
    store<uint32_t>(self.addr+0x0c,static_cast<uint32_t>(key));
}
#endif
GA2_END_DISC_NS
