// t204: three sound command senders without data (the family of the t185/t193 senders), the sound stream object's set up,
// shut down and restart, the CD stream stop and a panel slot retirement. No symbols: the names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t204.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx204s(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void print204s(uint32_t format, uint64_t arg1 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), arg1, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    // jal / j to a callee that leaves ctx->pc at its return address: keep the caller's own.
    int32_t release204s()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        const int32_t result = C04409();
        ::ga2::g_env.ctx->pc = pc;
        return result;
    }

    // Under the sound lock: start command `command` (diagnostics instead when another one is pending) without data and
    // finish it.
    int32_t sendBare204(uint32_t command)
    {
        {
            ::ga2::GuestFrame frame(0x10u);
            w114::save(frame, 0u, w114::kS0);
            w114::save(frame, 8u, w114::kRa);
            (void)C04410();
            const uint32_t pending = load<uint32_t>(kData_Word_SndCmd_t185);
            if (pending != 0xffffffffu)
            {
                print204s(kData_Str_SndStartError_t185);
                print204s(kData_Str_SndStartPrevious_t185, sx204s(load<uint32_t>(kData_Word_SndCmd_t185)));
                print204s(kData_Str_SndStartMustEnd_t185);
            }
            else
            {
                store<uint32_t>(kData_Word_SndCmd_t185, command);
                store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
            }
            (void)Game_SoundEndCommand_C04224();
        }
        return release204s();
    }

    uint64_t remote204(uint64_t a2)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(sceSdRemote(1u, 0x8020u, a2, w114::reg(7u), w114::reg(8u),
                                                                      w114::reg(9u), w114::reg(10u), w114::reg(11u))));
    }
}

// orig zettai 0x002131e0, mugen-1 0x0022ca10, mugen-2 0x00214c90, eigou-1 0x00239710, eigou-2 0x0022da80; cluster C04310
// descriptive name: sends the sound command 0xA without data. Frame 0x10, ends in a jump to the lock release.
int32_t Game_SoundCommandA_C04310()
{
    return sendBare204(0xau);
}

// orig zettai 0x00213268, mugen-1 0x0022ca98, mugen-2 0x00214d18, eigou-1 0x00239798, eigou-2 0x0022db08; cluster C04311
// descriptive name: sends the sound command 0xB without data.
int32_t Game_SoundCommandB_C04311()
{
    return sendBare204(0xbu);
}

// orig zettai 0x002141d0, mugen-1 0x0022da00, mugen-2 0x00215c80, eigou-1 0x0023a700, eigou-2 0x0022ea70; cluster C04338
// descriptive name: sends the sound command 0x3C without data.
int32_t Game_SoundCommand3C_C04338()
{
    return sendBare204(0x3cu);
}

// orig zettai 0x002453e8, mugen-1 0x0025efe8, mugen-2 0x00246e98, eigou-1 0x0026bd00, eigou-2 0x00260058; cluster C05060
// descriptive name: sets up the sound stream object `self` with two IOP buffers (`size` bytes and 0x800 bytes), clears
// them, reads the six SPU2 addresses (+0x60..+0x74) and starts it. eigou-1 takes fixed IOP addresses when the word of
// its flag is not zero. Returns 1, or 0 when an allocation is negative. Frame 0x20.
// The registers after the named arguments of the sceSdRemote, C07269 and C05075 calls are passed on as they are.
int32_t Game_SoundStreamInit_C05060(gptr<void> self, uint32_t a1, uint32_t a2, uint32_t size)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t object = self.addr;
    store<uint32_t>(object + 0x34u, a1);
    store<uint32_t>(object + 0x40u, a2);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t fixed = load<uint32_t>(kData_Flag_SoundFixedIop_t204);
#endif
    for (const uint32_t offset : {0x0u, 0x30u, 0x38u, 0x3cu, 0x44u, 0x58u})
        store<uint32_t>(object + offset, 0u);
    store<uint32_t>(object + 0x4cu, size);
    store<uint32_t>(object + 0x50u, 0u);
    store<uint32_t>(object + 0x54u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t ring = fixed != 0u ? 0x28900u + fixed : sceSifAllocIopHeap_C05928(size);
#else
    const uint32_t ring = sceSifAllocIopHeap_C05928(size);
#endif
    store<uint32_t>(object + 0x48u, ring);
    if (load<int32_t>(object + 0x48u) < 0)
        return 0;
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t again = load<uint32_t>(kData_Flag_SoundFixedIop_t204);
    const uint32_t zeroes = again != 0u ? 0x28100u + again : sceSifAllocIopHeap_C05928(0x800u);
#else
    const uint32_t zeroes = sceSifAllocIopHeap_C05928(0x800u);
#endif
    store<uint32_t>(object + 0x5cu, zeroes);
    if (static_cast<int32_t>(zeroes) < 0)
        return 0;
    (void)Libc_memset(gptr<void>(kData_Buf_StreamZero_t204), 0, 0x800u);
    (void)Common_SifDmaSendAndWait_C05072(load<uint32_t>(object + 0x5cu), kData_Buf_StreamZero_t204, 0x800);

    const auto half = [](uint64_t v) { return static_cast<uint32_t>(static_cast<int32_t>(static_cast<uint32_t>(v)) >> 1); };
    uint64_t result = remote204(0x1180u);
    store<uint32_t>(object + 0x60u, half(result));
    result = remote204(0x1280u);
    store<uint32_t>(object + 0x68u, half(result));
    result = remote204(0x1181u);
    store<uint32_t>(object + 0x64u, half(result));
    result = remote204(0x1281u);
    uint32_t core = load<uint16_t>(object + 4u);
    store<uint32_t>(object + 0x6cu, half(result));
    result = remote204(core | 0xf80u);
    core = load<uint16_t>(object + 4u);
    store<uint32_t>(object + 0x70u, static_cast<uint32_t>(result));
    result = remote204(core | 0x1080u);
    store<uint32_t>(object + 0x74u, static_cast<uint32_t>(result));
#if GA2_DISC_IS(EIGOU_1)
    (void)C05075(self, 0u, w114::reg(6u), w114::reg(7u), w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));
#else
    (void)C07269(self.addr, 0u, 0u, w114::reg(7u), w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));
    (void)C05075(self, 0x7fffu, w114::reg(6u), w114::reg(7u), w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));
#endif
    return 1;
}

// orig zettai 0x00245550, mugen-1 0x0025f150, mugen-2 0x00247000, eigou-1 0x0026be88, eigou-2 0x002601c0; cluster C05061
// descriptive name: frees the stream object's two IOP buffers (eigou-1: not when its fixed-address flag is set). Returns 1.
int32_t Game_SoundStreamFree_C05061(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    if (load<uint32_t>(kData_Flag_SoundFixedIop_t204) != 0u)
        return 1;
#endif
    (void)Sce_RpcCallWordForward_C05931(load<uint32_t>(self.addr + 0x48u));
    (void)Sce_RpcCallWordForward_C05931(load<uint32_t>(self.addr + 0x5cu));
    return 1;
}

// orig zettai 0x00245690, mugen-1 0x0025f290, mugen-2 0x00247140, eigou-1 0x0026bfd0, eigou-2 0x00260300; cluster C05065
// descriptive name: restarts the stream and clears its progress words. Returns the restart's result. Frame 0x10.
int32_t Game_SoundStreamReset_C05065(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    const int32_t result = Game_SoundStreamRestart_C05062(self);
    for (const uint32_t offset : {0x54u, 0x0u, 0x30u, 0x38u, 0x3cu, 0x44u, 0x58u, 0x50u})
        store<uint32_t>(self.addr + offset, 0u);
    return result;
}

// orig zettai 0x001d8428, mugen-1 0x001f09c0, mugen-2 0x001d9ed0, eigou-1 0x001fabb8, eigou-2 0x001f15a0; cluster C03459
// descriptive name: retires the panel slot whose word +8 is `id` with `bits`; nothing when there is none. Frame 0x20.
void Game_RetirePanelSlotById_C03459(gptr<void> self, int32_t id, uint64_t bits)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const int32_t index = Game_FindSlotIndexByWord8(self, id);
    if (index >= 0)
        Game_RetirePanelSlot_C03421(self, static_cast<uint32_t>(index), bits);
}

// orig zettai 0x0024d538, mugen-1 0x00267138, mugen-2 0x0024efe8, eigou-1 0x00273eb0, eigou-2 0x002681a8; cluster C05228
// descriptive name: stops the CD stream (command 7) after clearing the busy word; prints first at a positive message
// level. Frame 0x10.
int32_t Game_CdStreamStop_C05228()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const int32_t level = load<int32_t>(kData_Word_CdVerbose_t173);
    store<uint32_t>(kData_Word_StreamBusy_t204, 0u);
    if (level > 0)
        print204s(kData_Str_CdStreamStop_t204);
    return sceCdStream(0u, 0u, 0u, 7u, sx204s(kData_Obj_CdStreamMode_t204));
}
GA2_END_DISC_NS
