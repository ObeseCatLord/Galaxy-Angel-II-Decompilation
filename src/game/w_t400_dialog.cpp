// Populate the event interface and select its text display mode.
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "ga2/data_addr_wave_t15.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/data_addr_wave_t104.h"
#include "common/w_t114_frame.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sceneSlot=0x2d3be8, settingsOffset=0x8b3c, rateTable=0x2e4628;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sceneSlot=0x2f01e8, settingsOffset=0x9d85, rateTable=0x301cf8;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t sceneSlot=0x2d56e8, settingsOffset=0x8b44, rateTable=0x2e62c8;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sceneSlot=0x2fe2e8, settingsOffset=0xae98, rateTable=0x310368;
#else
constexpr uint32_t sceneSlot=0x2f12a8, settingsOffset=0x9d89, rateTable=0x303128;
#endif
#if GA2_FAMILY_IS(A)
constexpr uint32_t nameOffset=0xa0, textOffset=0xd3, objectOffset=0x67c, modeOffset=0x88;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t nameOffset=0xcc, textOffset=0xff, objectOffset=0x6a8, modeOffset=0xb4;
#else
constexpr uint32_t nameOffset=0xa4, textOffset=0xd7, objectOffset=0x680, modeOffset=0x8c;
#endif
uint32_t interfaceObject400(uint32_t index)
{
    const auto table=t104::handleTable();
    const auto manager=t104::interfaceMgr();
    return HandleTable_GetValue(table,Game_GetTableWord4OrDefault(manager,index));
}
#if !GA2_FAMILY_IS(A)
uint32_t dialogResource400(int32_t key,int64_t subkey)
{
    uint32_t db=load<uint32_t>(kData_Ptr_ResourceDb_C04209_t166);
    if (!db) {
        db=C00059(0x154).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(kData_Ptr_ResourceDb_C04209_t166,db);
    }
    const uint32_t row=Game_FindIntMapValue3236(gptr<void>(db),key);
    if (!row) return 0;
    return Game_FindFixString30ByKey_C03218(gptr<void>(row),static_cast<uint32_t>(subkey),1).addr;
}
#endif
uint32_t scene400()
{
    uint32_t scene=load<uint32_t>(sceneSlot);
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot,scene);
    }
    return scene;
}
}
// orig zettai 0x1e0350, mugen-1 0x1f8900, mugen-2 0x1e1df8, eigou-1 0x202fd0, eigou-2 0x1f94e0; cluster C03597
void C03597(gptr<void> self,int64_t key,uint64_t flags,int64_t subkey,uint32_t style,
            gptr<const uint8_t> text,int64_t voice,uint32_t extra,int64_t immediate,
            uint32_t extraA,uint32_t extraB,uint64_t skipRelease,float duration)
{
#if GA2_FAMILY_IS(B)
    ::ga2::GuestFrame frame(0x70);
    constexpr uint32_t base=0x10, savedFloat=0x60, savedRa=0x58;
#else
    ::ga2::GuestFrame frame(0x80);
    constexpr uint32_t base=0x20, savedFloat=0x70, savedRa=0x68;
#endif
    const uint32_t entrySp=frame.addr()+(GA2_FAMILY_IS(B)?0x70u:0x80u);
    // A call-in has the formal arguments in guest memory; a direct native call need not.
    const bool stackArguments=load<uint32_t>(entrySp)==static_cast<uint32_t>(immediate) &&
        load<uint32_t>(entrySp+8)==extraA && load<uint32_t>(entrySp+16)==extraB &&
        load<uint32_t>(entrySp+24)==static_cast<uint32_t>(skipRelease);
    const auto stackWord=[&](uint32_t offset,uint32_t value) {
        return stackArguments?load<uint32_t>(entrySp+offset):value;
    };
    for (unsigned i=0;i<8;++i) w114::save(frame,base+8*i,16+i);
    w114::save(frame,base+0x40,30); w114::save(frame,savedRa,31);
    const float incomingF20=::ga2::g_env.ctx->f[20];
    store<float>(frame.addr()+savedFloat,incomingF20);
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::g_env.ctx->f[20]=duration;
#else
    (void)duration; (void)skipRelease;
#endif
    const uint32_t p=self.addr;
#if !GA2_FAMILY_IS(A)
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t oldKeyOffset=0xa8;
#else
    constexpr uint32_t oldKeyOffset=0x84;
#endif
    store<uint32_t>(p+oldKeyOffset,load<uint32_t>(p+0x6c));
#endif
    store<uint32_t>(frame.addr(),style);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(frame.addr()+4,static_cast<uint32_t>(voice));
#else
    store<uint32_t>(frame.addr()+4,text.addr);
#endif
    store<uint32_t>(frame.addr()+8,extra);
#if GA2_FAMILY_IS(A)
    store<uint32_t>(frame.addr()+0xc,load<uint32_t>(p+0x6c));
#endif
    const auto eventTable=t104::handleTable();
    const auto eventManager=t104::eventMode();
    const uint32_t eventHandle=Game_GetTableWord14(eventManager,1);
    constexpr uint32_t styleSlot=GA2_FAMILY_IS(B)?0xcu:0x10u;
    constexpr uint32_t styleMask=GA2_DISC_IS(EIGOU_1)?7u:3u;
    store<uint32_t>(frame.addr()+styleSlot,load<uint32_t>(frame.addr())&styleMask);
    const uint32_t event=HandleTable_GetValue(eventTable,eventHandle);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(frame.addr()+0xc,event);
    const uint32_t liveExtraB=(stackArguments || p+oldKeyOffset==entrySp+16)?load<uint32_t>(entrySp+16):extraB;
    store<uint32_t>(p+0x6ac,liveExtraB);
    store<uint32_t>(p+0x6b0,stackWord(8,extraA));
    if (!stackWord(24,static_cast<uint32_t>(skipRelease))) {
        Game_ReleaseSlot84(self);
        Common_ActivateAllSlots(gptr<void>(load<uint32_t>(kData_Ptr_ActivateSlotMgr_t104)));
    }
#elif GA2_FAMILY_IS(B)
    const uint32_t liveExtraB=(stackArguments || p+oldKeyOffset==entrySp+16)?load<uint32_t>(entrySp+16):extraB;
    store<uint32_t>(p+0x684,liveExtraB);
    store<uint32_t>(p+0x688,stackWord(8,extraA));
    Game_ReleaseSlot84(self);
#else
    (void)extraA; (void)extraB;
    Game_ReleaseSlot84(self);
#endif
    if (!Game_CopyAdvResourceText_C03587(gptr<char>(p+nameOffset),static_cast<int32_t>(key),static_cast<uint32_t>(flags))) key=-1;
    int32_t slot=-1;
#if GA2_DISC_IS(EIGOU_1)
    const auto currentEvent=[&] { return load<uint32_t>(frame.addr()+0xc); };
#else
    const auto currentEvent=[&] { return event; };
#endif
    if (currentEvent()) {
        slot=Game_FindSlotIndexByWord8(gptr<void>(currentEvent()),static_cast<int32_t>(key));
        if (subkey<0 && slot>=0) subkey=Game_LookupSlotValueByKey_C03463(gptr<void>(currentEvent()),key);
#if GA2_DISC_IS(EIGOU_1)
        if (slot==5) slot=-1;
#elif GA2_FAMILY_IS(B)
        if (slot==3) slot=-1;
#endif
    }
    uint32_t word=(load<uint32_t>(p+0x48)|0x10u)&~0x28u;
    store<uint32_t>(p+0x48,word);
#if GA2_FAMILY_IS(A)
    bool found=false;
    if (key>=0 && slot<0) found=Game_GetAdvResourceString_C07211(static_cast<int32_t>(key),static_cast<int32_t>(subkey)).addr!=0;
#else
    const bool found=dialogResource400(static_cast<int32_t>(key),subkey)!=0;
#endif
    word=load<uint32_t>(p+0x48);
    if (key>=0 && slot<0 && found && !(flags&0x20u)) word|=4u;
    else word&=~4u;
    store<uint32_t>(p+0x48,word);
    store<uint32_t>(p+0x70,static_cast<uint32_t>(subkey));
    store<uint32_t>(p+0x74,static_cast<uint32_t>(flags));
    word=load<uint32_t>(p+0x48)&~0x400u;
    store<uint32_t>(p+0x78,load<uint32_t>(frame.addr()));
    const uint32_t storedExtra=load<uint32_t>(frame.addr()+8);
#if GA2_DISC_IS(EIGOU_1)
    const auto textPointer=[&] { return text; };
#else
    const auto textPointer=[&] { return gptr<const uint8_t>(load<uint32_t>(frame.addr()+4)); };
#endif
    const auto copyText=textPointer();
    store<uint32_t>(p+0x80,storedExtra);
    store<uint32_t>(p+0x48,word); store<uint32_t>(p+0x6c,static_cast<uint32_t>(key));
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(p+0x7c,load<uint32_t>(frame.addr()+4));
#else
    store<uint32_t>(p+0x7c,static_cast<uint32_t>(voice));
#endif
    (void)Libc_strncpy(gptr<char>(p+textOffset),gptr<const char>(copyText.addr),0x400);
    store<uint8_t>(p+textOffset+0x400,0);
    float rate=0.f;
    if (!stackWord(0,static_cast<uint32_t>(immediate))) {
        const uint32_t settings=load<uint32_t>(scene400()+0x1c);
        const uint32_t speed=load<uint8_t>(settings+settingsOffset);
#if GA2_DISC_IS(EIGOU_1)
        if (0.f<duration && speed!=2) {
            const int32_t length=Game_ParseTextToScratch(textPointer());
            rate=length>0?::ga2::fdivS(duration,static_cast<float>(length)):load<float>(rateTable+4*speed);
        } else
#endif
#if GA2_DISC_IS(EIGOU_1)
        if (load<int32_t>(frame.addr()+4)<0 || speed!=0) {
#else
        if (voice<0 || speed!=0) {
#endif
            rate=load<float>(rateTable+4*speed);
        } else {
            const auto record=Common_GetRecordTarget(gptr<void>(load<uint32_t>(kData_RecordMgr_2b68ec)),static_cast<int32_t>(
#if GA2_DISC_IS(EIGOU_1)
                load<uint32_t>(frame.addr()+4)
#else
                static_cast<uint32_t>(voice)
#endif
            ));
            const float seconds=Common_GetU16At2Div60(record);
            ::ga2::g_env.ctx->f[20]=seconds;
            const int32_t length=Game_ParseTextToScratch(textPointer());
            rate=length>0?::ga2::fdivS(seconds,static_cast<float>(length))*load<float>(rateTable+0x10):load<float>(rateTable);
        }
    }
    Game_SetFloat1C18IfNotNegative(gptr<void>(load<uint32_t>(p+objectOffset)),rate);
    const uint32_t colorStyle=load<uint32_t>(frame.addr()+styleSlot);
#if GA2_DISC_IS(EIGOU_1)
    const bool pale=(colorStyle==1 || colorStyle==2 || colorStyle==4);
#else
    const bool pale=colorStyle==1 || colorStyle==2;
#endif
    Game_SetupTextEntries(gptr<void>(load<uint32_t>(p+objectOffset)),textPointer(),0x12,pale?0x80808080u:0x80000000u,0,0);
    uint32_t mode;
#if GA2_DISC_IS(EIGOU_1)
    const bool hasActive=Game_AnySlotObjectWord70Set(gptr<void>(currentEvent()))!=0;
#endif
    const uint32_t maskedStyle=load<uint32_t>(frame.addr()+styleSlot)&styleMask;
#if GA2_DISC_IS(EIGOU_1)
    if (maskedStyle==3) mode=12;
    else if (maskedStyle==2 || maskedStyle==4) mode=slot<0?13u:static_cast<uint32_t>(slot)+14u;
    else if (hasActive) mode=6;
    else if (slot<0) mode=(load<uint32_t>(p+0x48)&4u)?0u:6u;
    else mode=Game_GetBit9OfWord48(self)?3u:static_cast<uint32_t>(slot)+1u;
#else
    if (maskedStyle==3) mode=10;
    else if (maskedStyle==2) mode=slot<0?11u:static_cast<uint32_t>(slot)+12u;
    else if (slot<0) mode=(load<uint32_t>(p+0x48)&4u)?0u:4u;
    else mode=Game_GetBit9OfWord48(self)?2u:static_cast<uint32_t>(slot)+1u;
#endif
    const uint32_t savedStyle=load<uint32_t>(frame.addr()+styleSlot);
    store<uint32_t>(p+modeOffset,mode);
    store<uint32_t>(p+modeOffset+4,savedStyle==1?1u:0u);
    const uint32_t display=interfaceObject400(4);
#if GA2_FAMILY_IS(A)
    const int64_t oldKey=load<int32_t>(frame.addr()+0xc);
#else
    const int64_t oldKey=load<int32_t>(p+oldKeyOffset);
#endif
    int64_t force=1;
    if (oldKey==key && Game_GetWord1A8(gptr<void>(display)))
        force=load<int32_t>(p+modeOffset)==static_cast<int32_t>(Game_GetWord1AC(gptr<void>(display)))?0:1;
    store<uint32_t>(p+0x4c,1);
    C03592(self,force,static_cast<int32_t>(stackWord(0,static_cast<uint32_t>(immediate))));
    // The dialog may overlap the save area. Reload the guest frame after the final update.
    auto *ctx=::ga2::g_env.ctx;
    for(unsigned i=0;i<8;++i)
        ::ga2::abi::setScalarReg(ctx->r[16+i],load<uint64_t>(frame.addr()+base+8*i));
    ::ga2::abi::setScalarReg(ctx->r[30],load<uint64_t>(frame.addr()+base+0x40));
    ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(frame.addr()+savedRa));
    ctx->f[20]=load<float>(frame.addr()+savedFloat);
}
GA2_END_DISC_NS
