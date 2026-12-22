// Wave t177, game: prints the statistics of the message history manager into the debug text window.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t177.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // lw / addu results are sign-extended into a 64-bit argument register
    uint64_t wide177(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // the listing's unsigned-to-float conversion: a word with bit 31 set is halved (keeping the low bit) and doubled
    float unsignedToFloat177(uint32_t word)
    {
        if (static_cast<int32_t>(word) >= 0)
            return static_cast<float>(static_cast<int32_t>(word));
        const float half = static_cast<float>(static_cast<int32_t>((word & 1u) | (word >> 1u)));
        return half + half;
    }

    bool windowIdle177()
    {
        return ::ga2::load<uint32_t>(kData_TextWindowWordA_t177) == ::ga2::load<uint32_t>(kData_TextWindowWordB_t177);
    }
    void print177(uint32_t format, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t a4 = 0u, float f12 = 0.0f)
    {
        Common_AppendFormattedText_C00291(gptr<void>(kData_TextWindow_t177), gptr<const char>(format), a2, a3, a4, 0u, 0u,
                                          0u, f12, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x001fbb10, mugen-1 0x002150c0, mugen-2 0x001fd5b8, eigou-1 0x00221a38, eigou-2 0x00215e20; cluster C04007
// descriptive name (string "HISTORY MGR INFO:"): while the window's words +0x80 and +0x84 are equal (read again before every
// line) prints the title, the buffer use of the history (+4 object: C04535 of C04536, as unsigned values and percent), the
// line count (self +0x10) and the data count (C04531).
void Game_PrintHistoryInfo_C04007(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x38, 23u);
    w114::save(frame, 0x40, 30u);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x48, w114::kRa);
    const uint32_t used = Axl_GetWord_38(gptr<void>(field<uint32_t>(self, 0x4u)));
    const uint32_t total = Axl_GetWord_2C(gptr<void>(field<uint32_t>(self, 0x4u)));
    if (!windowIdle177())
        return;
    print177(kData_StrHistoryTitle_t177);
    if (!windowIdle177())
        return;
    const float ratio = ::ga2::fdivS(unsignedToFloat177(used), unsignedToFloat177(total));
    const float percent = ratio * ::ga2::floatFromBits(0x42c80000u);
    const uint64_t asDouble = Libgcc_extendsfdf2(percent);
    print177(kData_StrHistoryBuffer_t177, wide177(used), wide177(total), asDouble, percent);
    if (!windowIdle177())
        return;
    print177(kData_StrHistoryLines_t177, wide177(field<uint32_t>(self, 0x10u)));
    if (!windowIdle177())
        return;
    const uint32_t data = Game_GetWord18(gptr<void>(field<uint32_t>(self, 0x4u)));
    print177(kData_StrHistoryData_t177, wide177(data));
}
GA2_END_DISC_NS
