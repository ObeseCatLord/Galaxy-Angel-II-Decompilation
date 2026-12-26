#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t kHandleTableSlot[5] = {0x002b64c0u, 0x002d29c0u, 0x002b7fc0u, 0x002e0a40u, 0x002d3a40u};
constexpr uint32_t kInterfaceSlot[5] = {0x002d481cu, 0x002f0e60u, 0x002d631cu, 0x002feff0u, 0x002f1f20u};
constexpr uint32_t kInterfaceSize[5] = {0x48u, 0x48u, 0x48u, 0x4cu, 0x48u};
}

// orig zettai 0x1ebd60, mugen-1 0x204b20, mugen-2 0x1ed808, eigou-1 0x210aa0, eigou-2 0x205788; cluster C03770
// Dispatch an event resource load when active, or report whether its interface handle is nonzero.
uint32_t C03770(gptr<void> self, uint64_t unk_a1, uint32_t query, uint32_t active, gptr<const uint32_t> eventWord)
{
    ::ga2::GuestFrame frame(0x30);
    for(unsigned i=0;i<4;++i)w114::save(frame,8*i,16+i);
    w114::save(frame,0x20,31);
    (void)unk_a1;
    if (active != 1u)
        return 4u;

    uint32_t event = 0u;
    if (query == 0u)
    {
        C03709(self);
        event = load<uint32_t>(eventWord.addr);
    }

    uint32_t table = load<uint32_t>(kHandleTableSlot[GA2_DISC]);
    if (table == 0u)
    {
        table = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(kHandleTableSlot[GA2_DISC], table);
    }
    uint32_t interfaceManager = load<uint32_t>(kInterfaceSlot[GA2_DISC]);
    if (interfaceManager == 0u)
    {
        interfaceManager = C00059(kInterfaceSize[GA2_DISC]).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(interfaceManager));
        store<uint32_t>(kInterfaceSlot[GA2_DISC], interfaceManager);
    }

    const uint32_t handleIndex = Game_GetTableWord4OrDefault(gptr<void>(interfaceManager), GA2_DISC_IS(EIGOU_1)?12:11);
    const uint32_t handle = HandleTable_GetValue(gptr<void>(table), handleIndex);
    if (query != 0u)
        return Game_IsNonzero5C_C03680(gptr<void>(handle)) != 0u ? 1u : 0u;

    (void)Game_LoadAdvParticleEvent_C03674(gptr<void>(handle), static_cast<int32_t>(event), -1);
    return 1u;
}
GA2_END_DISC_NS
