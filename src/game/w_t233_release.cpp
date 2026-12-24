// t233: release and destructor routines of scenes and game objects. Names are descriptive except the vtable hints
// (CScene_Tutorial::vfn_7, COCTrickFlyer::vfn_1, CScene_3DEffectTest::vfn_4, AdvMode::CParticleEffect::vfn_1).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t233_vcall.h"
#include "ga2/data_addr_wave_t233.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001a9a58, mugen-2 0x001ab4f8; cluster C07025
// Releases the range storage of six vectors (+0x60..+0x118), the four heap blocks at +0x154, +0x150, +0x15c, +0x158 and
// the textures at +0x148, +0x14c, then the five textures of the global table. Frame 0x20: s0..s2 +0, ra +0x18.
void Game_ReleaseModelCache_C07025(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t base = self.addr + 0x60u;
    (void)Game_ReleaseRangeStorage_C01627(gptr<void>(base));
    for (const uint32_t offset : {0x24u, 0x4cu, 0x70u, 0x94u, 0xb8u})
        (void)Game_ReleaseRangeStorage_C01627(gptr<void>(base + offset));
    for (const uint32_t offset : {0xf4u, 0xf0u, 0xfcu, 0xf8u})
        (void)C00060(gptr<void>(at<uint32_t>(base + offset)));
    for (const uint32_t offset : {0xe8u, 0xecu})
        (void)Axl_ReleaseTexture_C04692(gptr<void>(at<uint32_t>(base + offset)));
    for (uint32_t i = 0; i < 5u; ++i)
        (void)Axl_ReleaseTexture_C04692(gptr<void>(at<uint32_t>(kData_Table_EffectWords_t233 + 4u * i)));
}
#endif

// orig zettai 0x001574f8, mugen-1 0x0015d590, mugen-2 0x00158f90, eigou-1 0x0015f5f0, eigou-2 0x0015dfc0; cluster C01481
// Releases the textures of the four words at +0 and of the word at +0x10 (those set); frees self when bit 0 of `flags`
// is set (a tail call whose result is returned), else returns 0. Frame 0x30: s0..s3 +0, ra +0x20.
uint64_t Game_ReleaseTexturesAndDelete_C01481(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x20u, w114::kRa);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x18u, w114::kS3);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const uint32_t texture = at<uint32_t>(self.addr + 4u * i);
            if (texture != 0u)
                (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
        }
        const uint32_t last = field<uint32_t>(self, 0x10);
        if (last != 0u)
            (void)Axl_ReleaseTexture_C04692(gptr<void>(last));
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x001da548, mugen-1 0x001f2be8, mugen-2 0x001dbff0, eigou-1 0x001fcf20, eigou-2 0x001f37c8; cluster C03510
// Restores the class table at +0x18, releases the node at +0x1c from the list owner [[self+0]+0x48], destroys the
// emitter at +0x20 when set, stores the base table and frees self when bit 0 of `flags` is set (tail call; its result
// is returned, else the base table's address). Frame 0x20: s0 +0, s1 +8, ra +0x10.
uint64_t AdvMode_CParticleEffect_vfn_1_C03510(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        field<uint32_t>(self, 0x18) = kData_Vtbl_ParticleEffect_t233;
        const uint32_t parent = field<uint32_t>(self, 0x0);
        const uint32_t node = field<uint32_t>(self, 0x1c);
        Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(parent + 0x48u)), gptr<void>(node));
        const uint32_t emitter = field<uint32_t>(self, 0x20);
        if (emitter != 0u)
        {
            Game_C03528(gptr<void>(emitter));
            field<uint32_t>(self, 0x20) = 0u;
        }
        field<uint32_t>(self, 0x18) = kData_Vtbl_AdvEffectBase_t233;
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return t233::sx(kData_Vtbl_AdvEffectBase_t233);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0015be38, eigou-1 0x0015dea0, eigou-2 0x0015c868; cluster C01456
// Stores the class table at +4; when the word +8 is set releases the node +0xc from it, deletes it (flags 3) and clears
// it; stores the base table and frees self when bit 0 of `flags` is set (tail call; else the base table's address is
// returned). Frame 0x20: s0 +0, s1 +8, ra +0x10.
uint64_t CScene_Tutorial_vfn_7(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        field<uint32_t>(self, 4) = kData_Vtbl_TutorialA_t233;
        const uint32_t list = field<uint32_t>(self, 8);
        if (list != 0u)
        {
            Common_ReleaseCgNode_C00549(gptr<void>(list), gptr<void>(field<uint32_t>(self, 0xc)));
            const uint32_t again = field<uint32_t>(self, 8);
            if (again != 0u)
                Common_DeleteCgNodeList_C00578(gptr<void>(again), 3u);
            field<uint32_t>(self, 8) = 0u;
        }
        field<uint32_t>(self, 4) = kData_Vtbl_TutorialB_t233;
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return t233::sx(kData_Vtbl_TutorialB_t233);
}
#endif

// orig zettai 0x00178d30, mugen-1 0x00183ab0, mugen-2 0x0017a7d0, eigou-1 0x001879d0, eigou-2 0x001845d0; cluster C02030
// Restores the three class tables (+0x2c, +8, +0x24), queues the tree at +0x5c, removes the word +0x58 from the holder's
// list, runs the task destructor (flags 0) and frees self when bit 0 of `flags` is set (tail call; else the task
// destructor's result is returned). Frame 0x20: s0 +0, s1 +8, ra +0x10.
uint64_t COCTrickFlyer_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t result;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        field<uint32_t>(self, 0x2c) = kData_Vtbl_FlyerC_t233;
        field<uint32_t>(self, 0x8) = kData_Vtbl_Flyer_t233;
        field<uint32_t>(self, 0x24) = kData_Vtbl_FlyerB_t233;
        Game_QueueTreeAt5CAndClear_C02041(self);
        const uint32_t holder = at<uint32_t>(kData_Ptr_Handles_t233);
        const uint32_t list = at<uint32_t>(holder + 4u);
        Common_RemoveWordAndRelease_C00426(gptr<void>(list), t233::sx(field<uint32_t>(self, 0x58)));
        result = CTaskBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return result;
}

// orig zettai 0x001d7cc0, mugen-1 0x001f0318, mugen-2 0x001d9768, eigou-1 0x001fa4a8, eigou-2 0x001f0ef8; cluster C03434
// Releases the node +0x18 (owner +4), destroys the panels at +0x10 and +0x14 (flags 3), clears the three words and, when
// bit 0 of `flags` is set, returns self to the panel pool. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_ReleasePanelPair_C03434(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t node = field<uint32_t>(self, 0x18);
        if (node != 0u)
            Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 4)), gptr<void>(node));
        const uint32_t first = field<uint32_t>(self, 0x10);
        if (first != 0u)
            Game_DestroyPanel_C03311(gptr<void>(first), 3u);
        const uint32_t second = field<uint32_t>(self, 0x14);
        if (second != 0u)
            Game_DestroyPanel_C03311(gptr<void>(second), 3u);
        field<uint32_t>(self, 0x18) = 0u;
        field<uint32_t>(self, 0x10) = 0u;
        field<uint32_t>(self, 0x14) = 0u;
    }
    if ((flags & 1u) != 0u)
        AxlFixedMemPool_Free(gptr<void>(kData_Pool_Panels_t233), self);
}

// orig zettai 0x00154710, mugen-1 0x00158628, mugen-2 0x00155008, eigou-1 0x0015a5f0, eigou-2 0x00159498; cluster C01400
// Destroys the animation +0x44, the objects +0x3c and +0x40 (vtables at +8 and +4), the pool pair at +8 and the object
// +0x48 (vtable at +0xc8). Frame 0x10: s0 +0, ra +8.
void CScene_3DEffectTest_vfn_4(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    (void)AxlAnimDestroy(t233::sx(field<uint32_t>(self, 0x44)));
    uint32_t object = field<uint32_t>(self, 0x3c);
    if (object != 0u)
        t233::destroy3(object, 0x8u);
    object = field<uint32_t>(self, 0x40);
    if (object != 0u)
        t233::destroy3(object, 0x4u);
    Common_DestroyPoolPair_C00645(gptr<void>(self.addr + 8u));
    object = field<uint32_t>(self, 0x48);
    if (object != 0u)
        t233::destroy3(object, 0xc8u);
}

// orig zettai 0x00153808, mugen-1 0x00157780, mugen-2 0x001540f8, eigou-1 0x00159730, eigou-2 0x001585f0; cluster C01366
// Releases the font texture if the word is set, resets the CG slot state, clears the two words, hides the CG object
// (manager +0, object +4), releases the six pool nodes and clears the font word. Frame 0x20: s0..s2 +0, ra +0x18.
void Game_ReleaseEffectTestScene_C01366(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFont = 0xcecu, kSlots = 0x130u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFont = 0xe28u, kSlots = 0x1b8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFont = 0x1094u, kSlots = 0x180u;
#else
    constexpr uint32_t kFont = 0xe2cu, kSlots = 0x1b8u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x18u, w114::kRa);
    if (field<uint32_t>(self, kFont) != 0u)
        (void)Common_ReleaseFontTexture_C00287();
    (void)Game_ResetCgSlotStateBig_C01380(self);
    (void)Common_ClearTwoWords();
    const uint32_t object = field<uint32_t>(self, 4);
    if (object != 0u)
        (void)Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0)), gptr<void>(object), 0);
    for (uint32_t i = 0; i < 6u; ++i)
    {
        const uint32_t slot = self.addr + kSlots + 4u * i;
        const uint32_t node = at<uint32_t>(slot);
        if (node != 0u)
        {
            Common_ReleasePoolNode_C00195(t233::sx(node));
            at<uint32_t>(slot) = 0u;
        }
    }
    field<uint32_t>(self, kFont) = 0u;
}
GA2_END_DISC_NS
