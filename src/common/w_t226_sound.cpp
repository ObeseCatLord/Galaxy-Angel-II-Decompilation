// Wave t226, common: two commands of the sound library: closing the fast load server and setting the priority of its
// thread. Names are descriptive, from the diagnostics they print (SOUND_CloseFastLoad, SOUND_SetThreadPriority).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/data_addr_wave_t226.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sxSnd226(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void printSnd226(uint32_t format, uint64_t arg1 = 0u, uint64_t arg2 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), arg1, arg2, 0u, 0u, 0u, 0u, 0u);
    }

    // jal C04409 (release of the sound lock): C04409 leaves ctx->pc at its return address; keep the caller's own.
    void releaseSnd226()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        (void)C04409();
        ::ga2::g_env.ctx->pc = pc;
    }

    // The inlined SOUND_StartCommand: a pending command is reported and left.
    void startCommand226(uint32_t number)
    {
        const uint32_t command = kData_Word_SndCmd_t185;
        if (load<uint32_t>(command) != 0xffffffffu)
        {
            printSnd226(kData_Str_SndStartError_t185);
            printSnd226(kData_Str_SndStartPrevious_t185, sxSnd226(load<uint32_t>(command)));
            printSnd226(kData_Str_SndStartMustEnd_t185);
            return;
        }
        store<uint32_t>(command, number);
        store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
    }

    // The inlined SOUND_AddData of a signed halfword. What a1 and a2 hold at its first print depends on the caller:
    // 1 and the value (C04273, C04280), or the value in a1 (C04346, `valueFirst`).
    void addData226(uint32_t word, bool valueFirst = false)
    {
        const uint64_t value = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int16_t>(word)));
        if (load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            printSnd226(kData_Str_SndAddError_t185, valueFirst ? value : 1u, valueFirst ? 0u : value);
            printSnd226(kData_Str_SndAddFull_t185);
            return;
        }
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t185);
        store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1u), static_cast<uint16_t>(value));
        store<uint32_t>(kData_Word_SndCmdCount_t185, count + 1u);
    }

    int32_t closeFailed226(uint32_t reason)
    {
        printSnd226(kData_Str_CloseFastLoadError_t226);
        printSnd226(reason);
        releaseSnd226();
        return -1;
    }
}

// orig zettai 0x0020f788, mugen-1 0x00228fb8, mugen-2 0x00211238, eigou-1 0x00235cb8, eigou-2 0x0022a028; cluster C04277
// SOUND_CloseFastLoad: with the server running (+0x14 of the block is 1) takes the sound lock, sets mode 0, flushes,
// removes the RPC server, ends and deletes its thread and clears the running word. -1 with diagnostics on any failure.
// Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t Game_SoundCloseFastLoad_C04277()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t block = kData_Obj_SndStreamState_t194;
    if (load<uint32_t>(block + 0x14u) != 1u)
    {
        printSnd226(kData_Str_CloseFastLoadError_t226);
        printSnd226(kData_Str_CloseFastLoadNotStarted_t226);
        return -1;
    }
    (void)C04410();
    (void)Game_SoundSetMode_C04276(0u);
    (void)Game_SoundFlushIOPCommand_C04241(0u);
    if (sceSifRemoveRpc(sxSnd226(kData_Obj_FastLoadServer_t226), gptr<void>(kData_Obj_FastLoadQueue_t226)).addr == 0u)
        return closeFailed226(kData_Str_RemoveRpcFailed_t226);
    const uint32_t threadWord = kData_Word_FastLoadThread_t226;
#if GA2_DISC_IS(EIGOU_2)
    const int32_t ended = TerminateThread_C07392(sxSnd226(load<uint32_t>(threadWord)));
#else
    const int32_t ended = TerminateThread_C05754(sxSnd226(load<uint32_t>(threadWord)));
#endif
    if (ended == -1)
        return closeFailed226(kData_Str_TerminateFailed_t226);
    if (DeleteThread(sxSnd226(load<uint32_t>(threadWord))) == -1)
        return closeFailed226(kData_Str_DeleteFailed_t226);
    store<uint32_t>(block + 0x14u, 0u);
    releaseSnd226();
    return 0;
}

// orig zettai 0x00210030, mugen-1 0x00229860, mugen-2 0x00211ae0, eigou-1 0x00236560, eigou-2 0x0022a8d0; cluster C04280
// SOUND_SetThreadPriority: a priority of 0x7f or more (unsigned 64-bit) is refused with -1. With the ready word at 1 it
// queues command 0x62 with the priority (the inlined SOUND_StartCommand and SOUND_AddData; a pending command is only
// reported) and ends it; otherwise the priority is stored for later. Returns 0. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_SoundSetThreadPriority_C04280(uint64_t priority)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kRa);
    if (!(priority < 0x7fu))
    {
        printSnd226(kData_Str_PriorityError_t226);
        printSnd226(kData_Str_PriorityRange_t226, priority);
        printSnd226(kData_Str_PriorityValues_t226);
        return -1;
    }
    (void)C04410();
    if (load<uint32_t>(kData_Word_SndAreaSet_t194) != 1u)
        store<uint32_t>(kData_Half_SndReverbDepth_t194, static_cast<uint32_t>(priority));
    else
    {
        startCommand226(0x62u);
        addData226(static_cast<uint32_t>(priority));
        (void)Game_SoundEndCommand_C04224();
    }
    releaseSnd226();
    return 0;
}
// orig zettai 0x0020f120, mugen-1 0x00228950, mugen-2 0x00210bd0, eigou-1 0x00235650, eigou-2 0x002299c0; cluster C04273
// SOUND_StreamIgnoreVAGPitch: a stream not below the stream count (signed 64-bit) is refused with -1; otherwise command
// 0x4e with the stream is queued and ended under the sound lock. Returns 0. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_SoundStreamIgnoreVagPitch_C04273(int64_t stream)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kRa);
    if (!(stream < static_cast<int64_t>(load<int32_t>(kData_Word_StreamCount_t226))))
    {
        printSnd226(kData_Str_IgnorePitchError_t226);
        printSnd226(kData_Str_StreamChannelRange_t226, static_cast<uint64_t>(stream));
        printSnd226(kData_Str_StreamLimit_t226);
        return -1;
    }
    (void)C04410();
    startCommand226(0x4eu);
    addData226(static_cast<uint32_t>(stream));
    (void)Game_SoundEndCommand_C04224();
    releaseSnd226();
    return 0;
}

// orig zettai 0x00211888, mugen-1 0x0022b0b8, mugen-2 0x00213338, eigou-1 0x00237db8, eigou-2 0x0022c128; cluster C04293
// SOUND_SetMIBBufferSizes: the stream's buffer of (size * count, low 32 bits) * 2 bytes. A smaller one than the recorded
// size resizes the stream buffer first; a larger one is refused, as is a stream with no record or above the stream count.
// Then C04238(stream, size). Returns 0 or -1. Frame 0x30: s0..s3 +0..+0x18, ra +0x20.
int32_t Game_SoundSetMibBufferSizes_C04293(int64_t stream, uint64_t size, uint32_t count)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x20, w114::kRa);
    if (static_cast<int64_t>(load<int32_t>(kData_Word_StreamCount_t226)) < stream)
    {
        printSnd226(kData_Str_MibError_t226);
        printSnd226(kData_Str_StreamRange_t226, static_cast<uint64_t>(stream));
        printSnd226(static_cast<uint64_t>(stream) < 0x30u ? kData_Str_StreamLimit_t226 : kData_Str_StreamValues_t226);
        return -1;
    }
    const uint32_t record = kData_Arr_StreamSize_t226 + (static_cast<uint32_t>(stream) << 2u);
    const uint32_t recorded = load<uint32_t>(record);
    if (recorded == 0u)
    {
        printSnd226(kData_Str_MibError_t226);
        printSnd226(kData_Str_StreamNotAllocated_t226, static_cast<uint64_t>(stream));
        return -1;
    }
    const uint32_t bytes = (static_cast<uint32_t>(size) * count) << 1u;
    if (static_cast<int32_t>(bytes) < static_cast<int32_t>(recorded))
        (void)Game_SoundResizeStreamBuffer_C04237(stream, sxSnd226(bytes));
    else if (recorded != bytes)
    {
        printSnd226(kData_Str_MibError_t226);
        printSnd226(kData_Str_MibRequired_t226, sxSnd226(bytes));
        printSnd226(kData_Str_MibAllocated_t226, sxSnd226(load<uint32_t>(record)));
        return -1;
    }
    (void)C04238(stream, size);
    return 0;
}
// orig zettai 0x00214730, mugen-1 0x0022df60, mugen-2 0x002161e0, eigou-1 0x0023ac60, eigou-2 0x0022efd0; cluster C04346
// Descriptive name: queues sound command 0x46 with two signed halfwords under the sound lock and ends it. The result is
// C04409's (a tail jump). Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t Game_SoundCommand46_C04346(uint32_t first, uint32_t second)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kRa);
        (void)C04410();
        startCommand226(0x46u);
        addData226(first, true);
        addData226(second, true);
        (void)Game_SoundEndCommand_C04224();
    }
    const uint32_t pc = ::ga2::g_env.ctx->pc;
    const int32_t released = C04409();
    ::ga2::g_env.ctx->pc = pc;
    return released;
}
GA2_END_DISC_NS
