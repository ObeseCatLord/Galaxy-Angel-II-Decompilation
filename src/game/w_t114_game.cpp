// t114, game: the selected-child rotation C01151 and the quadword getter C02176; both call through a vtable entry (ga2::call).
// Names are descriptive (no symbol, string or RTTI names them); every number that differs between the discs is taken from that
// disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t114.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The `jalr` through a vtable entry at address `entry` (an i16 this-adjustment at +0 and the function at +4): the callee
    // gets the adjusted object and its result is not used.
    void callEntry(uint32_t object, uint32_t entry)
    {
        const int16_t adjust = field<int16_t>(gptr<void>(entry), 0);
        const uint32_t handler = field<uint32_t>(gptr<void>(entry), 4);
        ::ga2::call<void(gptr<void>)>(handler, gptr<void>(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
    }
}

// orig zettai 0x145ee8, mugen-1 0x148c60, mugen-2 0x146750, eigou-1 0x149c78, eigou-2 0x149750; cluster C01151
// descriptive name: Common_SetBlendDefault(the pointer variable kData_Ptr_2b68f4_t114, 1, 1); the word +0 of self gets bit 3
// set, and when its bit 5 was set that bit is cleared again and nothing else happens. Otherwise the selector (the word at
// self + word(+0x10) * 4 + 8) names a child: the pointer at self + selector * 4 + 0x2C. The child's words +8 and +0xC are set
// to 1 (each only when not 1 already) and its vtable (word +0x10) entries +0x30 and +0x38 are called for them (the child's
// pointer is read again after the first call). Then the five-word row of the block at word +0x3C of self (row at +0x28) is
// rotated: +0x38 becomes 0, +0x30 gets the old +0x28 and +0x34 the old +0x2C; +0x28 and +0x2C become -1 and 0 for a negative
// selector, else the pair at +0x10 / +0x14 of the block entry selector * 8. eigou-1: the index word is +0x14, the child array
// +0x30, the block word +0x48 and the row +0x40; eigou-2: the block word is +0x38. The original's frame is 0x30 bytes around
// the calls (s0..s3, ra).
void Game_RotateSelectedChild_C01151(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndexOffset = 0x14u, kSlotBase = 0x30u, kBlockOffset = 0x48u, kRow = 0x40u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kIndexOffset = 0x10u, kSlotBase = 0x2Cu, kBlockOffset = 0x38u, kRow = 0x28u;
#else
    constexpr uint32_t kIndexOffset = 0x10u, kSlotBase = 0x2Cu, kBlockOffset = 0x3Cu, kRow = 0x28u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kRa);
    Common_SetBlendDefault(gptr<void>(at<uint32_t>(kData_Ptr_2b68f4_t114)), 1, 1);
    const uint32_t flags = field<uint32_t>(self, 0) | 8u;
    field<uint32_t>(self, 0) = flags;
    if ((flags & 0x20u) != 0u)
    {
        field<uint32_t>(self, 0) = flags & 0xFFFFFFDFu;
        return;
    }
    const int32_t selector = at<int32_t>(self.addr + (field<uint32_t>(self, kIndexOffset) << 2) + 8u);
    const uint32_t slotAddress = self.addr + (static_cast<uint32_t>(selector) << 2) + kSlotBase;
    uint32_t child = at<uint32_t>(slotAddress);
    int32_t second = field<int32_t>(gptr<void>(child), 0xC);
    if (field<int32_t>(gptr<void>(child), 8) != 1)
    {
        const uint32_t vtable = field<uint32_t>(gptr<void>(child), 0x10);
        field<uint32_t>(gptr<void>(child), 8) = 1u;
        callEntry(child, vtable + 0x30u);
        child = at<uint32_t>(slotAddress);
        second = field<int32_t>(gptr<void>(child), 0xC);
    }
    if (second != 1)
    {
        const uint32_t vtable = field<uint32_t>(gptr<void>(child), 0x10);
        field<uint32_t>(gptr<void>(child), 0xC) = 1u;
        callEntry(child, vtable + 0x38u);
    }
    const uint32_t block = field<uint32_t>(self, kBlockOffset);
    if (selector < 0)
    {
        const uint32_t first = field<uint32_t>(gptr<void>(block), kRow);
        const uint32_t next = field<uint32_t>(gptr<void>(block), kRow + 4u);
        field<uint32_t>(gptr<void>(block), kRow + 0x10u) = 0u;
        field<uint32_t>(gptr<void>(block), kRow + 8u) = first;
        field<uint32_t>(gptr<void>(block), kRow) = 0xFFFFFFFFu;
        field<uint32_t>(gptr<void>(block), kRow + 0xCu) = next;
        field<uint32_t>(gptr<void>(block), kRow + 4u) = 0u;
    }
    else
    {
        const uint32_t entry = block + (static_cast<uint32_t>(selector) << 3);
        const uint32_t first = field<uint32_t>(gptr<void>(block), kRow);
        const uint32_t next = field<uint32_t>(gptr<void>(block), kRow + 4u);
        const uint32_t pairHigh = field<uint32_t>(gptr<void>(entry), 0x14);
        const uint32_t pairLow = field<uint32_t>(gptr<void>(entry), 0x10);
        field<uint32_t>(gptr<void>(block), kRow + 0x10u) = 0u;
        field<uint32_t>(gptr<void>(block), kRow + 8u) = first;
        field<uint32_t>(gptr<void>(block), kRow) = pairLow;
        field<uint32_t>(gptr<void>(block), kRow + 0xCu) = next;
        field<uint32_t>(gptr<void>(block), kRow + 4u) = pairHigh;
    }
}

// orig zettai 0x1817c8, mugen-1 0x18cd40, mugen-2 0x183268, eigou-1 0x192330, eigou-2 0x18d860; cluster C02176
// descriptive name: the object at word +0x624 of self (+0x684 on mugen-1 and eigou-2, +0x764 on eigou-1) is asked through its
// vtable entry +0x78 (i16 adjustment, function) for a pointer; the quadword at that pointer (lq: address & ~15) is stored to
// out (sq: address & ~15). The original's frame is 0x10 bytes (s0 at 0, ra at 8) around the jalr; the handler's v0 is the
// pointer (a 32-bit address).
void Game_CopyQuadFromChildVfn78_C02176(gptr<void> self, gptr<void> out)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kChild = 0x684u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kChild = 0x764u;
#else
    constexpr uint32_t kChild = 0x624u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    const uint32_t child = field<uint32_t>(self, kChild);
    const uint32_t entry = field<uint32_t>(gptr<void>(child), 0) + 0x78u;
    const int16_t adjust = field<int16_t>(gptr<void>(entry), 0);
    const uint32_t handler = field<uint32_t>(gptr<void>(entry), 4);
    const gptr<void> source = ::ga2::call<gptr<void>(gptr<void>)>(
        handler, gptr<void>(child + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
    ::ga2::store128(out.addr, ::ga2::load128(source.addr));
}

GA2_END_DISC_NS
