#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sceneSlot = 0x2d3be8u;
constexpr uint32_t mapWords = 0x2dff48u;
constexpr uint32_t keyedRecords = 0x2cca70u;
constexpr uint32_t sceneChildOffset = 0x5c54u;
#else
constexpr uint32_t sceneSlot = 0x2d56e8u;
constexpr uint32_t mapWords = 0x2e1be8u;
constexpr uint32_t keyedRecords = 0x2ce590u;
constexpr uint32_t sceneChildOffset = 0x5c5cu;
#endif
}

// orig zettai 0x164bc0, mugen-2 0x166660; cluster C06815
// Resolve a scene map selection for indices 1..5, then count matching entries in the keyed record.
int32_t Game_CountSceneMapKeyEntries_C06815(gptr<void> self, int64_t index, int64_t recordIndex)
{
    (void)self;
    uint32_t selected = 0u;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);

        if (index < 0)
            return 0;
        // The listing's addiu/sltiu range check and sll table index use the low word;
        // only the earlier bltz tests the full signed 64-bit register.
        const uint32_t indexWord = static_cast<uint32_t>(index);
        if (indexWord - 1u < 5u)
        {
            uint32_t scene = load<uint32_t>(sceneSlot);
            if (scene == 0u)
            {
                scene = C00059(0x20u).addr;
                Game_InitGalaxyScene_C00986(gptr<void>(scene));
                store<uint32_t>(sceneSlot, scene);
            }
            const uint32_t object = load<uint32_t>(scene + 0x1cu);
            const uint32_t words = Game_AddressOf5C54(gptr<void>(object)).addr;
            const uint32_t wordIndex = load<uint32_t>(mapWords + indexWord * 4u);
            selected = Game_GetIndexedWord(gptr<void>(words), static_cast<int32_t>(wordIndex));
        }
    }

    const uint64_t selection = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(selected)));
    // The listing loads the keyed-record object pointer from this global slot before the call.
    return Game_CountEntriesOfKeyedRecord_C01812(gptr<void>(load<uint32_t>(keyedRecords)),
                                                  static_cast<int32_t>(index), selection, recordIndex);
}
GA2_END_DISC_NS
#endif
