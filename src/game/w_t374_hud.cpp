// Update the scene HUD lists from the current projection and selection.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

gptr<void> hudPtr(uint32_t address) { return gptr<void>(address); }

#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t hudSystemSlot = 0x2f7070, hudSceneSlot = 0x2fe2e8;
constexpr uint32_t hudMode = 0x4f0, hudActive = 0x3ec, hudCount = 0x208;
constexpr uint32_t hudMain = 0xb2c, hudFlags = 0x748;
constexpr uint32_t hudLists[] = {0x974,0xa04,0xa28,0xa4c,0xa70,0xadc,0xb00,0xab8,0xa94,0x998,0x9bc,0x9e0};
#else
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t hudSystemSlot = 0x2e8fbc, hudSceneSlot = 0x2f01e8;
#else
constexpr uint32_t hudSystemSlot = 0x2ea06c, hudSceneSlot = 0x2f12a8;
#endif
constexpr uint32_t hudMode = 0x450, hudActive = 0x3bc, hudCount = 0x204;
constexpr uint32_t hudMain = 0xa24, hudFlags = 0x668;
constexpr uint32_t hudLists[] = {0x86c,0x8fc,0x920,0x944,0x968,0x9d4,0x9f8,0x9b0,0x98c,0x890,0x8b4,0x8d8};
#endif

void hudVisible(uint32_t self, uint32_t offset, int32_t visible)
{
    Game_SetCgListVisible(hudPtr(self + offset), visible);
}

void hideHudLists(uint32_t self, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
        hudVisible(self, hudLists[i], 0);
}

#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t hudSceneFlag=0xaeb0, hudSystemTarget=0x5c4, hudSystemState=0x5fc;
constexpr uint32_t hudRecord=0x96c, hudPending=0x970, hudState=0x2f8074;
constexpr uint32_t hudStateWord=0x178, hudTypeWord=0x17c, hudScreenCount=0x214;
#else
constexpr uint32_t hudSystemTarget=0x524, hudSystemState=0x554;
constexpr uint32_t hudRecord=0x864, hudPending=0x868;
constexpr uint32_t hudStateWord=0x16c, hudTypeWord=0x178, hudScreenCount=0x208;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t hudSceneFlag=0x9d9c, hudState=0x2e9f84;
#else
constexpr uint32_t hudSceneFlag=0x9da0, hudState=0x2eb034;
#endif
#endif
constexpr uint32_t hudCountDenom=0x200;
constexpr uint32_t hudX=0x190, hudZ=0x198, hudScreenX=0x1b0, hudScreenY=0x1b4;
constexpr uint32_t hudPhase=0x174, hudTarget=0x168;
float hudFloat(uint32_t bits) { return ::ga2::floatFromBits(bits); }
uint32_t hudSystem() { return load<uint32_t>(hudSystemSlot); }
uint32_t hudScene()
{
    uint32_t scene=load<uint32_t>(hudSceneSlot);
    if(!scene) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(hudPtr(scene));
        store<uint32_t>(hudSceneSlot,scene);
    }
    return scene;
}
float hudWrappedAngle(::ga2::GuestFrame &frame, float phase)
{
    const float turn=hudFloat(0x40c90fdau), pi=hudFloat(0x40490fdau);
    const float fraction=Libc_modff(::ga2::fdivS(phase*turn,turn),::ga2::gptr<float>(frame.addr()));
    float angle=fraction*turn;
    if(pi<angle) angle=angle-turn;
    else if(angle<=-pi) angle=angle+turn;
    return angle;
}
void hudPositions(uint32_t self, uint32_t offset, float x, float y)
{
    Game_SetCgListPositions(hudPtr(self+offset),x,y);
}
void hudSelect(uint32_t self,uint32_t offset,int32_t index)
{
    Game_SelectCgListEntry(hudPtr(self+offset),index);
}
void hudProject(uint32_t self,::ga2::GuestFrame &frame)
{
    const uint32_t sp=frame.addr();
    const float scale=hudFloat(0x3a83126eu);
    store<float>(sp+0x10,load<float>(self+hudX)*scale);
    store<float>(sp+0x14,0.0f);
    store<float>(sp+0x18,load<float>(self+hudZ)*scale);
    store<float>(sp+0x1c,1.0f);
    const auto matrix=Game_FieldAddr4C0(hudPtr(hudSystem()));
    const ::ga2::gptr<float> point(sp+0x10);
    sceVu0ApplyMatrix(point,::ga2::gptr<float>(matrix.addr),point);
}
int32_t hudEntry(uint32_t self)
{
    const uint32_t state=load<uint32_t>(self+hudStateWord);
#if GA2_DISC_IS(EIGOU_1)
    if(state==1) return 2;
    if(state==2) return 1;
    if(state==0) return 3;
    return 4;
#else
    const uint32_t index=load<uint32_t>(self+0x16c);
    // The table has 71 entries; out-of-range values only position the lists.
    if(index>=0x47u) return -1;
    if(index<=1) {
        if(load<uint32_t>(self+hudTarget)==load<uint32_t>(hudSystem()+hudSystemState)) return 5;
        const uint32_t phase=load<uint32_t>(self+hudPhase);
        return phase==0?3:(phase==1?2:4);
    }
    if(index==10 || index==50 || index==51 || index==60 || index==70) {
        const uint32_t phase=load<uint32_t>(self+hudPhase);
        return phase==0?(GA2_DISC_IS(EIGOU_2)?3:1):(phase==1?2:4);
    }
    return -1;
#endif
}
void hudProjectedLists(uint32_t self,::ga2::GuestFrame &frame,int32_t &onScreen)
{
    const uint32_t sp=frame.addr();
    hudProject(self,frame);
    const float w=load<float>(sp+0x1c);
    if(w==0.0f) return;
    const float x=(::ga2::fdivS(load<float>(sp+0x10),w)-2048.0f)+320.0f;
    const float y=(::ga2::fdivS(load<float>(sp+0x14),w)-2048.0f)+240.0f;
    store<float>(self+hudScreenX,x);
    store<float>(self+hudScreenY,y);
    hudPositions(self,hudLists[0],x,y);
    hudSelect(self,hudLists[1],0);
    hudPositions(self,hudLists[1],load<float>(self+hudScreenX),load<float>(self+hudScreenY));
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t state=load<uint32_t>(self+hudStateWord);
    if(state==0) {
        hudSelect(self,hudLists[2],3);
        if(load<uint32_t>(self+hudTarget)==load<uint32_t>(hudSystem()+hudSystemState))
            hudSelect(self,hudLists[2],5);
    } else {
        const int32_t entry=hudEntry(self);
        if(entry>=0) hudSelect(self,hudLists[2],entry);
    }
#else
    const int32_t entry=hudEntry(self);
    if(entry>=0) hudSelect(self,hudLists[2],entry);
#endif
    for(unsigned i=2;i<9;++i)
        hudPositions(self,hudLists[i],load<float>(self+hudScreenX),load<float>(self+hudScreenY));
    const float sx=load<float>(self+hudScreenX), sy=load<float>(self+hudScreenY);
    if(-128.0f<=sx && sx<=768.0f && -128.0f<=sy && sy<=608.0f)
        onScreen=1;
    if(!load<uint32_t>(self+hudScreenCount) || load<int32_t>(self+hudCount)<=0)
        onScreen=0;
}

void hudColorLists(uint32_t self,::ga2::GuestFrame &frame,uint32_t flags,int32_t onScreen);
void hudFinish(uint32_t self,::ga2::GuestFrame &frame,uint32_t flags,int32_t onScreen);
} // namespace

// orig mugen-1 0x0018d3c0, eigou-1 0x001929d0, eigou-2 0x0018dee0; cluster C02190
// Update the projected HUD lists, their selection and their colors.
void C02190(::ga2::gptr<void> object)
{
    ::ga2::GuestFrame frame(0x2e0);
    w114::save(frame,0x270,16);
    w114::save(frame,0x278,17);
    w114::save(frame,0x280,18);
    w114::save(frame,0x288,19);
    w114::save(frame,0x290,20);
    w114::save(frame,0x298,21);
    w114::save(frame,0x2a0,22);
    w114::save(frame,0x2a8,23);
    w114::save(frame,0x2b0,30);
    w114::save(frame,0x2b8,31);
    ::ga2::store<float>(frame.addr()+0x2c0,::ga2::g_env.ctx->f[20]);
    ::ga2::store<float>(frame.addr()+0x2c8,::ga2::g_env.ctx->f[21]);
    ::ga2::store<float>(frame.addr()+0x2d0,::ga2::g_env.ctx->f[22]);
    struct RestoreFloats {
        uint32_t sp;
        ~RestoreFloats() {
            for(unsigned i=0;i<3;++i) ::ga2::g_env.ctx->f[20+i]=::ga2::load<float>(sp+0x2c0+8*i);
        }
    } restore{frame.addr()};
    const uint32_t self=object.addr;
    if(!self || !load<uint32_t>(self+hudActive) || load<int32_t>(self+hudCount)<=0) {
        hideHudLists(self,9);
        hudVisible(self,hudMain,0);
        return;
    }
    if(!Game_GetListEntryCount(hudPtr(self+hudLists[0]))) {
        store<uint32_t>(self+hudRecord,0);
        store<uint32_t>(self+hudPending,0);
    }
    const uint32_t mode=load<uint32_t>(hudSystem()+hudMode);
    if((mode==0 || mode==1) && load<uint32_t>(self+hudPending)) {
        uint32_t p=Game_FieldAddr500(hudPtr(hudSystem())).addr;
        float extent=load<float>(p);
        p=Game_FieldAddr500(hudPtr(hudSystem())).addr;
        const float other=load<float>(p+8);
        if(extent<other) {
            p=Game_FieldAddr500(hudPtr(hudSystem())).addr;
            extent=load<float>(p+8);
        }
        const float scale=extent==0.0f?hudFloat(0x3b83126eu) : ::ga2::fdivS(128.0f,extent);
        const float x=load<float>(self+hudX)*scale;
        const float z=load<float>(self+hudZ)*scale;
        const uint32_t scene=hudScene();
        const uint32_t sceneData=load<uint32_t>(scene+0x1c);
        const float positionY=load<uint32_t>(sceneData+hudSceneFlag)?(-z+80.0f)+36.0f:-z+80.0f;
        const uint32_t sys=hudSystem();
        bool useWave;
        if(load<uint32_t>(sys+hudMode)==0)
            useWave=load<uint32_t>(load<uint32_t>(sys+hudSystemTarget)+0x28)==self;
        else useWave=load<uint32_t>(sys+hudSystemState)==load<uint32_t>(self+hudTarget);
        const int32_t visible=!useWave || Common_LookupTable1024(
            hudWrappedAngle(frame,load<float>(sys+hudPhase)))>=-0.5f;
        hudVisible(self,hudMain,visible);
        hudPositions(self,hudMain,x+85.0f,positionY);
    } else hudVisible(self,hudMain,0);
    const uint32_t flags=load<uint32_t>(self+hudFlags);
    const uint32_t isSpecial=Game_IsWord16COneOrConst(hudPtr(self));
    const uint32_t selection=isSpecial?((flags&0xffu)+((flags&0x400u)?5u:0u)):0u;
    const uint32_t currentMode=load<uint32_t>(hudSystem()+hudMode);
    const uint32_t record=(currentMode==0 || (currentMode==3 && load<uint32_t>(hudState)))
        ?load<uint32_t>(self+hudRecord):0;
    if(!record) {
        hideHudLists(self,12);
        return;
    }
    int32_t onScreen=0;
    hudProjectedLists(self,frame,onScreen);
    hudSelect(self,hudLists[0],static_cast<int32_t>(selection));
    if(load<uint32_t>(hudState)) hudSelect(self,hudLists[9],static_cast<int32_t>(selection));
    Game_GetCgListColor(hudPtr(self+hudLists[0]),::ga2::gptr<uint8_t>(frame.addr()+0x20));
    hudColorLists(self,frame,flags&0xff00u,onScreen);
    hudFinish(self,frame,flags&0xff00u,onScreen);
}

namespace {
uint8_t hudByte(float value)
{
    return static_cast<uint8_t>(::ga2::cvtWS(value));
}
uint8_t hudUnsignedByte(float value)
{
    uint32_t word;
    if(2147483648.0f<=value)
        word=static_cast<uint32_t>(::ga2::cvtWS(value-2147483648.0f))|0x80000000u;
    else word=static_cast<uint32_t>(::ga2::cvtWS(value));
    return static_cast<uint8_t>(word);
}
void hudColor(uint32_t self,uint32_t offset,uint32_t color)
{
    Game_SetCgListColor(hudPtr(self+offset),color);
}
float hudPulse(::ga2::GuestFrame &frame)
{
    return Common_LookupTable1024(hudWrappedAngle(frame,load<float>(hudSystem()+hudPhase)));
}
void hudColorLists(uint32_t self,::ga2::GuestFrame &frame,uint32_t flags,int32_t onScreen)
{
    const uint32_t color=frame.addr()+0x20;
    if(flags&0x100u) {
        const float wave=hudPulse(frame);
        const uint8_t alpha=hudByte((wave*0.5f+0.5f)*128.0f);
        const uint32_t packed=0xffu|(uint32_t(alpha)<<24);
        store<uint32_t>(color,packed);
        const uint32_t mode=load<uint32_t>(hudSystem()+hudMode);
        if(mode==0) {
            hudVisible(self,hudLists[3],onScreen);
            hudColor(self,hudLists[3],load<uint32_t>(color));
        } else if(load<uint32_t>(hudState))
            hudColor(self,hudLists[10],load<uint32_t>(color));
    } else if(flags&0x200u) {
        const float wave=hudPulse(frame);
        const uint8_t alpha=hudByte((wave*0.5f+0.5f)*128.0f);
        store<uint32_t>(color,0xffffu|(uint32_t(alpha)<<24));
        const uint32_t mode=load<uint32_t>(hudSystem()+hudMode);
        if(mode==0) {
            hudVisible(self,hudLists[3],onScreen);
            hudColor(self,hudLists[3],load<uint32_t>(color));
        } else if(load<uint32_t>(hudState))
            hudColor(self,hudLists[10],load<uint32_t>(color));
    } else {
        hudVisible(self,hudLists[3],0);
        store<uint32_t>(color,0);
        hudColor(self,hudLists[10],0);
    }
#if GA2_DISC_IS(EIGOU_1)
    const bool pulseList=(flags&0x2800u)!=0;
#else
    const bool pulseList=(flags&0x800u)!=0;
#endif
    if(pulseList) {
        const float turn=hudFloat(0x40c90fdau), pi=hudFloat(0x40490fdau);
        const float scaled=::ga2::fdivS(load<float>(hudSystem()+hudPhase)*turn,1.5f);
        float angle=Libc_modff(::ga2::fdivS(scaled,turn),::ga2::gptr<float>(frame.addr()))*turn;
        if(pi<angle) angle=angle-turn;
        else if(angle<=-pi) angle=angle+turn;
        const float wave=Common_LookupTable1024(angle);
        const uint32_t rgb=(flags&0x800u)?0xffffb4u:0xffu;
        const uint8_t alpha=hudByte((wave*0.5f+0.5f)*80.0f+120.0f);
        store<uint32_t>(color,rgb|(uint32_t(alpha)<<24));
        const uint32_t mode=load<uint32_t>(hudSystem()+hudMode);
        if(mode==0) {
            hudColor(self,hudLists[4],load<uint32_t>(color));
            const float brightness=((Common_LookupTable1024(angle)*0.5f+0.5f)*hudFloat(0x3eccccccu))+hudFloat(0x3f4cccccu);
            Game_SetFloats60OfList_C01636(brightness,-1.0f,hudPtr(self+hudLists[4]));
            Game_SetTypeNibbleOfListObjects_C01639(hudPtr(self+hudLists[4]),1);
            hudVisible(self,hudLists[4],onScreen);
        } else if(load<uint32_t>(hudState)) {
            hudColor(self,hudLists[11],load<uint32_t>(color));
            Game_SetTypeNibbleOfListObjects_C01639(hudPtr(self+hudLists[11]),1);
        }
    } else {
        hudVisible(self,hudLists[4],0);
        store<uint32_t>(color,0);
        hudColor(self,hudLists[11],0);
    }
}
void hudFinish(uint32_t self,::ga2::GuestFrame &frame,uint32_t flags,int32_t onScreen)
{
    if(load<uint32_t>(hudSystem()+hudMode)==3) return;
    hudVisible(self,hudLists[0],onScreen);
    hudVisible(self,hudLists[1],onScreen);
    hudVisible(self,hudLists[2],onScreen);
    const bool matches=load<uint32_t>(self+hudTarget)==load<uint32_t>(hudSystem()+hudSystemState);
#if GA2_DISC_IS(EIGOU_2)
    if(matches) {
        const uint32_t scene=hudScene();
        const uint32_t sceneData=load<uint32_t>(scene+0x1c);
        hudVisible(self,hudLists[5],load<uint32_t>(sceneData+0x9d98)!=0x30003u?onScreen:0);
    } else hudVisible(self,hudLists[5],0);
#else
    hudVisible(self,hudLists[5],matches?onScreen:0);
#endif
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t firstType=0x10;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t firstType=0x10;
#else
    constexpr uint32_t firstType=2;
#endif
    hudVisible(self,hudLists[6],(load<uint32_t>(self+hudTypeWord)&firstType)?onScreen:0);
    hudVisible(self,hudLists[7],(load<uint32_t>(self+hudTypeWord)&4u)?onScreen:0);
    hudVisible(self,hudLists[8],0);
    const float angle=Game_AngleOfFloatPair_C01939(hudPtr(self));
    Game_SetCgListFloats54(hudPtr(self+hudLists[2]),angle);
    const uint32_t count=load<uint32_t>(self+hudCount);
    const int32_t divisor=load<int32_t>(self+hudCountDenom);
    if(!divisor) __builtin_trap();
    const int32_t numerator=static_cast<int32_t>(count*255u);
    int32_t fill=static_cast<int32_t>(256u-static_cast<uint32_t>(int64_t(numerator)/divisor));
    if(fill>=253 && static_cast<int32_t>(count)>0) fill=252;
    const uint32_t state=Axl_GetStateWord40();
    Game_FillIndexTable(hudPtr(self),static_cast<int32_t>(state&1u),fill,flags);
    const uint32_t target=load<uint32_t>(hudSystem()+hudSystemTarget);
    const uint8_t alpha=hudUnsignedByte(load<float>(target+0x3c)*255.0f);
    const uint32_t color=frame.addr()+0x130;
    // Each list supplies its own RGB. The shared alpha is applied after each read.
    constexpr unsigned order[]={0,1,2,3,4,8,7,5,6};
    for(unsigned i:order) {
        Game_GetCgListColor(hudPtr(self+hudLists[i]),::ga2::gptr<uint8_t>(color));
        store<uint8_t>(color+3,alpha);
        hudColor(self,hudLists[i],load<uint32_t>(color));
    }
}
}
GA2_END_DISC_NS
#endif
