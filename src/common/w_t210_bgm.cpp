// t210: the flagged sound stop of the background-music managers and the two commands that start and stop a pair of
// streams.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx210(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // When bit 3 of the flag word is set: sends command 0x2e for the word at `argument`, clears bits 2 and 3 of the flags,
    // clears the word at `zero` and stores the time at `time`. Returns 1 then and 0 otherwise. Frame 0x10: s0 +0, ra +8.
    int32_t stopFlagged210(uint32_t self, uint32_t flagsOff, uint32_t argumentOff, uint32_t zeroOff, uint32_t timeOff)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kRa);
        if (((load<int32_t>(self + flagsOff) >> 3) & 1) == 0)
            return 0;
        (void)Game_SoundCommand2E_C04325(static_cast<int64_t>(load<int32_t>(self + argumentOff)));
        store<uint32_t>(self + flagsOff, load<uint32_t>(self + flagsOff) & 0xfffffff3u);
        const uint64_t time = Axl_GetState64();
        store<uint32_t>(self + zeroOff, 0u);
        store<uint64_t>(self + timeOff, time);
        return 1;
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kState210 = 0x7840u, kBusy210 = 0x7844u, kFirst210 = 0x7818u, kSecond210 = 0x7830u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kState210 = 0x8380u, kBusy210 = 0x8384u, kFirst210 = 0x8358u, kSecond210 = 0x8370u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState210 = 0xd880u, kBusy210 = 0xd884u, kFirst210 = 0xd858u, kSecond210 = 0xd870u;
#else
    constexpr uint32_t kState210 = 0xab80u, kBusy210 = 0xab84u, kFirst210 = 0xab58u, kSecond210 = 0xab70u;
#endif

    // Queues `command` for the two stream numbers: in one call when they are neighbours (the lower one first), otherwise one
    // call with each number twice (the second number is read again after the first call).
    void sendPair210(uint32_t self, int32_t (*command)(uint64_t, uint64_t))
    {
        const uint64_t first = sx210(load<uint32_t>(self + kFirst210));
        const uint64_t second = sx210(load<uint32_t>(self + kSecond210));
        if (sx210(static_cast<uint32_t>(first) + 1u) == second)
            (void)command(first, second);
        else if (first == sx210(static_cast<uint32_t>(second) + 1u))
            (void)command(second, first);
        else
        {
            (void)command(first, first);
            const uint64_t again = sx210(load<uint32_t>(self + kSecond210));
            (void)command(again, again);
        }
    }
}

#if GA2_DISC_IS(ZETTAI)
// orig zettai 0x00128618; cluster C06705
// descriptive name: the flagged sound stop (command 0x2e) of the manager at a0; C00700 is the same code with the later
// discs' offsets. Frame 0x10.
int32_t Common_StopFlaggedSound_C06705(gptr<void> self)
{
    return stopFlagged210(self.addr, 0x7878u, 0x7810u, 0x7890u, 0x7888u);
}
#else
// orig mugen-1 0x00128c88, mugen-2 0x00128b18, eigou-1 0x00128de8, eigou-2 0x00128c88; cluster C00700
// descriptive name: the flagged sound stop (command 0x2e) of the manager at a0. Frame 0x10.
int32_t Common_StopFlaggedSound_C00700(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_2)
    return stopFlagged210(self.addr, 0x83b8u, 0x8350u, 0x83d0u, 0x83c8u);
#elif GA2_DISC_IS(EIGOU_1)
    return stopFlagged210(self.addr, 0xd8b8u, 0xd850u, 0xd8d0u, 0xd8c8u);
#else
    return stopFlagged210(self.addr, 0xabb8u, 0xab50u, 0xabd0u, 0xabc8u);
#endif
}
#endif

// orig zettai 0x00128818, mugen-1 0x00128ff8, mugen-2 0x00128e40, eigou-1 0x00129158, eigou-2 0x00128ff8; cluster C00706
// descriptive name: once (state >= 0 and not yet sent), sends command 0x65 for the manager's two streams and sets the
// sent word. Frame 0x10.
void Common_QueueSoundPair65_C00706(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    if (load<int32_t>(self.addr + kState210) < 0)
        return;
    if (load<uint32_t>(self.addr + kBusy210) != 0u)
        return;
    sendPair210(self.addr, &Game_SoundCommand65_C04282);
    store<uint32_t>(self.addr + kBusy210, 1u);
}

// orig zettai 0x001288b8, mugen-1 0x001290c8, mugen-2 0x00128f10, eigou-1 0x00129228, eigou-2 0x001290c8; cluster C00707
// descriptive name: when sent (state >= 0 and the sent word set), sends command 0x66 for the manager's two streams and
// clears the sent word. Frame 0x10.
void Common_QueueSoundPair66_C00707(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    if (load<int32_t>(self.addr + kState210) < 0)
        return;
    if (load<uint32_t>(self.addr + kBusy210) == 0u)
        return;
    sendPair210(self.addr, &Game_SoundCommand66_C04283);
    store<uint32_t>(self.addr + kBusy210, 0u);
}
GA2_END_DISC_NS
