// orig zettai 0x1aa6e0, mugen-1 0x1b8888, mugen-2 0x1ac180, eigou-1 0x1be2f0, eigou-2 0x1b9420; cluster C02697
// Update the SLG camera view manager from the selected object's state.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t64.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
constexpr uint32_t kRootSlot97[]{0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kBankSlot97[]{0x002d3be4u, 0x002f01e4u, 0x002d56e4u, 0x002fe2e4u, 0x002f12a4u};
#if GA2_FAMILY_IS(A)
constexpr uint32_t kData97[]{0x002e3630u, 0u, 0x002e52d0u};
#endif
}

#if GA2_FAMILY_IS(A)
void CSLGCameraViewManager_vfn_4(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x48u, w114::kS5);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x38u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x50u, w114::kRa);
    if (load<uint32_t>(self.addr + 8u) != 0u)
        return;

    const uint32_t root = load<uint32_t>(kRootSlot97[GA2_DISC]);
    const uint32_t tableBase = load<uint32_t>(load<uint32_t>(kData_Ptr_Output_t64) + 0x0cu);
    const uint32_t word = Game_GetWord448(gptr<void>(root));
    uint32_t bank = load<uint32_t>(kBankSlot97[GA2_DISC]);
    const uint32_t globalWord = load<uint32_t>(tableBase + word * 4u);
    if (bank == 0u)
    {
        bank = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(bank));
        store<uint32_t>(kBankSlot97[GA2_DISC], bank);
    }
    const gptr<void> children = Common_ElementAddr50(gptr<void>(bank), 0);
    const auto current = [&]() {
        return Game_GetTableWord174(gptr<void>(root), load<int32_t>(root + 0x544u));
    };
    const auto dispatch = [&](int32_t key) {
        return Common_DispatchKeyToObjects_C00361(children, Game_GetIndexIfWord71C(gptr<void>(root), key));
    };
    const auto range = [&]() { return Game_RangeBaseOfWord168(gptr<void>(root)); };
    if (load<uint32_t>(root + 0x5f8u) != 0u ||
        (Game_GetWord2F4(gptr<void>(current())) != 2u && Game_GetWord2F4(gptr<void>(current())) != 5u))
    {
        if (load<uint32_t>(current() + 0xad0u) != 0u)
            store<uint32_t>(current() + 0xad0u, 0u);
    }

    if (dispatch(0x17) == 0 || Game_GetFlagBit0(gptr<void>(load<uint32_t>(root + 0x530u))) != 0u ||
        load<uint32_t>(root + 0x7c8u) == 0u || Game_IsGlobalWordOne_C02714() != 0u)
    {
        if (dispatch(5) != 0 && Game_GetFlagBit0(gptr<void>(load<uint32_t>(root + 0x530u))) == 0u &&
            load<uint32_t>(root + 0x7c8u) != 0u && Game_IsGlobalWordOne_C02714() == 0u)
        {
            if (load<uint32_t>(load<uint32_t>(load<uint32_t>(root + 0x514u) + 0x28u) + 0x338u) != 0u)
            {
                const int32_t value = range();
                if (value != 0x33 || load<uint32_t>(root + 0x54cu) == 0u)
                    Game_UpdateModelVoice_C06833(gptr<void>(0x38u), 0u);
            }
            else
            {
                const int32_t value = range();
                const uint32_t unsignedValue = static_cast<uint32_t>(value);
                if (unsignedValue < 6u ||
                    (load<uint32_t>(root + 0x54cu) == 0u && unsignedValue - 0x32u < 7u) ||
                    unsignedValue - 0x3cu < 0xau)
                {
                    store<uint32_t>(load<uint32_t>(root + 0x514u) + 0x34u, 1u);
                    Game_UpdateModelVoice_C06833(gptr<void>(0x3du), 0u);
                    ShortB3_C02713();
                    Game_SetFlagBit1(gptr<void>(load<uint32_t>(root + 0x530u)), 0);
                }
            }
        }
    }
    else
    {
        ShortB3_C02713();
        Game_UpdateModelVoice_C06833(gptr<void>(0x39u), 0u);
        Game_SetFlagBit1(gptr<void>(load<uint32_t>(root + 0x530u)), 0);
    }

    if (Game_LoadGlobalWord_C02715() != 0)
    {
        Game_CopyFloatWords_C02716(gptr<void>(globalWord));
        Game_SetStateAndStoreReturn_C02570(gptr<void>(load<uint32_t>(root + 0x514u)), load<uint32_t>(self.addr + 4u));
        Game_SetWordMember_C01697(gptr<void>(root), 0u);
    }
    if (dispatch(7) != 0)
    {
        if (load<uint32_t>(root + 0x5f8u) == 0u)
            (void)Game_SetFlag4AndRunHandlers_C01711(gptr<void>(root));
        else
            (void)Game_ClearFlag4AndRunHandlers_C01712(gptr<void>(root));
    }
    const uint32_t manager = load<uint32_t>(root + 0x530u);
    if (manager != 0u)
    {
        for (unsigned i = 0; i < 5u; ++i)
            store<uint32_t>(frame.addr() + i * 4u, load<uint32_t>(kData97[GA2_DISC] + i * 4u));
        for (unsigned i = 0; i < 5u; ++i)
        {
            const uint32_t key = load<uint32_t>(frame.addr() + i * 4u);
            const uint32_t object = Game_FindObjectByWord16C(gptr<void>(root), key);
            Game_SetGroupBit_C06778(gptr<void>(manager), key,
                object != 0u && load<uint32_t>(object + 0x364u) != 0u ? 1u : 0u);
        }
    }
}
#else
void CSLGCameraViewManager_vfn_4(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x38u, w114::kRa);
    if (load<uint32_t>(self.addr + 8u) != 0u)
        return;

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSelector = 0x5fcu, kArrayIndex = 0x4f0u;
    constexpr uint32_t kActive = 0xb90u, kPending = 0xda0u, kFlag = 0x5e0u;
    constexpr uint32_t kEnable = 0xe6cu, kObject = 0x5c4u;
    constexpr uint32_t kChildMode = 0x3ecu, kChildTimer = 0x208u, kChildGate = 0x398u;
#else
    constexpr uint32_t kSelector = 0x554u, kArrayIndex = 0x450u;
    constexpr uint32_t kActive = 0xa84u, kPending = 0xca0u, kFlag = 0x540u;
    constexpr uint32_t kEnable = 0xc80u, kObject = 0x524u;
    constexpr uint32_t kChildMode = 0x3bcu, kChildTimer = 0x204u, kChildGate = 0x378u;
#endif
    const uint32_t root = load<uint32_t>(kRootSlot97[GA2_DISC]);
    const uint32_t table = load<uint32_t>(load<uint32_t>(kData_Ptr_Output_t64) + 0x0cu);
    const uint32_t arrayIndex = load<uint32_t>(root + kArrayIndex);
    uint32_t bank = load<uint32_t>(kBankSlot97[GA2_DISC]);
    const uint32_t globalWord = load<uint32_t>(table + arrayIndex * 4u);
    if (bank == 0u)
    {
        bank = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(bank));
        store<uint32_t>(kBankSlot97[GA2_DISC], bank);
    }
    const gptr<void> children = Common_ElementAddr50(gptr<void>(bank), 0);
    const int32_t selectedIndex = load<int32_t>(root + kSelector);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t selected = selectedIndex > 0 ? Game_GetTableWord174(gptr<void>(root), selectedIndex) : 0u;
#else
    const uint32_t selected = selectedIndex > 0 ? Game_GetTableWord178(gptr<void>(root), selectedIndex) : 0u;
#endif
    const auto dispatch = [&](int32_t key) {
        return Common_DispatchKeyToObjects_C00361(children,
            Game_GetIndexIfWord71C(gptr<void>(root), key));
    };
    if (selected != 0u)
    {
        if ((load<uint32_t>(root + kActive) != 0u ||
             (Game_GetWord2F4(gptr<void>(selected)) != 2u && Game_GetWord2F4(gptr<void>(selected)) != 5u)) &&
            load<uint32_t>(selected + kPending) != 0u)
            store<uint32_t>(selected + kPending, 0u);
    }

    // The key-17 guard exits go directly to the global-word check.
    if (Game_GetFlagBit0(gptr<void>(load<uint32_t>(root + kFlag))) == 0u &&
        load<uint32_t>(root + kEnable) != 0u && Game_IsGlobalWordOne_C02714() == 0u)
    {
        const auto owner = [&]() { return load<uint32_t>(root + kObject); };
        const uint32_t camera = load<uint32_t>(owner() + 0x28u);
        const auto live = [&]() {
            return camera != 0u && load<uint32_t>(camera + kChildMode) != 0u &&
                   load<int32_t>(camera + kChildTimer) > 0;
        };
        const auto update = [&](uint32_t state) {
            const uint32_t object = owner();
            store<uint32_t>(object + 0x38u, 6u);
            store<uint32_t>(object + 0x34u, state);
            Game_UpdateVoiceReference_C01873(gptr<void>(0x3du), 0u);
            ShortB3_C02713();
            (void)Game_SetFlag8AndRunHandlers_C01709(gptr<void>(root));
            Game_SetFlagBit1(gptr<void>(load<uint32_t>(root + kFlag)), 0);
            Game_StoreWordAndMaybeClear_C03197(gptr<void>(load<uint32_t>(root + 0x160u)), 0);
        };
        if (dispatch(0x17) != 0)
        {
            ShortB3_C02713();
            Game_UpdateVoiceReference_C01873(gptr<void>(0x39u), 0u);
            Game_SetFlagBit1(gptr<void>(load<uint32_t>(root + kFlag)), 0);
            Game_StoreWordAndMaybeClear_C03197(gptr<void>(load<uint32_t>(root + 0x160u)), 0);
        }
        else if (dispatch(5) != 0 && live())
        {
            if (load<uint32_t>(camera + kChildGate) != 0u || Game_GetWord_C02734(gptr<void>(globalWord)) != 0)
                Game_StopVoiceIfEmpty_C02571(gptr<void>(owner()));
            else if (Game_GetWord17CUnlessWord174(gptr<void>(load<uint32_t>(owner() + 0x28u))) != 0u)
                update(1u);
        }
        else if (dispatch(0x22) != 0 && live())
        {
            if (load<uint32_t>(camera + kChildGate) != 0u ||
                Game_GetWord_C02734(gptr<void>(globalWord)) != 0)
                Game_StopVoiceIfEmpty_C02571(gptr<void>(owner()));
            // The zero probe branches past the stop-voice call to C02715.
            else if (Game_GetWord17CUnlessWord174(gptr<void>(load<uint32_t>(owner() + 0x28u))) != 0u)
                update(2u);
        }
    }

    if (Game_LoadGlobalWord_C02715() != 0u)
    {
        Game_CopyFloatWords_C02716(gptr<void>(globalWord));
#if GA2_DISC_IS(EIGOU_1)
        Game_SetStateAndStoreReturn_C02570(gptr<void>(load<uint32_t>(root + 0x5c4u)),
                                           load<uint32_t>(self.addr + 4u));
#else
        Game_SetStateAndStoreReturn_C02570(gptr<void>(load<uint32_t>(root + 0x524u)),
                                           load<uint32_t>(self.addr + 4u));
#endif
        Game_SetWordMember_C01697(gptr<void>(root), 0u);
    }
    if (dispatch(7) != 0)
    {
        if (load<uint32_t>(root + kActive) == 0u)
            (void)Game_SetFlag4AndRunHandlers_C01711(gptr<void>(root));
        else
            (void)Game_ClearFlag4AndRunHandlers_C01712(gptr<void>(root));
    }
    C01660(gptr<void>(root));
}
#endif
GA2_END_DISC_NS
