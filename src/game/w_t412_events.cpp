#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t framework412[]={0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t status412[]={0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
constexpr uint32_t window412[]={0x2d4810,0x2f0e64,0x2d6310,0x2feff4,0x2f1f24};
gptr<void> input412()
{
    const uint32_t slot=framework412[GA2_DISC];
    uint32_t framework=load<uint32_t>(slot);
    if (!framework) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(slot,framework);
    }
    return Common_ElementAddr50(gptr<void>(framework),0);
}
gptr<void> interface412(uint32_t index)
{
    const auto table=t104::handleTable();
    const auto manager=t104::interfaceMgr();
    const uint32_t handle=Game_GetTableWord4OrDefault(manager,index);
    return gptr<void>(HandleTable_GetValue(table,handle));
}
}

// orig zettai 0x1e7e18, mugen-1 0x2004f8, mugen-2 0x1e98c0, eigou-1 0x20aea0, eigou-2 0x2010f8; cluster C03719
// Reset the event and its script object.
void C03719(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)&~1u);
    Game_ClearWordF0(self);
    C03709(self);
    Asn_ResetObject_C04502(gptr<void>(load<uint32_t>(self.addr+8)));
}

// orig zettai 0x1fdd98, mugen-1 0x2173e0, mugen-2 0x1ff840, eigou-1 0x223f90, eigou-2 0x218250; cluster C04049
// Store the state and reset the event and window when it becomes two.
void C04049(gptr<void> self,int64_t state)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    store<uint32_t>(self.addr+0x4c,static_cast<uint32_t>(state));
    if (state!=2) return;
    C03709(t104::eventMode());
    const uint32_t slot=window412[GA2_DISC];
    uint32_t window=load<uint32_t>(slot);
    if (!window) {
        window=C00059(GA2_FAMILY_IS(A)?0x84:0x88).addr;
        Game_InitObject2D6308(gptr<void>(window));
        store<uint32_t>(slot,window);
    }
    (void)C03932(gptr<void>(window),0);
}

// orig zettai 0x1ee250, mugen-1 0x207280, mugen-2 0x1efd08, eigou-1 0x2134c0, eigou-2 0x207ee8; cluster C03808
// Reset the event and select the requested post effect or material.
uint32_t C03808(gptr<void> self,uint64_t unused,uint64_t poll,int64_t count,gptr<uint32_t> args)
{
    (void)unused; (void)poll;
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    if (count!=2) return 4;
    C03709(self);
    const int32_t second=load<int32_t>(args.addr+4);
    const int32_t first=load<int32_t>(args.addr);
    const gptr<void> status(load<uint32_t>(status412[GA2_DISC]));
#if GA2_DISC_IS(EIGOU_1)
    if (!second || !first) (void)Game_SelectPostEffect_C04044(status,0,first,second);
#else
    if (!second) (void)Game_SelectPostEffect_C04044(status,0,first,0);
#endif
    else {
        const uint32_t material=(static_cast<uint32_t>(first)<<16)|static_cast<uint32_t>(second);
        (void)Game_SetMaterialName_C04057(status,4,material,0);
    }
    return 3;
}

// orig zettai 0x1e01a0, mugen-1 0x1f8750, mugen-2 0x1e1c48, eigou-1 0x202e20, eigou-2 0x1f9330; cluster C03596
// Update the message window and its visibility while enabled.
void AdvMode_CMsgWin_vfn_2(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x30);
    for (unsigned i=0;i<4;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x20,31);
    store<float>(frame.addr()+0x28,::ga2::g_env.ctx->f[20]);
    struct Restore { uint32_t addr; ~Restore() { ::ga2::g_env.ctx->f[20]=load<float>(addr); } } restore{frame.addr()+0x28};
    ::ga2::g_env.ctx->f[20]=dt;
    if (!Game_GetBit4OfWord48(self)) return;
    if (load<uint32_t>(self.addr+0x48)&0x40u) {
        if (!Game_C03656(interface412(5))) C03612(self);
    } else {
        const gptr<void> status(load<uint32_t>(status412[GA2_DISC]));
        if (!Game_GetBit0OfWord48Dup(status) && !Game_GetBit0OfWord48B(self)) {
            if (Common_DispatchKeyToObjects_C00361(input412(),0xf)) {
                Game_SetInterfaceFlag100_C03628(self,Game_GetBit8OfWord48(self)==0);
                (void)Common_C00842(7);
            }
        }
        if (load<uint32_t>(self.addr+0x48)&8u) C03595(self,dt);
        else C03594(dt,self);
    }
    Game_UpdateCgSlotVisibility_C03593(self);
}
GA2_END_DISC_NS
