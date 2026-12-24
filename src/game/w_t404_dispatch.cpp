// State-dependent dispatch for scene list and camera controllers.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t gameSlots404[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
#if GA2_FAMILY_IS(A)
struct SavedF20_404 {
    uint32_t address;
    explicit SavedF20_404(uint32_t p):address(p) { store<float>(p,::ga2::g_env.ctx->f[20]); }
    ~SavedF20_404() { ::ga2::g_env.ctx->f[20]=load<float>(address); }
};
#endif
}
#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x198ce8, eigou-1 0x19e448, eigou-2 0x199870; cluster C02311
// Update the list in mode zero; hide it in modes one through four.
void C02311(float dt, gptr<void> self)
{
    uint32_t mode;
    {
        ::ga2::GuestFrame frame(0x10);
        w114::save(frame,0,31);
        const uint32_t game=load<uint32_t>(gameSlots404[GA2_DISC]);
        mode=load<uint32_t>(game+(GA2_DISC_IS(EIGOU_1)?0x4f0u:0x450u));
        if(mode==4) { Game_SetCgListVisible(gptr<void>(self.addr+0x60),0); return; }
    }
    if(mode==0) C02310(dt,self);
    else if(mode<4) Game_SetCgListVisible(gptr<void>(self.addr+0x60),0);
}
#else
// orig zettai 0x18b720, mugen-2 0x18d1c0; cluster C06942
// Update the model list in mode zero; hide it in modes one through four.
void C06942(float dt, gptr<void> self)
{
    uint32_t mode;
    {
        ::ga2::GuestFrame frame(0x20);
        w114::save(frame,0,16); w114::save(frame,8,31);
        SavedF20_404 saved(frame.addr()+0x10);
        ::ga2::g_env.ctx->f[20]=dt;
        mode=Game_GetWord448(gptr<void>(load<uint32_t>(gameSlots404[GA2_DISC])));
        if(mode==4) { Game_SetCgListVisibleW458(gptr<void>(self.addr+0x60),0); return; }
    }
    if(mode==0) C06941(dt,self);
    else if(mode<4) Game_SetCgListVisibleW458(gptr<void>(self.addr+0x60),0);
}

// orig zettai 0x1a9898, mugen-2 0x1ab338; cluster C07024
// Dispatch the camera controller or hide its six lists in modes three to five.
void C07024(float dt, gptr<void> self)
{
    uint32_t mode;
    constexpr uint32_t lists[]{0x60,0x84,0xac,0xd0,0xf4,0x118};
    {
        ::ga2::GuestFrame frame(0x20);
        w114::save(frame,0,16); w114::save(frame,8,31);
        SavedF20_404 saved(frame.addr()+0x10);
        ::ga2::g_env.ctx->f[20]=dt;
        mode=Game_GetWord448(gptr<void>(load<uint32_t>(gameSlots404[GA2_DISC])));
        if(mode>=3 && mode<=5) {
            for(unsigned i=0;i<5;++i) Game_SetCgListVisibleW458(gptr<void>(self.addr+lists[i]),0);
            if(mode==5) { Game_SetCgListVisibleW458(gptr<void>(self.addr+lists[5]),0); return; }
        }
    }
    if(mode==0) (void)Game_ResetCgListsAndTime_C07021(self);
    else if(mode==1) (void)Game_ResetCgListsAndTime_C07022(self);
    else if(mode==2) C07023(dt,self);
    else if(mode==3 || mode==4) Game_SetCgListVisibleW458(gptr<void>(self.addr+lists[5]),0);
}
#endif
GA2_END_DISC_NS
