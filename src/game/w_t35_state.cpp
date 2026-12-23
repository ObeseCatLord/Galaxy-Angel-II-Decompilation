// Wave t35, game: state record selection with cross-fading records (cluster C03287).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t35.h"
#include "ga2/field.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    // a block copy of the original (a few unaligned doubleword and word moves; the blocks never overlap)
    void copyBytes(uint32_t dst, uint32_t src, uint32_t n)
    {
        std::memmove(&at<uint8_t>(dst), &at<uint8_t>(src), n);
    }
    void copyRecord9(uint32_t dst, uint32_t src) { copyBytes(dst, src, 0x24u); }
    void copyRecord7(uint32_t dst, uint32_t src) { copyBytes(dst, src, 0x1cu); }
}

// orig zettai 0x001cf088, mugen-1 0x001e6b90, mugen-2 0x001d0b28, eigou-1 0x001f0ae0, eigou-2 0x001e7770; cluster C03287
// descriptive name: selects state number `state` (a0 = self, a1 = state, a2 = variant, a3 = force) of the cross-fading records in
// self: the two record tables kData_Table_2e46a8 (0x24 byte records, copied to +0xe0, +0x104, +0x128 and stored through the
// +0x100 / +0x124 / +0x148 words) and kData_Table_2e48c8 (0x1c byte records, copied to +0x14c, +0x168 and +0x184). With
// dt (f12) <= 0 everything is loaded at once and +0x1a4 becomes -1.0; otherwise the change is skipped when the same state and
// variant are already selected (and force is 0), the old record's Cg object (word +0xe0 as an index into the pointers from +0x50)
// is hidden (Cg_SetVisible with the manager at +0x48) and the new records are set up, with the fade (+0x1a0 = dt, +0x1a4 = 0)
// restarted. state, variant and force (compared / tested as whole 64-bit registers) is raised to 1 for the states 0xb .. 0xe and for a previous state
// 0xb .. 0xf (eigou-1: 0xd .. 0x12 and 0xd .. 0x13).
void Game_SelectStateRecords_C03287(float dt, gptr<void> self, int64_t state, int64_t variant, int64_t force)
{
    // eigou-1 has +0x18 more bytes in front of the record fields (every field from +0xe0 on moves)
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kShift = 0x18u;
    constexpr uint32_t kFirstForced = 0xdu, kForcedStates = 6u; // 0x1f0db0 .. 0x1f0dcc
#else
    constexpr uint32_t kShift = 0u;
    constexpr uint32_t kFirstForced = 0xbu, kForcedStates = 4u; // zettai 0x1cf358 .. 0x1cf374
#endif
    const uint32_t s0 = self.addr;
    const uint32_t rec1 = kData_Table_2e46a8;
    const uint32_t rec2 = kData_Table_2e48c8;
    auto hideOld = [&]() {
        const int32_t index = field<int32_t>(self, 0xe0 + kShift);
        if (index >= 0)
            Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x50u + static_cast<uint32_t>(index) * 4u)), 0);
    };
    if (dt <= floatFromBits(0u))
    {
        field<uint32_t>(self, 0x1a8 + kShift) = 1u;
        hideOld();
        field<int32_t>(self, 0x1ac + kShift) = static_cast<int32_t>(state);
        field<int32_t>(self, 0x1b0 + kShift) = static_cast<int32_t>(variant);
        const uint32_t entry1 = rec1 + static_cast<uint32_t>(state) * 0x24u;
        copyRecord9(s0 + 0xe0u + kShift, entry1);
        copyRecord9(s0 + 0x128u + kShift, s0 + 0xe0u + kShift);
        copyRecord9(s0 + 0x104u + kShift, s0 + 0x128u + kShift);
        const uint32_t entry2 = rec2 + field<uint32_t>(self, 0x1ac + kShift) * 0x1cu;
        copyRecord7(s0 + 0x14cu + kShift, entry2);
        copyRecord7(s0 + 0x184u + kShift, s0 + 0x14cu + kShift);
        copyRecord7(s0 + 0x168u + kShift, s0 + 0x184u + kShift);
        field<float>(self, 0x1a4 + kShift) = floatFromBits(0xBF800000u);
        return;
    }
    if (field<uint32_t>(self, 0x1a8 + kShift) != 0u && force == 0 && static_cast<int64_t>(field<int32_t>(self, 0x1ac + kShift)) == state &&
        static_cast<int64_t>(field<int32_t>(self, 0x1b0 + kShift)) == variant)
        return;
    field<uint32_t>(self, 0x1a8 + kShift) = 1u;
    bool keep = force != 0;
    if (static_cast<uint32_t>(state) - kFirstForced < kForcedStates ||
        static_cast<uint32_t>(field<int32_t>(self, 0x1ac + kShift)) - kFirstForced < kForcedStates + 1u)
        keep = true;
    const bool raised = keep;
    hideOld();
    const float zero = floatFromBits(0u);
    const float fadeWord = field<float>(self, 0x100 + kShift);
    const uint32_t entry1 = rec1 + static_cast<uint32_t>(state) * 0x24u;
    field<int32_t>(self, 0x1b0 + kShift) = static_cast<int32_t>(variant);
    field<int32_t>(self, 0x1ac + kShift) = static_cast<int32_t>(state);
    field<uint32_t>(self, 0xe0 + kShift) = at<uint32_t>(entry1);
    if (fadeWord == zero || raised)
    {
        copyRecord9(s0 + 0x104u + kShift, entry1);
        copyRecord9(s0 + 0x128u + kShift, s0 + 0x104u + kShift);
        field<float>(self, 0x124 + kShift) = zero;
        field<float>(self, 0x120 + kShift) = zero;
        copyRecord9(s0 + 0xe0u + kShift, s0 + 0x104u + kShift);
    }
    else
    {
        copyRecord9(s0 + 0x104u + kShift, s0 + 0xe0u + kShift);
        const float one = floatFromBits(0x3F800000u);
        const uint32_t current = rec1 + field<uint32_t>(self, 0x1ac + kShift) * 0x24u;
        copyRecord9(s0 + 0x128u + kShift, current);
        field<float>(self, 0x148 + kShift) = one;
        field<float>(self, 0x144 + kShift) = one;
    }
    if (field<float>(self, 0x164 + kShift) == zero || raised)
    {
        const uint32_t entry2 = rec2 + field<uint32_t>(self, 0x1ac + kShift) * 0x1cu;
        copyRecord7(s0 + 0x168u + kShift, entry2);
        copyRecord7(s0 + 0x184u + kShift, s0 + 0x168u + kShift);
        field<float>(self, 0x180 + kShift) = zero;
        copyRecord7(s0 + 0x14cu + kShift, s0 + 0x168u + kShift);
    }
    else
    {
        copyRecord7(s0 + 0x168u + kShift, s0 + 0x14cu + kShift);
        const uint32_t entry2 = rec2 + field<uint32_t>(self, 0x1ac + kShift) * 0x1cu;
        if (field<float>(gptr<void>(entry2), 0x18) == zero)
        {
            copyRecord7(s0 + 0x184u + kShift, s0 + 0x14cu + kShift);
            field<float>(self, 0x19c + kShift) = zero;
        }
        else
            copyRecord7(s0 + 0x184u + kShift, entry2);
    }
    field<float>(self, 0x1a0 + kShift) = dt;
    field<uint32_t>(self, 0x1a4 + kShift) = 0u;
}
GA2_END_DISC_NS
