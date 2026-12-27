// The sound command senders of the EE side (t193), a family with the t185 ones (w_t185_sound_cmd.cpp): under the sound
// lock (C04410 / C04409) they start a numbered command (SOUND_StartCommand, inlined), append halfword values to it
// (SOUND_AddData / AddData32 / AddString, inlined) and finish it with C04224. Names are descriptive: owner and symbols
// are unknown.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    uint64_t sx193(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void print193(uint32_t format, uint64_t arg1 = 0u, uint64_t arg2 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), arg1, arg2, 0u, 0u, 0u, 0u, 0u);
    }

    // jal / j C04409: it leaves ctx->pc at its return address; keep the caller's own.
    int32_t release193()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        const int32_t result = C04409();
        ::ga2::g_env.ctx->pc = pc;
        return result;
    }

    // What follows the load of the pending command: it must be -1; otherwise three diagnostics and the data goes to the
    // command that is already pending.
    void start193(uint32_t pending, uint32_t command)
    {
        if (pending != 0xffffffffu)
        {
            print193(kData_Str_SndStartError_t185);
            print193(kData_Str_SndStartPrevious_t185, sx193(::ga2::load<uint32_t>(kData_Word_SndCmd_t185)));
            print193(kData_Str_SndStartMustEnd_t185);
        }
        else
        {
            ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, command);
            ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
        }
    }

    bool full193() { return ::ga2::load<int16_t>(kData_Half_SndCmdFull_t185) == 1; }

    void add16_193(uint32_t value)
    {
        if (full193())
        {
            print193(kData_Str_SndAddError_t185);
            print193(kData_Str_SndAddFull_t185);
            return;
        }
        const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1u), static_cast<uint16_t>(value));
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 1u);
    }

    // high half first
    void add32_193(uint32_t value)
    {
        if (full193())
        {
            print193(kData_Str_Snd2e6b68_t193);
            print193(kData_Str_SndAddFull_t185);
            return;
        }
        const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1u), static_cast<uint16_t>(value >> 16u));
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 2u);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + ((count + 1u) << 1u), static_cast<uint16_t>(value));
    }

    // The body of the setters without arguments checks: lock, start, at most one halfword, end.
    void simple193(uint32_t command)
    {
        (void)C04410();
        start193(::ga2::load<uint32_t>(kData_Word_SndCmd_t185), command);
    }
}

// orig zettai 0x209648, mugen-1 0x222e78, mugen-2 0x20b0f8, eigou-1 0x22fb78, eigou-2 0x223ee8; cluster C04233
// Command 0xf with a sound id below 0x30 (whole register, unsigned): clears the id's three words and its byte, then sends
// the id. Returns 0, or -1 with diagnostics for a bad id. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t C04233(uint64_t id)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    if (!(id < 0x30u))
    {
        print193(kData_Str_Snd2e6d60_t193);
        print193(kData_Str_Snd2e6d80_t193, id);
        print193(kData_Str_Snd2e6da0_t193);
        return -1;
    }
    (void)C04410();
    const uint32_t index = static_cast<uint32_t>(id);
    const uint32_t pending = ::ga2::load<uint32_t>(kData_Word_SndCmd_t185);
    ::ga2::store<uint32_t>(kData_Arr_SndSize_t193 + (index << 2u), 0u);
    ::ga2::store<uint32_t>(kData_Arr_SndState_t193 + (index << 2u), 0u);
    ::ga2::store<uint32_t>(kData_Arr_SndCapacity_t193 + (index << 2u), 0u);
    ::ga2::store<uint8_t>(kData_Arr_SndFlag_t193 + index, 0u);
    start193(pending, 0xfu);
    add16_193(index);
    (void)Game_SoundEndCommand_C04224();
    (void)release193();
    return 0;
}

// orig zettai 0x2097b8, mugen-1 0x222fe8, mugen-2 0x20b268, eigou-1 0x22fce8, eigou-2 0x224058; cluster C04234
// Command 0x10 with a count below 0x30 (whole register, unsigned), which also becomes the bound of the sound ids.
// Returns 0, or -1 with diagnostics. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t C04234(uint64_t count)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kRa);
    if (!(count < 0x30u))
    {
        print193(kData_Str_Snd2e6db8_t193);
        print193(kData_Str_Snd2e6dd8_t193, count);
        return -1;
    }
    (void)C04410();
    const uint32_t pending = ::ga2::load<uint32_t>(kData_Word_SndCmd_t185);
    ::ga2::store<uint32_t>(kData_Word_SndLimit_t193, static_cast<uint32_t>(count));
    start193(pending, 0x10u);
    add16_193(static_cast<uint32_t>(count));
    (void)Game_SoundEndCommand_C04224();
    (void)release193();
    return 0;
}

// orig zettai 0x20a0d8, mugen-1 0x223908, mugen-2 0x20bb88, eigou-1 0x230608, eigou-2 0x224978; cluster C04238
// Command 0x52: sets the size of a sound id (below the signed bound; a size of 1..0x3ff is refused as too small, 0 and
// 0x400 up pass; the id's state word non-zero; the size is rounded up to 64, with a warning when it was not a multiple;
// the rounded size not above the id's capacity word, unsigned).
// Sends id and the size as two halves. Returns 0, -1 or -2 with diagnostics. Frame 0x30: s0..s4 +0..+0x20, ra +0x28.
int32_t C04238(int64_t id, uint64_t size)
{
    ::ga2::GuestFrame frame(0x30u);
    const int32_t limit = ::ga2::load<int32_t>(kData_Word_SndLimit_t193);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x28, w114::kRa);
    if (!(id < limit))
    {
        print193(kData_Str_Snd2e6f08_t193);
        print193(kData_Str_Snd2e6bf8_t193, static_cast<uint64_t>(id));
        print193(kData_Str_Snd2e6c18_t193);
        return -1;
    }
    const uint32_t scaled = static_cast<uint32_t>(id) << 2u;
    if (sx193(static_cast<uint32_t>(size) - 1u) < 0x3ffu)
    {
        print193(kData_Str_Snd2e6f30_t193);
        print193(kData_Str_Snd2e6f58_t193, size);
        print193(kData_Str_Snd2e6f70_t193);
        return -2;
    }
    if (::ga2::load<uint32_t>(kData_Arr_SndState_t193 + scaled) == 0u)
    {
        print193(kData_Str_Snd2e6f30_t193);
        print193(kData_Str_Snd2e6f98_t193, static_cast<uint64_t>(id));
        return -1;
    }
    const uint32_t rounded = (static_cast<uint32_t>(size) + 0x3fu) & 0xffffffc0u;
    if (size != sx193(rounded))
    {
        print193(kData_Str_Snd2e6fd8_t193);
        print193(kData_Str_Snd2e7000_t193, size);
        print193(kData_Str_Snd2e7028_t193, sx193(rounded));
    }
    const uint32_t capacity = kData_Arr_SndCapacity_t193 + scaled;
    if (sx193(::ga2::load<uint32_t>(capacity)) < sx193(rounded))
    {
        print193(kData_Str_Snd2e6f30_t193);
        const uint64_t have = sx193(::ga2::load<uint32_t>(capacity));
        print193(kData_Str_Snd2e7040_t193, size, have);
        return -1;
    }
    auto *ctx=::ga2::g_env.ctx;
    auto setReg=[&](unsigned reg,uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg],value); };
    setReg(16,size);
    setReg(17,capacity);
    setReg(18,sx193(scaled));
    setReg(19,sx193(rounded));
    setReg(20,static_cast<uint64_t>(id));
    setReg(31,kAddr_C04238+0x160u);
    (void)C04410();
    ::ga2::store<uint32_t>(kData_Arr_SndSize_t193 + scaled, rounded);
    start193(::ga2::load<uint32_t>(kData_Word_SndCmd_t185), 0x52u);
    add16_193(static_cast<uint32_t>(id));
    add32_193(rounded);
    // s0 holds the upper half of the command address while ending
    // and unlocking. Both nested calls spill this value.
    setReg(16,(kData_Word_SndCmd_t185+0x8000u)&0xffff0000u);
    setReg(31,kAddr_C04238+0x290u);
    (void)Game_SoundEndCommand_C04224();
    setReg(31,kAddr_C04238+0x298u);
    (void)release193();
    for(unsigned i=0;i<5u;++i)
        setReg(16u+i,::ga2::load<uint64_t>(frame.addr()+8u*i));
    setReg(31,::ga2::load<uint64_t>(frame.addr()+0x28u));
    return 0;
}

// orig zettai 0x20b070, mugen-1 0x2248a0, mugen-2 0x20cb20, eigou-1 0x2315a0, eigou-2 0x225910; cluster C04242
// Command 0x13 on one of two slots (0 or 1, unsigned) with an entry number below 10 (signed) and four more halfwords.
// The slot takes the first of the two bank words, or the second when the other slot is in use and holds the first; the
// entry's table word and the entry number are recorded for the slot. Returns 0, or -1 with diagnostics.
// Frame 0x40: s0..s6 +0..+0x30, ra +0x38.
int32_t C04242(uint64_t slot, int64_t entry, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x38, w114::kRa);
    if (!(slot < 2u))
    {
        print193(kData_Str_Snd2e7090_t193);
        print193(kData_Str_Snd2e70a8_t193, slot);
        return -1;
    }
    if (!(entry < 10))
    {
        print193(kData_Str_Snd2e7090_t193);
        print193(kData_Str_Snd2e70c8_t193, static_cast<uint64_t>(entry));
        return -1;
    }
    (void)C04410();
    const uint32_t mine = static_cast<uint32_t>(slot) << 2u;
    const uint32_t other = (1u - static_cast<uint32_t>(slot)) << 2u;
    if (::ga2::load<uint32_t>(kData_Arr_SndSlotEntry_t193 + other) == 0u)
    {
        const uint32_t bank = ::ga2::load<uint32_t>(kData_Word_SndBankA_t193);
        ::ga2::store<uint32_t>(kData_Arr_SndSlotBank_t193 + mine, bank);
    }
    else
    {
        uint32_t bank = ::ga2::load<uint32_t>(kData_Word_SndBankA_t193);
        if (::ga2::load<uint32_t>(kData_Arr_SndSlotBank_t193 + other) == bank)
            bank = ::ga2::load<uint32_t>(kData_Word_SndBankB_t193);
        ::ga2::store<uint32_t>(kData_Arr_SndSlotBank_t193 + mine, bank);
    }
    const uint32_t value = ::ga2::load<uint32_t>(kData_Tbl_SndEntry_t193 + (static_cast<uint32_t>(entry) << 2u));
    const uint32_t pending = ::ga2::load<uint32_t>(kData_Word_SndCmd_t185);
    ::ga2::store<uint32_t>(kData_Arr_SndSlotValue_t193 + mine, value);
    ::ga2::store<uint32_t>(kData_Arr_SndSlotEntry_t193 + mine, static_cast<uint32_t>(entry));
    start193(pending, 0x13u);
    add16_193(static_cast<uint32_t>(slot));
    add16_193(static_cast<uint32_t>(entry));
    add16_193(static_cast<uint32_t>(arg2));
    add16_193(static_cast<uint32_t>(arg3));
    add16_193(static_cast<uint32_t>(arg4));
    add16_193(static_cast<uint32_t>(arg5));
    (void)Game_SoundEndCommand_C04224();
    (void)release193();
    return 0;
}

// orig zettai 0x20c160, mugen-1 0x225990, mugen-2 0x20dc10, eigou-1 0x232690, eigou-2 0x226a00; cluster C04249
// Command 0x22 with a 32-bit value and a string (copied into the command with its terminator, rounded up to halfwords).
// Returns C04409's -1 (tail jump). Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t C04249(uint32_t value, gptr<const char> text)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kRa);
        simple193(0x22u);
        if (full193())
        {
            print193(kData_Str_Snd2e6b68_t193);
            print193(kData_Str_SndAddFull_t185);
        }
        else
        {
            const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
            ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1u), static_cast<uint16_t>(value >> 16u));
            ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + ((count + 1u) << 1u), static_cast<uint16_t>(value));
            ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 2u);
        }
        if (full193())
        {
            print193(kData_Str_Snd2e6b88_t193);
            print193(kData_Str_SndAddFull_t185);
        }
        else
        {
            const uint32_t to = kData_Buf_SndCmdData_t185 + (::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185) << 1u);
            (void)Libc_strcpy(gptr<char>(to), text);
            const uint32_t length = Libc_strlen(text);
            const uint32_t withEnd = length + 2u;
            const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
            ::ga2::store<uint8_t>(to + length, 0u);
            const int32_t halves = static_cast<int32_t>(withEnd + (withEnd >> 31u)) >> 1;
            ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + static_cast<uint32_t>(halves));
        }
        (void)Game_SoundEndCommand_C04224();
    }
    return release193();
}

// orig zettai 0x20cec8, mugen-1 0x2266f8, mugen-2 0x20e978, eigou-1 0x2333f8, eigou-2 0x227768; cluster C04255
// Command 0x74 with a sound id below the signed bound and a non-zero 32-bit value (both tests on the whole registers).
// Returns 0, or -1 with diagnostics. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t C04255(int64_t id, uint64_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    if (!(id < ::ga2::load<int32_t>(kData_Word_SndLimit_t193)))
    {
        print193(kData_Str_Snd2e7540_t193);
        const uint32_t limit = ::ga2::load<uint32_t>(kData_Word_SndLimit_t193);
        print193(kData_Str_Snd2e7478_t193, static_cast<uint64_t>(id), sx193(limit - 1u));
        print193(kData_Str_Snd2e7228_t193);
        return -1;
    }
    if (value == 0u)
    {
        print193(kData_Str_Snd2e7570_t193);
        print193(kData_Str_Snd2e74d0_t193);
        print193(kData_Str_Snd2e7500_t193);
        print193(kData_Str_Snd2e7528_t193);
        return -1;
    }
    simple193(0x74u);
    add16_193(static_cast<uint32_t>(id));
    add32_193(static_cast<uint32_t>(value));
    (void)Game_SoundEndCommand_C04224();
    (void)release193();
    return 0;
}

// orig zettai 0x20de98, mugen-1 0x2276c8, mugen-2 0x20f948, eigou-1 0x2343c8, eigou-2 0x228738; cluster C04264
// Command 0x43 with a sound id (0 to below the signed bound), a 32-bit value and a mode below 2 (whole register,
// unsigned). Returns 0; -1 for a bad id, -2 for a bad mode, without diagnostics. Frame 0x30: s0..s3 +0..+0x18, ra +0x20.
int32_t C04264(int64_t id, uint64_t value, uint64_t mode)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x20, w114::kRa);
    if (id < 0 || !(id < ::ga2::load<int32_t>(kData_Word_SndLimit_t193)))
        return -1;
    if (!(mode < 2u))
        return -2;
    simple193(0x43u);
    add16_193(static_cast<uint32_t>(id));
    add32_193(static_cast<uint32_t>(value));
    add16_193(static_cast<uint32_t>(mode));
    (void)Game_SoundEndCommand_C04224();
    (void)release193();
    return 0;
}

// orig zettai 0x212be0, mugen-1 0x22c410, mugen-2 0x214690, eigou-1 0x239110, eigou-2 0x22d480; cluster C04305
// Command 0x19 with one halfword. Returns C04409's -1 (tail jump). Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t C04305(uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        simple193(0x19u);
        add16_193(value);
        (void)Game_SoundEndCommand_C04224();
    }
    return release193();
}

// orig zettai 0x2135b0, mugen-1 0x22cde0, mugen-2 0x215060, eigou-1 0x239ae0, eigou-2 0x22de50; cluster C04317
// Command 0x2a with one halfword. Returns C04409's -1 (tail jump). Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t C04317(uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        simple193(0x2au);
        add16_193(value);
        (void)Game_SoundEndCommand_C04224();
    }
    return release193();
}

// orig zettai 0x2138f8, mugen-1 0x22d128, mugen-2 0x2153a8, eigou-1 0x239e28, eigou-2 0x22e198; cluster C04324
// Command 0x2f with a sound id below the signed bound (whole register). Returns 0, or -1. Frame 0x20: s0 +0, s1 +8,
// ra +0x10.
int32_t C04324(int64_t id)
{
    const int32_t limit = ::ga2::load<int32_t>(kData_Word_SndLimit_t193);
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kRa);
    if (!(id < limit))
        return -1;
    simple193(0x2fu);
    add16_193(static_cast<uint32_t>(id));
    (void)Game_SoundEndCommand_C04224();
    (void)release193();
    return 0;
}

// orig zettai 0x2140c0, mugen-1 0x22d8f0, mugen-2 0x215b70, eigou-1 0x23a5f0, eigou-2 0x22e960; cluster C04336
// Command 0x3a without data. Returns C04409's -1 (tail jump). Frame 0x10: s0 +0, ra +8.
int32_t C04336()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kRa);
        simple193(0x3au);
        (void)Game_SoundEndCommand_C04224();
    }
    return release193();
}

// orig zettai 0x214148, mugen-1 0x22d978, mugen-2 0x215bf8, eigou-1 0x23a678, eigou-2 0x22e9e8; cluster C04337
// Command 0x3b without data. Returns C04409's -1 (tail jump). Frame 0x10: s0 +0, ra +8.
int32_t C04337()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kRa);
        simple193(0x3bu);
        (void)Game_SoundEndCommand_C04224();
    }
    return release193();
}
GA2_END_DISC_NS
