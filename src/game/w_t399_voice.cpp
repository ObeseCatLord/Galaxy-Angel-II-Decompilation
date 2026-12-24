// Voice report manager update.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x19eeb8, mugen-1 0x1acc20, mugen-2 0x1a0958, eigou-1 0x1b26a0, eigou-2 0x1ad7a8; cluster C02527
// Update visibility of the linked report items according to the scene and game state.
void C02527(::ga2::gptr<void> self)
{
    using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
    ::ga2::GuestFrame frame(0x30);
    for (unsigned i=0;i<4;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x20,31);
    constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t gameSlots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr uint32_t flags[]{0x8b40,0x9d89,0x8b48,0xae9c,0x9d8d};
    constexpr uint32_t selected[]{0x544,0x554,0x544,0x5fc,0x554};
    uint32_t scene=load<uint32_t>(sceneSlots[GA2_DISC]);
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlots[GA2_DISC],scene);
    }
    const uint32_t data=load<uint32_t>(scene+0x1c);
    const int32_t visible=load<uint8_t>(data+flags[GA2_DISC]) != 0;
    uint32_t mode=0, record=0;
    const bool forced=load<uint32_t>(self.addr+0x184)!=0;
    if (!forced) {
        const gptr<void> game(load<uint32_t>(gameSlots[GA2_DISC]));
#if GA2_FAMILY_IS(A)
        mode=Game_GetWord448(game);
#else
        mode=load<uint32_t>(game.addr+(GA2_DISC_IS(EIGOU_1)?0x4f0u:0x450u));
#endif
        if (mode>=6) return;
        if (mode==2) {
            const gptr<void> selectedGame(load<uint32_t>(gameSlots[GA2_DISC]));
            const int32_t index=load<int32_t>(selectedGame.addr+selected[GA2_DISC]);
#if GA2_FAMILY_IS(B)
            record=Game_GetTableWord178(selectedGame,index);
#else
            record=Game_GetTableWord174(selectedGame,index);
#endif
        }
    }
    for (uint32_t item=load<uint32_t>(self.addr+0x10);item;item=load<uint32_t>(item)) {
        int32_t flag=forced ? 1 : (mode<=1 ? visible : 0);
        if (!forced && mode==2) {
            const int32_t word=Game_GetWord_C02552(gptr<void>(item));
            const uint32_t target=GA2_FAMILY_IS(A)?0x16cu:0x170u;
            flag=(word!=0 && word!=load<int32_t>(record+target)) ? visible : 0;
        }
#if GA2_FAMILY_IS(A)
        Game_SetVisibleOfWord60(gptr<void>(item),flag);
#else
        Game_SetCgVisibleOfWord60(gptr<void>(item),flag);
#endif
    }
}
GA2_END_DISC_NS
