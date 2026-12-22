// Wave t165, common: formatted append to a text window, and the task-group membership update.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x1126e0, mugen-1 0x112748, mugen-2 0x112760, eigou-1 0x112748, eigou-2 0x112748; cluster C00291
// descriptive name: printf form of Common_AppendTextThenAdjust_C00294. Variadic: a2..t3 and f12..f19 are spilled into the
// 0x480 byte frame (+0x450 and +0x430, s0 +0x410, s1 +0x418, ra +0x420). When the word +0x14 is set, formats into the
// frame at +0x10 (vsnprintf size 0x3ff, byte +0x40f cleared), appends the text and adjusts the cursor as C00294 does.
void Common_AppendFormattedText_C00291(gptr<void> self, gptr<const char> format, uint64_t a2, uint64_t a3, uint64_t a4,
                                       uint64_t a5, uint64_t a6, uint64_t a7, float f12, float f13, float f14, float f15,
                                       float f16, float f17, float f18, float f19)
{
    ::ga2::GuestFrame frame(0x480u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x418, w114::kS1);
    ::ga2::store<uint64_t>(sp + 0x450u, a2);
    w114::save(frame, 0x410, w114::kS0);
    w114::save(frame, 0x420, w114::kRa);
    const int32_t enabled = field<int32_t>(self, 0x14);
    const uint64_t words[]{a3, a4, a5, a6, a7};
    for (uint32_t i = 0; i < 5u; ++i)
        ::ga2::store<uint64_t>(sp + 0x458u + 8u * i, words[i]);
    const float floats[]{f12, f13, f14, f15, f16, f17, f18, f19};
    for (uint32_t i = 0; i < 8u; ++i)
        ::ga2::store<float>(sp + 0x430u + 4u * i, floats[i]);
    if (enabled == 0)
        return;
    const uint32_t arguments = sp + 0x450u;
    const uint32_t buffer = sp + 0x10u;
    ::ga2::store<uint32_t>(sp, arguments);
    (void)Libc_vsnprintf(gptr<char>(buffer), 0x3ffu, format, gptr<void>(arguments));
    ::ga2::store<uint8_t>(sp + 0x40fu, 0u);
    Common_AppendTextToRows_C00290(self, gptr<const char>(buffer));
    const uint32_t scroll = field<uint32_t>(self, 0x28);
    const uint32_t width = field<uint32_t>(self, 0x10);
    const int32_t used = field<int32_t>(self, 0x24);
    if (static_cast<int32_t>(scroll + width) < used)
        ShortD3_C00295(self, static_cast<int32_t>(static_cast<uint32_t>(used) - scroll + width));
}

// orig zettai 0x107228, mugen-1 0x107288, mugen-2 0x1072b0, eigou-1 0x107288, eigou-2 0x107288; cluster C00133
// descriptive name: applies a change of the group-membership bit set to the per-group key sets. `list` holds the begin and
// end pointers of 16-byte trees at +4 / +8. For every tree i: bit i set in `before` and clear in `after` erases the key;
// clear in `before` and set in `after` inserts it. The begin/end pair is read again after each call. Frame 0x70: the key
// at +0, the copies passed at +4 (erase) and +8 (insert), the insert result at +0x20, saves at +0x30..+0x60.
void Common_UpdateTaskGroupMembership_C00133(gptr<void> list, uint32_t key, gptr<const uint32_t> before,
                                             gptr<const uint32_t> after)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x30, w114::kS0);
    w114::save(frame, 0x38, w114::kS1);
    w114::save(frame, 0x48, w114::kS3);
    w114::save(frame, 0x50, w114::kS4);
    w114::save(frame, 0x40, w114::kS2);
    w114::save(frame, 0x58, w114::kS5);
    w114::save(frame, 0x60, w114::kRa);
    ::ga2::store<uint32_t>(sp, key);
    uint32_t begin = field<uint32_t>(list, 4);
    uint32_t end = field<uint32_t>(list, 8);
    const auto count = [&] { return static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 4); };
    if (count() == 0u)
        return;
    uint32_t index = 0u;
    do
    {
        const uint32_t word = (index >> 5) * 4u;
        const uint32_t mask = 1u << (index & 31u);
        const uint32_t was = ::ga2::load<uint32_t>(before.addr + word) & mask;
        const uint32_t now = ::ga2::load<uint32_t>(after.addr + word) & mask;
        if (was != 0u && now == 0u)
        {
            const uint32_t value = ::ga2::load<uint32_t>(sp);
            ::ga2::store<uint32_t>(sp + 4u, value);
            (void)Game_EraseTaskGroupKey_C06111(gptr<void>(begin + index * 16u), gptr<const uint32_t>(sp + 4u));
            end = field<uint32_t>(list, 8);
            begin = field<uint32_t>(list, 4);
        }
        else if (was == 0u && now != 0u)
        {
            const uint32_t value = ::ga2::load<uint32_t>(sp);
            ::ga2::store<uint32_t>(sp + 8u, value);
            (void)Game_InsertUniqueTaskGroupKey_C06110(sp + 0x20u, gptr<void>(begin + index * 16u),
                                                       gptr<const uint32_t>(sp + 8u));
            const uint32_t node = ::ga2::load<uint32_t>(sp + 0x20u);
            const uint32_t inserted = ::ga2::load<uint32_t>(sp + 0x24u);
            ::ga2::store<uint32_t>(sp + 0x10u, node);
            ::ga2::store<uint32_t>(sp + 0x14u, inserted);
            end = field<uint32_t>(list, 8);
            begin = field<uint32_t>(list, 4);
        }
        ++index;
    } while (index < count());
}
GA2_END_DISC_NS
