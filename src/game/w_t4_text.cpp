// AdvMode text display manager update (wave t4).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t4.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001dd3c0, mugen-1 0x001f5a48, mugen-2 0x001dee68, eigou-1 0x001ffe98, eigou-2 0x001f6628; cluster C03562
// AdvMode::CAdvTextDispMgr vtable slot 2 (RTTI, db/vtables.tsv). For each of the four records of 0xa0 bytes from +0x50: steps
// the staged fade object the word at +0x50 names by dt (Game_StepStagedFade); when the word at +0x5c is not 0 and
// Common_IsSlotFlagSet(the word kData_AdvTextSlotFlags_2b68e0, that word) is 0, adds dt to the float at +0x60. v0 is not
// meaningful.
void AdvMode_CAdvTextDispMgr_vfn_2(float dt, gptr<void> self)
{
    uint32_t s0 = self.addr + 0x60u;
    uint32_t s1 = self.addr + 0x5Cu;
    int32_t s2 = 3;
    do
    {
        Game_StepStagedFade(dt, gptr<void>(field<uint32_t>(gptr<void>(s0 - 0x10u), 0)));
        const uint32_t v0 = field<uint32_t>(gptr<void>(s1), 0);
        s1 += 0xA0u;
        if (v0 != 0u)
        {
            if (Common_IsSlotFlagSet(gptr<void>(at<uint32_t>(kData_AdvTextSlotFlags_2b68e0)), static_cast<int32_t>(v0)) == 0u)
                field<float>(gptr<void>(s0), 0) = field<float>(gptr<void>(s0), 0) + dt;
        }
        s2 -= 1;
        s0 += 0xA0u;
    } while (s2 >= 0);
}
GA2_END_DISC_NS
