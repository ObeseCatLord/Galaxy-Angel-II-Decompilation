// Small routines of wave t203: memory card start, a sound command, the sound state reset and the timer release.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sx203(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    int64_t print203(uint32_t format, uint64_t a1 = 0u)
    {
        return Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u);
    }
}

// orig zettai 0x00138058, mugen-1 0x00138bd0, mugen-2 0x00138880, eigou-1 0x00138d30, eigou-2 0x001398d0; cluster C00958
// Initialises the memory card library and returns 1. Frame 0x10: ra +0. The dossier's block goes on with a second entry
// (a setter of one word) that nothing references; it is a function of its own in the program and is not part of this one.
int32_t Common_InitMc_C00958()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    (void)Sce_McInit_C05342();
    return 1;
}

// orig zettai 0x0025d038, mugen-1 0x00276c38, mugen-2 0x0025eae8, eigou-1 0x002839b8, eigou-2 0x00277ca8; cluster C05464
// Sends sound command 0x2d with the two words `first` and `second` and returns its answer. Frame 0x20: the words +0 and
// +4, ra +0x10.
int32_t Sce_ScreamCommand2d_C05464(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr(), first);
    store<uint32_t>(frame.addr() + 4u, second);
    w114::save(frame, 0x10u, w114::kRa);
    return Sce_ScreamSendAndWait_C05448(0x2du, 8, gptr<const void>(frame.addr()));
}

// orig zettai 0x002132f0, mugen-1 0x0022cb20, mugen-2 0x00214da0, eigou-1 0x00239820, eigou-2 0x0022db90; cluster C04312
// Under the sound lock: sets the sound state word to 7 and clears the word before it when the state is -1, otherwise
// prints what the state is; ends the sound command and releases the lock, whose result it returns. Frame 0x10: s0 +0,
// ra +8 (both restored before the last call, which is a jump).
int32_t Common_ResetSoundState_C04312()
{
    const uint32_t state = kData_Word_SoundState_t203;
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kRa);
        (void)C04410();
        if (load<int32_t>(state) == -1)
        {
            store<uint32_t>(state, 7u);
            store<uint32_t>(state - 4u, 0u);
        }
        else
        {
            (void)print203(kData_Str_SoundInit_t203);
            (void)print203(kData_Str_SoundState_t203, sx203(load<uint32_t>(state)));
            (void)print203(kData_Str_SoundEnd_t203);
        }
        (void)Game_SoundEndCommand_C04224();
    }
    return C04409();
}

// orig zettai 0x00224438, mugen-1 0x0023de90, mugen-2 0x00225ee8, eigou-1 0x0024ab90, eigou-2 0x0023ef00; cluster C04580
// Releases the timer state and sets it up again for `kind` (value 2, enabled), sets its indirect flag and keeps the low
// word of `kind` just below it. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Common_RestartTimerState_C04580(uint64_t kind)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t state = kData_Obj_TimerState_t203;
    Common_ReleaseTimerState_C04581();
    (void)Common_SetUpTimer_C04563(gptr<void>(state), kind, 2u, 1);
    Common_SetIndirectFlag_C04566(gptr<void>(state));
    store<uint32_t>(state - 4u, static_cast<uint32_t>(kind));
}
GA2_END_DISC_NS
