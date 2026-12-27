// t311: update and draw the SLG model collision effect.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

#include <bit>
#include <cmath>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t root311[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr uint32_t bank311[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t rootOffset311[]{0x660,0xb00,0x660,0xc6c,0xb00};
    float bits311(uint32_t b) { return std::bit_cast<float>(b); }
    uint32_t rootObject311() { return load<uint32_t>(root311[GA2_DISC]); }
    uint32_t framework311()
    {
        const uint32_t slot=bank311[GA2_DISC];
        uint32_t p=load<uint32_t>(slot);
        if(!p) { p=C00059(0xc8).addr; CFramework_Init_C00296(gptr<void>(p)); store<uint32_t>(slot,p); }
        return p;
    }
    struct FloatFrame311
    {
        ::ga2::GuestFrame frame{0xd0};
        FloatFrame311()
        {
            for(unsigned i=0;i<6;++i) {
                w114::save(frame,0x60+8*i,16+i);
                store<uint32_t>(frame.addr()+0x98+8*i,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20+i]));
            }
            w114::save(frame,0x90,31);
        }
        ~FloatFrame311()
        {
            for(unsigned i=0;i<6;++i)
                ::ga2::g_env.ctx->f[20+i]=bits311(load<uint32_t>(frame.addr()+0x98+8*i));
        }
    };
    uint32_t manager311()
    {
#if GA2_FAMILY_IS(A)
        return Game_GetWord458(gptr<void>(rootObject311()));
#elif GA2_FAMILY_IS(C)
        return load<uint32_t>(rootObject311()+0x500);
#else
        return load<uint32_t>(rootObject311()+0x460);
#endif
    }
    void applyScale311(uint32_t p)
    {
        const uint32_t object=load<uint32_t>(p+0x60);
        if(object) (void)Cg_SetFloats60(load<float>(p+0x74),load<float>(p+0x78),
                    gptr<void>(manager311()),gptr<void>(object));
    }
    bool near311(float a,float b) { return std::fabs(a-b)<=bits311(0x3c23d70a); }
}

// orig zettai 0x19fce0, mugen-1 0x1ada30, mugen-2 0x1a1780, eigou-1 0x1b34b0, eigou-2 0x1ae5b8; cluster C02545
void Game_UpdateCollisionEffect_C02545(float seconds,gptr<void> self)
{
    FloatFrame311 frame;
    auto rd=[&](uint32_t off) { return load<uint32_t>(self.addr+off); };
    auto wr=[&](uint32_t off,uint32_t v) { store<uint32_t>(self.addr+off,v); };
    auto rf=[&](uint32_t off) { return load<float>(self.addr+off); };
    auto wf=[&](uint32_t off,float v) { store<float>(self.addr+off,v); };
    ::ga2::g_env.ctx->f[23]=seconds;
    if(rd(0x98)) return;
    const uint32_t state=rd(0x6c);
    if(state<=3 || state==6) {
        if(state==3 && rd(0x7c)) {
            Game_PromoteSlotState2To3(gptr<void>(load<uint32_t>(root311[GA2_DISC]+4)),rd(0x90));
            wr(0x9c,1); wr(0x80,0); wr(0x7c,0);
        }
        constexpr uint32_t coeffBits=0x3e999999;
        const float coeff=bits311(state==6?0x3f199999:coeffBits);
        const float addA=state==0?bits311(0x3eb33333):state==1?bits311(0x3d8f5c28):
                         state==6?bits311(0x3f199999):bits311(0x3f333333);
        const float addB=state==1 || state==3?bits311(0x3f333333):
                         state==6?0.0f:bits311(0x3d8f5c28);
        float remaining=seconds;
        if(remaining>0.0f) {
            do {
                ::ga2::g_env.ctx->f[20]=remaining;
                wf(0x74,rf(0x74)*coeff+addA);
                wf(0x78,rf(0x78)*coeff+addB);
                if(state!=0) applyScale311(self.addr);
                remaining-=load<float>(framework311()+8);
            } while(remaining>0.0f);
        }
        if(state==0) applyScale311(self.addr);
        if(state==0 && near311(rf(0x74),0.5f) && near311(rf(0x78),bits311(0x3dcccccc))) wr(0x6c,1);
        if(state==1 && near311(rf(0x74),bits311(0x3dcccccc)) && near311(rf(0x78),1.0f)) wr(0x6c,2);
        if(state==2 && near311(rf(0x74),1.0f) && near311(rf(0x78),bits311(0x3dcccccc))) wr(0x6c,3);
        if(state==6 && near311(rf(0x74),1.5f) && near311(rf(0x78),0.0f)) {
            Common_QueueTreeOfWord30_C00090(self);
            return;
        }
    }
    if(state==4) {
        if(rd(0x7c)) {
            Game_PromoteSlotState2To3(gptr<void>(load<uint32_t>(root311[GA2_DISC]+4)),rd(0x90));
            wr(0x9c,1); wr(0x80,0); wr(0x7c,0); wf(0x74,1); wf(0x78,1);
            applyScale311(self.addr);
        }
    } else if(state==5) {
        if(!rd(0x7c)) { Common_QueueTreeOfWord30_C00090(self); return; }
        wr(0x80,0); wr(0x7c,0);
    }
    auto setColor=[&](uint32_t offset,bool fade) {
        const uint32_t color=frame.frame.addr()+offset;
        (void)Cg_GetColor(gptr<void>(manager311()),gptr<void>(rd(0x60)),gptr<uint8_t>(color));
        if(fade) {
            const int32_t alpha=static_cast<int32_t>(rd(0x70)-14u);
            wr(0x70,alpha<0?0u:static_cast<uint32_t>(alpha));
            store<uint8_t>(color+3,static_cast<uint8_t>(rd(0x70)));
        } else {
            const uint32_t mode=rd(0x84);
            if(mode<=2 || mode==5) store<uint8_t>(color+3,0xff);
            else if(mode==4) store<uint8_t>(color+3,0x80);
        }
        store<uint32_t>(color+0x20,load<uint32_t>(color));
        (void)Cg_SetColorBytes(gptr<void>(manager311()),gptr<void>(rd(0x60)),load<uint32_t>(color+0x20));
    };
    if(state==7) {
        if(rd(0x7c)) { wr(0x80,0); wr(0x7c,0); }
        if(rd(0x60)) setColor(0,true);
        if(rf(0x80)>=bits311(0x3f199999)) wr(0x6c,6);
    }
    if(rd(0x60)) setColor(0x30,false);
    wf(0x80,rf(0x80)+seconds);
}
GA2_END_DISC_NS
