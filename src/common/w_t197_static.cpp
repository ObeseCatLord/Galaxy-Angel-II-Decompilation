// t197: the static initialiser/finaliser calls of the three debug draw modules.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t197.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;

// orig zettai 0x001a6848, mugen-1 0x001b5aa8, mugen-2 0x001a82e8, eigou-1 0x001bbf20, eigou-2 0x001b6968; cluster C02648
// Clears one word when called with initialize == 1 for priority 0xffff (both compared as whole registers).
void Common_StaticClear_C02648(uint64_t initialize, uint64_t priority)
{
    if (priority == 0xffffu && initialize == 1u)
        at<uint32_t>(kData_Word_DebugDrawA_t197) = 0u;
}

// orig zettai 0x001aa370, mugen-1 0x001b9698, mugen-2 0x001abe10, eigou-1 0x001bfb10, eigou-2 0x001ba558; cluster C02687
void Common_StaticClear_C02687(uint64_t initialize, uint64_t priority)
{
    if (priority == 0xffffu && initialize == 1u)
        at<uint32_t>(kData_Word_DebugDrawB_t197) = 0u;
}

// orig zettai 0x001bb7a0, mugen-1 0x001cac48, mugen-2 0x001bd240, eigou-1 0x001d1f10, eigou-2 0x001cbde0; cluster C02768
void Common_StaticClear_C02768(uint64_t initialize, uint64_t priority)
{
    if (priority == 0xffffu && initialize == 1u)
        at<uint32_t>(kData_Word_DebugDrawC_t197) = 0u;
}
GA2_END_DISC_NS
