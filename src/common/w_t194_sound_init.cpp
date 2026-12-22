// The set-up of the EE sound command side and command 0x72 (t194).
#include "ga2gen.h"

#include "common/w_t194_sound.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using namespace w194snd;

// orig zettai 0x207d50, mugen-1 0x221580, mugen-2 0x209800, eigou-1 0x22e280, eigou-2 0x2225f0; cluster C04223
// Initialises the sound command state: the lock is freed and taken, the per-channel tables and words are reset, the SIF
// RPC client of the sound server (sid 0x12345) is bound (retried until the server is there; a failed bind prints and
// hangs), then the lock is released. Returns 0. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t Game_SoundInitCommands_C04223()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    ::ga2::store<uint32_t>(kData_Word_SoundLockOwner_t165, 0xffffffffu);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    (void)C04410();
    ::ga2::store<uint32_t>(kData_Half_SndReverbDepth_t194, 0x28u);
    ::ga2::store<uint32_t>(kData_Word_SndSpuTop_t194, 0x5010u);
    ::ga2::store<uint32_t>(kData_Word_SndInit1_t194, 0u);
    ::ga2::store<uint32_t>(kData_Word_SndAreaSet_t194, 0u);
    ::ga2::store<uint8_t>(kData_Byte_SndInit2_t194, 0u);
    ::ga2::store<uint32_t>(kData_Word_SndInit3_t194, 0u);
    ::ga2::store<uint32_t>(kData_Word_SndInit4_t194, 0u);
    ::ga2::store<uint32_t>(kData_Obj_SndStreamState_t194 + 0x14u, 0u);
    ::ga2::store<uint32_t>(kData_Obj_SndStreamState_t194 + 0x18u, 0u);
    for (uint32_t i = 0; i < 0x30u; ++i)
    {
        ::ga2::store<uint8_t>(kData_Tab_SndChanState_t194 + i, 0u);
        ::ga2::store<uint8_t>(kData_Tab_SndChanB_t194 + i, 0u);
        ::ga2::store<uint8_t>(kData_Tab_SndChanC_t194 + i, 0u);
        ::ga2::store<uint8_t>(kData_Tab_SndBankState_t194 + i, 0u);
        ::ga2::store<uint16_t>(kData_Tab_SndHalfA_t194 + 2u * i, 0u);
        ::ga2::store<uint16_t>(kData_Tab_SndHalfB_t194 + 2u * i, 0u);
        ::ga2::store<uint8_t>(kData_Tab_SndChanIndex_t194 + i, 0xffu);
        ::ga2::store<uint32_t>(kData_Tab_SndChanWord_t194 + 4u * i, 0u);
    }
    for (uint32_t i = 0; i < 4u; ++i)
    {
        ::ga2::store<uint16_t>(kData_Tab_SndCoreA_t194 + 2u * i, 0x1000u);
        ::ga2::store<uint16_t>(kData_Tab_SndCoreB_t194 + 2u * i, 0x1000u);
    }
    (void)sceSifInitRpc_C05861();
    const uint32_t client = kData_Obj_SndRpcClient_t185;
    for (;;)
    {
        if (sceSifBindRpc(gptr<void>(client), 0x12345u, 0u) < 0)
        {
            (void)print(kData_Str_SndBindError_t194);
            for (;;)
                ::ga2::abi::spin(7u); // the hang loop is seven instructions
        }
        // the delay loop before the server pointer is read (2499 taken back edges)
        for (uint32_t turns = 0; turns < 2499u; ++turns)
            ::ga2::abi::spin(8u); // one round is eight instructions
        if (::ga2::load<uint32_t>(client + 0x24u) != 0u)
            break;
        ::ga2::abi::spin(); // the back edge to the bind
    }
    (void)release();
    return 0;
}

// orig zettai 0x2126d0, mugen-1 0x22bf00, mugen-2 0x214180, eigou-1 0x238c00, eigou-2 0x22cf70; cluster C04300
// Command 0x72 with two words. Takes the sound lock by its own inlined copy of C04410 and releases it by its own inlined
// copy of C04409. Returns -1. The rest of the cluster's range (0x212920) is another entry point, not part of this
// function. Frame 0x40: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, s5 +0x28, ra +0x30.
int32_t Game_SoundCommand72_C04300(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x30, w114::kRa);
    const int32_t self = GetThreadId();
    const int32_t owner = ::ga2::load<int32_t>(kData_Word_SoundLockOwner_t165);
    if (owner != -1 && owner != self)
    {
        (void)DIntr();
        const uint32_t index = ::ga2::load<uint8_t>(kData_Byte_SoundLockCount_t165);
        ::ga2::store<uint8_t>(kData_Byte_SoundLockCount_t165, static_cast<uint8_t>(index + 1u));
        ::ga2::store<int32_t>(kData_Obj_SoundLockQueue_t165 + index * 4u, self);
        (void)EIntr();
        (void)SleepThread();
    }
    const int32_t pending = ::ga2::load<int32_t>(kData_Word_SndCmd_t185);
    ::ga2::store<int32_t>(kData_Word_SoundLockOwner_t165, self);
    ::ga2::store<uint32_t>(kData_Word_SndArea2_t194 + 4u, second);
    ::ga2::store<uint32_t>(kData_Word_SndArea2_t194, first);
    if (pending != -1)
    {
        (void)print(kData_Str_SndStartError_t185);
        (void)print(kData_Str_SndStartPrevious_t185, sx(::ga2::load<uint32_t>(kData_Word_SndCmd_t185)));
        (void)print(kData_Str_SndStartMustEnd_t185);
    }
    else
    {
        ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, 0x72u);
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
    }
    add32(first);
    add32(second);
    (void)Game_SoundEndCommand_C04224();
    if (::ga2::load<uint8_t>(kData_Byte_SoundLockCount_t165) != ::ga2::load<uint8_t>(kData_Byte_SndQueueRead_t194))
    {
        (void)DIntr();
        const uint32_t read = ::ga2::load<uint8_t>(kData_Byte_SndQueueRead_t194);
        const int32_t waiter = ::ga2::load<int32_t>(kData_Obj_SoundLockQueue_t165 + read * 4u);
        ::ga2::store<uint8_t>(kData_Byte_SndQueueRead_t194, static_cast<uint8_t>(read + 1u));
        (void)EIntr();
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        (void)WakeupThread(static_cast<uint64_t>(static_cast<int64_t>(waiter)));
        ::ga2::g_env.ctx->pc = pc;
    }
    ::ga2::store<uint32_t>(kData_Word_SoundLockOwner_t165, 0xffffffffu);
    return -1;
}
GA2_END_DISC_NS
