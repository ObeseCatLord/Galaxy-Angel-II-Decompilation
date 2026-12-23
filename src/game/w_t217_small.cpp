// t217: small scene functions: the now loading and disc change draws, a sound command reorder and a BGM fade.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t217.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

// orig zettai 0x00155e78, mugen-1 0x00159de8, mugen-2 0x00156770, eigou-1 0x0015bdb0, eigou-2 0x0015ac58; cluster C01422
// The now loading scene's draw: draws the sprite list at +8. Frame 0x10: ra +0.
void CScene_SlgNowLoading_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    Common_DrawSpriteList_C00557(gptr<void>{load<uint32_t>(self.addr + 8u)});
}

// orig zettai 0x0012d7b0, mugen-1 0x0012e028, mugen-2 0x0012de70, eigou-1 0x0012e188, eigou-2 0x0012e028; cluster C00792
// Scream bank command with the bank last: (command, unused, bank). Frame 0x10: ra +0.
void Common_ScreamBankCommandReordered_C00792(int64_t command, int64_t unused, gptr<void> self)
{
    (void)unused; // passed on in a2, which the command function does not read
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    Common_ScreamBankCommand_C00793(self, command);
}

#if !GA2_DISC_IS(ZETTAI)
// orig mugen-1 0x0015b240, mugen-2 0x00157ad0, eigou-1 0x0015d238, eigou-2 0x0015bc70; cluster C01442
// The disc change scene's draw: the slot texture whose index is at +0x5c (mugen-2 +0x44) when it is not negative,
// then the common sprite list. Frame 0x10: ra +0.
void CScene_DiscChange_vfn_3(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kIndex = 0x44u;
#else
    constexpr uint32_t kIndex = 0x5cu;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const int32_t index = load<int32_t>(self.addr + kIndex);
    if (index >= 0)
        (void)Game_DrawSlotTexture_C01438(self, index, 0x80u, 0x80u, 0x80u, 0x80u);
    Common_DrawSpriteList_C00557(gptr<void>{load<uint32_t>(kData_Word_SpriteList_t217)});
}
#endif

// orig zettai 0x001be130, mugen-1 0x001c12e0, mugen-2 0x001bfbd0, eigou-1 0x001c8558, eigou-2 0x001c1e78; cluster C02889
// Fades the background music out over the time in table entry 0 of `self`. Zettai calls its own fade function, the
// other discs the BGM manager's stop. Returns 0. Frame 0x10: s0 +0, ra +8.
int32_t Game_FadeBgmByTable_C02889(gptr<uint32_t> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    const uint32_t manager = load<uint32_t>(kData_Word_BgmMgr_t217);
    w114::save(frame, 0x8u, w114::kRa);
    const float time = Common_GetTableFloat(self, 0);
#if GA2_DISC_IS(ZETTAI)
    Game_FadeOutBgm_C06709(gptr<void>{manager}, time);
#else
    Common_BgmMgrStop_C00705(gptr<void>{manager}, time);
#endif
    return 0;
}
GA2_END_DISC_NS
