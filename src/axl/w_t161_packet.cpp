// Wave t161, axl: the VIF1 packet state's slot wait (C04591) and restart (C04600) and the default plugin's packet builder
// (C04928, _PlgDefCreatePacket of plg_default/plg_default.c, string evidence).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    // printf with the arguments the listing sets; the other variadic registers hold nothing the format reads
    void print161(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t a4 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, a3, a4, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }
}

// orig zettai 0x00224758, mugen-1 0x0023e1b0, mugen-2 0x00226208, eigou-1 0x0024aeb0, eigou-2 0x0023f220; cluster C04591
// Descriptive name: the state block's slot (index +0x34; negative: 0) is the word +0xc + index * 0x10. With `poll` (whole
// register) non-zero the result is 1 while that word is non-zero; else it waits until another thread or an interrupt clears it
// and returns 0.
int32_t Axl_WaitPacketSlot_C04591(uint64_t poll)
{
    constexpr uint32_t kState = kData_Obj_PktState_t161;
    const int32_t index = load<int32_t>(kState + 0x34u);
    if (index < 0)
        return 0;
    const uint32_t slot = (static_cast<uint32_t>(index) << 4) + kState + 0xcu;
    if (poll != 0u)
        return load<uint32_t>(slot) != 0u ? 1 : 0;
    while (load<uint32_t>(slot) != 0u)
        ::ga2::abi::spin();
    return 0;
}

// orig zettai 0x00224bf8, mugen-1 0x0023e650, mugen-2 0x002266a8, eigou-1 0x0024b350, eigou-2 0x0023f6c0; cluster C04600
// AxlPktRestart (the name its error message carries). Without a suspended transfer (state +0x48 == 0) it prints the error;
// else it clears the flag, restores VIF1's MADR, TADR, ASR0, ASR1 from +0x50 .. +0x5c and writes CHCR = +0x4c | 0x100.
void Axl_PktRestart()
{
    constexpr uint32_t kState = kData_Obj_PktState_t161;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    if (load<uint32_t>(kState + 0x48u) == 0u)
    {
        print161(kData_Str_PktErrorFmt_t161, kData_Str_PktRestartName_t161);
        print161(kData_Str_PktNotSuspend_t161);
        return;
    }
    const uint32_t madr = load<uint32_t>(kState + 0x50u);
    store<uint32_t>(kState + 0x48u, 0u);
    store<uint32_t>(0x10009010u, madr);
    store<uint32_t>(0x10009030u, load<uint32_t>(kState + 0x54u));
    store<uint32_t>(0x10009040u, load<uint32_t>(kState + 0x58u));
    store<uint32_t>(0x10009050u, load<uint32_t>(kState + 0x5cu));
    store<uint32_t>(0x10009000u, load<uint32_t>(kState + 0x4cu) | 0x100u);
}

// orig zettai 0x0023e7c0, mugen-1 0x00258240, mugen-2 0x00240270, eigou-1 0x00264f40, eigou-2 0x002592b0; cluster C04928
// _PlgDefCreatePacket (the function name string of its assert). Builds, in a packet object at the frame base, one batch per
// 0x14 byte record of self +4 (count +0x14) with the emitter the plugin kind selects (the jump table; the same mapping on every
// disc), and returns the number of words written. `flag` is the caller's a2 (whole register) for the first record, 1 after it.
// A kind outside 1 .. 13 asserts (printf, `break`) and goes on. Kind 4 skips records whose first word is not 2, without
// reading the count again. Frame 0x50: packet +0, s0 +0x20, s1 +0x28, s2 +0x30, s3 +0x38, ra +0x40.
int32_t _PlgDefCreatePacket(gptr<void> self, uint32_t base, uint64_t flag)
{
    constexpr uint32_t kBreak = 0x140u; // the same offset on every disc
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kLine = 0x39eu;
#else
    constexpr uint32_t kLine = 0x3a0u;
#endif
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x28, w114::kS1);
    w114::save(frame, 0x20, w114::kS0);
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x38, w114::kS3);
    w114::save(frame, 0x40, w114::kRa);
    const gptr<void> packet(frame.addr());
    const gptr<uint32_t> cursor(frame.addr());
    const uint32_t object = self.addr;
    Sce_Packet_Init(packet, base);
    (void)Sce_Packet_Reset(packet);
    (void)Sce_Packet_OpenTag(packet, 0u);
    uint32_t count = load<uint32_t>(object + 0x14u);
    if (count != 0u)
    {
        uint32_t index = 0u;
        do
        {
            const uint32_t kind = load<uint32_t>(kData_Word_PlgKind_t161) - 1u;
            const uint32_t records = load<uint32_t>(object + 0x4u);
            const uint32_t record = records + index * 0x14u;
            bool reload = true;
            switch (kind)
            {
            case 0u: case 1u: case 2u: case 5u: case 6u: case 7u: case 8u: case 9u: case 10u:
                Axl_BuildVifBatchPacket(cursor, gptr<void>(record), static_cast<uint32_t>(flag));
                break;
            case 3u:
                if (load<uint32_t>(record) == 2u)
                    Axl_BuildVertexUnpackPackets_C04924(packet, gptr<void>(record), flag);
                else
                    reload = false;
                break;
            case 4u:
                Axl_EmitVifVertexBatches(cursor, gptr<void>(record), static_cast<int32_t>(flag));
                break;
            case 11u: case 12u:
                Axl_EmitVifVertexFanBatches(cursor, gptr<void>(record), static_cast<int32_t>(flag));
                break;
            default:
                print161(kData_Str_PlgAssertFmt_t161, kData_Str_PlgDefFile_t161, kLine, kData_Str_PlgDefFunc_t161,
                         kData_Str_PlgDefExpr_t161);
                if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
                {
                    const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
                    ctx->pc = kAddr__PlgDefCreatePacket + kBreak;
                    ctx->in_delay_slot = false;
                    ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
                    ctx->pc = savedPc;
                }
                break;
            }
            if (reload)
                count = load<uint32_t>(object + 0x14u);
            ++index;
            flag = 1u;
        } while (index < count);
    }
    (void)Sce_Packet_AlignQw(packet);
    return static_cast<int32_t>(load<uint32_t>(frame.addr()) - load<uint32_t>(frame.addr() + 4u)) >> 2;
}

GA2_END_DISC_NS
