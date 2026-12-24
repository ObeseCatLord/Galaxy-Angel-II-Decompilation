// t238: deleting destructors (vtable slot 1) of three unit classes, the TV effect and two omake pages. Names are the RTTI vtable
// hints of the dossiers.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t238.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // Frame 0x20: s0 +0, s1 +8, ra +0x10.
    void saveDtorFrame238(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
    }

    // The three class tables of a unit: +8, +0x24 and +0x2c.
    void vtables238(uint32_t object, uint32_t a, uint32_t b, uint32_t c)
    {
        at<uint32_t>(object + 8u) = a;
        at<uint32_t>(object + 0x24u) = b;
        at<uint32_t>(object + 0x2cu) = c;
    }

    // Flags bit 0 releases the object (a tail call, after the frame).
    void releaseIfAsked238(gptr<void> self, uint32_t flags)
    {
        if ((flags & 1u) != 0u)
            (void)C00060(self);
    }
}

// orig zettai 0x0017c050, mugen-1 0x00186d70, mugen-2 0x0017daf0, eigou-1 0x0018ac98, eigou-2 0x00187890; cluster C02088
// CUnitOCSharp::vfn_1 (RTTI): class tables, CUnitOldCrest's destructor without the release, then C00060 when flags bit 0 is set.
void CUnitOCSharp_vfn_1(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame238(frame);
        vtables238(self.addr, kData_Vtbl_OCSharpA_t238, kData_Vtbl_OCSharpB_t238, kData_Vtbl_OCSharpC_t238);
        CUnitOldCrest_vfn_1(self, 0u);
    }
    releaseIfAsked238(self, flags);
}

// orig zettai 0x0017c838, mugen-1 0x00187568, mugen-2 0x0017e2d8, eigou-1 0x0018b4b0, eigou-2 0x00188088; cluster C02103
// CUnitOCLucky::vfn_1 (RTTI): as C02088 with its own class tables.
void CUnitOCLucky_vfn_1(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame238(frame);
        vtables238(self.addr, kData_Vtbl_OCLuckyA_t238, kData_Vtbl_OCLuckyB_t238, kData_Vtbl_OCLuckyC_t238);
        CUnitOldCrest_vfn_1(self, 0u);
    }
    releaseIfAsked238(self, flags);
}

// orig zettai 0x0017ce70, mugen-1 0x001877d8, mugen-2 0x0017e910, eigou-1 0x0018bc38, eigou-2 0x001882f8; cluster C02117
// CUnitFriend::vfn_1 (RTTI): class tables, CUnit's destructor without the release, then C00060 when flags bit 0 is set.
void CUnitFriend_vfn_1(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame238(frame);
        vtables238(self.addr, kData_Vtbl_UnitFriendA_t238, kData_Vtbl_UnitFriendB_t238, kData_Vtbl_UnitFriendC_t238);
        CUnit_vfn_1(self, 0u);
    }
    releaseIfAsked238(self, flags);
}

// orig zettai 0x001dc130, mugen-1 0x001f47d0, mugen-2 0x001ddbd8, eigou-1 0x001feb08, eigou-2 0x001f53b0; cluster C03534
// AdvMode::CTvEffect::vfn_1 (RTTI): class table +0x18, the CG node +0x1c released to the manager at +0x48 of the object of +0,
// the base class table, then C00060 when flags bit 0 is set.
void AdvMode_CTvEffect_vfn_1(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame238(frame);
        const uint32_t object = self.addr;
        at<uint32_t>(object + 0x18u) = kData_Vtbl_TvEffect_t238;
        const uint32_t owner = at<uint32_t>(object);
        const uint32_t node = at<uint32_t>(object + 0x1cu);
        Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(owner + 0x48u)), gptr<void>(node));
        at<uint32_t>(object + 0x18u) = kData_Vtbl_AdvEffectBase_t238;
    }
    releaseIfAsked238(self, flags);
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0014a848; cluster C01172
// COmakeChapterSelectPage::vfn_1 (RTTI): class table +0x10, the scene nodes released when the word +0xb78 is set, the page base
// table, then C00060 when flags bit 0 is set.
void COmakeChapterSelectPage_vfn_1(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame238(frame);
        const uint32_t object = self.addr;
        at<uint32_t>(object + 0x10u) = kData_Vtbl_OmakeChapterPage_t238;
        if (at<uint32_t>(object + 0xb78u) != 0u)
            Game_ReleaseOmakeSceneNodes_C01106(self);
        at<uint32_t>(object + 0x10u) = kData_Vtbl_OmakePageBase_t238;
    }
    releaseIfAsked238(self, flags);
}

// orig eigou-1 0x0014b4e8; cluster C01203
// COmakeSoundTest::vfn_1 (RTTI): as C01172 with the word +0x5c and Game_ReleaseSoundTest_C01204.
void COmakeSoundTest_vfn_1(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame238(frame);
        const uint32_t object = self.addr;
        at<uint32_t>(object + 0x10u) = kData_Vtbl_OmakeSoundTest_t238;
        if (at<uint32_t>(object + 0x5cu) != 0u)
            Game_ReleaseSoundTest_C01204(self);
        at<uint32_t>(object + 0x10u) = kData_Vtbl_OmakePageBase_t238;
    }
    releaseIfAsked238(self, flags);
}
#endif
GA2_END_DISC_NS
