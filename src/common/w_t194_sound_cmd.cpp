// Sound commands of the EE side (t194): each takes the sound lock (C04410), inlines SOUND_StartCommand and
// SOUND_AddData for its command number, ends the command (C04224) and releases the lock (C04409). Names give the command
// number (hex) that is queued.
#include "ga2gen.h"

#include "common/w_t194_sound.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using namespace w194snd;
namespace
{
    struct Saved194
    {
        uint64_t saved[5];
        static unsigned reg(unsigned i) { return i == 4u ? 31u : 16u + i; }
        static void set(unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r], v); }
        Saved194() { for (unsigned i = 0; i < 5u; ++i) saved[i] = w114::reg(reg(i)); }
        ~Saved194() { for (unsigned i = 0; i < 5u; ++i) set(reg(i), saved[i]); }
    };
    constexpr uint32_t kDLockReturn194[]{0x209ca8u, 0x2234d8u, 0x20b758u, 0x2301d8u, 0x224548u};
    constexpr uint32_t kDEndReturn194[]{0x209e88u, 0x2236b8u, 0x20b938u, 0x2303b8u, 0x224728u};
}


// orig zettai 0x2134b0, mugen-1 0x22cce0, mugen-2 0x214f60, eigou-1 0x2399e0, eigou-2 0x22dd50; cluster C04316
// Command 0x20 with one word (two halfwords). Returns C04409's result (tail jump).
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_SoundCommand20_C04316(uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        (void)C04410();
        start(0x20u);
        add32(value);
        (void)Game_SoundEndCommand_C04224();
    }
    return release();
}

// orig zettai 0x214cb0, mugen-1 0x22e4e0, mugen-2 0x216760, eigou-1 0x23b1e0, eigou-2 0x22f550; cluster C04354
// Command 0x31 with one word, which is also kept (and a byte flag set) whether or not the command starts.
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_SoundCommand31_C04354(uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        (void)C04410();
        const int32_t pending = ::ga2::load<int32_t>(kData_Word_SndCmd_t185);
        ::ga2::store<uint8_t>(kData_Byte_SndFlag7_t194, 1u);
        ::ga2::store<uint32_t>(kData_Word_SndParam7_t194, value);
        if (pending != -1)
        {
            (void)print(kData_Str_SndStartError_t185);
            (void)print(kData_Str_SndStartPrevious_t185, sx(::ga2::load<uint32_t>(kData_Word_SndCmd_t185)));
            (void)print(kData_Str_SndStartMustEnd_t185);
        }
        else
        {
            ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, 0x31u);
            ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
        }
        add32(value);
        (void)Game_SoundEndCommand_C04224();
    }
    return release();
}

// orig zettai 0x20bab0, mugen-1 0x2252e0, mugen-2 0x20d560, eigou-1 0x231fe0, eigou-2 0x226350; cluster C04246
// Command 0x1d: the next value of the 8 bit counter and a string (copied into the command data, padded with a zero byte
// to halfwords: count += (length + 2) / 2). Returns the counter value. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18,
// ra +0x20.
uint32_t Game_SoundCommand1D_C04246(::ga2::gptr<const char> name)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x20, w114::kRa);
    (void)C04410();
    const uint32_t serial = Common_IncrementCounter8();
    start(0x1du);
    add(static_cast<uint32_t>(static_cast<int16_t>(static_cast<uint16_t>(serial))));
    if (full())
    {
        (void)print(kData_Str_SndAddStringError_t194);
        (void)print(kData_Str_SndAddFull_t185);
    }
    else
    {
        const uint32_t to = kData_Buf_SndCmdData_t185 + (::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185) << 1u);
        (void)Libc_strcpy(::ga2::gptr<char>(to), name);
        const uint32_t length = Libc_strlen(name);
        const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
        const uint32_t padded = length + 2u;
        ::ga2::store<uint8_t>(to + length, 0u);
        const int32_t halves = static_cast<int32_t>(padded + (padded >> 31u)) >> 1;
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + static_cast<uint32_t>(halves));
    }
    (void)Game_SoundEndCommand_C04224();
    (void)release();
    return serial;
}

// orig zettai 0x209c40, mugen-1 0x223470, mugen-2 0x20b6f0, eigou-1 0x230170, eigou-2 0x2244e0; cluster C04236
// Command 0xd for one channel (signed, below 0x30, else -1 after three prints): stores the word in three per-channel
// tables and a flag byte (flag == 1: 1 and the sent flag becomes 0, else 0), then sends channel, flag, value.
// Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
int32_t Game_SoundCommandD_C04236(int64_t channel, int64_t flag, uint32_t value)
{
    {
        Saved194 saved;
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kS3);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x20, w114::kRa);
        if (!(channel < 0x30))
        {
            (void)print(kData_Str_SndVolError_t194);
            (void)print(kData_Str_SndVolChannel_t194, static_cast<uint64_t>(channel));
            (void)print(kData_Str_SndVolExit_t194);
            return -1;
        }
        Saved194::set(17, static_cast<uint64_t>(channel));
        Saved194::set(18, static_cast<uint64_t>(flag));
        Saved194::set(19, sx(value));
        Saved194::set(31, kDLockReturn194[GA2_DISC]);
        (void)C04410();
        Saved194::set(16, (kData_Word_SndCmd_t185+0x8000u)&0xffff0000u);
        const uint32_t index = static_cast<uint32_t>(channel);
        const uint32_t word = index << 2u;
        ::ga2::store<uint32_t>(kData_Tab_SndVolume_t194 + word, value);
        ::ga2::store<uint32_t>(kData_Tab_SndVolumeB_t194 + word, value);
        ::ga2::store<uint32_t>(kData_Tab_SndVolumeC_t194 + word, value);
        int64_t sent = flag;
        if (flag == 1)
        {
            ::ga2::store<uint8_t>(kData_Tab_SndVolumeFlag_t194 + index, 1u);
            sent = 0;
        }
        else
            ::ga2::store<uint8_t>(kData_Tab_SndVolumeFlag_t194 + index, 0u);
        Saved194::set(18, static_cast<uint64_t>(sent));
        start(0xdu);
        add(index);
        add32(static_cast<uint32_t>(sent));
        add32(value);
        Saved194::set(31, kDEndReturn194[GA2_DISC]);
        (void)Game_SoundEndCommand_C04224();
        Saved194::set(31, kDEndReturn194[GA2_DISC]+8u);
        (void)release();
    }
    return 0;
}


// orig zettai 0x20c4d0, mugen-1 0x225d00, mugen-2 0x20df80, eigou-1 0x232a00, eigou-2 0x226d70; cluster C04251
// Command 0x2b for one channel (signed, below the channel limit word; else two prints and the tail print, whose result
// is returned): channel, a halfword, a word. Returns C04409's result. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18,
// ra +0x20.
int64_t Game_SoundCommand2B_C04251(int64_t channel, uint32_t half, uint32_t value)
{
    bool refused = false;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kS3);
        w114::save(frame, 0x20, w114::kRa);
        if (!(channel < static_cast<int64_t>(::ga2::load<int32_t>(kData_Word_SndChannelLimit_t194))))
        {
            (void)print(kData_Str_SndPlayRange_t194);
            (void)print(kData_Str_SndChannelRange_t194, static_cast<uint64_t>(channel),
                        sx(::ga2::load<uint32_t>(kData_Word_SndChannelLimit_t194) - 1u));
            refused = true;
        }
        else
        {
            (void)C04410();
            start(0x2bu);
            add(static_cast<uint32_t>(channel));
            add(half);
            add32(value);
            (void)Game_SoundEndCommand_C04224();
        }
    }
    if (refused)
        return print(kData_Str_SndRangeExit_t194);
    return release();
}
GA2_END_DISC_NS
