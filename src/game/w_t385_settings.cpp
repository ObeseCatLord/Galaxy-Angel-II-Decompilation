#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x13cd90, mugen-2 0x13d940; cluster C06727
// Copy the settings bytes and apply the selected sound operation.
void C06727(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t sceneSlot=0x2d3be8, soundOffset=0x8b3c;
    constexpr uint32_t movieSlot=0x2d3d80, soundSlot=0x2b68e0;
#else
    constexpr uint32_t sceneSlot=0x2d56e8, soundOffset=0x8b44;
    constexpr uint32_t movieSlot=0x2d5880, soundSlot=0x2b83e0;
#endif
    uint32_t scene=load<uint32_t>(sceneSlot);
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot,scene);
    }
    const uint32_t settings=load<uint32_t>(scene+0x1c)+soundOffset;
    store<uint8_t>(settings,load<uint8_t>(self.addr+0x130));
    store<uint8_t>(settings+1,load<uint8_t>(self.addr+0x134));
    store<uint8_t>(settings+2,load<uint32_t>(self.addr+0x138)==0);
    for (uint32_t i=3;i<8;++i)
        store<uint8_t>(settings+i,load<uint8_t>(self.addr+0x130+4*i));
    const uint32_t mode=load<uint32_t>(self.addr+0x12c);
    if (mode==0 || mode==3 || mode>=8) return;
    Game_ApplyDirectSoundSettings_C06783(gptr<const uint8_t>(settings));
    if (mode==1 && load<uint8_t>(settings+1)) {
        uint32_t movie=load<uint32_t>(movieSlot);
        if (!movie) {
            movie=C00059(0x1c).addr;
            Common_InitObjectWithTable18(gptr<void>(movie));
            store<uint32_t>(movieSlot,movie);
        }
        Common_SetMovieCommand0_C06692(gptr<void>(movie),0.5f,0xa0);
    } else if (mode==4) {
        const uint32_t old=load<uint32_t>(self.addr+0x150);
        if (old) {
            Common_ActivateSlot(gptr<void>(load<uint32_t>(soundSlot)),static_cast<int32_t>(old));
            store<uint32_t>(self.addr+0x150,0);
        }
        if (load<uint8_t>(settings+4))
            store<uint32_t>(self.addr+0x150,Common_PlaySoundOnFreeStream_C00652(
                gptr<void>(load<uint32_t>(soundSlot)),0,0x3fff,0,0));
    }
}
GA2_END_DISC_NS
#endif
