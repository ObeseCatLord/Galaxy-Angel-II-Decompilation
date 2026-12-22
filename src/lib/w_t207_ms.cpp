// t207, multistream: AxlMsPauseSystem and AxlMsAudioPlayFSB (names: the program's strings).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t207.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxa207(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void print207(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f);
    }

}

// orig zettai 0x217ee0, mugen-1 0x231710, mugen-2 0x219990, eigou-1 0x23e410, eigou-2 0x232780; cluster C04416
// AxlMsPauseSystem. pause != 0: refused (0) while the state at +0x1CC (opening) or +0x1D0 (reading) is set; 1 when already
// paused; else sound mode 2, records the time (+0x1D8), sets the paused word (+0x1D4) to 1, and when `how` is zero waits
// until the time is past +0x1D8 + 2 and the stream's status byte is clear, then sends two commands and sets the word to 2.
// pause == 0: resumes from state 1 (mode 4) or 2 (mode 4, restart; when `how` is zero also flushes). Returns 1.
int32_t AxlMsPauseSystem(uint64_t pause, uint64_t how)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x58u, w114::kS1);
    w114::save(frame, 0x50u, w114::kS0);
    w114::save(frame, 0x60u, w114::kRa);
    const uint32_t ms = kData_Obj_AxlMs_t207;
    if (pause != 0u)
    {
        if (load<int32_t>(ms + 0x1ccu) >= 0 || load<int32_t>(ms + 0x1d0u) >= 0)
        {
            print207(kData_Str_AxlMsErrorHead_t207, kData_Str_AxlMsPauseName_t207);
            const uint64_t reading = sxa207(load<uint32_t>(ms + 0x1d0u));
            print207(kData_Str_AxlMsCantPause_t207, sxa207(load<uint32_t>(ms + 0x1ccu)), reading);
            return 0;
        }
        if (load<uint32_t>(ms + 0x1d4u) != 0u)
            return 1;
        (void)Game_SoundSetMode_C04276(2u);
        (void)Game_SoundCommandA_C04310();
        const uint32_t now = Common_GetGlobalWord_2cdc60();
        store<uint32_t>(ms + 0x1d8u, now);
        store<uint32_t>(ms + 0x1d4u, 1u);
        if (how != 0u)
            return 1;
        // the first turn starts at the time read; the later ones queue, flush and wait first
        for (bool first = true;; first = false)
        {
            if (!first)
            {
                (void)Game_SoundCommand9_C04231(-1, 0u);
                (void)Game_SoundFlushIOPCommand_C04241(0u);
                (void)Game_C04835();
            }
            const uint32_t time = Common_GetGlobalWord_2cdc60();
            if (load<uint32_t>(ms + 0x1d8u) + 2u < time)
            {
                (void)Game_SoundGetStreamInfo_C04258(0, gptr<void>(sp));
                if (load<uint8_t>(sp + 8u) == 0u)
                {
                    (void)C04336();
                    (void)C04337();
                    (void)Game_SoundFlushIOPCommand_C04241(0u);
                    store<uint32_t>(ms + 0x1d4u, 2u);
                    break;
                }
            }
            ::ga2::abi::spin();
        }
        return 1;
    }
    const uint32_t state = load<uint32_t>(ms + 0x1d4u);
    if (state == 1u)
    {
        (void)Game_SoundSetMode_C04276(4u);
        (void)Game_SoundCommandB_C04311();
        store<uint32_t>(ms + 0x1d4u, 0u);
        return 1;
    }
    if (state != 2u)
        return 1;
    (void)Game_SoundSetMode_C04276(4u);
    (void)Game_SoundCommandB_C04311();
    (void)C04317(3u);
    (void)Game_SoundCommand3C_C04338();
    store<uint32_t>(ms + 0x1d4u, 0u);
    if (how == 0u)
    {
        (void)Game_SoundCommand9_C04231(-1, 0u);
        (void)Game_SoundFlushIOPCommand_C04241(0u);
    }
    return 1;
}

// orig zettai 0x2199b8, mugen-1 0x2331e8, mugen-2 0x21b468, eigou-1 0x23fee8, eigou-2 0x234258; cluster C04429
// AxlMsAudioPlayFSB: plays entry `number` of the bank `bank` on `stream`. Asserts the channel, the header buffer and the
// number, returns 0 for a bank whose kind (+0x9C) is not 2 or a number past the count, else opens the bank's file
// (closing the one at stream +0x14 first), and starts the stream; 1. 0 when the file does not open.
int32_t AxlMsAudioPlayFSB(gptr<void> stream, gptr<void> bank, int64_t number, uint32_t left, uint32_t right,
                          uint32_t voice, uint64_t mode)
{
    ::ga2::GuestFrame frame(0x80u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x30u, w114::kS0);
    w114::save(frame, 0x40u, w114::kS2);
    w114::save(frame, 0x48u, w114::kS3);
    w114::save(frame, 0x50u, w114::kS4);
    w114::save(frame, 0x58u, w114::kS5);
    w114::save(frame, 0x60u, 22u);
    w114::save(frame, 0x68u, 23u);
    w114::save(frame, 0x38u, w114::kS1);
    w114::save(frame, 0x70u, w114::kRa);
    const uint32_t s = stream.addr, b = bank.addr;
    const auto assertion = [](uint32_t line, uint32_t expression, uint32_t at) {
        trap::assertionFailed({kData_Str_AxlMsAssert_t207, kData_Str_AxlMsFile_t207, line, kData_Str_AxlMsPlayName_t207,
                               expression},
                              at);
    };
    if (load<int32_t>(s) < 0)
        assertion(0xaceu, kData_Str_AxlMsExprCh_t207, kAddr_AxlMsAudioPlayFSB + 0x74u);
    if (load<uint32_t>(b + 0x94u) == 0u)
        assertion(0xacfu, kData_Str_AxlMsExprHeader_t207, kAddr_AxlMsAudioPlayFSB + 0xa8u);
    if (number < 0)
        assertion(0xad0u, kData_Str_AxlMsExprNo_t207, kAddr_AxlMsAudioPlayFSB + 0xdcu);
    if (load<uint32_t>(b + 0x9cu) != 2u)
    {
        print207(kData_Str_AxlMsErrorHead_t207, kData_Str_AxlMsPlayName_t207);
        print207(kData_Str_AxlMsNotBank_t207);
        return 0;
    }
    const int64_t count = static_cast<int32_t>(Common_GetWord8(gptr<void>(load<uint32_t>(b + 0x94u))));
    if (!(number < count))
    {
        print207(kData_Str_AxlMsErrorHead_t207, kData_Str_AxlMsPlayName_t207);
        print207(kData_Str_AxlMsBadNo_t207, static_cast<uint64_t>(number));
        return 0;
    }
    (void)Common_FetchTableEntry_C04320(gptr<void>(load<uint32_t>(b + 0x94u)), gptr<void>(sp + 0x10u),
                                        static_cast<uint64_t>(number));
    const uint32_t open = load<uint32_t>(s + 0x14u);
    if (open != 0u)
        (void)AxlMsFileClose(sxa207(open));
    const uint32_t file = static_cast<uint32_t>(Game_SoundOpenLogicalFile_C04421(gptr<uint32_t>(b)));
    store<uint32_t>(s + 0x14u, file);
    if (file == 0u)
        return 0;
    const uint32_t handle = (file & 0xffffu) | 0x10000000u;
    const uint32_t quiet = mode < 1u ? 1u : 0u;
    const uint32_t extra = static_cast<uint32_t>(Common_ShiftedDiv48000(load<int32_t>(sp + 0x28u)));
    (void)Game_SoundResizeStreamBuffer_C04237(load<int32_t>(s), 0u);
    (void)Game_SoundCommand29_C04250(handle, load<uint32_t>(b + 0x8cu) + load<uint32_t>(sp + 0x24u),
                                     load<uint32_t>(sp + 0x20u));
    store<uint32_t>(sp, 0u); // the ninth argument of the call
    (void)Game_SoundCommandStream_C04225(handle, load<int32_t>(s), load<uint32_t>(s + 8u) | voice, left, right, extra,
                                         quiet, 0u, 0u);
    return 1;
}
GA2_END_DISC_NS
