// Wave t163, game: the script command printer (C03261).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t163.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    inline uint64_t sx163s(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void printScript163(uint32_t format, uint64_t a1, uint64_t a2)
    {
        Libc_printf(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x001cdf30, mugen-1 0x001e5a38, mugen-2 0x001cf9d0, eigou-1 0x001ef978, eigou-2 0x001e6618; cluster C03261
// descriptive name (the formats "SCRIPT %s", "RMB    %d-%d", "NEXT   %d"): prints the command record at self by its kind word:
// 0 the text at +4, 1 the halves of the word at +4 (arithmetic high half, low half), 3 that word; other kinds print nothing.
void Game_PrintScriptCommand_C03261(gptr<void> self)
{
    const int32_t kind = static_cast<int32_t>(::ga2::load<uint32_t>(self.addr));
    if (kind == 1)
    {
        const uint32_t word = ::ga2::load<uint32_t>(self.addr + 4u);
        printScript163(kData_Str_Rmb_t163, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word) >> 16)),
                       word & 0xFFFFu);
    }
    else if (kind >= 2)
    {
        if (kind == 3)
        {
            ::ga2::GuestFrame frame(0x10u);
            w114::save(frame, 0x00, w114::kRa);
            printScript163(kData_Str_Next_t163, sx163s(::ga2::load<uint32_t>(self.addr + 4u)), 0u);
        }
    }
    else if (kind == 0)
        printScript163(kData_Str_Script_t163, sx163s(self.addr + 4u), 0u);
}
GA2_END_DISC_NS
