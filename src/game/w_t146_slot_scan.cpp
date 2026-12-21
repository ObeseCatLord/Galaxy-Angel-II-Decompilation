// Wave t146, game: C01669, the scan of the game object's object pointer table and the queueing of three tree lists of the handle table
// (gap area posteffect .. slg_sys_mapattr; no symbols: the name is descriptive).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t146.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    // The three list walks after the scan: the table object (kData_Ptr_C01669_HandleTables_t146, created with C00059(0x144c) +
    // Common_InitRaHandleTables_C00077 when the pointer is 0) is asked for the object of link `index` (Common_ObjectOfLink), and every object
    // of the chain (its link word +0x1c less 0x1c, 0 ends it) goes to `visit`.
    template <class Visit>
    void walkLinks(int32_t index, Visit visit)
    {
        uint32_t table = at<uint32_t>(kData_Ptr_C01669_HandleTables_t146);
        if (table == 0u)
        {
            // UNVERIFIED: the allocation (the harness never saw the pointer null here)
            table = C00059(0x144Cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(table));
            at<uint32_t>(kData_Ptr_C01669_HandleTables_t146) = table;
        }
        uint32_t object = Common_ObjectOfLink(gptr<void>(table), index).addr;
        while (object != 0u)
        {
            visit(gptr<void>(object));
            const uint32_t link = at<uint32_t>(object + 0x1Cu);
            object = link != 0u ? link - 0x1Cu : 0u;
        }
    }
}

// orig zettai 0x00163fc8, mugen-1 0x0016e408, mugen-2 0x00165a68, eigou-1 0x00171228, eigou-2 0x0016ef28; cluster C01669
// Descriptive name: every object pointer of the game object's table (80 words, 100 on eigou-1; from +0x174 on zettai and mugen-2, +0x178
// elsewhere; the game object pointer is read again for every word) that is non-zero, has a non-zero flag word (+0x364; +0x3bc, eigou-1
// +0x3ec) and, on mugen-1, eigou-1 and eigou-2, a positive count word (+0x204; eigou-1 +0x208) and whose kind is 10 (zettai and mugen-2:
// Game_RangeBaseOfWord168 returns 10; elsewhere the word +0x16c is 10, eigou-1: 0x14) gets Game_SetModelColumnWord_C02137(object, a1).
// With the whole register a1 zero the three link chains 0x8e, 0x90, 0x8f of the table object are walked and their objects passed to
// C06953 / C02364, C06960 / C02371 and C02386 (zettai and mugen-2 / the other discs). Void. Frame 0x40 (s0 +0 .. s5 +0x28, ra +0x30) on zettai and
// mugen-2, 0x30 (s0 +0 .. s4 +0x20, ra +0x28) elsewhere. The first parameter is not used.
void Game_UpdateSlotObjectsAndQueueTrees_C01669(uint64_t a0, uint64_t value)
{
    (void)a0;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x30, w114::kRa);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    for (int32_t counter = 0x4F, offset = 0x170; counter >= 0; --counter, offset += 4)
    {
        const uint32_t item = at<uint32_t>(at<uint32_t>(kData_Ptr_C01669_Game_t146) + static_cast<uint32_t>(offset) + 4u);
        if (item == 0u || at<uint32_t>(item + 0x364u) == 0u)
            continue;
        if (Game_RangeBaseOfWord168(gptr<void>(item)) == 10)
            Game_SetModelColumnWord_C02137(gptr<void>(item), static_cast<uint32_t>(value));
    }
#else
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x28, w114::kRa);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kLast = 0x63;
    constexpr uint32_t kFlag = 0x3ECu, kCount = 0x208u, kKind = 0x14u;
#else
    constexpr int32_t kLast = 0x4F;
    constexpr uint32_t kFlag = 0x3BCu, kCount = 0x204u, kKind = 0xAu;
#endif
    for (int32_t counter = kLast, offset = 0x170; counter >= 0; --counter, offset += 4)
    {
        const uint32_t item = at<uint32_t>(at<uint32_t>(kData_Ptr_C01669_Game_t146) + static_cast<uint32_t>(offset) + 8u);
        if (item == 0u || at<uint32_t>(item + kFlag) == 0u || static_cast<int32_t>(at<uint32_t>(item + kCount)) <= 0 ||
            at<uint32_t>(item + 0x16Cu) != kKind)
            continue;
        Game_SetModelColumnWord_C02137(gptr<void>(item), static_cast<uint32_t>(value));
    }
#endif
    if (value != 0u)
        return;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    walkLinks(0x8E, [](gptr<void> o) { Game_ForwardQueueTreeOfWord30_C06953(o); });
    walkLinks(0x90, [](gptr<void> o) { Game_ForwardQueueTreeOfWord30_C06960(o); });
#else
    walkLinks(0x8E, [](gptr<void> o) { Game_QueueTreeOfWord30Wrapper_C02364(o); });
    walkLinks(0x90, [](gptr<void> o) { Game_ForwardQueueTreeOfWord30_C02371(o); });
#endif
    walkLinks(0x8F, [](gptr<void> o) { Game_InitializeHalfScaleNext_C02386(o); });
}
GA2_END_DISC_NS
