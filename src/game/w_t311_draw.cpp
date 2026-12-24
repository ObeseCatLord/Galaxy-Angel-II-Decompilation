// t311: collision effect sprite passes.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t rootsDraw311[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr uint32_t offDraw311[]{0x660,0xb00,0x660,0xc6c,0xb00};
    struct DrawFrame311
    {
        ::ga2::GuestFrame frame{0x60};
        DrawFrame311() {
            for(unsigned i=0;i<6;++i) w114::save(frame,0x20+8*i,16+i);
            w114::save(frame,0x50,31);
            store<uint32_t>(frame.addr()+0x58,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
        }
        ~DrawFrame311() {
            ::ga2::g_env.ctx->f[20]=::ga2::floatFromBits(load<uint32_t>(frame.addr()+0x58));
        }
    };
}

// orig zettai 0x19f830, mugen-1 0x1ad580, mugen-2 0x1a12d0, eigou-1 0x1b3000, eigou-2 0x1ae108; cluster C02544
void Game_DrawCollisionEffect_C02544(uint64_t unused0,uint64_t unused1,uint64_t unused2,gptr<void> sprite,gptr<void> owner)
{
    (void)unused0; (void)unused1; (void)unused2;
    DrawFrame311 frame;
    (void)Gs_SetFrameMask(0,0);
    auto root=[] { return load<uint32_t>(rootsDraw311[GA2_DISC]); };
    auto data=[&] { return load<uint32_t>(root()+offDraw311[GA2_DISC]); };
    const uint32_t texture=Game_GetWord170(gptr<void>(data()));
    const float time=::ga2::fdivS(load<float>(root()+(GA2_FAMILY_IS(A)?0x170u:0x174u)),
                                  load<float>([&] {
        constexpr uint32_t slots[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
        uint32_t p=load<uint32_t>(slots[GA2_DISC]);
        if(!p) { p=C00059(0xc8).addr; CFramework_Init_C00296(gptr<void>(p)); store<uint32_t>(slots[GA2_DISC],p); }
        return p;
    }()+8));
    int32_t tick=::ga2::cvtWS(time);
    if(time>=2147483648.0f) tick=static_cast<int32_t>(::ga2::cvtWS(time-2147483648.0f)|0x80000000u);
    const uint32_t s=owner.addr+0x60;
    if(tick%3==0) {
        const int32_t count=load<int32_t>(data()+0x180);
        const int32_t random=static_cast<int32_t>(Common_RandomNext31())%count;
        if(load<int32_t>(s+0x2c)==random) store<int32_t>(s+0x2c,(random+1)%count);
        else store<int32_t>(s+0x2c,random);
    }
    const uint32_t second=Game_GetWord174ByIndex(gptr<void>(data()),load<int32_t>(s+0x2c));
    const uint32_t color=load<uint32_t>(sprite.addr+0x10);
    store<uint32_t>(frame.frame.addr(),color);
    (void)Gs_SetAlphaBlend(0,2,2,0,1,0);
    Game_DrawScaledSprite_C02543(gptr<const void>(sprite.addr),gptr<void>(texture));
    if(load<uint32_t>(s+0x28)) {
        (void)Gs_SetAlphaBlend(0,0,1,1,1,0);
        Game_DrawScaledSprite_C02543(gptr<const void>(sprite.addr),gptr<void>(load<uint32_t>(sprite.addr+0xc)));
    }
    const uint32_t mode=load<uint32_t>(s+0x24);
    if(mode==1 || mode==2 || mode==5) {
        constexpr float tau=std::bit_cast<float>(0x40c90fdau), pi=std::bit_cast<float>(0x40490fdau);
        const float angle=load<float>(root()+(GA2_FAMILY_IS(A)?0x170u:0x174u));
        float phase=Libc_modff(::ga2::fdivS(angle*tau,tau),frame.frame.ptr<float>(0x10))*tau;
        if(phase>pi) phase-=tau;
        else if(phase<=-pi) phase+=tau;
        if(mode==1) { store<uint8_t>(sprite.addr+0x10,255); store<uint8_t>(sprite.addr+0x11,255); store<uint8_t>(sprite.addr+0x12,0); }
        if(mode==2) { store<uint8_t>(sprite.addr+0x10,255); store<uint8_t>(sprite.addr+0x11,0); store<uint8_t>(sprite.addr+0x12,0); }
        if(mode==5) { store<uint8_t>(sprite.addr+0x10,32); store<uint8_t>(sprite.addr+0x11,255); store<uint8_t>(sprite.addr+0x12,128); }
        const float wave=Common_LookupTable1024(phase);
        const int32_t alpha=::ga2::cvtWS(((wave*0.5f)+0.5f)*(mode==2?96.0f:64.0f)+64.0f);
        store<uint8_t>(sprite.addr+0x13,static_cast<uint8_t>(alpha));
        (void)Gs_SetAlphaBlend(0,0,2,0,1,0);
        Game_DrawScaledSprite_C02543(gptr<const void>(sprite.addr),gptr<void>(second));
        store<uint32_t>(sprite.addr+0x10,color);
    } else if(mode==3) {
        store<uint8_t>(sprite.addr+0x13,255);
        (void)Gs_SetAlphaPreset(0,0);
        Game_DrawScaledSprite_C02543(gptr<const void>(sprite.addr),gptr<void>(second));
        store<uint32_t>(sprite.addr+0x10,color);
    }
    (void)Gs_SetAlphaPreset(0,0);
}
GA2_END_DISC_NS
