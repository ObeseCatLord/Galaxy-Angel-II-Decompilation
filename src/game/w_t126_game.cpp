// Wave t126, game: the slot lookup that re-keys the Cg slots (C03465).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t126.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x1d85d8, mugen-1 0x1f0bf0, mugen-2 0x1da080, eigou-1 0x1fade8, eigou-2 0x1f17d0; cluster C03465
// Descriptive name (sibling of Game_RekeyCgSlotsBySortedWord_C03426, the same 8 byte slots from +0x50 and the same slot count:
// 3; 4 on mugen-1 and eigou-2; 6 on eigou-1). Looks for the first nonempty slot whose entry has the word +8 equal to `key`
// (the whole register against the sign-extended word) and, when Cg_GetWord0C(entry + 4, entry + 0x18) lies in 0x4ba .. 0x4c3,
// re-keys the slots with Game_RekeyCgSlotsBySortedWord_C03426(self, slot index). Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_RekeyCgSlotsOfWord8_C03465(::ga2::gptr<void> self, uint64_t key)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr int32_t kSlots = 3;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kSlots = 6;
#else
    constexpr int32_t kSlots = 4; // mugen-1, eigou-2
#endif
    const auto reg = [](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); };
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint64_t>(frame.addr() + 8u, reg(17u));
    ::ga2::store<uint64_t>(frame.addr(), reg(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, reg(31u));
    uint32_t slot = self.addr + 0x50u; // a0
    for (int32_t index = 0; index < kSlots; ++index, slot += 8u)
    {
        const uint32_t entry = ::ga2::at<uint32_t>(slot);
        if (entry == 0u)
            continue;
        const uint64_t word = static_cast<uint64_t>(static_cast<int64_t>(::ga2::at<int32_t>(entry + 8u)));
        if (word != key)
            continue;
        const uint32_t value = Cg_GetWord0C(::ga2::gptr<void>(::ga2::at<uint32_t>(entry + 4u)), ::ga2::gptr<void>(::ga2::at<uint32_t>(entry + 0x18u)));
        if (value - 0x4bau >= 10u)
            return;
        (void)Game_RekeyCgSlotsBySortedWord_C03426(self, static_cast<uint64_t>(index));
        return;
    }
}

// orig zettai 0x1d8670, mugen-1 0x1f0c88, mugen-2 0x1da118, eigou-1 0x1fae80, eigou-2 0x1f1868; cluster C03466
// Descriptive name (the same 8 byte slot array from +0x50 as C03426 / C03465 and the same slot count: 3; 4 on mugen-1 and eigou-2; 6 on
// eigou-1). `level` (whole register, signed) is clamped to 0 .. 29 and gives the key 0x4b0 + level. The first nonempty slot whose
// entry word +8 equals `key` (whole register against the sign-extended word) is used: for a level of 10 .. 19 the slots are re-keyed with
// Game_RekeyCgSlotsBySortedWord_C03426(self, slot index) (its result is the result); otherwise the entry's node is re-keyed with
// Common_ReinsertSortedNodeIfAny(word +4, word +0x18, 0x4b0 + level, 0) (its result is the result). 0 when no slot matches.
// The original's code after the final return (zettai, mugen-1, mugen-2, eigou-2: a second routine from entry + 0xb0 that nothing here
// branches to) is not part of it. Frame 0x10: ra at +0.
uint64_t Game_RekeyCgSlotOfWord8ByLevel_C03466(::ga2::gptr<void> self, int64_t key, int64_t level, uint64_t unk_a3)
{
    (void)unk_a3;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr int32_t kSlots = 3;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kSlots = 6;
#else
    constexpr int32_t kSlots = 4; // mugen-1, eigou-2
#endif
    const auto reg = [](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); };
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), reg(31u));
    if (level < 0)
        level = 0;
    else if (!(level < 0x1e))
        level = 0x1d;
    const uint32_t rekeyKey = static_cast<uint32_t>(level) + 0x4b0u;                  // a2
    const bool sorted = static_cast<uint32_t>(level) - 0xau < 0xau;                    // t0: sltiu (level - 10) < 10
    uint32_t slot = self.addr + 0x50u;                                                  // a3
    for (int32_t index = 0; index < kSlots; ++index, slot += 8u)
    {
        const uint32_t entry = ::ga2::at<uint32_t>(slot); // v1
        if (entry == 0u)
            continue;
        if (static_cast<int64_t>(::ga2::at<int32_t>(entry + 8u)) != key)
            continue;
        if (sorted)
            return Game_RekeyCgSlotsBySortedWord_C03426(self, static_cast<uint64_t>(index));
        const uint32_t result = Common_ReinsertSortedNodeIfAny(::ga2::gptr<void>(::ga2::at<uint32_t>(entry + 4u)),
                                                               ::ga2::gptr<void>(::ga2::at<uint32_t>(entry + 0x18u)), rekeyKey, 0u);
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(result)));
    }
    return 0u;
}

// orig zettai 0x1e66d0, mugen-1 0x1fedb0, mugen-2 0x1e8178, eigou-1 0x209678, eigou-2 0x1ff9b0; cluster C03703
// Descriptive name. The words +4 .. +0x40 of self (16 words; 17, to +0x44, on eigou-1) are RA handles: each one that differs from
// the global word kData_Word_C03703_Cleared is queued with Common_QueueHandleObjectNode_C00098(handle table, handle) (the global handle
// table, kData_Ptr_C03487_Handles, is created on demand: C00059(0x144c), Common_InitRaHandleTables_C00077, then stored) and the word
// is overwritten with the global one. Frame 0x40: s0 .. s5 at +0 .. +0x28, ra +0x30.
void Game_ReleaseRaHandleWords_C03703(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCount = 0x11u;
#else
    constexpr uint32_t kCount = 0x10u;
#endif
    const auto reg = [](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); };
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned n = 0; n < 6u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + 8u * n, reg(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + 0x30u, reg(31u));
    uint32_t word = self.addr + 4u; // s1
    for (uint32_t n = 0; n < kCount; ++n, word += 4u)
    {
        uint32_t handle = ::ga2::at<uint32_t>(word); // a1
        if (handle == ::ga2::at<uint32_t>(kData_Word_C03703_Cleared))
            continue;
        uint32_t table = ::ga2::at<uint32_t>(kData_Ptr_C03487_Handles);
        if (table == 0u)
        {
            const ::ga2::gptr<void> block = C00059(0x144cu);
            Common_InitRaHandleTables_C00077(block);
            ::ga2::at<uint32_t>(kData_Ptr_C03487_Handles) = block.addr;
            table = block.addr;
            handle = ::ga2::at<uint32_t>(word);
        }
        (void)Common_QueueHandleObjectNode_C00098(::ga2::gptr<void>(table), handle);
        ::ga2::at<uint32_t>(word) = ::ga2::at<uint32_t>(kData_Word_C03703_Cleared);
    }
}

GA2_END_DISC_NS
