// Model sprite draw conditions, keyed release and the two centre ramps.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
    uint64_t sxModel258(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x16c470, mugen-1 0x176e68, mugen-2 0x16df10, eigou-1 0x17ab28, eigou-2 0x177988; cluster C01877
// Release the key at +0x60 through the scream bank.
uint32_t Game_ReleaseKeyAt60_C01877(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    const gptr<void> bank = Common_GetScreamBank_C00890();
    const uint32_t key = load<uint32_t>(self.addr + 0x60u);
    return Common_ReleaseKeyedSlot_C00855(sxModel258(bank.addr), sxModel258(key));
}

// orig zettai 0x1aa518, mugen-1 0x1b8550, mugen-2 0x1abfb8, eigou-1 0x1bdfb8, eigou-2 0x1b90e8; cluster C02688
// Centre ramp with lo 1 and hi 16. The jump runs after the wrapper's frame is removed.
float Game_CentreRamp16_C02688(int32_t x)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
    }
    return Common_RampAroundCentre(x, 0x28, 0x10, 1.0f, 16.0f);
}

// orig zettai 0x1aa5e0, mugen-1 0x1b8618, mugen-2 0x1ac080, eigou-1 0x1be080, eigou-2 0x1b91b0; cluster C02691
// Draw the fourth argument if the word reached through the fifth argument is set.
void Game_DrawSpriteByModelWord_C02691(uint64_t unused0, uint64_t unused1, uint64_t unused2, gptr<void> sprite, gptr<void> self)
{
    (void)unused0, (void)unused1, (void)unused2;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kLink = 0x13cu, kWord = 0x994u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLink = 0x10cu, kWord = 0xb74u;
#else
    constexpr uint32_t kLink = 0x10cu, kWord = 0xa74u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t link = load<uint32_t>(self.addr + kLink);
    if (load<uint32_t>(link + kWord) != 0u)
        Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x1bcbf0, mugen-1 0x1bff70, mugen-2 0x1be690, eigou-1 0x1c71a8, eigou-2 0x1c0b08; cluster C02829
// Draw the fourth argument when indexed word +0x70 of the fifth argument is nonzero.
void Game_DrawSpriteByIndexedWord_C02829(uint64_t unused0, uint64_t unused1, uint32_t index, gptr<void> sprite, gptr<void> self)
{
    (void)unused0, (void)unused1;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t address = self.addr + (index << 2u) + 0x70u;
    if (load<uint32_t>(address) != 0u)
        Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x1c0ba8, mugen-1 0x1c51d0, mugen-2 0x1c2648, eigou-1 0x1cc770, eigou-2 0x1c5d68; cluster C02988
// Call the function at +8 of the pointer held at +0x64.
uint64_t Game_CallModelDraw_C02988(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t link = load<uint32_t>(self.addr + 0x64u);
    const uint32_t function = load<uint32_t>(link + 8u);
    return ::ga2::call<uint64_t(gptr<void>)>(function, self);
}

// orig zettai 0x1f02a8, mugen-1 0x2096d0, mugen-2 0x1f1d60, eigou-1 0x215cf8, eigou-2 0x20a430; cluster C03861
// Centre ramp with lo 8 and hi 40.
float Game_CentreRamp40_C03861(int32_t x)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
    }
    return Common_RampAroundCentre(x, 0x28, 0x10, 8.0f, 40.0f);
}
GA2_END_DISC_NS
