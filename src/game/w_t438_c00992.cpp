// orig zettai 0x13a290, mugen-1 0x13ae30, mugen-2 0x13aab8, eigou-1 0x13af90, eigou-2 0x13bb48; cluster C00992
// Allocate and initialize the scene selected by the factory's one-based selector.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
inline gptr<void> makeScene(uint64_t size)
{
    return C00059(size);
}
}

gptr<void> CGalaxyAngel2SceneFactory_vfn_1(gptr<void> self, uint32_t selector)
{
    (void)self;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);

    // Each disc's jump table sends selectors 2, 3, 4, 5 to bodies 3, 4, 5, 2 in address order.
    switch (selector)
    {
#if GA2_DISC_IS(ZETTAI)
    case 1:
    {
        const gptr<void> scene = makeScene(0x1a4u);
        Game_InitSceneTitle(scene);
        return scene;
    }
#else
    case 1:
    {
#if GA2_DISC_IS(EIGOU_1)
        const gptr<void> scene = makeScene(0x1c8u);
        (void)C01005(scene);
#else
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        const gptr<void> scene = makeScene(0x1e0u);
#else
        const gptr<void> scene = makeScene(0x1a4u);
#endif
        (void)Game_InitializeSceneTitle_C07284(scene);
#endif
        return scene;
    }
#endif
    case 5:
    {
        const gptr<void> scene = makeScene(0x38u);
        (void)Game_InitSceneConfig_C01091(scene);
        return scene;
    }
    case 2:
    {
#if GA2_DISC_IS(EIGOU_1)
        const gptr<void> scene = makeScene(0x24u);
        (void)C01258(scene);
#else
        const gptr<void> scene = makeScene(0x20u);
        (void)Game_InitializeAdvObject_C06761(scene);
#endif
        return scene;
    }
    case 3:
    {
        const gptr<void> scene = makeScene(0x0cu);
        C01233(scene);
        return scene;
    }
    case 4:
    {
        const gptr<void> scene = makeScene(0x14u);
        Game_InitSceneAngelSelect(scene);
        return scene;
    }
    case 6:
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const gptr<void> scene = makeScene(0x24u);
#else
        const gptr<void> scene = makeScene(0x28u);
#endif
        (void)Game_InitSceneGameOver_C01311(scene);
        return scene;
    }
    case 7:
    {
        const gptr<void> scene = makeScene(0x14u);
        Common_StoreStaticAddress_C01335(scene);
        return scene;
    }
    case 8:
    {
        const gptr<void> scene = makeScene(0x08u);
        Game_InitSceneMovie(scene);
        return scene;
    }
    case 9:
    {
        const gptr<void> scene = makeScene(0x10u);
        Game_SetVtblCScene_SaveLoadAt4(scene);
        return scene;
    }
    case 10:
    {
#if GA2_DISC_IS(EIGOU_1)
        const gptr<void> scene = makeScene(0x18u);
        C01152(scene);
#else
        const gptr<void> scene = makeScene(0x18u);
        (void)Game_InitSceneOmake_C06760(scene);
#endif
        return scene;
    }
    case 11:
    {
        const gptr<void> scene = makeScene(0x58u);
        (void)Game_InitSlgNowLoading_C01421(scene);
        return scene;
    }
#if !GA2_DISC_IS(ZETTAI)
    case 12:
    {
#if GA2_DISC_IS(MUGEN_2)
        const gptr<void> scene = makeScene(0x118u);
#else
        const gptr<void> scene = makeScene(0x16cu);
#endif
        Game_InitSceneDiscChange(scene);
        return scene;
    }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    case 13:
    {
#if GA2_DISC_IS(EIGOU_1)
        const gptr<void> scene = makeScene(0x59cu);
        (void)C01455(scene);
#else
        const gptr<void> scene = makeScene(0x69cu);
        (void)Game_InitSceneTutorial_C07290(scene);
#endif
        return scene;
    }
#endif
#endif
    default:
        return gptr<void>(0u);
    }
}

GA2_END_DISC_NS
