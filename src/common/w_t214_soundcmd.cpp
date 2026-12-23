// t214: the sound command that starts a voice. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t214.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t sxVoice214(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint64_t sx16Voice214(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int16_t>(value))); }

    void printVoice214(uint32_t format, uint64_t a1)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    // The inlined SOUND_StartCommand.
    void startVoice214(uint32_t command)
    {
        if (::ga2::load<uint32_t>(kData_Word_SndCmd_t185) != 0xffffffffu)
        {
            printVoice214(kData_Str_SndStartError_t185, 0u);
            printVoice214(kData_Str_SndStartPrevious_t185, sxVoice214(::ga2::load<uint32_t>(kData_Word_SndCmd_t185)));
            printVoice214(kData_Str_SndStartMustEnd_t185, 0u);
            return;
        }
        ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, command);
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
    }

    // The inlined SOUND_AddData.
    void addVoice214(uint64_t value)
    {
        if (::ga2::load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            printVoice214(kData_Str_SndAddError_t185, value);
            printVoice214(kData_Str_SndAddFull_t185, value);
            return;
        }
        const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1), static_cast<uint16_t>(value));
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 1u);
    }

    // The same for a word: its high half first.
    void addVoiceWord214(uint32_t value)
    {
        if (::ga2::load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            printVoice214(kData_Str_SndAddError32_t214, 0u);
            printVoice214(kData_Str_SndAddFull_t185, 0u);
            return;
        }
        const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1), static_cast<uint16_t>(value >> 16));
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 2u);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + ((count + 1u) << 1), static_cast<uint16_t>(value));
    }

    // C04409 stores its return address in the context's pc: put the caller's back.
    void unlockVoice214()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        (void)C04409();
        ::ga2::g_env.ctx->pc = pc;
    }
}

// orig zettai 0x00208a20, mugen-1 0x00222250, mugen-2 0x0020a4d0, eigou-1 0x0022ef50, eigou-2 0x002232c0; cluster C04227
// descriptive name: starts voice `id` (low 16 bits, below 0x30; else -1) unless `last` is above 0xffff (-2): notes its
// state (3) and data word, hands the id's upper half to C04348 and the pair to C04350, then queues command 0x39 with the
// data word, the id, the two published pair values, `p5`, `pitch + (bank << 8)` and `last`. Frame 0x50.
int32_t Game_SoundStartVoice_C04227(uint32_t data, uint32_t id, int32_t left, int32_t right, uint32_t p5, uint32_t pitch,
                                    uint32_t bank, uint32_t last)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x38u, 23u);
    w114::save(frame, 0x40u, w114::kRa);
    (void)C04410();
    const uint32_t upper = id & 0xffff0000u;
    const uint32_t voice = id & 0xffffu;
    if (!(voice < 0x30u))
    {
        unlockVoice214();
        return -1;
    }
    if (0xffffu < last)
    {
        unlockVoice214();
        return -2;
    }
    const uint32_t shifted = bank << 8;
    ::ga2::store<uint8_t>(kData_Buf_SndVoiceKind_t214 + voice, 3u);
    ::ga2::store<uint32_t>(kData_Buf_SndVoiceData_t214 + 4u * voice, data);
    Common_SetPairTab250Word(voice, upper);
    const uint32_t tone = pitch + shifted;
    Common_StorePairScaled(static_cast<int32_t>(voice), static_cast<int16_t>(left), static_cast<int16_t>(right));
    startVoice214(0x39u);
    addVoiceWord214(data);
    addVoice214(sx16Voice214(voice));
    const uint32_t outA = ::ga2::load<uint16_t>(kData_Word_SndPairOutA_t190);
    addVoice214(sx16Voice214(outA));
    const uint32_t outB = ::ga2::load<uint16_t>(kData_Word_SndPairOutB_t190);
    addVoice214(sx16Voice214(outB));
    addVoice214(sx16Voice214(p5));
    addVoice214(sx16Voice214(tone));
    addVoice214(sx16Voice214(last));
    (void)Game_SoundEndCommand_C04224();
    unlockVoice214();
    return 0;
}

// orig zettai 0x0020fb78, mugen-1 0x002293a8, mugen-2 0x00211628, eigou-1 0x002360a8, eigou-2 0x0022a418; cluster C04279
// descriptive name: queues command 0x5f with two halfwords and three words, under the sound lock. Returns what C04409
// (tail jump) returns. Frame 0x40. The cluster's range also holds another entry point, not part of this function.
int32_t Game_SoundCommand5F_C04279(uint32_t first, uint32_t second, uint32_t a, uint32_t b, uint32_t c)
{
    {
        ::ga2::GuestFrame frame(0x40u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x28u, w114::kS5);
        w114::save(frame, 0x30u, w114::kRa);
        (void)C04410();
        startVoice214(0x5fu);
        addVoice214(sx16Voice214(first));
        addVoice214(sx16Voice214(second));
        addVoiceWord214(a);
        addVoiceWord214(b);
        addVoiceWord214(c);
        (void)Game_SoundEndCommand_C04224();
    }
    const uint32_t pc = ::ga2::g_env.ctx->pc;
    const int32_t result = C04409();
    ::ga2::g_env.ctx->pc = pc;
    return result;
}
GA2_END_DISC_NS
