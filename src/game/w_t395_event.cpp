#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t handleSlots395[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t eventSlots395[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t eventSizes395[]{0xf8,0x100,0xf8,0x138,0x100};
constexpr uint32_t bgmSlots395[]{0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
uint32_t handles395()
{
    uint32_t p=load<uint32_t>(handleSlots395[GA2_DISC]);
    if (!p) {
        p=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(p));
        store<uint32_t>(handleSlots395[GA2_DISC],p);
    }
    return p;
}
uint32_t event395()
{
    uint32_t p=load<uint32_t>(eventSlots395[GA2_DISC]);
    if (!p) {
        p=C00059(eventSizes395[GA2_DISC]).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(p));
        store<uint32_t>(eventSlots395[GA2_DISC],p);
    }
    return p;
}
uint32_t eventObject395(uint32_t index)
{
    const uint32_t handles=handles395();
    const uint32_t event=event395();
    return HandleTable_GetValue(gptr<void>(handles),Game_GetTableWord14(gptr<void>(event),index));
}
}

// orig zettai 0x1f8c18, mugen-1 0x2121d0, mugen-2 0x1fa6c0, eigou-1 0x21e8f0, eigou-2 0x212f30; cluster C03974
// Apply the event's CG records and, when requested, update the BGM.
void C03974(gptr<void> records, uint64_t skipBgm)
{
    const uint32_t record=records.addr;
    int32_t bgmIndex=-1;
    uint32_t volume=0, bgmManager=0;
    {
        ::ga2::GuestFrame frame(0x50);
        for (unsigned i=0;i<7;++i) w114::save(frame,8*i,16+i);
        w114::save(frame,0x38,31);
        auto *ctx=::ga2::g_env.ctx;
        store<uint32_t>(frame.addr()+0x40,::ga2::bitsOfFloat(ctx->f[20]));
        const uint32_t first=eventObject395(0);
        const uint32_t secondHandles=handles395();
        const uint32_t secondEvent=event395();
        ctx->f[20]=0.f;
        const uint32_t second=HandleTable_GetValue(gptr<void>(secondHandles),
            Game_GetTableWord14(gptr<void>(secondEvent),1));
        C03376(0.f,0.f,gptr<void>(first),load<int16_t>(record),0,0);
        const float x=static_cast<float>(load<int16_t>(record+2));
        const float y=static_cast<float>(load<int16_t>(record+4));
        Game_UpdateCgPairAndStep_C03387(gptr<void>(first),x,y,0.f);
        C03377(gptr<void>(first),load<int16_t>(record+6));
#if GA2_FAMILY_IS(A)
        C07200(gptr<void>(second),gptr<void>(record+0x10));
#else
        C03425(gptr<void>(second),gptr<void>(record+0x10));
#endif
        (void)Game_UpdateRamblingCgEntry_C03714(gptr<void>(event395()),records);
        if (!skipBgm) {
            bgmIndex=load<int16_t>(record+8);
            if (bgmIndex>=0) {
                constexpr uint32_t divisor=GA2_FAMILY_IS(A)?100u:200u;
                volume=static_cast<uint32_t>(load<uint8_t>(record+0xa))*16383u/divisor;
                bgmManager=load<uint32_t>(bgmSlots395[GA2_DISC]);
            } else {
#if GA2_DISC_IS(ZETTAI)
                Game_FadeOutBgm_C06709(gptr<void>(load<uint32_t>(bgmSlots395[GA2_DISC])),0.5f);
#else
                Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(bgmSlots395[GA2_DISC])),0.5f);
#endif
            }
        }
        ctx->f[20]=::ga2::floatFromBits(load<uint32_t>(frame.addr()+0x40));
    }
    if (!skipBgm && bgmIndex>=0) {
#if GA2_DISC_IS(ZETTAI)
        (void)Game_SwitchBgmEntry_C06701(gptr<void>(bgmManager),bgmIndex,volume,volume,1,0.5f,0.f);
#else
        (void)Game_SwitchBgmEntry_C00696(gptr<void>(bgmManager),bgmIndex,volume,volume,1,0.5f,0.f);
#endif
    }
}
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
// orig zettai 0x1eb8d8, mugen-1 0x204260, mugen-2 0x1ed380, eigou-1 0x210170, eigou-2 0x204ec8; cluster C03766
// Decode event command words into the records passed to C03765.
uint32_t C03766(::ga2::gptr<void> self, uint64_t unused, uint64_t mode, int64_t opcode,
                int64_t count, ::ga2::gptr<const uint32_t> words)
{
    (void)unused;
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
#if GA2_FAMILY_IS(A)
    constexpr uint32_t frameSize=0x90, saveBase=0x40;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t frameSize=0xd0, saveBase=0x80;
#else
    constexpr uint32_t frameSize=0xa0, saveBase=0x50;
#endif
    ::ga2::GuestFrame frame(frameSize);
    for (unsigned i=0;i<8;++i) w114::save(frame,saveBase+8*i,16+i);
#if !GA2_FAMILY_IS(A)
    w114::save(frame,saveBase+0x40,30);
    w114::save(frame,saveBase+0x48,31);
#else
    w114::save(frame,saveBase+0x40,31);
#endif
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(frame.addr()+0x70,self.addr);
    store<uint32_t>(frame.addr()+0x74,static_cast<uint32_t>(mode));
#elif !GA2_FAMILY_IS(A)
    store<uint32_t>(frame.addr()+0x40,static_cast<uint32_t>(mode));
#endif
    uint32_t framework=load<uint32_t>(frameworks[GA2_DISC]);
    if (!framework) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworks[GA2_DISC],framework);
    }
    const auto controls=Common_ElementAddr50(gptr<void>(framework),0);
    const bool multi=opcode==0x19
#if GA2_DISC_IS(EIGOU_1)
        || opcode==0x70
#endif
        ;
    const bool single=(opcode>=0x1a && opcode<=0x1c)
#if GA2_DISC_IS(EIGOU_1)
        || opcode==0x71 || opcode==0x72
#endif
        ;
    if (!multi && !single) return 4;
    if (single && count==0) return 4;
    int32_t entries=1;
    if (multi) {
        const int32_t lowCount=static_cast<int32_t>(count);
        entries=lowCount/2;
#if GA2_DISC_IS(EIGOU_1)
        const int32_t minimum=opcode==0x70?5:3;
#else
        constexpr int32_t minimum=3;
#endif
        if(entries<minimum) entries=minimum;
    }
    const uint32_t singleWord=single?load<uint32_t>(words.addr):0;
    const uint32_t singleKey=single && count>=2?load<uint32_t>(words.addr+4):0;
    const int32_t fast=Common_AnyChildVfn08ByIndex_C00360(controls,0x10);
    uint32_t flags=0;
    if (!fast) {
        flags=1;
        const int32_t flagIndex=multi
#if GA2_DISC_IS(EIGOU_1)
            ? (opcode==0x70?10:6)
#else
            ? 6
#endif
            : 2;
        if (count>flagIndex) flags=load<uint32_t>(words.addr+4u*static_cast<uint32_t>(flagIndex));
    }
    uint32_t order=10;
    if (single) {
        if(count>=4) order=load<uint32_t>(words.addr+12);
#if !GA2_FAMILY_IS(A)
        else {
            const uint32_t raw=singleWord;
            const int32_t id=static_cast<int32_t>(raw)<0?static_cast<int32_t>(raw):static_cast<int32_t>(raw&0xffffu);
            order=Game_FindSlotIndexByWord8(gptr<void>(eventObject395(1)),id)<0?10u:50u;
        }
#endif
    }
    for (int32_t i=0;i<entries;++i) {
        const uint32_t word=single?singleWord:load<uint32_t>(words.addr+8u*static_cast<uint32_t>(i));
        const bool negative=static_cast<int32_t>(word)<0;
        const uint32_t type=negative?word:word&0xffffu;
        const uint32_t extra=negative?0:(word>>16)&0xffu;
        uint32_t slot=static_cast<uint32_t>(i);
        if(single) {
#if GA2_DISC_IS(EIGOU_1)
            slot=opcode==0x71?0:opcode==0x1b?1:opcode==0x1a?2:opcode==0x1c?3:4;
#else
            slot=opcode==0x1a?1:opcode==0x1b?0:2;
#endif
        }
#if GA2_DISC_IS(EIGOU_1)
        else if(opcode!=0x70) slot*=2;
#endif
        const uint32_t row=frame.addr()+static_cast<uint32_t>(i)*0x14u;
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t key=single?singleKey:load<uint32_t>(words.addr+8u*static_cast<uint32_t>(i)+4);
        store<uint32_t>(row,slot);
#else
        store<uint32_t>(row,slot);
        const uint32_t key=single?singleKey:load<uint32_t>(words.addr+8u*static_cast<uint32_t>(i)+4);
#endif
        store<uint32_t>(row+4,type);
        store<uint32_t>(row+8,extra);
        store<uint32_t>(row+12,key);
        store<uint32_t>(row+16,multi?10:order);
    }
#if GA2_DISC_IS(EIGOU_1)
    const gptr<void> actualSelf(load<uint32_t>(frame.addr()+0x70));
    const uint64_t actualMode=static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(frame.addr()+0x74)));
#elif !GA2_FAMILY_IS(A)
    const gptr<void> actualSelf=self;
    const uint64_t actualMode=static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(frame.addr()+0x40)));
#else
    const gptr<void> actualSelf=self;
    const uint64_t actualMode=mode;
#endif
    return C03765(actualSelf,actualMode,gptr<void>(frame.addr()),entries,
                  static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(flags))));
}
GA2_END_DISC_NS
