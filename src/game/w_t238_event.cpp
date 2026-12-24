// t238: two event mode commands that change or stop the sound effect channel of the event mode's slot 4. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t238.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint64_t kEventModeSize238 = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint64_t kEventModeSize238 = 0x138u;
#else
    constexpr uint64_t kEventModeSize238 = 0xF8u;
#endif

    int64_t sx238e(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }

    // The RA handle table (0x144c bytes) and the event mode object are created when missing; returns the node of the handle
    // that word 4 of the event mode's table names (the manager of the sound channels).
    uint32_t soundManager238()
    {
        uint32_t table = at<uint32_t>(kData_Word_RaHandleTable_t238);
        if (table == 0u)
        {
            const gptr<void> block = C00059(0x144Cu);
            Common_InitRaHandleTables_C00077(block);
            table = block.addr;
            at<uint32_t>(kData_Word_RaHandleTable_t238) = table;
        }
        uint32_t eventMode = at<uint32_t>(kData_Ptr_EventMode_t238);
        if (eventMode == 0u)
        {
            const gptr<void> block = C00059(kEventModeSize238);
            AdvMode_CEventMode_CEventMode(block);
            eventMode = block.addr;
            at<uint32_t>(kData_Ptr_EventMode_t238) = eventMode;
        }
        const uint32_t handle = Game_GetTableWord14(gptr<void>(eventMode), 4u);
        return HandleTable_GetValue(gptr<void>(table), handle);
    }

    float seconds238(uint32_t milliseconds)
    {
        return ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(milliseconds)), ::ga2::floatFromBits(0x447a0000u));
    }
}

// orig zettai 0x001ed408, mugen-1 0x002064d8, mugen-2 0x001eeec0, eigou-1 0x002125c0, eigou-2 0x00207140; cluster C03787
// Command handler (a2 = flag register, a3 = argument count, t0 = argument words): count below 2 is error 4, a set flag does
// nothing. Word 0 is the channel, word 1 the volume in percent (level = percent * 0x400 / 100), word 2 the time in
// milliseconds (0.5 s when absent); C03544 changes the channel. Returns 0. Frame 0x40: s0..s4 +0..+0x20, ra +0x28, f20 +0x30.
int32_t Game_ChangeSoundChannelCommand_C03787(uint64_t unk_a0, uint64_t unk_a1, int64_t flags, int64_t count,
                                              gptr<uint32_t> args)
{
    (void)unk_a0;
    (void)unk_a1;
    ::ga2::GuestFrame frame(0x40u);
    for (uint32_t i = 0; i < 5u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x28u, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x30u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    if (count < 2)
        return 4;
    if (flags != 0)
        return 0;
    const uint32_t words = args.addr;
    const int32_t scaled = static_cast<int32_t>(at<uint32_t>(words + 4u) << 10);
    const uint32_t index = at<uint32_t>(words);
    const int32_t level = scaled / 100;
    float time = ::ga2::floatFromBits(0x3f000000u);
    if (!(count < 3))
        time = seconds238(at<uint32_t>(words + 8u));
    const uint32_t manager = soundManager238();
    Game_StartVoiceChannel_C03544(gptr<void>(manager), static_cast<uint64_t>(sx238e(index)), level, time);
    return 0;
}

// orig zettai 0x001ed538, mugen-1 0x00206608, mugen-2 0x001eeff0, eigou-1 0x002126f0, eigou-2 0x00207270; cluster C03788
// Command handler: count not above 0 is error 4, a set flag does nothing. Word 0 is the channel, word 1 the fade time in
// milliseconds (0 when absent); C03543 stops the channel. Returns 0. Frame 0x30: s0..s3 +0..+0x18, ra +0x20, f20 +0x28.
int32_t Game_StopSoundChannelCommand_C03788(uint64_t unk_a0, uint64_t unk_a1, int64_t flags, int64_t count,
                                            gptr<uint32_t> args)
{
    (void)unk_a0;
    (void)unk_a1;
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 4u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x20u, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x28u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    if (!(0 < count))
        return 4;
    if (flags != 0)
        return 0;
    const uint32_t words = args.addr;
    float time = 0.0f;
    const uint32_t index = at<uint32_t>(words);
    if (!(count < 2))
        time = seconds238(at<uint32_t>(words + 4u));
    const uint32_t manager = soundManager238();
    Game_FadeOutVoiceChannel_C03543(gptr<void>(manager), static_cast<uint64_t>(sx238e(index)), time);
    return 0;
}
GA2_END_DISC_NS
