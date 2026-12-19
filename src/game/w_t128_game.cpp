// t128, game: C01648 (mugen-1, eigou-1, eigou-2) and C06804 (zettai, mugen-2) release two objects held in words of a table through
// their virtual entry at +8 of the table at +0x24 (a jalr, ga2::call); C01222 flips the "enabled" flag of the objects the selector
// words name; C03495 replays a list of slot-effect commands. Names are descriptive (no symbols, strings or RTTI for these).
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "ga2/bits.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The 0x20 byte frame of C01648 / C06804: s0 +0, s1 +8, s2 +0x10, ra +0x18 (the three registers are saved before the routine
    // overwrites them).
    [[maybe_unused]] void spillTableFrame(const ::ga2::GuestFrame &frame)
    {
        t115::spill(frame, 0x00u, 16u);
        t115::spill(frame, 0x08u, 17u);
        t115::spill(frame, 0x10u, 18u);
        t115::spill(frame, 0x18u, 31u);
    }

    // One table word: a non-null object (the word) is released through the entry at +8 of its table at +0x24 (a0 = object + 0x1c +
    // the halfword adjustment, a1 = 3) and then the word is cleared; a null word is left alone (the store is skipped).
    [[maybe_unused]] void releaseTableObject(uint32_t slot)
    {
        const uint32_t object = at<uint32_t>(slot);
        if (object == 0u)
            return;
        const t115::Slot target = t115::slotIn(object + 0x1Cu, at<uint32_t>(object + 0x24u) + 8u);
        ::ga2::call<void(gptr<void>, int32_t)>(target.function, gptr<void>(target.self), 3);
        at<uint32_t>(slot) = 0u;
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0016c018, eigou-1 0x0016eb38, eigou-2 0x0016cb38; cluster C01648 (no code on zettai and mugen-2: C06804 is the
// same routine there with other offsets)
// Descriptive name. Releases the objects in the words self + 0x178 + index * 4 and self + 0x2bc (eigou-1: 0x30c) + index * 4,
// the first one before the second slot is read.
void Game_ReleaseTableObjectPair_C01648(gptr<void> self, int32_t index)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSecond = 0x30Cu;
#else
    constexpr uint32_t kSecond = 0x2BCu;
#endif
    ::ga2::GuestFrame frame(0x20u);
    spillTableFrame(frame);
    const uint32_t scaled = static_cast<uint32_t>(index) << 2;
    releaseTableObject(self.addr + scaled + 0x178u);
    releaseTableObject(self.addr + scaled + kSecond);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00162240, mugen-2 0x00163ce0; cluster C06804 (no code on mugen-1, eigou-1 and eigou-2)
// Descriptive name. The same as C01648 with the words at (self + 4) + 0x170 + index * 4 and (self + 4) + 0x2b0 + index * 4.
void Game_ReleaseTableObjectPair_C06804(gptr<void> self, int32_t index)
{
    ::ga2::GuestFrame frame(0x20u);
    spillTableFrame(frame);
    const uint32_t scaled = static_cast<uint32_t>(index) << 2;
    const uint32_t base = self.addr + 4u;
    releaseTableObject(base + (scaled + 0x170u));
    releaseTableObject(base + (scaled + 0x2B0u));
}
#endif

// orig zettai 0x00147bb0, mugen-1 0x0014a958, mugen-2 0x00148458, eigou-1 0x0014bc88, eigou-2 0x0014b520; cluster C01222
// Descriptive name. The word +0x14 (eigou-1: +0x18) selects the state: want = (word == 0). When the selector word +0x10 (eigou-1:
// +0x14) is not negative, the object at self + 0x2c (eigou-1: +0x30) + (word at self + 8 + selector * 4) * 4 gets want in its
// word +8 when that differs, and its virtual entry at +0x30 of the table at +0x10 is called (a0 = object + adjustment, a1 = object).
// zettai and mugen-1 then do the same with the object in the word +0x38 and the opposite state (want == 0), read after the first
// call. Frame 0x20 (s0 +0, s1 +8, ra +0x10) on zettai and mugen-1, 0x10 (ra +0) on the others. Returns nothing.
void Game_SyncSelectedObjectStates_C01222(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlag = 0x18u, kSelector = 0x14u, kObjects = 0x30u;
#else
    constexpr uint32_t kFlag = 0x14u, kSelector = 0x10u, kObjects = 0x2Cu;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
    ::ga2::GuestFrame frame(0x20u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 31u);
#else
    ::ga2::GuestFrame frame(0x10u);
    t115::spill(frame, 0x00u, 31u);
#endif
    const uint32_t want = field<uint32_t>(self, kFlag) == 0u ? 1u : 0u;
    const int32_t selector = field<int32_t>(self, kSelector);
    if (selector >= 0)
    {
        const uint32_t index = field<uint32_t>(self, (static_cast<uint32_t>(selector) << 2) + 8u);
        const uint32_t object = field<uint32_t>(self, (index << 2) + kObjects);
        if (want != at<uint32_t>(object + 8u))
        {
            const uint32_t table = at<uint32_t>(object + 0x10u);
            at<uint32_t>(object + 8u) = want;
            const t115::Slot target = t115::slotIn(object, table + 0x30u);
            ::ga2::call<void(gptr<void>, gptr<void>)>(target.function, gptr<void>(target.self), gptr<void>(object));
        }
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
    const uint32_t other = field<uint32_t>(self, 0x38u);
    const uint32_t opposite = want == 0u ? 1u : 0u;
    if (opposite != at<uint32_t>(other + 8u))
    {
        const uint32_t table = at<uint32_t>(other + 0x10u);
        at<uint32_t>(other + 8u) = opposite;
        const t115::Slot target = t115::slotIn(other, table + 0x30u);
        ::ga2::call<void(gptr<void>, gptr<void>)>(target.function, gptr<void>(target.self), gptr<void>(other));
    }
#endif
}

// orig zettai 0x001d9d18, mugen-1 0x001f23b8, mugen-2 0x001db7c0, eigou-1 0x001fc6f0, eigou-2 0x001f2f98; cluster C03495
// Descriptive name. Releases the finished slots (Game_ReleaseFinishedSlots16_C03489), then runs the command list `list`: a count
// word and 0x10 byte records (byte +0 index, byte +1 kind selector, halfword +2 kind). A record whose selector byte is 0 calls
// Game_CreateEventSlotEffect_C03487(self, index, kind, word +4); another one calls Game_CreateSlotEffect_C03488(self, index, kind,
// word +0xc, float +4, float +8). The count is read again after every record. Frame 0x30: s0 +0 .. s3 +0x18, ra +0x20.
void Game_RunSlotEffectCommands_C03495(gptr<void> self, gptr<void> list)
{
    ::ga2::GuestFrame frame(0x30u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 19u);
    t115::spill(frame, 0x20u, 31u);
    Game_ReleaseFinishedSlots16_C03489(self);
    if (field<int32_t>(list, 0) <= 0)
        return;
    uint32_t record = list.addr + 4u;
    int32_t done = 0;
    do
    {
        // lb sign-extends the index byte into the whole register, lh the kind
        const uint64_t index = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int8_t>(field<uint8_t>(gptr<void>(record), 0))));
        const int64_t kind = static_cast<int64_t>(static_cast<int16_t>(field<uint16_t>(gptr<void>(record), 2)));
        if (field<int8_t>(gptr<void>(record), 1) == 0)
        {
            const uint64_t key = static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(gptr<void>(record), 4)));
            Game_CreateEventSlotEffect_C03487(self, index, kind, key);
        }
        else
        {
            const float x = ::ga2::floatFromBits(field<uint32_t>(gptr<void>(record), 4));
            const float y = ::ga2::floatFromBits(field<uint32_t>(gptr<void>(record), 8));
            Game_CreateSlotEffect_C03488(self, index, kind, field<uint32_t>(gptr<void>(record), 0xC), x, y);
        }
        ++done;
        record += 0x10u;
    } while (done < field<int32_t>(list, 0));
}
GA2_END_DISC_NS
