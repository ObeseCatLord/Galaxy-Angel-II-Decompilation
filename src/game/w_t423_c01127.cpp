#include "ga2gen.h"
#include "ga2/assert_trap.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
constexpr uint32_t banks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t directions[]{0x2dd810,0x2fa280,0x2df3c0,0x3085f8,0x2fb570};
constexpr uint32_t pageOff=GA2_DISC_IS(EIGOU_1)?0x10c:0xf8;
constexpr uint32_t pagesOff=GA2_DISC_IS(EIGOU_1)?0x110:0xfc;
constexpr uint32_t selectedOff=GA2_DISC_IS(EIGOU_1)?0x114:0x100;
constexpr uint32_t rendererOff=GA2_DISC_IS(EIGOU_1)?0x120:0x10c;
uint64_t signed1127(uint32_t p) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(p))); }
uint32_t bank1127()
{
    const uint32_t slot=banks[GA2_DISC];
    uint32_t bank=load<uint32_t>(slot);
    if(!bank) { bank=C00059(0xc8).addr; CFramework_Init_C00296(gptr<void>(bank)); store<uint32_t>(slot,bank); }
    return bank;
}
int32_t remainder1127(uint32_t dividend,int32_t divisor,bool previous)
{
    if(!divisor) {
        constexpr uint32_t nextOff=GA2_DISC_IS(EIGOU_1)?0x144:(GA2_DISC_IS(MUGEN_2)||GA2_DISC_IS(EIGOU_2)?0xac:0x1b0);
        constexpr uint32_t prevOff=GA2_DISC_IS(EIGOU_1)?0x188:(GA2_DISC_IS(MUGEN_2)||GA2_DISC_IS(EIGOU_2)?0xf0:0x1f8);
        const uint32_t at=kAddr_COmakeGalleryPage_vfn_2+(previous?prevOff:nextOff);
        trap::breakAt(at,at-4); return static_cast<int32_t>(dividend);
    }
    const int64_t n=static_cast<int32_t>(dividend);
    return static_cast<int32_t>(n%static_cast<int64_t>(divisor));
}
void advancePage1127(uint32_t self,bool previous)
{
    const int32_t pages=load<int32_t>(self+pagesOff);
    const uint32_t page=load<uint32_t>(self+pageOff);
    const uint32_t dividend=previous?page+static_cast<uint32_t>(pages)-1u:page+1u;
    const int32_t next=remainder1127(dividend,pages,previous);
    store<uint32_t>(self+selectedOff,0);
    store<int32_t>(self+pageOff,next);
    Game_UpdateSelectionReferences_C01128(gptr<void>(self));
    (void)Common_C00842(1);
}
void category1127(uint32_t self,int step)
{
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t current=load<uint32_t>(self+0x104);
    (void)Common_C00842(1);
    store<int32_t>(self+0x108,static_cast<int32_t>(current+static_cast<uint32_t>(step>0?1:7))%8);
#else
    const int32_t next=static_cast<int32_t>(load<uint32_t>(self+0xf4)+static_cast<uint32_t>(step>0?1:5))%6;
    store<uint32_t>(self+0xf8,0); store<uint32_t>(self+0x100,0); store<int32_t>(self+0xf4,next);
    const uint32_t header=load<uint32_t>(self+0x108)+static_cast<uint32_t>(next)*0x10;
    store<int32_t>(self+0xfc,static_cast<int32_t>(load<uint32_t>(header+8)+5u)/6);
    Game_UpdateSelectionReferences_C01128(gptr<void>(self));
    (void)Game_CallSlotObjectMethod_C01225(gptr<void>(load<uint32_t>(self)),5,0,signed1127(static_cast<uint32_t>(next)));
    (void)Common_C00842(1);
#endif
}
int32_t direction1127(uint32_t controls)
{
    constexpr int32_t keys[]{1,2,4,3}, values[]{0,2,1,3};
    for(unsigned i=0;i<4;++i) if(Common_DispatchKeyToObjects_C00361(gptr<void>(controls),keys[i])) return values[i];
    return -1;
}
bool navigate1127(uint32_t self,int32_t direction)
{
    if(direction<0) return false;
    int32_t current=load<int32_t>(self+selectedOff);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t countAddress=load<uint32_t>(self+0x11c)+0x28;
#else
    const uint32_t countAddress=load<uint32_t>(self+0x108)+load<uint32_t>(self+0xf4)*0x10+8;
#endif
    for(;;) {
        const uint32_t index=(static_cast<uint32_t>(current)*4u+static_cast<uint32_t>(direction))*4u;
        const int32_t next=load<int32_t>(directions[GA2_DISC]+index);
        if(next<0) {
#if !GA2_DISC_IS(EIGOU_1)
            if(next==-2) {
                (void)Common_C00842(0);
                Game_StoreThreeWords_C01224(gptr<void>(load<uint32_t>(self)),4,GA2_DISC_IS(EIGOU_2)?3:4,0);
                return true;
            }
#endif
            return false;
        }
        const int32_t number=static_cast<int32_t>(load<uint32_t>(self+pageOff)*6u+static_cast<uint32_t>(next));
        if(number<load<int32_t>(countAddress)) {
            store<int32_t>(self+selectedOff,next);
            Game_UpdateSelectionReferences_C01128(gptr<void>(self));
            (void)Common_C00842(0); return false;
        }
        current=next;
    }
}
void closeGallery1127(uint32_t self)
{
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t list=load<uint32_t>(self+0x11c);
    for(int32_t i=0;i<load<int32_t>(list+0x28);++i) {
        const uint32_t entry=load<uint32_t>(list+0x34)+static_cast<uint32_t>(i)*0x150;
        const uint32_t resource=load<uint32_t>(entry+0x14c);
        if(resource) { Common_ReleasePoolNode_C00195(signed1127(resource)); store<uint32_t>(entry+0x14c,0); }
    }
#endif
    Game_StoreThreeWords_C01224(gptr<void>(load<uint32_t>(self)),2,
        GA2_DISC_IS(EIGOU_1)?6:(GA2_DISC_IS(EIGOU_2)?3:4),0);
    (void)Common_C00842(5);
}
void replaceTexture1127(uint32_t self)
{
    const uint32_t renderer=load<uint32_t>(self+rendererOff);
    const uint32_t state=load<uint32_t>(renderer);
    if(state==1 && !load<uint32_t>(renderer+0x44)) return;
    if(state!=1 && state!=2) return;
    const uint32_t previous=load<uint32_t>(renderer+0x48);
    store<uint32_t>(renderer,3); store<uint32_t>(renderer+0x50,0);
    if(previous) Common_ReleasePoolNode_C00195(signed1127(previous));
    const uint32_t next=load<uint32_t>(renderer+0x44);
    store<uint32_t>(renderer+0x48,next);
    store<uint32_t>(renderer+0x60,load<uint32_t>(renderer+0x58));
    store<uint32_t>(renderer+0x5c,load<uint32_t>(renderer+0x54));
    store<uint32_t>(renderer+0x44,0);
}
}
// orig zettai 0x141df8, mugen-1 0x144120, mugen-2 0x142840, eigou-1 0x145228, eigou-2 0x144d70; cluster C01127
// Update the gallery page's input selection and texture view.
// UNVERIFIED: resource allocation and selection transitions require integrated original comparison.
void COmakeGalleryPage_vfn_2(gptr<void> self,float dt)
{
    constexpr uint32_t frameSize=GA2_DISC_IS(EIGOU_1)?0x40:0x30;
    ::ga2::GuestFrame frame(frameSize);
    for(unsigned i=0;i<(GA2_DISC_IS(EIGOU_1)?5u:4u);++i) w114::save(frame,8*i,16+i);
    w114::save(frame,GA2_DISC_IS(EIGOU_1)?0x28:0x20,31);
    const uint32_t sp=frame.addr(),s=self.addr; auto *ctx=::ga2::g_env.ctx;
    const uint32_t floatOff=GA2_DISC_IS(EIGOU_1)?0x30:0x28;
    store<float>(sp+floatOff,ctx->f[20]);
    struct Restore {uint32_t p; ~Restore(){::ga2::g_env.ctx->f[20]=load<float>(p);}} restore{sp+floatOff};
    ctx->f[20]=dt;
    if(!load<uint32_t>(s+8)) return;
    const uint32_t controls=Common_ElementAddr50(gptr<void>(bank1127()),0).addr;
    const uint32_t renderer=load<uint32_t>(s+rendererOff);
    const uint32_t mode=load<uint32_t>(renderer);
    if(mode==0) {
        if(!Cg_TestFlag4(gptr<void>(load<uint32_t>(s+4)),gptr<void>(load<uint32_t>(s+0x14)))) return;
#if GA2_DISC_IS(EIGOU_1)
        if(load<uint32_t>(s+0x104)!=load<uint32_t>(s+0x108)) {
            store<uint32_t>(s+0x104,load<uint32_t>(s+0x108)); C01126(self);
        }
#endif
        bool category=false;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1)
        if(Common_AnyChildVfn10_C00347(gptr<void>(controls),2)) { category1127(s,1); category=true; }
        else if(Common_AnyChildVfn10_C00347(gptr<void>(controls),1)) { category1127(s,-1); category=true; }
#endif
        if(!category) {
            if(Common_AnyChildVfn10_C00347(gptr<void>(controls),8)) advancePage1127(s,false);
            else if(Common_AnyChildVfn10_C00347(gptr<void>(controls),4)) advancePage1127(s,true);
        }
        if(navigate1127(s,direction1127(controls))) return;
        if(Common_DispatchKeyToObjects_C00361(gptr<void>(controls),5)) {
            if(C01123(self)) (void)Common_C00842(1);
        } else if(Common_DispatchKeyToObjects_C00361(gptr<void>(controls),6)) closeGallery1127(s);
    } else if(mode==2) {
        if(Common_DispatchKeyToObjects_C00361(gptr<void>(controls),5)) {
            (void)Common_C00842(1);
            if(!Game_SelectSceneEntry_C01125(self,1)) replaceTexture1127(s);
        } else if(Common_DispatchKeyToObjects_C00361(gptr<void>(controls),6)) {
            (void)Common_C00842(5); replaceTexture1127(s);
        } else if(Common_AnyChildVfn10_C00347(gptr<void>(controls),8)) {
            (void)Common_C00842(1); (void)C01124(self,1);
        } else if(Common_AnyChildVfn10_C00347(gptr<void>(controls),4)) {
            (void)Common_C00842(1); (void)C01124(self,-1);
        }
    }
    C01119(gptr<void>(load<uint32_t>(s+rendererOff)),dt);
}
GA2_END_DISC_NS
