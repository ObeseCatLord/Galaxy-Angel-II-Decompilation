// t206: the start of a stereo ADPCM music stream (name hint from the library's multistream source).
#include "ga2gen.h"
#include "ga2/assert_trap.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t206.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxPlay206(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void sayPlay206(uint32_t format, uint64_t argument = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), argument, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f);
    }

    // The offsets of the four `break` instructions from the function's start are the same on the five discs.
    void failPlay206(uint32_t line, uint32_t expression, uint32_t offset)
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kBase = 0x00219be0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kBase = 0x00233410u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kBase = 0x0021b690u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBase = 0x00240110u;
#else
        constexpr uint32_t kBase = 0x00234480u;
#endif
        trap::assertionFailed({kData_Str_MsAssertFmt_t206, kData_Str_MsAssertFile_t206, line, kData_Str_MsFunction_t206,
                               expression},
                              kBase + offset);
    }
}

// orig zettai 0x00219be0, mugen-1 0x00233410, mugen-2 0x0021b690, eigou-1 0x00240110, eigou-2 0x00234480; cluster C04430
// Plays the stereo stream of the MIB file `info` on the object `self`: checks, reads the file's MIH (two channels, a
// buffer of at least four interleave blocks), reopens the stream file, then queues the sound commands. `once` is tested
// against zero as a whole register. Returns 1, or 0 after a message. Frame 0x90: the MIH block at +0x10, the a3 word at
// +0x30, s0..s7 at +0x40..+0x78, fp at +0x80, ra at +0x88.
int32_t Game_PlayStereoStream_C04430(gptr<void> self, gptr<void> info, uint32_t left, uint32_t a3, uint32_t voiceBits,
                                     uint64_t once)
{
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x50u, w114::kS2);
    w114::save(frame, 0x58u, w114::kS3);
    w114::save(frame, 0x68u, w114::kS5);
    w114::save(frame, 0x70u, 22u);
    w114::save(frame, 0x78u, 23u);
    w114::save(frame, 0x80u, 30u);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x60u, w114::kS4);
    w114::save(frame, 0x88u, w114::kRa);
    store<uint32_t>(sp + 0x30u, a3);

    const uint32_t object = self.addr;
    const uint32_t file = info.addr;
    const uint32_t channels = object + 0x18u;
    if (load<int32_t>(object) < 0)
        failPlay206(0xb27u, kData_Str_MsExprStream_t206, 0x78u);
    if (channels == 0u)
        failPlay206(0xb28u, kData_Str_MsExprSlot_t206, 0xacu);
    if (load<int32_t>(channels) < 0)
        failPlay206(0xb29u, kData_Str_MsExprChannel_t206, 0xe8u);
    if (load<uint32_t>(file + 0x94u) == 0u)
        failPlay206(0xb2au, kData_Str_MsExprHeader_t206, 0x120u);

    const uint32_t kind = load<uint32_t>(file + 0x9cu);
    if (kind != 2u)
    {
        sayPlay206(kData_Str_MsWarnFmt_t206, sxPlay206(kData_Str_MsFunction_t206));
        sayPlay206(kData_Str_MsNotOpened_t206);
        return 0;
    }
    (void)Sound_GetMIHInfo_C04253(gptr<void>(load<uint32_t>(file + 0x94u)), gptr<void>(sp + 0x10u), 0u);
    if (load<uint32_t>(sp + 0x18u) != 2u)
    {
        sayPlay206(kData_Str_MsWarnFmt_t206, sxPlay206(kData_Str_MsFunction_t206));
        sayPlay206(kData_Str_MsNot2ch_t206);
        return 0;
    }
    const uint32_t need = load<uint32_t>(sp + 0x20u) << 2;
    if (load<uint32_t>(object + 4u) < need)
    {
        sayPlay206(kData_Str_MsWarnFmt_t206, sxPlay206(kData_Str_MsFunction_t206));
        sayPlay206(kData_Str_MsSmall_t206, sxPlay206(need));
        return 0;
    }
    const uint32_t old = load<uint32_t>(object + 0x14u);
    if (old != 0u)
        (void)AxlMsFileClose(sxPlay206(old));
    const uint32_t mode = once == 0u ? 1u : 0u;
    const uint32_t stream = static_cast<uint32_t>(Game_SoundOpenLogicalFile_C04421(gptr<uint32_t>(file)));
    store<uint32_t>(object + 0x14u, stream);
    const uint32_t id = (stream & 0xffffu) | 0x10000000u;
    const int32_t rate = Common_ShiftedDiv48000(load<int32_t>(sp + 0x28u));
    (void)Game_SoundCommand29_C04250(id, load<uint32_t>(file + 0x8cu), load<uint32_t>(file + 0x90u));
    (void)Game_SoundResizeStreamBuffer_C04237(load<int32_t>(object), sxPlay206(need));
    const uint32_t slot = load<uint32_t>(object);
    const uint32_t voice = load<uint32_t>(object + 8u) | voiceBits;
    store<uint32_t>(sp, 0u);
    (void)Game_SoundCommandStream_C04225(id, static_cast<int32_t>(slot), voice, left, 0u, static_cast<uint32_t>(rate),
                                         mode, 0u, 0u);
    (void)Game_SoundCommand2B_C04251(load<int32_t>(object), 0u, load<uint32_t>(sp + 0x20u));
    const uint32_t number = load<uint32_t>(channels + 8u) | voiceBits;
    const uint32_t last = load<uint32_t>(channels + 0xcu);
    const uint32_t extra = load<uint32_t>(sp + 0x30u);
    (void)Game_SoundCommand2C_C04252(load<int32_t>(channels), sxPlay206(load<uint32_t>(object)), number, 1u, 0u, extra,
                                     last);
    (void)Game_SoundCommand63_C04254(load<int32_t>(object), load<int32_t>(sp + 0x2cu));
    return 1;
}
GA2_END_DISC_NS
