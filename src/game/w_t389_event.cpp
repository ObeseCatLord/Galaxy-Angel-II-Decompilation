// Event resource request, transition, and panel-record handling.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
namespace w389_event {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t handleSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t eventSlots[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t eventSizes[]{0xf8,0x100,0xf8,0x138,0x100};

// The listing resolves these two independently on each use, including lazy allocation.
static uint32_t handles()
{
    const uint32_t slot=handleSlots[GA2_DISC];
    uint32_t value=load<uint32_t>(slot);
    if(value==0) {
        value=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(value));
        store<uint32_t>(slot,value);
    }
    return value;
}
static uint32_t eventMode()
{
    const uint32_t slot=eventSlots[GA2_DISC];
    uint32_t value=load<uint32_t>(slot);
    if(value==0) {
        value=C00059(eventSizes[GA2_DISC]).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(value));
        store<uint32_t>(slot,value);
    }
    return value;
}
static uint32_t eventResource()
{
    const uint32_t table=handles();
    const uint32_t event=eventMode();
    return HandleTable_GetValue(gptr<void>(table),Game_GetTableWord14(gptr<void>(event),1));
}

// Begin the requested resource transition. Records already reside in the guest frame.
static void beginEvent(gptr<void> self,uint32_t frame,uint32_t wordSlot,int32_t count)
{
    constexpr uint32_t listSlots[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
    store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)|4u);
    Game_ClearListedKeyOfTwo(gptr<void>(load<uint32_t>(listSlots[GA2_DISC])));
    const uint32_t owner=eventResource();
    Game_LoadSlotPairs50(gptr<void>(owner));
    Game_RequestAdvEventResource_C03374(gptr<void>(load<uint32_t>(frame+wordSlot+4)),
        load<int32_t>(frame+wordSlot+8),1);
    if(count>0) {
        const uint32_t destination=eventResource();
        for(int32_t i=0;i<count;++i) {
            const uint32_t record=frame+static_cast<uint32_t>(i)*0x14u;
            const int32_t type=load<int32_t>(record+4);
            if(type>=0)
                Game_SetAdvResourceSlot_C03418(gptr<void>(destination),load<int32_t>(record),
                    static_cast<uint32_t>(type),load<uint32_t>(record+12),1);
        }
    }
    Game_ClearListedMask2OfTwo(gptr<void>(load<uint32_t>(listSlots[GA2_DISC])));
}

// Apply completed records and retain the selected record's word.
static void applyRecords(gptr<void> self,uint32_t frame,int32_t count)
{
    if(count<=0) return;
    const uint32_t destination=eventResource();
    for(int32_t i=0;i<count;++i) {
        const uint32_t record=frame+static_cast<uint32_t>(i)*0x14u;
        const int32_t type=load<int32_t>(record+4);
        if(type<0) continue;
        const int64_t slot=load<int32_t>(record);
        const uint64_t key=static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(record+12)));
        const int32_t order=load<int32_t>(record+16);
#if GA2_FAMILY_IS(A)
        C07198(gptr<void>(destination),slot,type,key,0,order);
#else
        C03420(gptr<void>(destination),slot,static_cast<uint64_t>(static_cast<int64_t>(type)),key,0,order);
#endif
        if(load<uint32_t>(self.addr+0xb0)==load<uint32_t>(record+4) &&
           load<uint32_t>(self.addr+0xb8)==load<uint32_t>(record+8))
            store<uint32_t>(self.addr+0xb4,load<uint32_t>(record+12));
    }
}

// Read the transition arguments after the resource lists are ready.
static void startTransition(uint32_t frame,uint32_t wordSlot,uint64_t opcode,int64_t count)
{
    constexpr uint32_t frameworkSlots[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    const uint32_t slot=frameworkSlots[GA2_DISC];
    uint32_t framework=load<uint32_t>(slot);
    if(framework==0) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(slot,framework);
    }
    const auto controls=Common_ElementAddr50(gptr<void>(framework),0);
    const int32_t fast=Common_AnyChildVfn08ByIndex_C00360(controls,0x10);
    uint64_t mode=0;
    int64_t levels=0;
    float duration=0.5f, angle=0.f;
    if(count>=2) mode=static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(load<uint32_t>(frame+wordSlot)+4)));
    if(opcode==0x36 || opcode==0x54
#if GA2_DISC_IS(EIGOU_1)
       || opcode==0x6f
#endif
       ) {
        if(count>=3) duration=static_cast<float>(load<int32_t>(load<uint32_t>(frame+wordSlot)+8))*::ga2::floatFromBits(0x3a83126e);
        if(count>=4) levels=load<int32_t>(load<uint32_t>(frame+wordSlot)+12);
        if(count>=5) {
            const float radians=static_cast<float>(load<int32_t>(load<uint32_t>(frame+wordSlot)+16))*::ga2::floatFromBits(0x40490fda);
            angle=::ga2::fdivS(radians,180.f);
        }
    }
    if(fast!=0) duration*=0.25f;
    C03376(duration,angle,gptr<void>(load<uint32_t>(frame+wordSlot+4)),
           load<int32_t>(frame+wordSlot+8),mode,levels);
}

// Decode the 20-byte guest-frame records at zettai 0x1ea87c-0x1ea97c,
// mugen-1 0x2030bc-0x2031bc, mugen-2 0x1ec324-0x1ec424,
// eigou-1 0x20e85c-0x20e988 and eigou-2 0x203d24-0x203e24.
static int32_t decodeRecords(uint64_t opcode,int64_t count,gptr<const uint32_t> words,uint32_t frame)
{
    int32_t start=2, stride=2;
    if(opcode==0x36 || opcode==0x54) start=5;
    if(opcode==0x54) stride=3;
#if GA2_DISC_IS(EIGOU_1)
    if(opcode==0x6f) { start=5; stride=3; }
    const int32_t maximum=opcode==0x6f?5:3;
    const int32_t slotStride=opcode==0x6f?1:2;
#else
    constexpr int32_t maximum=3,slotStride=1;
#endif
    if(count<=start) return 0;
    const int32_t difference=static_cast<int32_t>(static_cast<uint32_t>(count)-static_cast<uint32_t>(start));
    int32_t total=difference/stride;
    if(total>maximum) total=maximum;
    for(int32_t i=0;i<total;++i) {
        const uint32_t input=words.addr+4u*static_cast<uint32_t>(start+i*stride);
        const uint32_t packed=load<uint32_t>(input);
        const uint32_t value=static_cast<int32_t>(packed)<0?packed:(packed&0xffffu);
        const uint32_t kind=static_cast<int32_t>(packed)<0?0u:((packed>>16)&0xffu);
        const uint32_t argument=load<uint32_t>(input+4);
        const uint32_t duration=(opcode==0x54
#if GA2_DISC_IS(EIGOU_1)
            || opcode==0x6f
#endif
            )?load<uint32_t>(input+8):10u;
        const uint32_t record=frame+static_cast<uint32_t>(i)*0x14u;
        store<uint32_t>(record,static_cast<uint32_t>(i*slotStride));
        store<uint32_t>(record+4,value);
        store<uint32_t>(record+8,kind);
        store<uint32_t>(record+12,argument);
        store<uint32_t>(record+16,duration);
    }
    return total;
}
}
// orig zettai 0x1ea7f8, mugen-1 0x203038, mugen-2 0x1ec2a0, eigou-1 0x20e7d8, eigou-2 0x203ca0; cluster C03755
// Request an event resource, then apply the records when its listed nodes are ready.
uint32_t C03755(::ga2::gptr<void> self,uint64_t unused,uint64_t pending,uint64_t opcode,
                int64_t count,::ga2::gptr<const uint32_t> words)
{
    using namespace w389_event;
    (void)unused;
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0xd0);
    constexpr uint32_t save=0x80,wordSlot=0x70;
#else
    ::ga2::GuestFrame frame(0xa0);
    constexpr uint32_t save=0x50,wordSlot=0x40;
#endif
    w114::save(frame,save,16); w114::save(frame,save+8,17);
    w114::save(frame,save+0x10,18); w114::save(frame,save+0x18,19);
    w114::save(frame,save+0x20,20); w114::save(frame,save+0x28,21);
    w114::save(frame,save+0x30,22); w114::save(frame,save+0x38,23);
    w114::save(frame,save+0x40,30); w114::save(frame,save+0x48,31);
    store<uint32_t>(frame.addr()+wordSlot,words.addr);
    if(count<=0) return 4;
    const uint32_t table=handles();
    const uint32_t resource=HandleTable_GetValue(gptr<void>(table),load<uint32_t>(self.addr+0x14));
    store<uint32_t>(frame.addr()+wordSlot+4,resource);
    const int32_t key=load<int32_t>(load<uint32_t>(frame.addr()+wordSlot));
    store<uint32_t>(frame.addr()+wordSlot+8,static_cast<uint32_t>(key));
    const int32_t records=decodeRecords(opcode,count,gptr<const uint32_t>(load<uint32_t>(frame.addr()+wordSlot)),frame.addr());
    if(pending==0) beginEvent(self,frame.addr(),wordSlot,records);
    if((load<uint32_t>(self.addr+4)&4u)==0)
        return Game_IsWordA4Final(gptr<void>(load<uint32_t>(frame.addr()+wordSlot+4))) ? 0u : 1u;
    constexpr uint32_t lists[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
    if(Game_AllListedNodesStateOnePair(gptr<void>(load<uint32_t>(lists[GA2_DISC])),1)) {
        startTransition(frame.addr(),wordSlot,opcode,count);
        applyRecords(self,frame.addr(),records);
        const uint32_t visible=load<uint32_t>(self.addr+4)&~4u;
        const uint32_t object=load<uint32_t>(self.addr+0x38);
        const uint32_t manager=load<uint32_t>(self.addr+0x34);
        store<uint32_t>(self.addr+4,visible);
        (void)Cg_SetVisible(gptr<void>(manager),gptr<void>(object),0);
        return 1;
    }
    if(Game_GetBit0Of16_6(self))
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x34)),
                            gptr<void>(load<uint32_t>(self.addr+0x38)),1);
    return 1;
}
GA2_END_DISC_NS
