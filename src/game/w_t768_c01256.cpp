// orig zettai 0x149300, mugen-1 0x14c568, mugen-2 0x149b68,
// eigou-1 0x14d960, eigou-2 0x14d180; cluster C01256.
// Adventure scene vfn_3: dispatches draw-list or movie-manager work from the global mode and restores the GS frame mask.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

void CScene_Adv_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,31u);

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kModeObjectSlot=0x2cdb80u;
    constexpr uint32_t kObject2DSlot=0x2d4810u;
    constexpr uint32_t kMovieSlot=0x2d3d84u;
    constexpr uint32_t kObject2DSize=0x84u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kModeObjectSlot=0x2ea1b0u;
    constexpr uint32_t kObject2DSlot=0x2f0e64u;
    constexpr uint32_t kMovieSlot=0x2f0384u;
    constexpr uint32_t kObject2DSize=0x88u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kModeObjectSlot=0x2cf6a0u;
    constexpr uint32_t kObject2DSlot=0x2d6310u;
    constexpr uint32_t kMovieSlot=0x2d5884u;
    constexpr uint32_t kObject2DSize=0x84u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kModeObjectSlot=0x2f82b0u;
    constexpr uint32_t kObject2DSlot=0x2feff4u;
    constexpr uint32_t kMovieSlot=0x2fe484u;
    constexpr uint32_t kObject2DSize=0x88u;
#else
    constexpr uint32_t kModeObjectSlot=0x2eb260u;
    constexpr uint32_t kObject2DSlot=0x2f1f24u;
    constexpr uint32_t kMovieSlot=0x2f1444u;
    constexpr uint32_t kObject2DSize=0x88u;
#endif

    const uint32_t modeObject=load<uint32_t>(kModeObjectSlot);
    const uint32_t mode=Game_GetWord50(gptr<void>(modeObject));
    if(mode==0u) {
        const uint32_t foreground=load<uint32_t>(self.addr+0x0cu);
        if(foreground!=0u) {
            (void)Gs_SetFrameMask(0u,0xff000000u);
            Common_DrawSpriteList_C00557(gptr<void>(load<uint32_t>(self.addr+0x0cu)));
        }
        uint32_t manager=load<uint32_t>(kObject2DSlot);
        if(manager==0u) {
            manager=C00059(kObject2DSize).addr;
            Game_InitObject2D6308(gptr<void>(manager));
            store<uint32_t>(kObject2DSlot,manager);
        }
        C03939(gptr<void>(manager));
        const uint32_t secondary=load<uint32_t>(self.addr+0x10u);
        if(secondary!=0u)
            Common_DrawSpriteList_C00557(gptr<void>(secondary));
    } else if(mode==1u) {
        uint32_t movie=load<uint32_t>(kMovieSlot);
        if(movie==0u) {
            movie=C00059(0x0cu).addr;
            Common_InitMovieManager(gptr<void>(movie));
            store<uint32_t>(kMovieSlot,movie);
        }
        C00473(gptr<void>(movie));
    }
    (void)Gs_SetFrameMask(0u,0u);
}

GA2_END_DISC_NS
