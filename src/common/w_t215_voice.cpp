// t215: playing a sound of the manager's bank on the first free stream. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The four stream records of 0x48 bytes start at +kRecords: flags +0, sound number +4, play counter +8, fade +0xC,
    // volume +0x10, pan class +0x14, left/right +0x18/+0x1C, start word +0x20, stream object +0x24 (its id +0x2C),
    // start time +0x40.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kRecords = 0xd0u;
#else
    constexpr uint32_t kRecords = 0xa8u;
#endif
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kPanTable = 0x002bae40u, kOutputMode = 0x002b68e4u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kPanTable = 0x002d7340u, kOutputMode = 0x002d2de4u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kPanTable = 0x002bc940u, kOutputMode = 0x002b83e4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kPanTable = 0x002e53c0u, kOutputMode = 0x002e0e64u;
#else
    constexpr uint32_t kPanTable = 0x002d83c0u, kOutputMode = 0x002d3e64u;
#endif
}

// orig zettai 0x001262e8, mugen-1 0x001264b8, mugen-2 0x00126368, eigou-1 0x00126590, eigou-2 0x001264b8; cluster C00652
// Only for a bank of kind 2 (manager +8): plays sound `number` (refused below 0 or at or above the bank's count) on
// the first stream whose voice is idle, else on the last stream that is marked (flag bits 0 and 1) with a fade below
// 1.125, which is stopped first. Left and right volume come from `volume` and the table entry `pan` (output mode 1:
// the entries' signed squares; mode 2: the ratio of the squares with the signs; else the entries). `pause` picks
// Scream command 0x18, else 0x19, for the stream's id (eigou-1: a global word at +0xA8 picks, which `pause` sets after
// a changed set of group parameters is sent). Returns the record's counter word (+8), or 0. Frame 0x60: the two
// scaled values +0, s0..s7 +0x10, ra +0x50.
uint32_t Common_PlaySoundOnFreeStream_C00652(gptr<void> self, int64_t number, int32_t volume, int32_t pan,
                                             uint64_t pause)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x38u, w114::kS5);
    w114::save(frame, 0x40u, 22u);
    w114::save(frame, 0x48u, 23u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x50u, w114::kRa);
    const uint32_t sp = frame.addr(), mgr = self.addr;
    const gptr<void> bank(mgr + 8u);
    if (Common_GetWord9C(bank) != 2u)
        return 0u;
    const int32_t count = static_cast<int32_t>(Common_GetStateWord8_C04452(bank));
    if (number < 0 || !(number < static_cast<int64_t>(count)))
        return 0u;
    const auto record = [mgr](uint32_t i) { return mgr + kRecords + 0x48u * i; };
    int32_t chosen = -1;
    for (uint32_t i = 0u; i < 4u; ++i)
    {
        if (Common_LookupMaskedByte48(static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(record(i) + 0x2cu)))) == 0)
        {
            chosen = static_cast<int32_t>(i);
            break;
        }
    }
    if (chosen < 0)
    {
        const float limit = 1.125f;
        for (uint32_t i = 0u; i < 4u; ++i)
        {
            const uint32_t flags = load<uint32_t>(record(i));
            if ((flags & 1u) != 0u && (flags & 2u) != 0u && load<float>(record(i) + 0xcu) < limit)
                chosen = static_cast<int32_t>(i);
        }
        if (chosen < 0)
            return 0u;
        const uint32_t stopped = record(static_cast<uint32_t>(chosen));
        (void)Game_SoundStopVoice_C04230(
            static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(stopped + 0x24u))));
        store<uint32_t>(stopped, 0u);
    }
    const uint32_t r = record(static_cast<uint32_t>(chosen));
    const uint32_t counter = load<uint32_t>(r + 8u);
    store<uint32_t>(r + 4u, static_cast<uint32_t>(number));
    const uint32_t plays = counter >> 8u;
    const uint32_t next = (plays ^ 0x00ffffffu) != 0u ? plays + 1u : 1u;
    store<uint32_t>(r + 8u, (next << 8u) | (counter & 0xffu));
    const uint32_t entry = kPanTable + (static_cast<uint32_t>(pan) << 3u);
    store<uint32_t>(r + 0x14u, static_cast<uint32_t>(pan));
    store<uint32_t>(r + 0x10u, static_cast<uint32_t>(volume));
    float first = load<float>(entry);
    const uint32_t mode = load<uint32_t>(kOutputMode);
    float second = load<float>(entry + 4u);
    if (mode == 1u)
    {
        first = first < 0.0f ? (-first) * first : first * first;
        second = second < 0.0f ? (-second) * second : second * second;
    }
    else if (mode == 2u)
    {
        const float firstSign = first < 0.0f ? -1.0f : 1.0f;
        const float secondSign = second < 0.0f ? -1.0f : 1.0f;
        first = first * first;
        second = second * second;
        if (second < first)
        {
            second = ::ga2::fdivS(second, first);
            first = 1.0f * firstSign;
        }
        else
        {
            first = ::ga2::fdivS(first, second) * firstSign;
            second = 1.0f;
        }
        second = second * secondSign;
    }
    const float scale = static_cast<float>(volume);
    second = scale * second;
    first = scale * first;
    store<int32_t>(r + 0x18u, ::ga2::cvtWS(first));
    store<int32_t>(r + 0x1cu, ::ga2::cvtWS(second));
#if GA2_DISC_IS(EIGOU_1)
    if (pause != 0u)
    {
        const int32_t level = static_cast<int32_t>(load<uint32_t>(mgr + 0xb4u) * 0x7fffu) / 100;
        const uint32_t third = load<uint32_t>(mgr + 0xb8u);
        const uint32_t group = load<uint32_t>(mgr + 0xb0u);
        const uint32_t fourth = load<uint32_t>(mgr + 0xbcu);
        store<uint32_t>(mgr + 0xa8u, 1u);
        if (group != load<uint32_t>(mgr + 0xc0u) || static_cast<uint32_t>(level) != load<uint32_t>(mgr + 0xc4u) ||
            third != load<uint32_t>(mgr + 0xc8u) || fourth != load<uint32_t>(mgr + 0xccu))
        {
            store<uint32_t>(mgr + 0xc0u, group);
            store<uint32_t>(mgr + 0xc4u, static_cast<uint32_t>(level));
            store<uint32_t>(mgr + 0xc8u, third);
            store<uint32_t>(mgr + 0xccu, fourth);
            const uint64_t wide = static_cast<uint64_t>(static_cast<int64_t>(level));
            (void)C04242(0u, static_cast<int64_t>(static_cast<int32_t>(group)), wide, wide,
                         static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(third))),
                         static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(fourth))));
        }
        (void)Game_SoundFlushIOPCommand_C04241(0u);
    }
    if (load<uint32_t>(mgr + 0xa8u) != 0u)
    {
        store<uint32_t>(mgr + 0xa8u, 0u);
        (void)Game_SoundCommand18_C04306(load<uint32_t>(r + 0x2cu));
    }
    else
        (void)C04305(load<uint32_t>(r + 0x2cu));
#else
    if (pause != 0u)
        (void)Game_SoundCommand18_C04306(load<uint32_t>(r + 0x2cu));
    else
        (void)C04305(load<uint32_t>(r + 0x2cu));
#endif
    (void)Common_GetScaledPair(gptr<void>(r), static_cast<int32_t>(load<uint32_t>(mgr)), gptr<int32_t>(sp),
                               gptr<int32_t>(sp + 4u));
    int32_t left = load<int32_t>(sp);
    int32_t right = load<int32_t>(sp + 4u);
    if (left < 0)
        left += 0x7fff;
    if (right < 0)
        right += 0x7fff;
    const int32_t played =
        AxlMsAudioPlayFSB(gptr<void>(r + 0x24u), bank, number, static_cast<uint32_t>(left),
                          static_cast<uint32_t>(right), 0x20000u, 0u);
    if (played == 0)
        return 0u;
    store<uint32_t>(r + 0x20u, Common_GetGlobalWord_2cdc60());
    store<uint64_t>(r + 0x40u, Axl_GetState64());
    store<uint32_t>(r, 1u);
    return load<uint32_t>(r + 8u);
}
GA2_END_DISC_NS
