#include "ga2gen.h"
#include "ga2/data_addr_wave_t104.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t frameworkSlot431[] = {0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t handleSlot431 = kData_Ptr_HandleTable_t104;
constexpr uint32_t interfaceSlot431 = kData_Ptr_InterfaceMgr_t104;
}

// orig zettai 0x1f6538, mugen-1 0x20fa28, mugen-2 0x1f7ff0, eigou-1 0x21c050, eigou-2 0x210788; cluster C03934
// Initialize the framework if needed, select the matching event slot, and refresh the adventure CG state.
void C03934(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned i = 0; i < 7u; ++i)
        w114::save(frame, i * 8u, 16u + i);
    w114::save(frame, 0x38u, 31u);

    uint32_t framework = load<uint32_t>(frameworkSlot431[GA2_DISC]);
    if (framework == 0u)
    {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot431[GA2_DISC], framework);
    }
    const gptr<void> first = Common_ElementAddr50(gptr<void>(framework), 0);

    if ((load<uint32_t>(self.addr + 4u) & 0x20u) != 0u)
    {
        Game_StopEventBgm_C03945(self);
        Game_UpdateAdvCgFromHit_C03937(self);
        return;
    }
    if (Game_GetBit0OfWord48Dup(gptr<void>(load<uint32_t>(kData_Ptr_StateOwner_t104))) != 0u)
    {
        Game_UpdateAdvCgFromHit_C03937(self);
        return;
    }
    if ((load<uint8_t>(self.addr + 4u) & 0x80u) == 0u && Game_GetBit1OfWord4(self) != 0u)
    {
        Game_UpdateAdvCgFromHit_C03937(self);
        return;
    }

    uint32_t handleTable = load<uint32_t>(handleSlot431);
    if (handleTable == 0u)
    {
        handleTable = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handleTable));
        store<uint32_t>(handleSlot431, handleTable);
    }
    uint32_t interfaceManager = load<uint32_t>(interfaceSlot431);
    if (interfaceManager == 0u)
    {
        interfaceManager = C00059(GA2_DISC_IS(EIGOU_1) ? 0x4cu : 0x48u).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(interfaceManager));
        store<uint32_t>(interfaceSlot431, interfaceManager);
    }

    const uint32_t handle6 = Game_GetTableWord4OrDefault(gptr<void>(interfaceManager), 6u);
    const uint32_t selected6 = HandleTable_GetValue(gptr<void>(handleTable), handle6);
    const uint32_t dispatch20Result = load<uint32_t>(self.addr + 0x68u);
    if (Game_GetFlagBit0(gptr<void>(selected6)) == 0u)
    {
        if (Common_DispatchKeyToObjects_C00361(first, 8) != 0)
        {
            const uint32_t handle9 = Game_GetTableWord4OrDefault(gptr<void>(interfaceManager), 9u);
            const uint32_t selected9 = HandleTable_GetValue(gptr<void>(handleTable), handle9);
            Game_StartSlotAndNotify_C01517(gptr<void>(selected9), 1u);
            Game_UpdateAdvCgFromHit_C03937(self);
            return;
        }
    }

    if (static_cast<int32_t>(dispatch20Result) > 0 && Common_DispatchKeyToObjects_C00361(first, 0x14) != 0)
    {
        Game_ResetSlotObjects_C03925(gptr<void>(load<uint32_t>(self.addr + 0x10u)));
        (void)Common_C00842(9);
    }
    Game_UpdateAdvCgFromHit_C03937(self);
}
GA2_END_DISC_NS
