#pragma once

#include "ga2/disc.h"
#include "runtime/ga2_abi.h"

#include <span>

GA2_BEGIN_DISC_NS
namespace pad_host
{
    // Only the live ELF override activates this. Synthetic worlds exercise the EE routines.
    void restore(PS2Runtime &runtime, std::span<const uint32_t> addresses);
    bool useHost(uint32_t address);
    void detachForTest(PS2Runtime &runtime);
}
GA2_END_DISC_NS
