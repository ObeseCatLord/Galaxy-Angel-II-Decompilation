// Wave t191, sound command builders (IOP command buffer): C04225, C04247, C04269, C04276.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sx191(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    void say191(uint32_t format, uint64_t argument = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), argument, 0u, 0u, 0u, 0u, 0u, 0u);
    }
    // gives the command lock back; the caller's pc stays
    void unlock191()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        (void)C04409();
        ::ga2::g_env.ctx->pc = pc;
    }
    // complains when a command is already pending, else records `command` with no halfwords
    void begin191(uint32_t command)
    {
        if (load<int32_t>(kData_Word_SndCmd_t191) != -1)
        {
            say191(kData_Str_SndStartError_t191);
            say191(kData_Str_SndStartPrevious_t191, sx191(load<uint32_t>(kData_Word_SndCmd_t191)));
            say191(kData_Str_SndStartMustEnd_t191);
        }
        else
        {
            store<uint32_t>(kData_Word_SndCmd_t191, command);
            store<uint32_t>(kData_Word_SndCmdCount_t191, 0u);
        }
    }
    // true (after both diagnostics, the first is `format`) when the buffer is full
    bool full191(uint32_t format)
    {
        if (load<int16_t>(kData_Half_SndCmdFull_t191) != 1)
            return false;
        say191(format);
        say191(kData_Str_SndAddFull_t191);
        return true;
    }
    // one halfword: the data first, then the count
    void add191(uint32_t value)
    {
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t191);
        store<uint16_t>(kData_Buf_SndCmdData_t191 + (count << 1u), static_cast<uint16_t>(value));
        store<uint32_t>(kData_Word_SndCmdCount_t191, count + 1u);
    }
    // two halfwords, high then low; the count is stored between them
    void addPair191(uint32_t value)
    {
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t191);
        const uint32_t first = kData_Buf_SndCmdData_t191 + (count << 1u);
        const uint32_t second = kData_Buf_SndCmdData_t191 + ((count + 1u) << 1u);
        store<uint16_t>(first, static_cast<uint16_t>(value >> 16u));
        store<uint32_t>(kData_Word_SndCmdCount_t191, count + 2u);
        store<uint16_t>(second, static_cast<uint16_t>(value));
    }
}

// orig zettai 0x00208130, mugen-1 0x00221960, mugen-2 0x00209be0, eigou-1 0x0022e660, eigou-2 0x002229d0; cluster C04225
// Sound command 1, a stream start. `slot` 0x80 takes a free stream, 0x81 / 0x82 search the streams for one that is not
// marked 1 / not marked (they retry until there is one), any other value is the stream. The low half of `voice` must be
// below 0x30; its upper half goes to the voice's table pair for modes 0 and 1, which also take the two volumes from the
// data words instead of the arguments. v0 is the stream, or -1. Frame 0x60: the sixth argument at +0.
int64_t Game_SoundCommandStream_C04225(uint32_t sound, int64_t slot, uint32_t voice, uint32_t left, uint32_t right,
                                       uint32_t extra, uint64_t mode, uint32_t base, uint32_t bank)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x30, w114::kS4);
    w114::save(frame, 0x38, w114::kS5);
    w114::save(frame, 0x40, 22u);
    w114::save(frame, 0x48, 23u);
    w114::save(frame, 0x50, 30u);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x58, w114::kRa);
    store<uint32_t>(frame.addr(), extra);
    (void)C04410();

    int64_t stream = slot;
    if (slot == 0x80)
    {
        stream = static_cast<int64_t>(Common_SoundFindFreeStream_C04326());
    }
    else if (slot == 0x81 || slot == 0x82)
    {
        int64_t first = 0;
        for (;;)
        {
            const uint32_t last = load<uint32_t>(kData_Word_SndStreamCount_t191) - 1u;
            stream = Common_SoundFindFreeStreamRange_C04398(first, static_cast<int64_t>(sx191(last)));
            first = static_cast<int64_t>(sx191(static_cast<uint32_t>(stream) + 1u));
            if (stream != -1)
            {
                const uint8_t busy = load<uint8_t>(kData_Buf_SndStreamBusy_t191 + static_cast<uint32_t>(stream));
                if (slot == 0x81 ? busy == 1u : busy == 0u)
                    break;
            }
            if (first == static_cast<int64_t>(load<int32_t>(kData_Word_SndStreamCount_t191)))
                break;
            ::ga2::abi::spin();
        }
    }

    const auto refuse = [] {
        unlock191();
        return static_cast<int64_t>(-1);
    };
    if (stream < 0)
    {
        say191(kData_Str_SndNoStream_t191);
        say191(kData_Str_SndNoStream2_t191);
        return refuse();
    }
    if (!(stream < static_cast<int64_t>(load<int32_t>(kData_Word_SndStreamCount_t191))))
    {
        say191(kData_Str_SndStreamRange_t191);
        say191(kData_Str_SndStreamNumber_t191, static_cast<uint64_t>(stream));
        say191(kData_Str_SndStreamRange2_t191);
        return refuse();
    }

    const uint32_t s = static_cast<uint32_t>(stream);
    const uint32_t upper = voice & 0xffff0000u;
    uint32_t channel = voice & 0xffffu;
    store<uint16_t>(kData_Half_SndStreamCommand_t191 + (s << 1u), 0x8080u);
    store<uint8_t>(kData_Buf_SndStreamState_t191 + s, 2u);
    store<uint8_t>(kData_Buf_SndStreamFlag_t191 + s, 0u);
    if (!(channel < 0x30u))
        return refuse();

    if (mode < 2u)
    {
        store<uint8_t>(kData_Buf_SndVoiceState_t191 + channel, 3u);
        Common_SetPairTab250Word(channel, upper);
        Common_StorePairScaled(static_cast<int32_t>(channel), static_cast<int16_t>(left), static_cast<int16_t>(right));
        left = load<uint32_t>(kData_Half_SndVoiceVolumeA_t191);
        right = load<uint32_t>(kData_Half_SndVoiceVolumeB_t191);
    }
    const uint32_t bankWord = bank; // the ninth argument, at the entry sp
    const uint32_t high = s << 8u;
    store<uint8_t>(kData_Buf_SndStreamVoice_t191 + channel, static_cast<uint8_t>(s));
    channel += high;
    const uint32_t address = base + (bankWord << 8u);
    if (mode == 0x7eu)
        store<uint32_t>(kData_Word_SndStreamSlot_t191 + (s << 2u), 0u);

    begin191(1u);
    if (!full191(kData_Str_SndAddOver_t191))
        addPair191(sound);
    if (!full191(kData_Str_SndAddOver2_t191))
        add191(channel);
    if (!full191(kData_Str_SndAddOver2_t191))
        add191(left);
    if (!full191(kData_Str_SndAddOver2_t191))
        add191(right);
    const uint32_t sixth = load<uint32_t>(frame.addr());
    if (!full191(kData_Str_SndAddOver2_t191))
        add191(sixth);
    if (!full191(kData_Str_SndAddOver2_t191))
        add191(static_cast<uint32_t>(mode));
    if (!full191(kData_Str_SndAddOver2_t191))
        add191(address);
    (void)Game_SoundEndCommand_C04224();
    unlock191();
    return stream;
}

// orig zettai 0x0020bc48, mugen-1 0x00225478, mugen-2 0x0020d6f8, eigou-1 0x00232178, eigou-2 0x002264e8; cluster C04247
// Sound command 0x1e: `id` (C04387 makes one when the whole register is -1), then `first` and `second` as halfword pairs,
// `level` as one halfword and `last` as a pair. v0 is the id. Frame 0x40.
uint64_t Game_SoundCommand1E_C04247(uint64_t id, uint32_t first, uint32_t second, uint32_t level, uint32_t last)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x38, w114::kRa);
    (void)C04410();
    if (id == ~0ull)
        id = sx191(static_cast<uint32_t>(Common_C04387()));
    begin191(0x1eu);
    if (!full191(kData_Str_SndAddOver_t191))
        addPair191(static_cast<uint32_t>(id));
    if (!full191(kData_Str_SndAddOver_t191))
        addPair191(first);
    if (!full191(kData_Str_SndAddOver_t191))
        addPair191(second);
    if (!full191(kData_Str_SndAddOver2_t191))
        add191(level);
    if (!full191(kData_Str_SndAddOver_t191))
        addPair191(last);
    (void)Game_SoundEndCommand_C04224();
    unlock191();
    return id;
}

// orig zettai 0x0020e860, mugen-1 0x00228090, mugen-2 0x00210310, eigou-1 0x00234d90, eigou-2 0x00229100; cluster C04269
// For each of the 0x30 voices that `owner` (the whole register) owns and that has a state: stores the voice's table pair
// (C04349) and sends command 2 with the voice number and the two volume halfwords. v0 is 0. Frame 0x50.
int32_t Game_SoundCommandOwnedVoices_C04269(uint64_t owner)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x48, w114::kRa);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x38, 23u);
    w114::save(frame, 0x40, 30u);
    // this one stores the count before the data
    const auto add = [](uint32_t value) {
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t191);
        store<uint32_t>(kData_Word_SndCmdCount_t191, count + 1u);
        store<uint16_t>(kData_Buf_SndCmdData_t191 + (count << 1u), static_cast<uint16_t>(value));
    };
    for (uint32_t voice = 0u; voice < 0x30u; ++voice)
    {
        if (sx191(load<uint32_t>(kData_Word_SndVoiceOwner_t191 + 4u * voice)) != owner)
            continue;
        if (load<uint8_t>(kData_Buf_SndVoiceState_t191 + voice) == 0u)
            continue;
        (void)C04410();
        (void)Common_StoreScaledTablePair_C04349(static_cast<int32_t>(owner), static_cast<int32_t>(voice));
        begin191(2u);
        if (!full191(kData_Str_SndAddOver2_t191))
            add(voice);
        const bool fullA = load<int16_t>(kData_Half_SndCmdFull_t191) == 1;
        const uint32_t volumeA = load<uint16_t>(kData_Half_SndVoiceVolumeA_t191);
        if (fullA)
        {
            say191(kData_Str_SndAddOver2_t191);
            say191(kData_Str_SndAddFull_t191);
        }
        else
        {
            add(volumeA);
        }
        const bool fullB = load<int16_t>(kData_Half_SndCmdFull_t191) == 1;
        const uint32_t volumeB = load<uint16_t>(kData_Half_SndVoiceVolumeB_t191);
        if (fullB)
        {
            say191(kData_Str_SndAddOver2_t191);
            say191(kData_Str_SndAddFull_t191);
        }
        else
        {
            add(volumeB);
        }
        (void)Game_SoundEndCommand_C04224();
        unlock191();
    }
    return 0;
}

// orig zettai 0x0020f588, mugen-1 0x00228db8, mugen-2 0x00211038, eigou-1 0x00235ab8, eigou-2 0x00229e28; cluster C04276
// Sound mode change. Modes 0, 1, 6 and 7 need the ready word (+0x14) to be 1: they note the mode at +0x18 and send command
// 0x51 (1, mode); modes 0 and 1 then set the state (+0x10) to 4. Modes 2..4 only set the state. v0 is 0, or -1 when not
// ready or for another mode. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t Game_SoundSetMode_C04276(uint64_t mode)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t object = kData_Obj_SndMode_t191;
    if (mode < 2u || mode == 7u || mode == 6u)
    {
        if (load<uint32_t>(object + 0x14u) != 1u)
        {
            say191(kData_Str_SndModeBusy_t191);
            say191(kData_Str_SndModeNotReady_t191);
            return -1;
        }
        store<uint32_t>(object + 0x18u, static_cast<uint32_t>(mode));
        begin191(0x51u);
        if (!full191(kData_Str_SndAddOver2_t191))
            add191(1u);
        if (!full191(kData_Str_SndAddOver2_t191))
            add191(static_cast<uint32_t>(mode));
        (void)Game_SoundEndCommand_C04224();
        if (sx191(static_cast<uint32_t>(mode) - 6u) < 2u)
            return 0;
        store<uint32_t>(object + 0x10u, 4u);
        return 0;
    }
    if (!(sx191(static_cast<uint32_t>(mode) - 2u) < 3u))
    {
        say191(kData_Str_SndModeBusy_t191);
        say191(kData_Str_SndModeBad_t191, mode);
        return -1;
    }
    store<uint32_t>(object + 0x10u, static_cast<uint32_t>(mode));
    return 0;
}
GA2_END_DISC_NS
