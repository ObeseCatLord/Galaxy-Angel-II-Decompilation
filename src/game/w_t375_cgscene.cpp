// Project and animate the scene's CG lists on the two discs that contain this routine.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/assert_trap.h"
#include "common/w_t114_frame.h"
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
#if GA2_FAMILY_IS(A)
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t gameSlot=0x2cca6c, sceneSlot=0x2d3be8, markerFlag=0x8b4c;
#else
constexpr uint32_t gameSlot=0x2ce58c, sceneSlot=0x2d56e8, markerFlag=0x8b54;
#endif
gptr<void> object375(uint32_t p) { return gptr<void>(p); }
uint32_t game375() { return load<uint32_t>(gameSlot); }
float number375(uint32_t bits) { return std::bit_cast<float>(bits); }

struct SavedFloats375 {
    uint32_t sp;
    ~SavedFloats375() {
        for(unsigned i=0;i<3;++i)
            ::ga2::g_env.ctx->f[20+i]=number375(load<uint32_t>(sp+0x230+8*i));
    }
};

void visible375(uint32_t self,uint32_t off,int32_t visible) {
    Game_SetCgListVisibleW458(object375(self+off),visible);
}
void position375(uint32_t self,uint32_t off,float x,float y) {
    Game_SetCgListPositionsW458(object375(self+off),x,y);
}
void color375(uint32_t self,uint32_t off,uint32_t color) {
    Game_SetCgListColorW458(object375(self+off),color);
}
uint32_t readColor375(uint32_t self,uint32_t off,uint32_t sp) {
    (void)Game_GetCgListColorW458(object375(self+off),gptr<uint8_t>(sp));
    return load<uint32_t>(sp);
}
// Reduce to (-pi,pi] using the same modff and lookup routines as the caller.
float wave375(float angle,uint32_t scratch,bool halfScale=false,float *reduced=nullptr) {
    const float turn=number375(0x40c90fda);
    ::ga2::g_env.ctx->f[20]=turn;
    float x=Libc_modff(::ga2::fdivS(angle,turn),gptr<float>(scratch))*turn;
    if(number375(0x40490fda)<x) x=x-turn;
    else if(x<=number375(0xc0490fda)) x=x+turn;
    if(reduced) *reduced=x;
    if(halfScale) {
        ::ga2::g_env.ctx->f[20]=0.5f;
        ::ga2::g_env.ctx->f[21]=x;
    }
    return Common_LookupTable1024(x);
}
uint8_t byte375(float v) {
    // The original converts through an unsigned word and keeps its low byte.
    const uint32_t word=v>=2147483648.f
        ? static_cast<uint32_t>(::ga2::cvtWS(v-2147483648.f))|0x80000000u
        : static_cast<uint32_t>(::ga2::cvtWS(v));
    return static_cast<uint8_t>(word);
}
void resetLists375(uint32_t self,bool includeMarker=true) {
    for(uint32_t off:{0x7f4u,0x818u,0x83cu,0x860u,0x884u,0x8f0u,0x914u,0x8ccu,0x8a8u})
        visible375(self,off,0);
    if(includeMarker) visible375(self,0x940,0);
}
// Project the scaled position through the game's view matrix.
bool project375(uint32_t self,uint32_t sp) {
    const float scale=number375(0x3a83126e);
    store<float>(sp+0x10,load<float>(self+0x180)*scale);
    store<float>(sp+0x14,0.f);
    store<float>(sp+0x18,load<float>(self+0x188)*scale);
    store<float>(sp+0x1c,1.f);
    const auto matrix=Game_FieldAddr4C0(object375(game375()));
    sceVu0ApplyMatrix(gptr<float>(sp),gptr<float>(matrix.addr),gptr<float>(sp+0x10));
    const float w=load<float>(sp+0x0c);
    if(w==0.f) return false;
    store<float>(self+0x1a0,::ga2::fdivS(load<float>(sp),w)-2048.f+320.f);
    store<float>(self+0x1a4,::ga2::fdivS(load<float>(sp+4),w)-2048.f+240.f);
    position375(self,0x7f4,load<float>(self+0x1a0),load<float>(self+0x1a4));
    Game_SelectCgListEntry(object375(self+0x818),0);
    position375(self,0x818,load<float>(self+0x1a0),load<float>(self+0x1a4));
    return true;
}
void positionGroup375(uint32_t self) {
    for(uint32_t off:{0x83cu,0x860u,0x884u,0x8f0u,0x914u,0x8ccu,0x8a8u})
        position375(self,off,load<float>(self+0x1a0),load<float>(self+0x1a4));
}
}
#endif

// orig zettai 0x1818f8, mugen-2 0x183398; cluster C06902
// Update the projected scene marker, its selected list and the pulsing colours.
void Game_UpdateSceneMarker_C06902(gptr<void> selfPtr) {
#if GA2_FAMILY_IS(A)
    const uint32_t self=selfPtr.addr;
    ::ga2::GuestFrame frame(0x250);
    w114::save(frame,0x1e0,16);
    w114::save(frame,0x1e8,17);
    w114::save(frame,0x1f0,18);
    w114::save(frame,0x1f8,19);
    w114::save(frame,0x200,20);
    w114::save(frame,0x208,21);
    w114::save(frame,0x210,22);
    w114::save(frame,0x218,23);
    w114::save(frame,0x220,30);
    w114::save(frame,0x228,31);
    store<uint32_t>(frame.addr()+0x230,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    store<uint32_t>(frame.addr()+0x238,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[21]));
    store<uint32_t>(frame.addr()+0x240,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[22]));
    const uint32_t sp=frame.addr();
    SavedFloats375 saved{sp};
    if(!load<uint32_t>(self+0x364)) {
        resetLists375(self);
        return;
    }
    uint32_t game=game375();
    uint32_t mode=Game_GetWord448(object375(game));
    const bool hideOnly=mode!=1 && Game_GetWord448(object375(game))!=0;
    if(hideOnly) {
        visible375(self,0x940,0);
    } else {
        const auto bounds=Game_FieldAddr500(object375(game));
        const float low=load<float>(bounds.addr);
        ::ga2::g_env.ctx->f[20]=low;
        const float high=load<float>(Game_FieldAddr500(object375(game)).addr+8);
        const float extent=low<high?load<float>(Game_FieldAddr500(object375(game)).addr+8):low;
        const float scale=extent==0.f?number375(0x3b83126e) : ::ga2::fdivS(128.f,extent);
        ::ga2::g_env.ctx->f[20]=extent;
        ::ga2::g_env.ctx->f[21]=scale;
        const float markerScale=load<float>(self+0x180)*scale+85.f;

        ::ga2::g_env.ctx->f[22]=markerScale;
        uint32_t scene=load<uint32_t>(sceneSlot);
        if(!scene) {
            scene=C00059(0x20).addr;
            Game_InitGalaxyScene_C00986(object375(scene));
            store<uint32_t>(sceneSlot,scene);
        }
        const uint32_t child=load<uint32_t>(scene+0x1c);
        const float markerHeight=load<float>(self+0x188);
        const float markerY=load<uint32_t>(child+markerFlag)
            ? (-(markerHeight*scale)+84.f)+64.f
            : -(markerHeight*scale)+84.f;
        ::ga2::g_env.ctx->f[21]=markerY;
        ::ga2::g_env.ctx->f[22]=markerScale;
        game=game375();
        const uint32_t sceneMode=Game_GetWord448(object375(game));
        const bool selected=sceneMode
            ? load<uint32_t>(self+0x168)==load<uint32_t>(game+0x544)
            : load<uint32_t>(load<uint32_t>(game+0x514)+0x28)==self;
        const bool show=!selected ||
            -0.5f<=wave375(load<float>(game+0x170)*number375(0x40c90fda),sp);
        visible375(self,0x940,show?1:0);
        position375(self,0x940,markerScale,markerY);
    }
    game=game375();
    if(Game_GetWord448(object375(game))!=0) {
        resetLists375(self,false);
        return;
    }
    const bool projected=project375(self,sp);
    bool inside=false;
    if(projected) {
        const int32_t state=Game_RangeBaseOfWord168(selfPtr);
        const uint32_t currentGame=game375();
        switch(state) {
        case 0: case 1:
            Game_SelectCgListEntry(object375(self+0x83c),
                load<uint32_t>(self+0x168)==load<uint32_t>(currentGame+0x544)?5:3);
            break;
        case 10: Game_SelectCgListEntry(object375(self+0x83c),2); break;
        case 50: case 51:
            Game_SelectCgListEntry(object375(self+0x83c),load<uint32_t>(currentGame+0x54c)?2:1);
            break;
        case 60: Game_SelectCgListEntry(object375(self+0x83c),1); break;
        case 70: Game_SelectCgListEntry(object375(self+0x83c),4); break;
        default: break;
        }
        positionGroup375(self);
        const float x=load<float>(self+0x1a0), y=load<float>(self+0x1a4);
        inside=-128.f<=x && x<=768.f && -128.f<=y && y<=608.f;
        const uint32_t total=load<uint32_t>(self+0x1d4);
        if(total && static_cast<int32_t>(load<uint32_t>(self+0x1d0))<=0) inside=false;
    }
    const uint32_t control=load<uint32_t>(self+0x608);
    const int32_t listState=Game_RangeBaseOfWord168(selfPtr);
    const int32_t index=(listState==1 || Game_RangeBaseOfWord168(selfPtr)==51)
        ? static_cast<int32_t>((control&0xffu)+((control&0x400u)?5u:0u)) : 0;
    Game_SelectCgListEntry(object375(self+0x7f4),index);
    (void)readColor375(self,0x7f4,sp+0x20);
    const uint32_t flags=control&0xff00u;
    if(flags&0x100u || flags&0x200u) {
        const float wave=wave375(load<float>(game375()+0x170)*number375(0x40c90fda),sp);
        const uint8_t alpha=byte375((wave*0.5f+0.5f)*128.f);
        visible375(self,0x860,inside?1:0);
        color375(self,0x860,(flags&0x100u?0xffu:0xffffu)|(uint32_t(alpha)<<24));
    } else {
        visible375(self,0x860,0);
    }
    if(flags&0x800u) {
        const float phase=::ga2::fdivS(load<float>(game375()+0x170)*number375(0x40c90fda),1.5f);
        ::ga2::g_env.ctx->f[21]=phase;
        float reduced;
        const float wave=wave375(phase,sp,true,&reduced);
        const uint8_t alpha=byte375((wave*0.5f+0.5f)*80.f+120.f);
        color375(self,0x884,0xffffb4u|(uint32_t(alpha)<<24));
        const float pulse=Common_LookupTable1024(reduced);
        Game_SetCgListFloats60W458_C07186(number375(0x3f4ccccc)+(pulse*0.5f+0.5f)*number375(0x3ecccccc),-1.f,object375(self+0x884));
        Game_SetTypeNibbleOfListObjectsW458_C07189(object375(self+0x884),1u);
        visible375(self,0x884,inside?1:0);
    } else {
        visible375(self,0x884,0);
    }
    for(uint32_t off:{0x7f4u,0x818u,0x83cu}) visible375(self,off,inside?1:0);
    visible375(self,0x8f0,load<uint32_t>(self+0x168)==load<uint32_t>(game375()+0x544) && inside?1:0);
    visible375(self,0x914,(load<uint32_t>(self+0x170)&2u)&&inside?1:0);
    visible375(self,0x8cc,(load<uint32_t>(self+0x170)&4u)&&inside?1:0);
    visible375(self,0x8a8,0);
    const float angle=Game_AngleOfFloatPair_C01939(selfPtr);
    Game_SetCgListFloats54W458(object375(self+0x83c),angle);
    const int32_t stateWord=static_cast<int32_t>(Axl_GetStateWord40()&1u);
    const int32_t value=load<int32_t>(self+0x1d0);
    const int32_t denominator=static_cast<int32_t>(load<uint32_t>(self+0x1cc));
    const int32_t numerator=static_cast<int32_t>(static_cast<uint32_t>(value)*255u);
    if(!denominator) trap::breakAt(kAddr_Game_UpdateSceneMarker_C06902+0xbccu, kAddr_Game_UpdateSceneMarker_C06902+0xbc8u);
    const int32_t quotient=trap::divLo(numerator,denominator);
    const uint32_t count=256u-static_cast<uint32_t>(quotient);
    const int32_t bounded=static_cast<int32_t>(count)>=253 && value>0?252:static_cast<int32_t>(count);
    Game_FillIndexedColors_C06909(selfPtr,stateWord,bounded,flags);
    const uint32_t current=load<uint32_t>(game375()+0x514);
    const uint8_t alpha=byte375(load<float>(current+0x38)*255.f);
    const uint32_t firstRgb=readColor375(self,0x7f4,sp+0x90)&0xffffffu;
    store<uint8_t>(sp+0x93,alpha);
    ::ga2::g_env.ctx->f[20]=static_cast<float>(alpha);
    color375(self,0x7f4,firstRgb|(uint32_t(alpha)<<24));
    for(uint32_t off:{0x818u,0x83cu,0x860u,0x884u,0x8a8u,0x8ccu,0x8f0u,0x914u}) {
        const uint32_t rgb=readColor375(self,off,sp+0x90)&0xffffffu;
        uint8_t a=alpha;
        if(off==0x860u) a=byte375(float(alpha)*::ga2::fdivS(float(alpha),255.f));
        if(off==0x884u) {
            const uint8_t squared=byte375(float(alpha)*::ga2::fdivS(float(alpha),255.f));
            a=byte375(float(squared)*::ga2::fdivS(float(alpha),255.f));
        }
        color375(self,off,rgb|(uint32_t(a)<<24));
    }
#else
    (void)selfPtr;
#endif
}
GA2_END_DISC_NS
