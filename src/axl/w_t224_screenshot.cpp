// t224: AxlFBufSaveScreenShot (the name the assertion-style messages print): checks the work buffer and saves the frame
// buffer of the display through C04656.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t224.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
    uint64_t sxShot224(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    void printShot224(uint32_t format, uint64_t a1 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }
}

// orig zettai 0x00228eb8, mugen-1 0x00242910, mugen-2 0x0022a968, eigou-1 0x0024f610, eigou-2 0x00243980; cluster C04658
// Returns 0 with a message for a work buffer that is not 64 byte aligned or smaller (unsigned, whole register) than
// C04657 asks for. Else waits for the GS and saves the buffer described by the Axl state block: with `second` set, the
// one at +0x14 (page number at +0x20 + 4 * C04653()), else the one at +4 (page number at +0 + 0x20 or 0x24). Frame 0x30.
int32_t AxlFBufSaveScreenShot(uint64_t second, uint32_t buffer, uint64_t size)
{
    uint32_t sbp = 0u, width = 0u, height = 0u, psm = 0u;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x28u, w114::kRa);
        const uint32_t state = Axl_GetStateMember().addr;
        if ((buffer & 0x3fu) != 0u)
        {
            printShot224(kData_Str_ErrorPrefix_t224, kData_Str_ShotName_t224);
            printShot224(kData_Str_ShotAlignment_t224);
            return 0;
        }
        const uint64_t needed = static_cast<uint64_t>(static_cast<int64_t>(Axl_GetStateBufferBytes_C04657(second)));
        if (size < needed)
        {
            printShot224(kData_Str_ErrorPrefix_t224, kData_Str_ShotName_t224);
            printShot224(kData_Str_ShotTooSmall_t224, needed);
            return 0;
        }
        (void)sceGsSyncPath(0u);
        if (second != 0u)
        {
            const uint32_t field = Common_C04653();
            psm = load<uint32_t>(state + 0x14u);
            const uint32_t entry = (field << 2u) + state;
            width = load<uint32_t>(state + 0x18u);
            sbp = load<uint32_t>(entry + 0x20u);
            height = load<uint32_t>(state + 0x1cu);
        }
        else
        {
            const uint32_t offset = Common_C04653() != 0u ? 0x20u : 0x24u;
            psm = load<uint32_t>(state + 4u);
            width = load<uint32_t>(state + 8u);
            sbp = load<uint32_t>(state + offset);
            height = load<uint32_t>(state + 0xcu);
        }
        sbp <<= 5u;
    }
    return Game_SaveScreenShot_C04656(sbp, width, height, sxShot224(psm), buffer, size);
}
GA2_END_DISC_NS
