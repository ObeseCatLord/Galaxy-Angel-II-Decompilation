// t209: the hide/reset routine of a CG panel set (two identical functions, C02678 and C02679) and the voice request of
// C03764.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t209.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    // Offsets in the owner: the flag that says the timed object exists and the CG manager.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOwnerFlag = 0xb90u, kOwnerManager = 0x500u;
#else
    constexpr uint32_t kOwnerFlag = 0xa84u, kOwnerManager = 0x460u;
#endif

    // Releases the bank slot kept at `kept` unless it is the "none" value, then takes that value.
    void releaseSlot209(uint32_t kept, uint32_t &none)
    {
        const uint32_t slot = at<uint32_t>(kept);
        if (slot == none)
            return;
        (void)Common_ReleaseBankSlot_C01875(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(slot))));
        at<uint32_t>(kept) = at<uint32_t>(kData_Word_BankSlotNone_t209);
        none = at<uint32_t>(kData_Word_BankSlotNone_t209);
    }

    // Hides the ten CG lists of the set, restarts the timed object at (288, 208) when the owner has one, and releases the
    // two bank slots. Frame 0x20: s0..s2 +0..+0x10, ra +0x18.
    void resetPanels209(uint32_t self)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        const uint32_t set = self + 0x60u;
        const uint32_t timed = self + 0x84u;
        Game_SetCgListVisible(gptr<void>(set), 0);
        Game_SetCgListVisible(gptr<void>(timed), 0);
        Game_SetCgListVisible(gptr<void>(self + 0xacu), 0);
        Game_SetCgListVisible(gptr<void>(self + 0xd8u), 0);
        for (const uint32_t offset : {0xa4u, 0xa8u, 0x70u, 0x74u, 0x9cu, 0xa0u})
            Game_SetCgListVisible(gptr<void>(at<uint32_t>(set + offset)), 0);
        const uint32_t owner = at<uint32_t>(kData_Ptr_Owner_t209);
        if (at<uint32_t>(owner + kOwnerFlag) != 0u)
        {
            const uint32_t index = at<uint32_t>(timed + 0x10u);
            const uint32_t list = at<uint32_t>(timed + 0x4u);
            at<uint32_t>(set + 0x48u) = 0u;
            const uint32_t entry = list + (index << 2);
            at<float>(set + 0xb0u) = 288.0f;
            at<float>(set + 0xb4u) = 208.0f;
            const uint32_t manager = at<uint32_t>(owner + kOwnerManager);
            const uint32_t object = at<uint32_t>(entry);
            (void)Cg_SetTime(at<float>(set + 0x48u), gptr<void>(manager), gptr<void>(object));
        }
        uint32_t none = at<uint32_t>(kData_Word_BankSlotNone_t209);
        releaseSlot209(set + 0xd0u, none);
        releaseSlot209(set + 0xd4u, none);
    }
}

// orig mugen-1 0x001b6850, eigou-1 0x001bc308, eigou-2 0x001b73e8; cluster C02678
void Game_ResetPanels_C02678(gptr<void> self)
{
    resetPanels209(self.addr);
}

// orig mugen-1 0x001b6998, eigou-1 0x001bc450, eigou-2 0x001b7530; cluster C02679
// The same instructions as C02678.
void Game_ResetPanels_C02679(gptr<void> self)
{
    resetPanels209(self.addr);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0020fdd0; cluster C03764
// A voice command described by params = {entry, volume, pan, third value}. A negative mode (whole register) only returns
// 4. A positive entry with mode >= 2 starts the voice: the volume (0..100) is scaled to 0..0x7fff, pan (0..127) is used
// for entries 7 and 8 from mode 3, and the third value (0..127) as well from mode 4; the four values are recorded in the
// bytes +0xcc..+0xcf. Otherwise the bytes are cleared and entry 4 with volume 0xf5c is requested. Returns 0.
int32_t Game_RequestVoiceParams_C03764(gptr<void> self, uint64_t arg1, uint64_t arg2, int64_t mode, gptr<void> params)
{
    (void)arg1;
    (void)arg2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    if (mode < 0)
        return 4;
    const int32_t entry = static_cast<int32_t>(at<uint32_t>(params.addr));
    int32_t pan = 0;
    int32_t third = 0;
    if (entry > 0 && mode >= 2)
    {
        int32_t volume = static_cast<int32_t>(at<uint32_t>(params.addr + 0x4u));
        volume = volume < 0 ? 0 : volume > 100 ? 100 : volume;
        if (static_cast<uint32_t>(entry - 7) < 2u && mode >= 3)
        {
            pan = static_cast<int32_t>(at<uint32_t>(params.addr + 0x8u));
            pan = pan < 0 ? 0 : pan > 0x7f ? 0x7f : pan;
            if (mode >= 4)
            {
                third = static_cast<int32_t>(at<uint32_t>(params.addr + 0xcu));
                third = third < 0 ? 0 : third > 0x7f ? 0x7f : third;
            }
        }
        const int32_t scaled = (volume * 0x7fff) / 100;
        at<uint8_t>(self.addr + 0xcdu) = static_cast<uint8_t>(volume);
        at<uint8_t>(self.addr + 0xceu) = static_cast<uint8_t>(pan);
        at<uint8_t>(self.addr + 0xcfu) = static_cast<uint8_t>(third);
        at<uint8_t>(self.addr + 0xccu) = static_cast<uint8_t>(entry);
        Common_RequestVoice_C00664(gptr<void>(at<uint32_t>(kData_Ptr_VoiceSelf_t209)), 1u, static_cast<uint64_t>(entry),
                                   static_cast<uint64_t>(scaled), static_cast<uint64_t>(pan),
                                   static_cast<uint64_t>(third), 1u);
        return 0;
    }
    at<uint8_t>(self.addr + 0xcfu) = 0u;
    at<uint8_t>(self.addr + 0xccu) = 0u;
    at<uint8_t>(self.addr + 0xcdu) = 0u;
    at<uint8_t>(self.addr + 0xceu) = 0u;
    Common_RequestVoice_C00664(gptr<void>(at<uint32_t>(kData_Ptr_VoiceSelf_t209)), 0u, 4u, 0xf5cu, 0u, 0u, 1u);
    return 0;
}
#endif
GA2_END_DISC_NS
