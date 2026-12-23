// t212: the map view manager's reset (C02558) and four per-file static initialisers.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t212.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x001a0b00, mugen-1 0x001ae7b0, mugen-2 0x001a25a0, eigou-1 0x001b4240, eigou-2 0x001af338; cluster C02558
// CSLGMapViewManager::vfn_3: clears +0x20, +0x24 and +0x2c, sets bit 1 of the game's camera object from +0x30, clears the
// first object of the global holder's list, releases the sound bank's finished slots, and starts the view from the game's
// mode: 1, 2 and 3 fade from 0 (state 7, 9, 5), anything else from 1 (state 0). Frame 0x20 with f20 at +0x18.
void CSLGMapViewManager_vfn_3(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCamera = 0x5e0u, kMode = 0x4f8u, kFade = 0x3cu;
#elif GA2_FAMILY_IS(A)
    constexpr uint32_t kCamera = 0x530u, kMode = 0x450u, kFade = 0x38u;
#else
    constexpr uint32_t kCamera = 0x540u, kMode = 0x458u, kFade = 0x3cu;
#endif
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t s = self.addr;
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    store<float>(frame.addr() + 0x18u, ::ga2::g_env.ctx->f[20]);
    store<uint32_t>(s + 0x20u, 0u);
    const int32_t on = load<int32_t>(s + 0x30u);
    const uint32_t game = load<uint32_t>(kData_Ptr_Game_t212);
    store<uint32_t>(s + 0x24u, 0u);
    const uint32_t camera = load<uint32_t>(game + kCamera);
    store<uint32_t>(s + 0x2cu, 0u);
    Game_SetFlagBit1(gptr<void>(camera), static_cast<int64_t>(on));
    {
        const uint32_t holder = load<uint32_t>(kData_Ptr_ModelSet_t212);
        const uint32_t list = load<uint32_t>(holder + 0xcu);
        Game_ClearWord_C02586(gptr<void>(load<uint32_t>(list)));
    }
    (void)Common_GetScreamBank_C00890();
    Common_ReleaseKeyedSlotObjectsAnsweringZero_C00856();
    const int32_t mode = load<int32_t>(load<uint32_t>(kData_Ptr_Game_t212) + kMode);
    const uint32_t state = mode == 1 ? 7u : mode == 2 ? 9u : mode == 3 ? 5u : 0u;
    const float fade = state != 0u ? 0.0f : 1.0f;
    (void)Game_StoreFloatToObjectD4_C02576(gptr<void>(load<uint32_t>(s + 0x10u)), fade);
    store<float>(s + kFade, fade);
    store<uint32_t>(s + 0xcu, state);
    store<uint32_t>(s + 8u, state);
}

// orig zettai 0x00198f50, mugen-1 0x00199540, mugen-2 0x0019a9f0, eigou-1 0x0019eca0, eigou-2 0x0019a0c8; cluster C02325
// Static initialiser: calls its file's construction function with (1, 0xffff). That function is C06997 on zettai and
// mugen-2 and C02314 on the other discs. Frame 0x10.
void Game_GlobalCtor_C02325()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
#if GA2_FAMILY_IS(A)
    (void)Game_ClearWordOnEvent1FFFF_C06997(1, 0xffff);
#else
    Game_StaticInit_C02314(1u, 0xffffu);
#endif
}

// orig zettai 0x001a6d98, mugen-1 0x001b46f0, mugen-2 0x001a8838, eigou-1 0x001ba1a8, eigou-2 0x001b5288; cluster C02655
// Static initialiser: calls Common_StaticClear_C02648(1, 0xffff). Frame 0x10.
void Game_GlobalCtor_C02655()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    Common_StaticClear_C02648(1u, 0xffffu);
}

// orig zettai 0x001aa640, mugen-1 0x001b87e0, mugen-2 0x001ac0e0, eigou-1 0x001be248, eigou-2 0x001b9378; cluster C02695
// Static initialiser: calls Common_StaticClear_C02687(1, 0xffff). Frame 0x10.
void Game_GlobalCtor_C02695()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    Common_StaticClear_C02687(1u, 0xffffu);
}

// orig zettai 0x001bba10, mugen-1 0x001bd558, mugen-2 0x001bd4b0, eigou-1 0x001c3080, eigou-2 0x001be0f0; cluster C02772
// Static initialiser: calls Common_StaticClear_C02768(1, 0xffff). Frame 0x10.
void Game_GlobalCtor_C02772()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    Common_StaticClear_C02768(1u, 0xffffu);
}
GA2_END_DISC_NS
