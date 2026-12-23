// t217: sound command 0, the start of one voice (C04226).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t217.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sxs217(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    void says217(uint32_t format, uint64_t argument = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), argument, 0u, 0u, 0u, 0u, 0u, 0u);
    }
    // the buffer-full test before every push: true (after both diagnostics, the first is `format`) when it is full
    bool fulls217(uint32_t format)
    {
        if (load<int16_t>(kData_Half_SndCmdFull_t191) != 1)
            return false;
        says217(format);
        says217(kData_Str_SndAddFull_t191);
        return true;
    }
    // one halfword: the data first, then the count
    void adds217(uint32_t value)
    {
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t191);
        store<uint16_t>(kData_Buf_SndCmdData_t191 + (count << 1u), static_cast<uint16_t>(value));
        store<uint32_t>(kData_Word_SndCmdCount_t191, count + 1u);
    }
    void unlocks217()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        (void)C04409();
        ::ga2::g_env.ctx->pc = pc;
    }
}

// orig zettai 0x002086b8, mugen-1 0x00221ee8, mugen-2 0x0020a168, eigou-1 0x0022ebe8, eigou-2 0x00222f58; cluster C04226
// Sound command 0 under the sound lock. The low half of `id` is the voice (below 0x30, else -1), its upper half goes to
// the voice's pair table; `word` is remembered for the voice and pushed high half first, then the voice, the two words
// of the volume pair, `tag` and base + (bank << 8). Returns 0. Frame 0x40: s0..s6 +0 .. +0x30, ra +0x38.
int32_t Game_SoundStartVoice_C04226(uint32_t word, uint32_t id, uint32_t left, uint32_t right, uint32_t tag,
                                    uint32_t base, uint32_t bank)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x38u, w114::kRa);
    (void)C04410();

    const uint32_t upper = id & 0xffff0000u;
    const uint32_t voice = id & 0xffffu;
    const uint32_t address = base + (bank << 8u);
    if (!(voice < 0x30u))
    {
        unlocks217();
        return -1;
    }
    store<uint8_t>(kData_Buf_SndVoiceState_t191 + voice, 3u);
    store<uint32_t>(kData_Buf_SndVoiceWord_t217 + (voice << 2u), word);
    Common_SetPairTab250Word(voice, upper);
    Common_StorePairScaled(static_cast<int32_t>(voice), static_cast<int16_t>(left), static_cast<int16_t>(right));

    if (load<int32_t>(kData_Word_SndCmd_t191) != -1)
    {
        says217(kData_Str_SndStartError_t191);
        says217(kData_Str_SndStartPrevious_t191, sxs217(load<uint32_t>(kData_Word_SndCmd_t191)));
        says217(kData_Str_SndStartMustEnd_t191);
    }
    else
    {
        store<uint32_t>(kData_Word_SndCmd_t191, 0u);
        store<uint32_t>(kData_Word_SndCmdCount_t191, 0u);
    }

    if (!fulls217(kData_Str_SndAddOver_t191))
    {
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t191);
        const uint32_t first = kData_Buf_SndCmdData_t191 + (count << 1u);
        const uint32_t second = kData_Buf_SndCmdData_t191 + ((count + 1u) << 1u);
        store<uint16_t>(first, static_cast<uint16_t>(word >> 16u));
        store<uint32_t>(kData_Word_SndCmdCount_t191, count + 2u);
        store<uint16_t>(second, static_cast<uint16_t>(word));
    }
    if (!fulls217(kData_Str_SndAddOver2_t191))
        adds217(voice);
    // the volumes are read before the full test
    const uint32_t volumeA = load<uint16_t>(kData_Half_SndVoiceVolumeA_t191);
    if (!fulls217(kData_Str_SndAddOver2_t191))
        adds217(volumeA);
    const uint32_t volumeB = load<uint16_t>(kData_Half_SndVoiceVolumeB_t191);
    if (!fulls217(kData_Str_SndAddOver2_t191))
        adds217(volumeB);
    if (!fulls217(kData_Str_SndAddOver2_t191))
        adds217(tag);
    if (!fulls217(kData_Str_SndAddOver2_t191))
        adds217(address);
    (void)Game_SoundEndCommand_C04224();
    unlocks217();
    return 0;
}
GA2_END_DISC_NS
