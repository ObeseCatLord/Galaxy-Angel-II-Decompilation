// Wave t191, the sound command starter.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    void print191(uint32_t format, uint64_t argument = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), argument, 0u, 0u, 0u, 0u, 0u, 0u);
    }
}

// orig zettai 0x00215350, mugen-1 0x0022eb80, mugen-2 0x00216e00, eigou-1 0x0023b880, eigou-2 0x0022fbf0; cluster C04362
// Starts sound command 0x49: complains when another command is pending (else records it and clears the halfword count),
// appends two zero halfwords (or reports the full buffer), ends the command and tail-calls C04409. Frame 0x10.
int32_t Game_SoundCommand49_C04362()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kRa);
        (void)C04410();
        const int32_t pending = load<int32_t>(kData_Word_SndCmd_t191);
        if (pending != -1)
        {
            print191(kData_Str_SndStartError_t191);
            print191(kData_Str_SndStartPrevious_t191,
                     static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(kData_Word_SndCmd_t191))));
            print191(kData_Str_SndStartMustEnd_t191);
        }
        else
        {
            store<uint32_t>(kData_Word_SndCmd_t191, 0x49u);
            store<uint32_t>(kData_Word_SndCmdCount_t191, 0u);
        }
        if (load<int16_t>(kData_Half_SndCmdFull_t191) == 1)
        {
            print191(kData_Str_SndAddOver_t191);
            print191(kData_Str_SndAddFull_t191);
        }
        else
        {
            const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t191);
            const uint32_t first = kData_Buf_SndCmdData_t191 + (count << 1u);
            const uint32_t second = kData_Buf_SndCmdData_t191 + ((count + 1u) << 1u);
            store<uint32_t>(kData_Word_SndCmdCount_t191, count + 2u);
            store<uint16_t>(first, 0u);
            store<uint16_t>(second, 0u);
        }
        (void)Game_SoundEndCommand_C04224();
    }
    const uint32_t pc = ::ga2::g_env.ctx->pc;
    const int32_t result = C04409();
    ::ga2::g_env.ctx->pc = pc;
    return result;
}
GA2_END_DISC_NS
