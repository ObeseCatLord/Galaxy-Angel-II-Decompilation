// t215: sound: the multistream system's initialisation (AxlMsInit, the name in its own assertion), a stream command
// with its optional parameter command, and the start of a background music entry (zettai only).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/assert_trap.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx215n(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The object's stereo stream and the block of fields that follows it (kObj), and the entry table (kEntries).
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kObj = 0x7810u, kEntries = 0x3c0cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kObj = 0x8350u, kEntries = 0x41acu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kObj = 0xd850u, kEntries = 0x6c2cu;
#else
    constexpr uint32_t kObj = 0xab50u, kEntries = 0x55acu;
#endif

    // The body of C06698 (zettai) and C00686 (the other discs): the same code with other offsets; eigou-1 also sends
    // C04305 for the first voice after the volumes.
    uint64_t startBgmEntry215(gptr<void> self, int32_t index, uint32_t left, uint32_t right, uint64_t once, float fade)
    {
        ::ga2::GuestFrame frame(0x60u);
        w114::save(frame, 0x20u, w114::kS0);
        w114::save(frame, 0x28u, w114::kS1);
        w114::save(frame, 0x30u, w114::kS2);
        w114::save(frame, 0x40u, w114::kS4);
        w114::save(frame, 0x48u, w114::kS5);
        store<uint32_t>(frame.addr() + 0x58u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
        w114::save(frame, 0x38u, w114::kS3);
        w114::save(frame, 0x50u, w114::kRa);
        const uint32_t sp = frame.addr(), s = self.addr;
        (void)Game_CloseBgmStream_C00694(self);
        if (0.0f < fade)
        {
            store<uint32_t>(s + kObj + 0x48u, left);
            store<uint32_t>(s + kObj + 0x4cu, right);
            store<float>(s + kObj + 0x6cu, 0.0f);
            store<float>(s + kObj + 0x70u, fade);
            store<uint32_t>(s + kObj + 0x68u, 2u);
            store<uint32_t>(s + kObj + 0x40u, 0u);
            store<uint32_t>(s + kObj + 0x38u, 0u);
            store<uint32_t>(s + kObj + 0x44u, 0u);
            store<uint32_t>(s + kObj + 0x3cu, 0u);
        }
        else
        {
            store<uint32_t>(s + kObj + 0x38u, left);
            store<uint32_t>(s + kObj + 0x3cu, right);
            store<float>(s + kObj + 0x6cu, 0.0f);
            store<uint32_t>(s + kObj + 0x48u, left);
            store<uint32_t>(s + kObj + 0x40u, left);
            store<uint32_t>(s + kObj + 0x4cu, right);
            store<uint32_t>(s + kObj + 0x44u, right);
            store<float>(s + kObj + 0x70u, 0.0f);
            store<uint32_t>(s + kObj + 0x68u, 0u);
        }
        const uint32_t offset = static_cast<uint32_t>(index) * 0xa0u;
        (void)Game_PlayStereoStream_C04430(gptr<void>(s + kObj), gptr<void>(s + offset + 0xcu),
                                           load<uint32_t>(s + kObj + 0x38u), load<uint32_t>(s + kObj + 0x3cu), 0x10000u, once);
        const uint32_t firstId = load<uint32_t>(s + kObj + 0x8u);
        const uint32_t whole = load<uint32_t>(s);
        const uint32_t secondId = load<uint32_t>(s + kObj + 0x20u);
        const int32_t leftNow = load<int32_t>(s + kObj + 0x38u);
        const int32_t rightNow = load<int32_t>(s + kObj + 0x3cu);
        if (whole != 0u)
        {
            (void)Game_SoundSetVoicePair_C04228(firstId, static_cast<int16_t>(leftNow), 0);
            (void)Game_SoundSetVoicePair_C04228(secondId, 0, static_cast<int16_t>(rightNow));
        }
        else
        {
            (void)Game_SoundSetVoicePair_C04228(firstId, static_cast<int16_t>(leftNow / 2), 0);
            (void)Game_SoundSetVoicePair_C04228(secondId, static_cast<int16_t>(rightNow / 2), 0);
        }
#if GA2_DISC_IS(EIGOU_1)
        (void)C04305(load<uint32_t>(s + kObj + 0x8u));
#endif
        const uint32_t entry = s + offset + kEntries;
        if (Common_GetWord9C(gptr<void>(entry)) == 2u)
        {
            const int32_t file = Game_SoundOpenLogicalFile_C04421(gptr<uint32_t>(entry));
            const uint32_t fileId = AxlMsFileGetFileId(static_cast<uint32_t>(file));
            store<uint32_t>(s + kObj - 0x4u, static_cast<uint32_t>(file));
            (void)Game_SoundCommand29_C04250(fileId, load<uint32_t>(entry + 0x8cu), load<uint32_t>(entry + 0x90u));
            (void)C04264(static_cast<int64_t>(sx215n(load<uint32_t>(s + kObj))), sx215n(fileId), 1u);
            (void)Sound_GetMIHInfo_C04253(gptr<void>(load<uint32_t>(entry + 0x94u)), gptr<void>(sp), 0u);
            (void)C04255(static_cast<int64_t>(sx215n(load<uint32_t>(s + kObj))), sx215n(load<uint32_t>(sp + 0x1cu)));
        }
        store<uint32_t>(s + kObj + 0x30u, static_cast<uint32_t>(index));
        store<uint32_t>(s + kObj + 0x54u, 0xffffffffu);
        store<uint32_t>(s + kObj + 0x34u, 0u);
        store<uint32_t>(s + kObj + 0x50u, Common_GetGlobalWord_2cdc60());
        const uint64_t now = Axl_GetState64();
        store<uint32_t>(s + kObj + 0x80u, 0u);
        store<uint64_t>(s + kObj + 0x78u, now);
        return now;
    }
}

// orig zettai 0x00217ae8, mugen-1 0x00231318, mugen-2 0x00219598, eigou-1 0x0023e018, eigou-2 0x00232388; cluster C04413
// name from its assertion: AxlMsInit. Starts the IOP sound system (mode 1 or 2 selects the output), the sound thread
// and the stream system block: `entries` gets `count` (signed, whole register) voice records of 0xB8 bytes, the block
// keeps the arguments, one stream slot is opened at +0x1b4 with `value`. `master` (signed, whole register) below 25
// gives the first core `master` voices, otherwise all 24 and the second core the rest. The ninth argument is on the
// stack. Returns the last flush's result. Frame 0x50: s0..s7 +0, fp +0x40, ra +0x48.
int32_t AxlMsInit(int64_t count, gptr<void> entries, uint32_t value, uint32_t word10, int64_t master, uint32_t word20,
                  uint32_t word1c, uint32_t priority, int32_t mode)
{
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0u; i < 8u; ++i)
        w114::save(frame, 8u * i, 16u + i);
    w114::save(frame, 0x40u, 30u);
    w114::save(frame, 0x48u, w114::kRa);
    if (Game_SoundInitCommands_C04223() < 0)
        trap::assertionFailed({kData_Str_MsInitFormat_t215, kData_Str_MsInitFile_t215, 0x11cu,
                                         kData_Str_MsInitFunction_t215, kData_Str_MsInitExpression_t215},
                                        kAddr_AxlMsInit + 0x80u);
    (void)Common_ResetSoundState_C04312();
    if (mode == 1)
        (void)C04317(1u);
    else if (mode == 2)
        (void)C04317(2u);
    (void)Game_SoundCommandC_C04232(0u, static_cast<uint32_t>(count), 0u);
    (void)C04317(5u);
    uint32_t first, second;
    if (master < 25)
    {
        first = (1u << (static_cast<uint32_t>(master) & 31u)) - 1u;
        second = 0u;
    }
    else
    {
        first = 0x00ffffffu;
        second = (1u << (static_cast<uint32_t>(master - 24) & 31u)) - 1u;
    }
    (void)Game_SoundCommand72_C04300(first, second);
    (void)C04234(static_cast<uint64_t>(count));
    if (Game_StartSoundThread_C04274(priority, kData_Buf_SoundThreadStack_t215, 0x8000u) == 0)
    {
        (void)Game_SoundSetMode_C04276(1u);
        (void)Game_SoundSetMode_C04276(4u);
    }
    (void)Game_SoundFlushIOPCommand_C04241(0u);
    const uint32_t system = kData_Obj_MsSystem_t215;
    store<uint32_t>(system + 0x10u, word10);
    store<uint32_t>(system + 0x14u, static_cast<uint32_t>(master));
    store<uint32_t>(system + 0x1cu, word1c);
    store<uint32_t>(system + 0x20u, word20);
    store<uint32_t>(system + 0x1d0u, 0xffffffffu);
    store<uint32_t>(system + 0x1b0u, 0u);
    store<uint64_t>(system, 0u);
    store<uint64_t>(system + 8u, 0u);
    store<uint32_t>(system + 0x18u, word20);
    store<uint32_t>(system + 0x1a8u, entries.addr);
    store<uint32_t>(system + 0x1acu, static_cast<uint32_t>(count));
    store<uint32_t>(system + 0x1ccu, 0xffffffffu);
    if (count > 0)
    {
        uint32_t record = entries.addr;
        uint32_t index = 0u;
        bool more;
        do
        {
            const uint32_t id = index | 0x10000u;
            ++index;
            more = static_cast<int64_t>(static_cast<int32_t>(index)) < count;
            store<uint32_t>(record + 0x84u, id);
            store<uint32_t>(record + 0x80u, 0u);
            store<uint32_t>(record + 0xacu, 0u);
            store<uint32_t>(record + 0xb0u, 0u);
            store<uint32_t>(record + 0xb4u, 0u);
            record += 0xb8u;
        } while (more);
    }
    (void)Game_OpenStreamSlot_C04417(gptr<void>(system + 0x1b4u), value, 0u);
    AxlMsAudioInit();
    return Game_SoundFlushIOPCommand_C04241(0u);
}

// orig zettai 0x00214ba0, mugen-1 0x0022e3d0, mugen-2 0x00216650, eigou-1 0x0023b0d0, eigou-2 0x0022f440; cluster C04353
// Under the sound lock: for the stream modes 0x7b, 0x7d, 0x7e and 0x7f (the whole register) first sends the mode's
// parameter command with `value` when that is not zero (0x7e command 0x31, 0x7f command 0xE, 0x7d command 0x32), then
// the stream command for `sound` in `slot`; returns its result. Another mode prints two messages and returns -2.
// Frame 0x40: ninth argument +0, s0 +0x10, s1 +0x18, s2 +0x20, s3 +0x28, ra +0x30.
int64_t Game_SoundStreamWithParameter_C04353(uint64_t mode, int64_t slot, uint32_t sound, uint64_t value)
{
    const auto release = [] {
        // C04409 leaves ctx->pc at its own return address; keep the caller's.
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        (void)C04409();
        ::ga2::g_env.ctx->pc = pc;
    };
    const auto message = [](uint32_t format) {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    };
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kRa);
    (void)C04410();
    if (mode != 0x7eu && mode != 0x7bu && mode != 0x7du && mode != 0x7fu)
    {
        message(kData_Str_SoundBadModeA_t215);
        message(kData_Str_SoundBadModeB_t215);
        release();
        return -2;
    }
    if (value != 0u)
    {
        const uint32_t parameter = static_cast<uint32_t>(value);
        if (mode == 0x7eu)
            (void)Game_SoundCommand31_C04354(parameter);
        else if (mode == 0x7fu)
            (void)Game_SoundCommandE_C04309(parameter);
        else if (mode == 0x7du)
            (void)Game_SoundCommand32_C04355(parameter);
    }
    store<uint32_t>(frame.addr(), 0u);
    const int64_t result = Game_SoundCommandStream_C04225(sound, slot, 0u, 0u, 0u, 0u, mode, 0u, 0u);
    release();
    return result;
}

#if GA2_DISC_IS(ZETTAI)
// orig zettai 0x00127b08; cluster C06698
// Starts entry `index` (0xA0 bytes each) of the background music manager as a stereo stream: the old file is closed;
// with a positive fade time the volumes start at 0 and ramp to left/right (state 2), otherwise they are set at once.
// Sends the two voice volumes (halved unless the word +0 is set), and for an entry of kind 2 opens its MIH file and
// sends its data. Records the entry and the start time. Returns the time. Frame 0x60: the MIH info +0, s0..s5 +0x20,
// ra +0x50, f20 +0x58.
uint64_t Game_StartBgmEntry_C06698(gptr<void> self, int32_t index, uint32_t left, uint32_t right, uint64_t once,
                                   float fade)
{
    return startBgmEntry215(self, index, left, right, once, fade);
}
#else
// orig mugen-1 0x00127d10, mugen-2 0x00127ba0, eigou-1 0x00127e58, eigou-2 0x00127d10; cluster C00686
// As C06698 on zettai (the same source built into the later discs, with a longer entry table).
uint64_t Game_StartBgmEntry_C00686(gptr<void> self, int32_t index, uint32_t left, uint32_t right, uint64_t once,
                                   float fade)
{
    return startBgmEntry215(self, index, left, right, once, fade);
}
#endif
GA2_END_DISC_NS
