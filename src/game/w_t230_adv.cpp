// t230: two adventure mode steps that reach the singletons they need through their lazy creation. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t230.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The handle table object, created on first use.
    uint32_t handleTables230()
    {
        uint32_t tables = at<uint32_t>(kData_Ptr_HandleTables_t230);
        if (tables == 0u)
        {
            const gptr<void> fresh = C00059(0x144cu);
            Common_InitRaHandleTables_C00077(fresh);
            tables = fresh.addr;
            at<uint32_t>(kData_Ptr_HandleTables_t230) = fresh.addr;
        }
        return tables;
    }
}

// orig zettai 0x001d5bd0, mugen-1 0x001ede10, mugen-2 0x001d7678, eigou-1 0x001f7ec0, eigou-2 0x001ee9f0; cluster C03391
// Descriptive name. Sets the busy bit, moves the node of the other of the two panels (word +0x9c plus one, remainder by 2)
// to key 0x64 and, unless `flag` (all 64 bits) is set, promotes the waiting panels of the event mode's entry 1.
// Frame 0x20: s0..s2 +0, ra +0x18.
void Game_AdvancePanel_C03391(gptr<void> self, uint64_t flag)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t s = self.addr;
    const uint32_t next = static_cast<uint32_t>(at<uint32_t>(s + 0x9cu) + 1u);
    const int32_t panel = static_cast<int32_t>(next) % 2;
    Game_SetBit0OfWord48(self, 1);
    const uint32_t node = at<uint32_t>(s + 0x50u + static_cast<uint32_t>(panel) * 4u);
    (void)Common_ReinsertSortedNodeIfAny(gptr<void>(at<uint32_t>(s + 0x4cu)), gptr<void>(node), 0x64u, 0u);
    if (flag != 0u)
        return;
    const uint32_t tables = handleTables230();
    uint32_t mode = at<uint32_t>(kData_Ptr_EventMode_t230);
    if (mode == 0u)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint64_t kSize = 0xf8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint64_t kSize = 0x138u;
#else
        constexpr uint64_t kSize = 0x100u;
#endif
        const gptr<void> fresh = C00059(kSize);
        AdvMode_CEventMode_CEventMode(fresh);
        mode = fresh.addr;
        at<uint32_t>(kData_Ptr_EventMode_t230) = mode;
    }
    const uint32_t entry = Game_GetTableWord14(gptr<void>(mode), 1u);
    const uint32_t value = HandleTable_GetValue(gptr<void>(tables), entry);
    Game_PromoteWaitingPanels_C03422(gptr<void>(value));
}

// orig zettai 0x001e4018, mugen-1 0x001fc638, mugen-2 0x001e5ac0, eigou-1 0x00206e70, eigou-2 0x001fd218; cluster C03660
// Descriptive name. The resource text of `key` is copied to the frame and, when there is one, drawn as an icon label at
// (x, y) in `color` with the object the interface manager's entry 4 names. Frame 0x80: the text +0, s0..s3 +0x40,
// ra +0x60, f20 +0x68, f21 +0x70.
void Game_DrawResourceLabel_C03660(uint32_t color, int32_t key, uint32_t flags, float x, float y)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x58u, w114::kS3);
    w114::save(frame, 0x50u, w114::kS2);
    store<float>(frame.addr() + 0x70u, ::ga2::g_env.ctx->f[21]);
    store<float>(frame.addr() + 0x68u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x60u, w114::kRa);
    const uint32_t text = frame.addr();
    if (Game_CopyAdvResourceText_C03587(gptr<char>(text), key, flags) == 0)
        return;
    const uint32_t tables = handleTables230();
    uint32_t manager = at<uint32_t>(kData_Ptr_InterfaceMgr_t230);
    if (manager == 0u)
    {
#if GA2_DISC_IS(EIGOU_1)
        const gptr<void> fresh = C00059(0x4cu);
#else
        const gptr<void> fresh = C00059(0x48u);
#endif
        AdvMode_CIntefaceMgr_CIntefaceMgr(fresh);
        manager = fresh.addr;
        at<uint32_t>(kData_Ptr_InterfaceMgr_t230) = manager;
    }
    const uint32_t entry = Game_GetTableWord4OrDefault(gptr<void>(manager), 4u);
    const uint32_t icon = HandleTable_GetValue(gptr<void>(tables), entry);
    Game_DrawIconLabel_C03303(gptr<void>(icon), color, gptr<const uint8_t>(text), x, y);
}
GA2_END_DISC_NS
