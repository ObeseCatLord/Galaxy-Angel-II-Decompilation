// t227: voice entry requests of the sound manager (release, change of clip / angle / volume words, start), the release of
// the voice manager, the voice setup of the sound system and the report of the voice counts. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t227.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    int64_t sx227v(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }
    gptr<void> voiceManager227() { return gptr<void>(load<uint32_t>(kData_Word_VoiceManager_t227)); }
    // The angle loops of C00836 / C00838: a negative value has 360 added until it is not negative, any other value has 360
    // subtracted while it is not below 360. The compares see the whole register, the sums are 32-bit and sign-extended.
    int64_t wrapAngle227(int64_t angle)
    {
        if (angle < 0)
        {
            do
                angle = sx227v(static_cast<uint32_t>(angle) + 360u);
            while (angle < 0);
        }
        while (!(angle < 360))
            angle = sx227v(static_cast<uint32_t>(angle) - 360u);
        return angle;
    }
}

// orig zettai 0x0012f478, mugen-1 0x0012fcf0, mugen-2 0x0012fb38, eigou-1 0x0012fe50, eigou-2 0x0012fcf0; cluster C00829
// Releases the voice entry of the slot (C00807 of the voice manager, not detaching). Frame 0x10: ra +0.
int32_t Game_ReleaseVoiceSlot_C00829(gptr<void> slot)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    return Game_ReleaseVoiceEntry_C00807(voiceManager227(), slot, 0u);
}

// orig zettai 0x0012f4a0, mugen-1 0x0012fd18, mugen-2 0x0012fb60, eigou-1 0x0012fe78, eigou-2 0x0012fd18; cluster C00830
// Destructor of a voice slot: releases (detaching) the entry when the slot holds one, then deallocates the slot when bit 0
// of the flags is set (returns that result, else 0). Frame 0x20: s0 +0, s1 +8, ra +0x10.
uint64_t Game_DestroyVoiceSlot_C00830(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        if (load<uint32_t>(self.addr) != 0u)
            (void)Game_ReleaseVoiceEntry_C00807(voiceManager227(), self, 1u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x00126bf8, mugen-1 0x00126dc8, mugen-2 0x00126c78, eigou-1 0x00126f38, eigou-2 0x00126dc8; cluster C00657
// Destructor of the voice manager: C00658, then C00060 when bit 0 of the flags is set (its result is returned, else the
// sign-extended result of C00658). Frame 0x20: s0 +0, s1 +8, ra +0x10.
uint64_t Game_DestroyVoiceManager_C00657(gptr<void> self, uint64_t flags)
{
    uint32_t released;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        released = Game_ReleaseVoiceManager_C00658(self);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return static_cast<uint64_t>(sx227v(released));
}

// orig zettai 0x0012f840, mugen-1 0x001300b8, mugen-2 0x0012ff00, eigou-1 0x00130218, eigou-2 0x001300b8; cluster C00837
// Changes the clip word +0x14 of the entry of a slot (flag bit 0 of +0x24) and, when start is set, starts the sound.
// Frame 0x10: ra +0.
void Game_SetVoiceClip_C00837(gptr<void> slot, int64_t clip, uint64_t start)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t entry = load<uint32_t>(slot.addr);
    if (entry == 0u || sx227v(load<uint32_t>(entry + 0x14u)) == clip)
        return;
    const uint32_t changed = load<uint32_t>(entry + 0x24u);
    store<uint32_t>(entry + 0x14u, static_cast<uint32_t>(clip));
    store<uint32_t>(entry + 0x24u, changed | 1u);
    if (start != 0u)
        (void)Game_StartVoiceEntry_C00805(voiceManager227().addr, gptr<void>(entry));
}

// orig zettai 0x0012f890, mugen-1 0x00130108, mugen-2 0x0012ff50, eigou-1 0x00130268, eigou-2 0x00130108; cluster C00838
// Changes the angle word +0x18 of the entry of a slot, wrapped to below 360 (flag bit 2 of +0x24) and, when start is set,
// starts the sound. Frame 0x10: ra +0.
void Game_SetVoiceAngle_C00838(gptr<void> slot, int64_t angle, uint64_t start)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t entry = load<uint32_t>(slot.addr);
    if (entry == 0u)
        return;
    angle = wrapAngle227(angle);
    if (sx227v(load<uint32_t>(entry + 0x18u)) == angle)
        return;
    const uint32_t changed = load<uint32_t>(entry + 0x24u);
    store<uint32_t>(entry + 0x18u, static_cast<uint32_t>(angle));
    store<uint32_t>(entry + 0x24u, changed | 4u);
    if (start != 0u)
        (void)Game_StartVoiceEntry_C00805(voiceManager227().addr, gptr<void>(entry));
}

// orig zettai 0x0012f748, mugen-1 0x0012ffc0, mugen-2 0x0012fe08, eigou-1 0x00130120, eigou-2 0x0012ffc0; cluster C00836
// Changes the words +0x14, +0x18 (angle), +0x1c and +0x20 of the entry of a slot, marking each change in +0x24 (bits 0, 2,
// 3 and 4); when start is set and +0x24 is not zero the sound is started. a1 is not read. Frame 0x10: ra +0.
void Game_SetVoiceParameters_C00836(gptr<void> slot, uint64_t unusedA1, int64_t clip, int64_t angle, int64_t word1c,
                                    int64_t word20, uint64_t start)
{
    (void)unusedA1;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t entry = load<uint32_t>(slot.addr);
    if (entry == 0u)
        return;
    if (sx227v(load<uint32_t>(entry + 0x14u)) != clip)
    {
        const uint32_t changed = load<uint32_t>(entry + 0x24u);
        store<uint32_t>(entry + 0x14u, static_cast<uint32_t>(clip));
        store<uint32_t>(entry + 0x24u, changed | 1u);
    }
    angle = wrapAngle227(angle);
    if (sx227v(load<uint32_t>(entry + 0x18u)) != angle)
    {
        const uint32_t changed = load<uint32_t>(entry + 0x24u);
        store<uint32_t>(entry + 0x18u, static_cast<uint32_t>(angle));
        store<uint32_t>(entry + 0x24u, changed | 4u);
    }
    if (sx227v(load<uint32_t>(entry + 0x1cu)) != word1c)
    {
        const uint32_t changed = load<uint32_t>(entry + 0x24u);
        store<uint32_t>(entry + 0x1cu, static_cast<uint32_t>(word1c));
        store<uint32_t>(entry + 0x24u, changed | 8u);
    }
    if (sx227v(load<uint32_t>(entry + 0x20u)) != word20)
    {
        const uint32_t changed = load<uint32_t>(entry + 0x24u);
        store<uint32_t>(entry + 0x20u, static_cast<uint32_t>(word20));
        store<uint32_t>(entry + 0x24u, changed | 0x10u);
    }
    if (start != 0u && load<uint32_t>(entry + 0x24u) != 0u)
        (void)Game_StartVoiceEntry_C00805(voiceManager227().addr, gptr<void>(entry));
}

// orig zettai 0x0012e1f0, mugen-1 0x0012ea68, mugen-2 0x0012e8b0, eigou-1 0x0012ebc8, eigou-2 0x0012ea68; cluster C00806
// Starts the voice of the entry of a slot: C00807 releases it first; an entry without bit 8 is moved from the free list
// of the list object to the front of its active list. The entry is marked (flags 0x100 | 8 | 0x20), the manager's virtual
// function at vtable +0x20 gives the voice and Scream command 0xD starts it with the entry's words. Returns 1, or 0 when
// the release failed or no list node was free. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
int32_t Game_PlayVoiceEntry_C00806(gptr<void> mgr, gptr<void> slot)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kCallback = 0x0012f1a8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCallback = 0x0012f868u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCallback = 0x0012fb80u;
#else
    constexpr uint32_t kCallback = 0x0012fa20u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    if (Game_ReleaseVoiceEntry_C00807(mgr, slot, 0u) == 0)
        return 0;
    uint32_t entry = load<uint32_t>(slot.addr);
    if ((load<uint32_t>(entry) & 0x100u) == 0u)
    {
        const uint32_t lists = kData_Obj_SoundList_t227;
        const uint32_t active = load<uint32_t>(lists + 4u);
        uint32_t taken = 0u;
        if (active != 0u && load<uint32_t>(lists + 0x18u) != 0x100u)
        {
            const uint32_t sentinel = lists + 0xcu;
            const uint32_t node = load<uint32_t>(sentinel);
            if (node != sentinel)
            {
                store<uint32_t>(sentinel, load<uint32_t>(node));
                store<uint32_t>(load<uint32_t>(node) + 4u, sentinel);
                taken = node;
            }
            if (taken != 0u)
            {
                store<uint32_t>(taken + 4u, active);
                store<uint32_t>(taken + 8u, entry);
                const uint32_t first = load<uint32_t>(active);
                const uint32_t count = load<uint32_t>(lists + 0x18u);
                store<uint32_t>(taken, first);
                const uint32_t behind = load<uint32_t>(active);
                store<uint32_t>(lists + 0x18u, count + 1u);
                store<uint32_t>(behind + 4u, taken);
                store<uint32_t>(active, taken);
            }
        }
        if (taken == 0u)
            return 0;
        entry = load<uint32_t>(slot.addr);
    }
    store<uint32_t>(entry, 0x100u);
    store<uint32_t>(entry + 8u, 1u);
    const uint32_t vtable = load<uint32_t>(mgr.addr);
    const uint32_t flags = load<uint32_t>(entry);
    const uint32_t word10 = load<uint32_t>(entry + 0x10u);
    const uint32_t methodSlot = vtable + 0x20u;
    const uint32_t adjust = static_cast<uint32_t>(static_cast<int32_t>(::ga2::load<int16_t>(methodSlot)));
    store<uint32_t>(entry, flags | 8u);
    store<uint32_t>(entry + 0x24u, 0u);
    const int32_t high = word10 == 0xffffffffu ? -1 : static_cast<int32_t>(word10) >> 16;
    const uint32_t method = load<uint32_t>(methodSlot + 4u);
    store<uint32_t>(entry, load<uint32_t>(entry) | 0x20u);
    const uint32_t marked = load<uint32_t>(entry);
    store<uint32_t>(entry + 0xcu, 0u);
    const uint32_t voice = ::ga2::call<uint32_t(uint32_t, int32_t, uint32_t, uint32_t)>(
        method, mgr.addr + adjust, high, marked, word10 ^ 0xffffffffu);
    const uint32_t again = load<uint32_t>(slot.addr);
    const uint32_t angle = load<uint32_t>(again + 0x18u);
    const uint32_t word = load<uint32_t>(again + 0x10u);
    const uint32_t word20 = load<uint32_t>(again + 0x20u);
    const uint32_t low = word == 0xffffffffu ? 0xffffffffu : word & 0xffffu;
    const uint32_t volume = load<uint32_t>(kData_Table_ScreamGroupVolume_t227 + (angle << 2));
    (void)Sce_ScreamCommandD_C05408(voice, low, load<uint32_t>(again + 0x14u), volume, load<uint32_t>(again + 0x1cu),
                                    word20, kCallback, static_cast<uint64_t>(entry));
    return 1;
}

// orig zettai 0x0012ed58, mugen-1 0x0012f5d0, mugen-2 0x0012f418, eigou-1 0x0012f730, eigou-2 0x0012f5d0; cluster C00817
// Registers the two voice callbacks, counts the set bits of the two 24-bit voice masks and the manager's 24 slots (used
// and busy) and, when the two words of the report pair are equal, appends the counts as text; then C00804. Frame 0x20:
// the two bit counts +0, +4, s0 +0x10, ra +0x18.
void Game_ReportVoiceCounts_C00817()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kCallback = 0x0012fb18u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCallback = 0x001301d8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCallback = 0x001304f0u;
#else
    constexpr uint32_t kCallback = 0x00130390u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    (void)Sce_ScreamCommand27_C05447(0u, kCallback, 0u);
    (void)Sce_ScreamCommand27_C05447(1u, kCallback, 1u);
    (void)Libc_memset(gptr<void>(frame.addr()), 0, 8u);
    for (uint32_t set = 0u; set < 2u; ++set)
    {
        const uint32_t counter = frame.addr() + set * 4u;
        store<uint32_t>(counter, 0u);
        const uint32_t mask = load<uint32_t>(kData_Table_VoiceMasks_t227 + set * 4u);
        for (uint32_t bit = 0u; bit < 0x18u; ++bit)
            if ((mask & (1u << bit)) != 0u)
                store<uint32_t>(counter, load<uint32_t>(counter) + 1u);
    }
    uint32_t used = 0u, busy = 0u;
    uint32_t cursor = load<uint32_t>(kData_Word_VoiceManager_t227) + 8u;
    for (int32_t left = 0x17; left >= 0; --left)
    {
        const uint32_t entry = load<uint32_t>(cursor);
        cursor += 4u;
        if (entry == 0u)
            continue;
        ++used;
        const uint32_t state = load<uint32_t>(entry + 8u);
        if (state != 0u && (state != 5u || (load<uint32_t>(entry) & 0x100u) != 0u))
            ++busy;
    }
    const uint32_t first = load<uint32_t>(kData_Word_VoiceReportLeft_t227);
    const uint32_t second = load<uint32_t>(kData_Word_VoiceReportRight_t227);
    if (first == second)
    {
        const auto wide = [](uint32_t v) { return static_cast<uint64_t>(sx227v(v)); };
        Common_AppendFormattedText_C00291(gptr<void>(kData_Obj_DebugText_t227), gptr<const char>(kData_Str_VoiceReport_t227),
                                          wide(load<uint32_t>(frame.addr())), wide(load<uint32_t>(frame.addr() + 4u)),
                                          wide(load<uint32_t>(kData_Word_SoundListCount_t227)),
                                          wide(load<uint32_t>(kData_Word_VoiceFreeCount_t227)), wide(used), wide(busy),
                                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    Common_C00804(gptr<void>(load<uint32_t>(kData_Word_VoiceManager_t227)), 0);
}

// orig zettai 0x001228f8, mugen-1 0x00122b10, mugen-2 0x00122978, eigou-1 0x00122b10, eigou-2 0x00122b10; cluster C00620
// Voice setup of the sound system: allocates the 0x20 multistream entries from the allocator {context, function},
// initialises the multistream system, Scream and its settings, then C04433 (1 when the flag is 0, else 0). Frame 0x40:
// the ninth argument +0, the two outputs +0x10 and +0x14, s0 +0x20, s1 +0x28, ra +0x30.
uint32_t Game_InitVoiceSystem_C00620(gptr<void> allocator, uint64_t flag)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t bytes = static_cast<uint32_t>(Game_Multiply184_C04432(0x20));
    const uint32_t context = load<uint32_t>(allocator.addr);
    const uint32_t function = load<uint32_t>(allocator.addr + 4u);
    const uint32_t entries = ::ga2::call<uint32_t(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
        function, context, bytes, 0x10u, kData_Str_VoiceAllocFile_t227, kData_Str_VoiceAllocFunc_t227, 0x43u);
    store<uint32_t>(frame.addr(), 2u);
    (void)AxlMsInit(0x20, gptr<void>(entries), 0x19000u, 8u, 6, 0x5010u, 0x20180u, 7u, 2);
    Sce_ScreamInit_C05374(0u);
    (void)C04431(6, gptr<uint32_t>(frame.addr() + 0x10u), gptr<uint32_t>(frame.addr() + 0x14u));
    (void)Sce_ScreamCommand46_C05462(load<uint32_t>(frame.addr() + 0x10u), load<uint32_t>(frame.addr() + 0x14u));
    (void)Sce_ScreamCommand2d_C05464(0x5010u, 0x20180u);
    (void)Sce_ScreamCommand2d_C05464(0x1c0000u, 0x40000u);
    (void)Sce_ScreamPollCallbacks_C05375();
    return C04433(flag == 0u ? 1u : 0u);
}
GA2_END_DISC_NS
