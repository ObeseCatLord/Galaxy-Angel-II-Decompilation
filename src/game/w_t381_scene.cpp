// Scene title setup, BGM transitions, and crest unit initialization.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x13b860; cluster C01005
// Initialize the title scene and apply its sound settings.
void C01005(gptr<void> self)
{
    uint32_t settings;
    {
        ::ga2::GuestFrame frame(0x20);
        w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
        const uint32_t p=self.addr;
        store<uint32_t>(p+4,0x2fea98);
        store<uint32_t>(p+0xc,0);
        store<uint32_t>(p+8,1);
        store<uint32_t>(p+0x10,0); store<uint32_t>(p+0x14,0);
        store<uint32_t>(0x2e759c,0);
        uint32_t scene=load<uint32_t>(0x2fe2e8);
        if(!scene) {
            scene=C00059(0x20).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(0x2fe2e8,scene);
        }
        settings=load<uint32_t>(scene+0x1c)+0xae98;
    }
    // The original restores its frame before tail-jumping to the sound routine.
    Game_ApplySoundSettings_C01559(gptr<const uint8_t>(settings));
}

// orig eigou-1 0x20f810; cluster C03761
// Store a pending BGM command or apply the supplied BGM parameters.
int32_t C03761(gptr<void> self,uint64_t unused,uint64_t flag,int64_t count,gptr<uint32_t> params)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    if(count==0 || count>=6) return 4;
    if(flag) return 0;
    const uint32_t p=self.addr;
    if(load<uint32_t>(p+0x130)==1) {
        store<uint8_t>(p+0xd4,0x11);
        store<uint32_t>(p+0x130,2);
        const uint32_t first=load<uint32_t>(params.addr);
        store<uint32_t>(p+0xdc,500);
        store<uint32_t>(p+0xd8,first);
        store<uint32_t>(p+0xe4,100);
        store<uint32_t>(p+0xe8,1);
        store<uint32_t>(p+0xe0,0);
        if(count>=2) store<uint32_t>(p+0xdc,load<uint32_t>(params.addr+4));
        if(count>=3) store<uint32_t>(p+0xe0,load<uint32_t>(params.addr+8));
        if(count>=4) store<uint32_t>(p+0xe4,load<uint32_t>(params.addr+12));
        if(count>=5) store<uint32_t>(p+0xe8,load<uint32_t>(params.addr+16));
    } else {
        const uint32_t index=load<uint32_t>(params.addr);
        const float left=count>=2 ? ::ga2::fdivS(static_cast<float>(load<int32_t>(params.addr+4)),1000.f) : 0.5f;
        const float right=count>=3 ? ::ga2::fdivS(static_cast<float>(load<int32_t>(params.addr+8)),1000.f) : 0.f;
        const uint32_t volume=count>=4
            ? static_cast<uint32_t>(static_cast<int32_t>((load<uint32_t>(params.addr+12)<<14)-load<uint32_t>(params.addr+12))/200)
            : 0x1fffu;
        const uint64_t once=count>=5 ? (load<uint32_t>(params.addr+16)!=0 ? 1u : 0u) : 1u;
        (void)Game_SwitchBgmEntry_C00696(gptr<void>(load<uint32_t>(0x2e0e70)),
            static_cast<int32_t>(index),volume,volume,once,left,right);
        uint32_t scene=load<uint32_t>(0x2fe2e8);
        if(!scene) {
            scene=C00059(0x20).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(0x2fe2e8,scene);
        }
        (void)Game_SetBitInFlagArray(gptr<void>(load<uint32_t>(scene+0x1c)+8),
                                    static_cast<int32_t>(index),1);
    }
    return 0;
}
#endif

#if GA2_FAMILY_IS(A)
// orig zettai 0x1741f0, mugen-2 0x175c90; cluster C06861
// Construct the crest unit and initialize its animation members.
void C06861(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    const uint32_t p=self.addr;
    CUnitCrest_Init_C06860(self);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t vtable=0x2d5278, data24=0x2d52f0, data2c=0x2d52d8;
#else
    constexpr uint32_t vtable=0x2d6dc0, data24=0x2d6e38, data2c=0x2d6e20;
#endif
    store<uint32_t>(p+8,vtable);
    store<uint32_t>(p+0x2c,data2c);
    store<uint32_t>(p+0x24,data24);
    CHGObjAnime_CHGObjAnime(gptr<void>(p+0xaf0));
    CHGObjAnime_CHGObjAnime(gptr<void>(p+0xb14));
    store<uint32_t>(p+0x9b4,0);
    store<uint32_t>(p+0xab4,1);
    store<uint32_t>(p+0xa98,0x3f733333);
    for(uint32_t off:{0xac4u,0xac8u,0xaccu,0xad0u,0x9b0u}) store<uint32_t>(p+off,0);
    store<uint32_t>(p+0xaec,1);
    for(uint32_t off:{0xae8u,0xb38u,0xa9cu,0xaa0u,0xaa4u,0xaa8u,0xaacu,0xabcu,0xac0u,0xab0u,0xab8u,0x9bcu,0x9c0u})
        store<uint32_t>(p+off,0);
    for(uint32_t off:{0x9d0u,0x9e0u,0x9f0u,0xa00u})
        ::ga2::vu0::sqc2(p+off,::ga2::vu0::reg(0));
    store<uint32_t>(p+0xa90,0x3f800000);
    store<uint32_t>(p+0xa94,0x42340000);
    store<uint32_t>(p+0x9b8,0);
}
#endif
GA2_END_DISC_NS
