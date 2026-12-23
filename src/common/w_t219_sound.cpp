// t219: the starts of three sound commands.
#include "ga2gen.h"

#include "common/w_t219_support.h"
#include "ga2/data_addr_wave_t219.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // a1, a2 and t0 are passed where the listing knows what it leaves there; the messages themselves do not name them.
    int64_t print219(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t t0 = 0u)
    {
        return Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, a2, 0u, t0, 0u, 0u, 0u);
    }

    // The high half the listing has in a2 from the lui of the command count's address.
    uint64_t countHigh219()
    {
        return w219::sx((kData_Word_SndCmdCount_t219 + 0x8000u) & 0xffff0000u);
    }

    bool verbose219()
    {
        return load<int16_t>(kData_Half_SndCmdFull_t219) == 1;
    }

    // Queues one halfword, or says that the buffer is full.
    void pushHalf219(uint32_t value, uint64_t a1 = 0u, uint64_t a2 = 0u)
    {
        if (verbose219())
        {
            (void)print219(kData_Str_SndAddDataError_t219, a1, a2);
            (void)print219(kData_Str_SndAddOver_t219);
            return;
        }
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t219);
        store<uint16_t>(kData_Buf_SndCmdData_t219 + count * 2u, static_cast<uint16_t>(value));
        store<uint32_t>(kData_Word_SndCmdCount_t219, count + 1u);
    }

    // Queues one address as two halfwords, the high one first.
    void pushAddress219(uint32_t value)
    {
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t219);
        store<uint16_t>(kData_Buf_SndCmdData_t219 + count * 2u, static_cast<uint16_t>(value >> 16));
        store<uint32_t>(kData_Word_SndCmdCount_t219, count + 2u);
        store<uint16_t>(kData_Buf_SndCmdData_t219 + (count + 1u) * 2u, static_cast<uint16_t>(value));
    }
}

// orig zettai 0x00211ce0, mugen-1 0x0022b510, mugen-2 0x00213790, eigou-1 0x00238210, eigou-2 0x0022c580; cluster C04295
// descriptive name: unless the third argument (16 bits, signed) is negative: locks, keeps it, starts sound command 0x6f
// (with diagnostics when a command is already pending, which is then added to), queues the address `buffer` and the
// stream buffer's address, then the second and third arguments as halfwords, ends the command and unlocks. Returns the
// third argument shifted left 10, 0 when it is negative. A set flag halfword only adds diagnostics. Frame 0x30.
int64_t Game_SoundStreamCommand_C04295(uint64_t buffer, int64_t second, int64_t third)
{
    ::ga2::GuestFrame frame(0x30u);
    const int32_t size = static_cast<int16_t>(third);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    const int32_t option = static_cast<int16_t>(second);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    if (size < 0)
        return 0;
    (void)C04410();
    store<int32_t>(kData_Word_SndRate_t219, size);
    const uint32_t pending = load<uint32_t>(kData_Word_SndCmd_t219);
    if (pending != 0xffffffffu)
    {
        (void)print219(kData_Str_SndStartError_t219);
        (void)print219(kData_Str_SndStartNumber_t219, w219::sx(load<uint32_t>(kData_Word_SndCmd_t219)));
        (void)print219(kData_Str_SndStartEnd_t219);
    }
    else
    {
        store<uint32_t>(kData_Word_SndCmd_t219, 0x6fu);
        store<uint32_t>(kData_Word_SndCmdCount_t219, 0u);
    }
    if (verbose219())
    {
        (void)print219(kData_Str_SndAddLongError_t219, 0u, countHigh219());
        (void)print219(kData_Str_SndAddOver_t219);
    }
    else
    {
        pushAddress219(static_cast<uint32_t>(buffer));
    }
    if (verbose219())
    {
        (void)print219(kData_Str_SndAddLongError_t219, 0u, 0u, w219::sx(kData_Buf_SndStream_t219));
        (void)print219(kData_Str_SndAddOver_t219);
    }
    else
    {
        pushAddress219(kData_Buf_SndStream_t219);
    }
    pushHalf219(static_cast<uint32_t>(option));
    if (verbose219())
    {
        (void)print219(kData_Str_SndAddDataError_t219);
        (void)print219(kData_Str_SndAddOver_t219);
    }
    else
    {
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t219);
        store<uint32_t>(kData_Word_SndCmdCount_t219, count + 1u);
        store<uint16_t>(kData_Buf_SndCmdData_t219 + count * 2u, static_cast<uint16_t>(size));
    }
    (void)Game_SoundEndCommand_C04224();
    (void)C04409();
    return static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(size) << 10));
}

// orig zettai 0x00216ea8, mugen-1 0x002306d8, mugen-2 0x00218958, eigou-1 0x0023d3d8, eigou-2 0x00231748; cluster C04399
// descriptive name: locks, starts sound command 0x68 (with diagnostics when a command is already pending, which is
// then added to), queues the address `buffer`, ends the command and unlocks by a tail call. Frame 0x20. The cluster's
// range also holds two functions nothing refers to (+0x100, command 0x69, and +0x200, a table getter): not translated.
int32_t Game_SoundBufferCommand_C04399(uint64_t buffer)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        (void)C04410();
        const uint32_t pending = load<uint32_t>(kData_Word_SndCmd_t219);
        if (pending != 0xffffffffu)
        {
            (void)print219(kData_Str_SndStartError_t219);
            (void)print219(kData_Str_SndStartNumber_t219, w219::sx(load<uint32_t>(kData_Word_SndCmd_t219)));
            (void)print219(kData_Str_SndStartEnd_t219);
        }
        else
        {
            store<uint32_t>(kData_Word_SndCmd_t219, 0x68u);
            store<uint32_t>(kData_Word_SndCmdCount_t219, 0u);
        }
        if (verbose219())
        {
            (void)print219(kData_Str_SndAddLongError_t219, 0u, countHigh219());
            (void)print219(kData_Str_SndAddOver_t219);
        }
        else
        {
            pushAddress219(static_cast<uint32_t>(buffer));
        }
        (void)Game_SoundEndCommand_C04224();
    }
    return C04409();
}

// orig zettai 0x0020e0a0, mugen-1 0x002278d0, mugen-2 0x0020fb50, eigou-1 0x002345d0, eigou-2 0x00228940; cluster C04265
// descriptive name: locks and keeps the channel's word (high half of `value`) and the two volumes; then, for a channel
// (low half) under 0x30 and a voice 0 <= `voice` < the count, starts sound command 0x40 and queues the voice, the
// channel and the two kept volumes as halfwords. Returns 0; -1 for the channel, -2 for the voice. No path releases
// the lock, as the original's none does. Frame 0x30.
int32_t Game_SoundVoiceCommand_C04265(int64_t voice, uint32_t value, int64_t left, int64_t right)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    const uint32_t channel = value & 0xffffu;
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);
    (void)C04410();
    Common_SetPairTab250Word(channel, value & 0xffff0000u);
    Common_StorePairScaled(static_cast<int32_t>(channel), static_cast<int16_t>(left), static_cast<int16_t>(right));
    const uint32_t keptLeft = load<uint32_t>(kData_Word_SndVolumeLeft_t219);
    const uint32_t keptRight = load<uint32_t>(kData_Word_SndVolumeRight_t219);
    if (!(channel < 0x30u))
        return -1;
    if (voice < 0 || !(voice < load<int32_t>(kData_Word_SndVoiceCount_t219)))
        return -2;
    if (load<uint32_t>(kData_Word_SndCmd_t219) != 0xffffffffu)
    {
        (void)print219(kData_Str_SndStartError_t219);
        (void)print219(kData_Str_SndStartNumber_t219, w219::sx(load<uint32_t>(kData_Word_SndCmd_t219)));
        (void)print219(kData_Str_SndStartEnd_t219);
    }
    else
    {
        store<uint32_t>(kData_Word_SndCmd_t219, 0x40u);
        store<uint32_t>(kData_Word_SndCmdCount_t219, 0u);
    }
    const auto half = [](uint32_t word) { return w219::sx(static_cast<uint32_t>(static_cast<int16_t>(word))); };
    pushHalf219(static_cast<uint32_t>(voice), half(static_cast<uint32_t>(voice)));
    pushHalf219(channel, half(channel));
    pushHalf219(keptLeft, half(keptLeft));
    pushHalf219(keptRight, 0u, half(keptRight));
    (void)Game_SoundEndCommand_C04224();
    return 0;
}

GA2_END_DISC_NS
