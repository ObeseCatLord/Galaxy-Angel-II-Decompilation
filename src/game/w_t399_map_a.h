#pragma once
// C02559: Zettai and Mugen-2 map-view manager update.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
namespace w399mapa {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t gameSlot=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
constexpr uint32_t frameworkSlot=GA2_DISC_IS(ZETTAI)?0x2d3be4:0x2d56e4;
constexpr uint32_t viewSlot=GA2_DISC_IS(ZETTAI)?0x2b6640:0x2b8140;
constexpr uint32_t groupTable=GA2_DISC_IS(ZETTAI)?0x2e3030:0x2e4cd0;
inline gptr<void> ptr(uint32_t address) { return gptr<void>(address); }
inline uint32_t game() { return load<uint32_t>(gameSlot); }
inline uint32_t member(uint32_t base,uint32_t offset) { return load<uint32_t>(base+offset); }
inline uint64_t signedWord(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
inline uint32_t currentRecord()
{
    const uint32_t g=game();
    return Game_GetTableWord174(ptr(g),load<int32_t>(g+0x544));
}
inline uint32_t framework()
{
    uint32_t f=load<uint32_t>(frameworkSlot);
    if (!f) {
        f=C00059(0xc8).addr;
        CFramework_Init_C00296(ptr(f));
        store<uint32_t>(frameworkSlot,f);
    }
    return f;
}
inline gptr<void> controls() { return Common_ElementAddr50(ptr(framework()),0); }
inline int32_t pressed(gptr<void> controls,int32_t key)
{
    const int32_t index=Game_GetIndexIfWord71C(ptr(game()),key);
    return Common_DispatchKeyToObjects_C00361(controls,index);
}
inline int32_t held(gptr<void> controls,int32_t key)
{
    const int32_t index=Game_GetIndexIfWord71C(ptr(game()),key);
    return Common_DispatchKeyToObjectsSlot18_C00362(controls,index);
}
inline int32_t active(uint32_t p)
{
    return p && member(p,0x364) && load<int32_t>(p+0x1d0)>0;
}
inline uint32_t mapObject() { return member(game(),0x530); }
inline uint32_t cameraArray() { return member(load<uint32_t>(viewSlot),0xc); }
inline uint32_t camera() { return member(cameraArray(),0); }
inline uint32_t modeObject() { return member(game(),0x52c); }
inline void visibility(int64_t on) { Game_SetFlagBit1(ptr(mapObject()),on); }
inline void sound(uint32_t id) { Game_UpdateModelVoice_C06833(ptr(id),0); }
inline void begin(gptr<void> self,uint32_t target,uint32_t state,float time)
{
    (void)Game_BeginObjState24(self,target,state,0,time);
}
inline int32_t allowed(uint32_t base,uint32_t flag)
{
    return base<6u || (!flag && base-0x32u<7u) || base-0x3cu<10u;
}
}

// orig zettai 0x1a0c30, mugen-2 0x1a26d0; cluster C02559
// UNVERIFIED: the coordinator will exercise the state paths with synthetic fixtures.
inline void updateMap399(::ga2::gptr<void> self,float dt)
{
    using namespace w399mapa;
    ::ga2::GuestFrame frame(0x60);
    for (unsigned i=0;i<5;++i) w114::save(frame,0x20+8*i,16+i);
    w114::save(frame,0x48,31);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x50,ctx->f[20]);
    store<float>(frame.addr()+0x58,ctx->f[21]);
    struct Restore { uint32_t frame; R5900Context *ctx; ~Restore() {
        ctx->f[20]=load<float>(frame+0x50); ctx->f[21]=load<float>(frame+0x58);
    }} restore{frame.addr(),ctx};
    ctx->f[20]=dt;
    const uint32_t p=self.addr;
    if (member(p,4)) return;
    const auto firstControls=controls();
    if (pressed(firstControls,7)) {
        if (Game_TestWord700Bit2(ptr(game()))) (void)Game_ClearFlag4AndRunHandlers_C01712(ptr(game()));
        else (void)Game_SetFlag4AndRunHandlers_C01711(ptr(game()));
    }
    bool clearRecord=true;
    if (!member(game(),0x5f8)) {
        if (Game_GetWord2F4(ptr(currentRecord()))==2) clearRecord=false;
        else if (Game_GetWord2F4(ptr(currentRecord()))==5) clearRecord=false;
    }
    if (clearRecord && member(currentRecord(),0xad0)) store<uint32_t>(currentRecord()+0xad0,0);
    const uint32_t state=member(p,0xc);
    store<uint32_t>(p+8,state);
    const float t02=::ga2::floatFromBits(0x3e4cccccu);
    const float t01=::ga2::floatFromBits(0x3dccccccu);
    switch (state) {
    case 0: {
        store<float>(p+0x38,1.f);
        visibility(static_cast<int64_t>(static_cast<int32_t>(member(p,0x30))));
        if (member(camera(),0x150)) break;
        Game_FindNearestEntryToCenter(self);
        const auto keys=controls();
        if (pressed(keys,5) && !held(keys,9) && !Game_GetFlagBit0(ptr(mapObject())) && !member(p,0x34)) {
            const uint32_t item=member(p,0x28);
            if (!active(item)) break;
            if (!member(item,0x338)) {
                const uint32_t base=static_cast<uint32_t>(Game_RangeBaseOfWord168(ptr(item)));
                if (!allowed(base,member(game(),0x54c))) break;
                begin(self,member(p,0x28),0,t02);
                (void)Game_SetFlag8AndRunHandlers_C01709(ptr(game()));
                visibility(0); sound(0x3d); store<uint32_t>(p+0xc,1);
                break;
            }
            const int32_t base=Game_RangeBaseOfWord168(ptr(item));
            if (base!=0x33 || !member(game(),0x54c)) sound(0x38);
            break;
        }
        if (pressed(keys,0x15) && !held(keys,9) && !Game_GetFlagBit0(ptr(mapObject())) && !member(p,0x34)) {
            const uint32_t item=member(p,0x28);
            if (!active(item)) break;
            if (!member(item,0x338)) {
                const uint32_t base=static_cast<uint32_t>(Game_RangeBaseOfWord168(ptr(item)));
                if (!allowed(base,member(game(),0x54c))) break;
                if (Game_GetWord8C(ptr(modeObject()))!=2) break;
                begin(self,member(p,0x28),3,t02);
                (void)Game_SetWord94IfZero_C02324(ptr(modeObject()),4);
                (void)Game_SetFlag8AndRunHandlers_C01709(ptr(game()));
                visibility(0); store<uint32_t>(p+0xc,3);
                break;
            }
            const int32_t base=Game_RangeBaseOfWord168(ptr(item));
            if (base!=0x33 || !member(game(),0x54c)) sound(0x38);
            break;
        }
        if (pressed(keys,0x21) && !held(keys,9) && !Game_GetFlagBit0(ptr(mapObject())) && !member(p,0x34)) {
            (void)Game_SetFlag8AndRunHandlers_C01709(ptr(game()));
            store<uint32_t>(p+0x28,0); sound(0x3d); store<uint32_t>(p+0xc,2);
            break;
        }
        if (Game_GetFlagBit0(ptr(mapObject())) && !member(p,0x34)) { store<uint32_t>(p+0xc,4); break; }
        if (pressed(keys,0x16) && !member(p,0x34)) {
            const uint32_t rec=currentRecord();
            const bool other=member(rec,0xaac)!=0;
            if (member(game(),other?0x7d0:0x7cc)) {
                visibility(0); sound(0x39); store<uint32_t>(p+0xc,other?10:8);
            }
        } else if ((pressed(keys,0x17) || member(p,0x34)==1) && active(member(p,0x28)) && member(game(),0x7d4)) {
            visibility(0);
            if (!member(p,0x34)) sound(0x39);
            store<uint32_t>(p+0x34,0); store<uint32_t>(p+0xc,6);
        }
        break;
    }
    case 1: case 2: {
        store<float>(p+0x38,1.f); visibility(0); Game_FindNearestEntryToCenterB(self);
        uint32_t selected=member(p,0x28);
        if (selected && !active(selected)) {
            (void)Game_ClearFlag8AndRunHandlers_C01710(ptr(game())); store<uint32_t>(p+0xc,0); break;
        }
        const auto keys=controls();
        if (!pressed(keys,5)) {
            if (pressed(keys,6)) {
                selected=member(p,0x28);
                if (active(selected)) begin(self,selected,0,t02);
                sound(0x62); (void)Game_ClearFlag8AndRunHandlers_C01710(ptr(game())); store<uint32_t>(p+0xc,0);
            }
            break;
        }
        const uint32_t cam=camera();
        if (!Game_HitTestGridCellOfWord510(ptr(game()),load<float>(cam),load<float>(cam+8))) break;
        selected=member(p,0x28);
        if (active(selected)) {
            if (member(selected,0x338)) sound(0x38);
            else {
                begin(self,selected,0,t02);
                const uint32_t target=member(p,0x2c);
                if (active(target)) {
                    const int32_t transition=Game_CheckRange168Transition(ptr(member(p,0x28)),load<int32_t>(target+0x168));
                    const uint32_t object=member(p,0x28), dest=member(p,0x2c);
                    if (!transition && member(dest,0x168)==member(object,0x168)) {
                        Game_SetSelectionLink_C06890(ptr(object),0,static_cast<int64_t>(static_cast<int32_t>(dest)));
                        const uint32_t after=member(p,0x28);
                        if (load<int32_t>(after+0x1dc)>0) Game_ClaimCurrentSceneRecord_C06848(ptr(after),0x31);
                    } else {
                        Game_SetSelectionLink_C06890(ptr(object),transition?2:3,static_cast<int64_t>(static_cast<int32_t>(dest)));
                        const uint32_t after=member(p,0x28);
                        if (load<int32_t>(after+0x1dc)>0) Game_ClaimCurrentSceneRecord_C06848(ptr(after),0);
                    }
                } else {
                    const uint32_t array=cameraArray();
                    const uint32_t index=Game_GetWord448(ptr(game()));
                    const uint32_t point=member(array,index*4);
                    const uint32_t object=member(p,0x28);
                    Game_SetPhaseAndVector_C06900(ptr(object),1,load<float>(point)*1000.f,load<float>(object+0x184),load<float>(point+8)*1000.f);
                    const uint32_t after=member(p,0x28);
                    if (load<int32_t>(after+0x1dc)>0) Game_ClaimCurrentSceneRecord_C06848(ptr(after),0);
                }
                sound(0x3e);
            }
        } else {
            const uint32_t target=member(p,0x2c);
            if (active(target)) {
                int32_t kind=3;
                if (member(game(),0x54c)) {
                    if (Game_RangeBaseOfWord168(ptr(target))==0x32 || Game_RangeBaseOfWord168(ptr(member(p,0x2c)))==0x33) kind=2;
                } else if (Game_RangeBaseOfWord168(ptr(target))==10) kind=2;
                Game_SetSelectionLinkOnSlots_C06820(ptr(game()),kind,static_cast<int64_t>(static_cast<int32_t>(member(p,0x2c))));
            } else {
                const uint32_t array=cameraArray();
                const uint32_t index=Game_GetWord448(ptr(game()));
                const uint32_t point=member(array,index*4);
                Game_SetPhaseAndVectorOnSlots_C06821(signedWord(game()),1,load<float>(point)*1000.f,load<float>(point+8)*1000.f);
            }
            sound(0x3e);
        }
        (void)Game_ClearFlag8AndRunHandlers_C01710(ptr(game())); store<uint32_t>(p+0xc,0);
        break;
    }
    case 3: {
        store<float>(p+0x38,1.f);
        const uint32_t visible=Game_GetWord8C(ptr(modeObject()))==5 ? member(p,0x30) : 0;
        visibility(static_cast<int64_t>(static_cast<int32_t>(visible)));
        if (!active(member(p,0x28))) {
            (void)Game_ClearFlag8AndRunHandlers_C01710(ptr(game())); store<uint32_t>(p+0xc,0); break;
        }
        const auto keys=controls();
        if ((pressed(keys,0x15) || pressed(keys,6)) && Game_GetWord8C(ptr(modeObject()))==5) {
            Game_ClearWord_C02586(ptr(camera()));
            (void)Game_SetWord94IfZero_C02324(ptr(modeObject()),3);
            (void)Game_ClearFlag8AndRunHandlers_C01710(ptr(game())); store<uint32_t>(p+0xc,0);
            break;
        }
        if (Game_GetFlagBit0(ptr(mapObject()))) {
            (void)Game_SetWord94IfZero_C02324(ptr(modeObject()),3);
            (void)Game_ClearFlag8AndRunHandlers_C01710(ptr(game())); store<uint32_t>(p+0xc,4);
        }
        break;
    }
    case 4:
        store<float>(p+0x38,1.f);
        Game_FindNearestEntryToCenter(self);
        if (Game_GetFlagBit0(ptr(mapObject()))) (void)Game_StoreReturnValue_C02585(ptr(camera()));
        else store<uint32_t>(p+0xc,0);
        break;
    case 5: case 7: case 9: {
        visibility(0);
        const uint32_t cam=camera();
        const float scale=::ga2::floatFromBits(0x3f4cccccu);
        const float bias=::ga2::floatFromBits(0xbfffffffu);
        const float height=load<float>(cam+4)*scale+bias;
        store<float>(cam+4,height);
        if (state==5) {
            ctx->f[20]=::ga2::fdivS(-height,10.f);
            (void)Game_StoreFloatToObjectD4_C02576(ptr(member(p,0x10)),ctx->f[20]);
            store<float>(p+0x38,ctx->f[20]);
            const uint32_t item=member(p,0x28);
            if (active(item)) begin(self,item,0,0.f);
        } else {
            const uint32_t item=currentRecord();
            begin(self,item,0,0.f);
            ctx->f[20]=::ga2::fdivS(-load<float>(cam+4),10.f);
            (void)Game_StoreFloatToObjectD4_C02576(ptr(member(p,0x10)),ctx->f[20]);
            store<float>(p+0x38,ctx->f[20]);
        }
        if (::ga2::floatFromBits(0x3f666666u)<Game_GetFloatD4ThroughPointer60_C07012(ptr(member(p,0x10)))) {
            ctx->f[20]=1.f;
            (void)Game_StoreFloatToObjectD4_C02576(ptr(member(p,0x10)),ctx->f[20]);
            store<float>(p+0x38,ctx->f[20]);
            Game_ClearWord_C02586(ptr(cam));
            if (state==5 && member(p,0x34) && active(member(p,0x28))) {
                (void)Game_SetFlag8AndRunHandlers_C01709(ptr(game()));
                store<uint32_t>(p+0xc,1); store<uint32_t>(p+8,1);
            } else if (state==5) {
                store<uint32_t>(p+0xc,0); store<uint32_t>(p+8,0);
            } else {
                store<uint32_t>(p+8,0); store<uint32_t>(p+0xc,0);
            }
        }
        break;
    }
    case 6: case 8: case 10: {
        ctx->f[21]=0.f;
        visibility(0);
        uint32_t item;
        if (state==6) item=member(p,0x28);
        else { item=currentRecord(); store<uint32_t>(p+0x28,item); }
        begin(self,item,0,t01);
        const uint32_t cam=camera();
        const float nextHeight=load<float>(cam+4)*::ga2::floatFromBits(0x3f4cccccu)+ctx->f[21];
        store<float>(cam+4,nextHeight);
        const float old=Game_GetFloatD4ThroughPointer60_C07012(ptr(member(p,0x10)));
        ctx->f[20]=old-::ga2::fdivS(ctx->f[20],t02);
        (void)Game_StoreFloatToObjectD4_C02576(ptr(member(p,0x10)),ctx->f[20]);
        store<float>(p+0x38,ctx->f[20]);
        if (Game_GetFloatD4ThroughPointer60_C07012(ptr(member(p,0x10)))<ctx->f[21]) {
            (void)Game_StoreFloatToObjectD4_C02576(ptr(member(p,0x10)),ctx->f[21]);
            store<float>(p+0x38,ctx->f[21]);
            const uint32_t next=state==6?3u:(member(item,0xaac)?2u:1u);
            Game_SetWordMember_C01697(ptr(game()),next);
        }
        break;
    }
    default:
        break;
    }
    const uint32_t group=mapObject();
    if (group) {
        store<uint64_t>(frame.addr(),load<uint64_t>(groupTable));
        store<uint64_t>(frame.addr()+8,load<uint64_t>(groupTable+8));
        store<uint32_t>(frame.addr()+0x10,load<uint32_t>(groupTable+0x10));
        for (uint32_t i=0;i<5;++i) {
            const uint32_t key=load<uint32_t>(frame.addr()+4*i);
            const uint32_t object=Game_FindObjectByWord16C(ptr(game()),key);
            const uint32_t keyAfter=load<uint32_t>(frame.addr()+4*i);
            Game_SetGroupBit_C06778(ptr(group),signedWord(keyAfter),active(object)?1:0);
        }
        if (!Game_GetBit1OfWordA8(ptr(group)) && Game_GetFlagBit0(ptr(group)))
            (void)Game_StartCgAndClearFlag_C01486(signedWord(group));
    }
}
GA2_END_DISC_NS
