// t216: two scene draw methods, a timed music stop and two unit constructors. Descriptive names; the class names are
// the program's (RTTI, the Ghidra vtable symbols).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00153e80, mugen-1 0x00157e08, mugen-2 0x00154778, eigou-1 0x00159db8, eigou-2 0x00158c78; cluster C01384
// Draws the save/load scene's sprite list, then sets the depth test state. Frame 0x10: ra at +0.
void CScene_SaveLoad_vfn_3(gptr<void> self)
{
    (void)self;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    Common_DrawSpriteList_C00557(gptr<void>(load<uint32_t>(kData_Ptr_SaveLoadList_t216)));
    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
}

// orig zettai 0x0013c510, mugen-1 0x0013d600, mugen-2 0x0013d0b0, eigou-1 0x0013d280, eigou-2 0x0013e488; cluster C01017
// Draws the title scene when its word +8 is set: the background clumps in state 4 (5 on mugen-2), then the sprite list.
// Frame 0x10: s0 at +0, ra at +8.
void CScene_Title_vfn_3(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kState = 0x68u, kClumps = 0x98u, kShown = 4u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kState = 0x68u, kClumps = 0x98u, kShown = 5u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x88u, kClumps = 0xbcu, kShown = 4u;
#else
    constexpr uint32_t kState = 0xa0u, kClumps = 0xd4u, kShown = 4u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t object = self.addr;
    if (load<uint32_t>(object + 8u) == 0u)
        return;
    if (load<uint32_t>(object + kState) == kShown)
        Game_DrawBackgroundClumps_C01002(gptr<void>(load<uint32_t>(object + kClumps)));
    Common_DrawSpriteList_C00557(gptr<void>(load<uint32_t>(object + 0xcu)));
}

// orig zettai 0x001ed0a0, mugen-1 0x00206170, mugen-2 0x001eeb58, eigou-1 0x00212360, eigou-2 0x00206dd8; cluster C03784
// When the third argument is zero, stops the music over *milliseconds / 1000 seconds (0.5 unless the fourth argument is
// positive). Returns 0. Frame 0x10: ra at +0.
int32_t Game_StopBgmTimed_C03784(uint64_t unk_a0, uint64_t unk_a1, uint64_t skip, int64_t count, gptr<int32_t> milliseconds)
{
    (void)unk_a0;
    (void)unk_a1;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    if (skip != 0u)
        return 0;
    float seconds = 0.5f;
    if (count > 0)
        seconds = static_cast<float>(load<int32_t>(milliseconds.addr)) / 1000.0f;
    const gptr<void> manager(load<uint32_t>(kData_Ptr_BgmMgr_t216));
#if GA2_DISC_IS(ZETTAI)
    Game_FadeOutBgm_C06709(manager, seconds);
#else
    Common_BgmMgrStop_C00705(manager, seconds);
#endif
    return 0;
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
namespace
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kUnit216 = 0xba0u, kRecords216 = 0xea4u;
#else
    constexpr uint32_t kUnit216 = 0xaa0u, kRecords216 = 0xcb8u;
#endif
}

// orig mugen-1 0x001874f0, eigou-1 0x0018b438, eigou-2 0x00188010; cluster C02102
// Constructor on top of CUnitOldCrest: the three tables, then its own words; +0xc of the unit block is the record
// (0x80 bytes each) the index word selects. Frame 0x10: s0 at +0, ra at +8.
void CUnitOCLucky_CUnitOCLucky(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t object = self.addr;
    CUnitOldCrest_CUnitOldCrest(self);
    store<uint32_t>(object + 8u, kData_Vt_LuckyMain_t216);
    store<uint32_t>(object + 0x24u, kData_Vt_LuckyB_t216);
    store<uint32_t>(object + 0x2cu, kData_Vt_LuckyC_t216);
    store<uint32_t>(object + kUnit216, 0u);
    store<uint32_t>(object + kUnit216 + 4u, 0u);
    const uint32_t tables = load<uint32_t>(kData_Ptr_GameTables_t216);
    const uint32_t index = load<uint32_t>(kData_Word_LuckyIndex_t216);
    const uint32_t records = load<uint32_t>(tables + kRecords216);
    store<uint32_t>(object + kUnit216 + 8u, 0u);
    store<uint32_t>(object + kUnit216 + 0xcu, records + (index << 7));
}

// orig mugen-1 0x00185f20, eigou-1 0x00189e40, eigou-2 0x00186a40; cluster C02082
// Constructor on top of CUnitOldCrest, as above, with five more words cleared from +0x28 downwards. Frame 0x10.
void CUnitOCSharp_CUnitOCSharp(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t object = self.addr;
    CUnitOldCrest_CUnitOldCrest(self);
    store<uint32_t>(object + 8u, kData_Vt_SharpMain_t216);
    store<uint32_t>(object + 0x24u, kData_Vt_SharpB_t216);
    store<uint32_t>(object + 0x2cu, kData_Vt_SharpC_t216);
    store<uint32_t>(object + kUnit216, 0u);
    store<uint32_t>(object + kUnit216 + 4u, 0u);
    const uint32_t tables = load<uint32_t>(kData_Ptr_GameTables_t216);
    const uint32_t index = load<uint32_t>(kData_Word_SharpIndex_t216);
    const uint32_t records = load<uint32_t>(tables + kRecords216);
    store<uint32_t>(object + kUnit216 + 0xcu, 0u);
    store<uint32_t>(object + kUnit216 + 0x10u, 0u);
    store<uint32_t>(object + kUnit216 + 8u, records + (index << 7));
    store<uint32_t>(object + kUnit216 + 0x14u, 0u);
    store<uint32_t>(object + kUnit216 + 0x2cu, 0u);
    store<uint32_t>(object + kUnit216 + 0x30u, 0u);
    store<uint32_t>(object + kUnit216 + 0x34u, 0u);
    for (uint32_t i = 0; i < 5u; ++i)
        store<uint32_t>(object + kUnit216 + 0x28u - 4u * i, 0u);
    store<uint32_t>(object + kUnit216 + 0x3cu, 0u);
    store<uint32_t>(object + kUnit216 + 0x40u, 0u);
    store<uint32_t>(object + kUnit216 + 0x44u, 0u);
    store<uint32_t>(object + kUnit216 + 0x48u, 0u);
    store<uint32_t>(object + kUnit216 + 0x38u, 0u);
}
#endif
GA2_END_DISC_NS
