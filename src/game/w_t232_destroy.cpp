// t232: deleting destructors (vtable slot 1 / 7) and the release of a counter effect. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t232.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t sx232d(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The three class tables of a task object: +8, +0x24 and +0x2c.
    void vtables232(uint32_t object, uint32_t a, uint32_t b, uint32_t c)
    {
        at<uint32_t>(object + 8u) = a;
        at<uint32_t>(object + 0x24u) = b;
        at<uint32_t>(object + 0x2cu) = c;
    }
}

// orig zettai 0x0016c968, mugen-1 0x00177410, mugen-2 0x0016e408, eigou-1 0x0017b0d8, eigou-2 0x00177f30; cluster C01888
// CSLGTBoxManager::vfn_1 (RTTI): class tables, the CG node at +0x160 released to the game's manager (zettai and mugen-2 ask
// Game_GetWord458 and read the node again; the others read the word +0x460, eigou-1 +0x500, of the game object), the object at
// +0x164 released through C03269, then CObjBase's destructor. Flags bit 0 frees self (tail call), else v0 is 0.
// Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
uint64_t CSLGTBoxManager_vfn_1(gptr<void> self, uint64_t flags)
{
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        const uint32_t node = at<uint32_t>(object + 0x160u);
        vtables232(object, kData_Vt_SlgtBoxA_t232, kData_Vt_SlgtBoxB_t232, kData_Vt_SlgtBoxC_t232);
        if (node != 0u)
        {
#if GA2_FAMILY_IS(A)
            const uint32_t manager = Game_GetWord458(gptr<void>(at<uint32_t>(kData_Ptr_Game_t232)));
            Common_ReleaseCgNode_C00549(gptr<void>(manager), gptr<void>(at<uint32_t>(object + 0x160u)));
#else
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kManager = 0x500u;
#else
            constexpr uint32_t kManager = 0x460u;
#endif
            const uint32_t manager = at<uint32_t>(at<uint32_t>(kData_Ptr_Game_t232) + kManager);
            Common_ReleaseCgNode_C00549(gptr<void>(manager), gptr<void>(node));
#endif
            at<uint32_t>(object + 0x160u) = 0u;
        }
        const uint32_t cache = at<uint32_t>(object + 0x164u);
        if (cache != 0u)
        {
            Game_ReleaseResCacheIfSelected_C03269(gptr<void>(cache), 3u);
            at<uint32_t>(object + 0x164u) = 0u;
        }
        (void)CObjBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x0017a0f8, mugen-1 0x00184df0, mugen-2 0x0017bb98, eigou-1 0x00188d10, eigou-2 0x00185910; cluster C02067
// CUnitOCHappy::vfn_1 (RTTI): class tables, the record vector at +0x9b0 (mugen-1 / eigou-2 +0xaa0, eigou-1 +0xba0) freed to the
// default heap (the original first walks its records, which have nothing to destroy), then CUnitOldCrest's destructor and,
// with flags bit 0, C00060. v0 is C00060's result or 0. Frame 0x30: the begin pointer +0, s0 +0x10, s1 +0x18, ra +0x20.
uint64_t CUnitOCHappy_vfn_1(gptr<void> self, uint64_t flags)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kRecords = 0x9b0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kRecords = 0xba0u;
#else
    constexpr uint32_t kRecords = 0xaa0u;
#endif
    const uint32_t object = self.addr;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t begin = at<uint32_t>(object + kRecords + 4u);
    vtables232(object, kData_Vt_OCHappyA_t232, kData_Vt_OCHappyB_t232, kData_Vt_OCHappyC_t232);
    at<uint32_t>(frame.addr()) = begin;
    if (begin != 0u)
        (void)C00024(gptr<void>(kData_Heap_Default_t232), gptr<void>(begin), sx232d(kData_Str_OCHappyFile_t232), 0x86u);
    CUnitOldCrest_vfn_1(self, 0u);
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x001c7fd8, mugen-1 0x001cc680, mugen-2 0x001c9a78, eigou-1 0x001d3d00, eigou-2 0x001cd218; cluster C03049
// COCKungFuClaw::vfn_1 (RTTI): class tables, Game_QueueTreeAt58AndClear_C03054, then CTaskBase's destructor, whose result is
// returned unless flags bit 0 frees self (tail call). Frame 0x20: s0 +0, s1 +8, ra +0x10. The dossier's block goes on with two
// more routines behind the return that are functions of their own.
uint64_t COCKungFuClaw_vfn_1(gptr<void> self, uint64_t flags)
{
    uint64_t result;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        vtables232(self.addr, kData_Vt_ClawA_t232, kData_Vt_ClawB_t232, kData_Vt_ClawC_t232);
        Game_QueueTreeAt58AndClear_C03054(self);
        result = CTaskBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return result;
}

// orig zettai 0x001d2468, mugen-1 0x001ea698, mugen-2 0x001d3f08, eigou-1 0x001f4688, eigou-2 0x001eb278; cluster C03332
// AdvMode::CGuideWin::vfn_1 (RTTI): class tables, the three CG nodes +0x4c..+0x54 released to the manager +0x48, then the task
// base. Flags bit 0 frees self (tail call), else v0 is 0. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
uint64_t AdvMode_CGuideWin_vfn_1(gptr<void> self, uint64_t flags)
{
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);
        vtables232(object, kData_Vt_GuideA_t232, kData_Vt_GuideB_t232, kData_Vt_GuideC_t232);
        for (uint32_t i = 0; i < 3u; ++i)
        {
            const uint32_t slot = object + 0x4cu + 4u * i;
            const uint32_t node = at<uint32_t>(slot);
            Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(object + 0x48u)), gptr<void>(node));
            at<uint32_t>(slot) = 0u;
        }
        (void)CTaskBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x0014de80, mugen-1 0x001513d0, mugen-2 0x0014e6e8, eigou-1 0x00152ce8, eigou-2 0x00151fe8; cluster C01312
// CScene_GameOver::vfn_7 (RTTI): class table +4; when the CG manager +0xc exists, the nodes +0x10..+0x18 and +0x1c are released to
// it (the manager is read again after each call) and it is destroyed; then the CScene table. Flags bit 0 frees self (tail call),
// else v0 is the CScene table address the last store used. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
uint64_t CScene_GameOver_vfn_7(gptr<void> self, uint64_t flags)
{
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x18u, w114::kRa);
        at<uint32_t>(object + 4u) = kData_Vt_GameOver_t232;
        uint32_t manager = at<uint32_t>(object + 0xcu);
        if (manager != 0u)
        {
            for (uint32_t i = 0; i < 3u; ++i)
            {
                Common_ReleaseCgNode_C00549(gptr<void>(manager), gptr<void>(at<uint32_t>(object + 0x10u + 4u * i)));
                manager = at<uint32_t>(object + 0xcu);
            }
            Common_ReleaseCgNode_C00549(gptr<void>(manager), gptr<void>(at<uint32_t>(object + 0x1cu)));
            manager = at<uint32_t>(object + 0xcu);
            if (manager != 0u)
                Common_DeleteCgNodeList_C00578(gptr<void>(manager), 3u);
            at<uint32_t>(object + 0xcu) = 0u;
        }
        at<uint32_t>(object + 4u) = kData_Vt_Scene_t232;
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return sx232d(kData_Vt_Scene_t232);
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001debd0, eigou-1 0x001e6670, eigou-2 0x001df768; cluster C03164
// Releases what the counter effect holds from +0x60: its list entry (the list is word +4 of the handle owner) and the object
// at +0x60 (deleting destructor in the vtable at +0x1c, slot +8); when the word +0x74 is 1 the clump +0x64 goes to the game's
// clump list (+0x670, eigou-1 +0x734). eigou-1 then clears the bit numbered by word +0x170 of the record +0x68 (1..15) in the
// game's word +0xb80. Frame 0x10: s0 +0, ra +8 (eigou-1 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18).
void Game_ReleaseCounterEffect_C03164(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kClumps = 0x734u;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
#else
    constexpr uint32_t kClumps = 0x670u;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
#endif
    const uint32_t block = self.addr + 0x60u;
    const uint32_t key = at<uint32_t>(block);
    Common_RemoveWordFromList28_C00429(gptr<void>(at<uint32_t>(at<uint32_t>(kData_Ptr_HandleOwner_t232) + 4u)), key);
    const uint32_t object = at<uint32_t>(block);
    if (object != 0u)
    {
        const uint32_t slot = at<uint32_t>(object + 0x1cu) + 8u;
        const uint32_t adjust = static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(slot)));
        const uint32_t function = at<uint32_t>(slot + 4u);
        ::ga2::call<void(uint32_t, uint64_t, uint64_t)>(function, object + adjust, 3u, sx232d(object));
    }
    if (at<uint32_t>(block + 0x14u) == 1u)
    {
        const uint32_t clump = at<uint32_t>(block + 4u);
        Common_ReleaseClumpParts_C00646(gptr<void>(at<uint32_t>(kData_Ptr_Game_t232) + kClumps), gptr<void>(clump));
    }
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t record = at<uint32_t>(block + 8u);
    const uint32_t game = at<uint32_t>(kData_Ptr_Game_t232);
    const uint32_t number = at<uint32_t>(record + 0x170u);
    if (number - 1u < 0xfu)
        at<uint32_t>(game + 0xb80u) = at<uint32_t>(game + 0xb80u) & ~(1u << (number & 31u));
#endif
}
#endif
GA2_END_DISC_NS
