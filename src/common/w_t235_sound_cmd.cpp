// The sound command senders without arguments (t235), siblings of the t193 ones (w_t193_sound_cmd.cpp): under the sound
// lock (C04410 / C04409) they start a numbered command (SOUND_StartCommand, inlined) and finish it with C04224. Each
// returns what C04409 returns (the tail call). Names are descriptive: owner and symbols are unknown.
// Frame 0x10 of every one: s0 +0, ra +8.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t218.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    void print235(uint32_t format, uint64_t arg1 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(::ga2::gptr<const char>(format), arg1, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    // With no command pending (-1) the number becomes the pending one with no data; otherwise three diagnostics.
    void start235(uint32_t pending, uint32_t command, uint64_t firstArg)
    {
        if (pending != 0xffffffffu)
        {
            print235(kData_Str_SndStartError_t185, firstArg);
            const uint32_t previous = ::ga2::load<uint32_t>(kData_Word_SndCmd_t185);
            print235(kData_Str_SndStartPrevious_t185, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(previous))));
            print235(kData_Str_SndStartMustEnd_t185);
        }
        else
        {
            ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, command);
            ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
        }
    }

    // j C04409: it leaves ctx->pc at its return address; keep the caller's own.
    int32_t release235()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        const int32_t result = C04409();
        ::ga2::g_env.ctx->pc = pc;
        return result;
    }

    template <bool kClearResetWord>
    int32_t send235(uint32_t command)
    {
        {
            ::ga2::GuestFrame frame(0x10u);
            w114::save(frame, 0x0u, w114::kS0);
            w114::save(frame, 0x8u, w114::kRa);
            (void)C04410();
            const uint32_t pending = ::ga2::load<uint32_t>(kData_Word_SndCmd_t185);
            uint64_t firstArg = 0u;
            if constexpr (kClearResetWord)
            {
                // a1 still holds the pending command at the first print
                firstArg = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(pending)));
                ::ga2::store<uint32_t>(kData_Word_SndResetClear_t218, 0u);
            }
            start235(pending, command, firstArg);
            (void)Game_SoundEndCommand_C04224();
        }
        return release235();
    }
}

// orig zettai 0x00213378, mugen-1 0x0022cba8, mugen-2 0x00214e28, eigou-1 0x002398a8, eigou-2 0x0022dc18; cluster C04313
// Sound command 0x12, no data.
int32_t Game_SoundCommand12_C04313()
{
    return send235<false>(0x12u);
}

// orig zettai 0x00213420, mugen-1 0x0022cc50, mugen-2 0x00214ed0, eigou-1 0x00239950, eigou-2 0x0022dcc0; cluster C04315
// Sound command 0x21, no data. Also clears the word the reset (C04291) clears, before the test of the pending command.
int32_t Game_SoundCommand21_C04315()
{
    return send235<true>(0x21u);
}

// orig zettai 0x002137f8, mugen-1 0x0022d028, mugen-2 0x002152a8, eigou-1 0x00239d28, eigou-2 0x0022e098; cluster C04322
// Sound command 0x2d, no data.
int32_t Game_SoundCommand2D_C04322()
{
    return send235<false>(0x2du);
}

// orig zettai 0x00213ba0, mugen-1 0x0022d3d0, mugen-2 0x00215650, eigou-1 0x0023a0d0, eigou-2 0x0022e440; cluster C04327
// Sound command 0x35, no data.
int32_t Game_SoundCommand35_C04327()
{
    return send235<false>(0x35u);
}

// orig zettai 0x00213c28, mugen-1 0x0022d458, mugen-2 0x002156d8, eigou-1 0x0023a158, eigou-2 0x0022e4c8; cluster C04328
// Sound command 0x36, no data.
int32_t Game_SoundCommand36_C04328()
{
    return send235<false>(0x36u);
}

// orig zettai 0x00213cb0, mugen-1 0x0022d4e0, mugen-2 0x00215760, eigou-1 0x0023a1e0, eigou-2 0x0022e550; cluster C04329
// Sound command 0x38, no data.
int32_t Game_SoundCommand38_C04329()
{
    return send235<false>(0x38u);
}

// orig zettai 0x00213d38, mugen-1 0x0022d568, mugen-2 0x002157e8, eigou-1 0x0023a268, eigou-2 0x0022e5d8; cluster C04330
// Sound command 0x37, no data.
int32_t Game_SoundCommand37_C04330()
{
    return send235<false>(0x37u);
}

// orig zettai 0x00215760, mugen-1 0x0022ef90, mugen-2 0x00217210, eigou-1 0x0023bc90, eigou-2 0x00230000; cluster C04367
// Sound command 0x4b, no data.
int32_t Game_SoundCommand4B_C04367()
{
    return send235<false>(0x4bu);
}

// orig zettai 0x002157e8, mugen-1 0x0022f018, mugen-2 0x00217298, eigou-1 0x0023bd18, eigou-2 0x00230088; cluster C04368
// Sound command 0x4c, no data. The unreferenced four-word getter behind it in the cluster (+0x88) is not written.
int32_t Game_SoundCommand4C_C04368()
{
    return send235<false>(0x4cu);
}

// orig zettai 0x002158a8, mugen-1 0x0022f0d8, mugen-2 0x00217358, eigou-1 0x0023bdd8, eigou-2 0x00230148; cluster C04369
// Sound command 0x4f, no data.
int32_t Game_SoundCommand4F_C04369()
{
    return send235<false>(0x4fu);
}

// orig zettai 0x00215f00, mugen-1 0x0022f730, mugen-2 0x002179b0, eigou-1 0x0023c430, eigou-2 0x002307a0; cluster C04378
// Sound command 0x57, no data.
int32_t Game_SoundCommand57_C04378()
{
    return send235<false>(0x57u);
}

// orig zettai 0x00215f88, mugen-1 0x0022f7b8, mugen-2 0x00217a38, eigou-1 0x0023c4b8, eigou-2 0x00230828; cluster C04379
// Sound command 0x58, no data.
int32_t Game_SoundCommand58_C04379()
{
    return send235<false>(0x58u);
}

// orig zettai 0x00216010, mugen-1 0x0022f840, mugen-2 0x00217ac0, eigou-1 0x0023c540, eigou-2 0x002308b0; cluster C04380
// Sound command 0x5a, no data.
int32_t Game_SoundCommand5A_C04380()
{
    return send235<false>(0x5au);
}

// orig zettai 0x00216098, mugen-1 0x0022f8c8, mugen-2 0x00217b48, eigou-1 0x0023c5c8, eigou-2 0x00230938; cluster C04381
// Sound command 0x59, no data. The unreferenced callback setter behind it in the cluster (+0x88) is not written.
int32_t Game_SoundCommand59_C04381()
{
    return send235<false>(0x59u);
}

// orig zettai 0x00217300, mugen-1 0x00230b30, mugen-2 0x00218db0, eigou-1 0x0023d830, eigou-2 0x00231ba0; cluster C04403
// Sound command 0x6c, no data.
int32_t Game_SoundCommand6C_C04403()
{
    return send235<false>(0x6cu);
}

// orig zettai 0x00217a60, mugen-1 0x00231290, mugen-2 0x00219510, eigou-1 0x0023df90, eigou-2 0x00232300; cluster C04412
// Sound command 0x71, no data.
int32_t Game_SoundCommand71_C04412()
{
    return send235<false>(0x71u);
}
GA2_END_DISC_NS
