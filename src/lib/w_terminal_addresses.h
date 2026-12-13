#pragma once

#include <cstdint>

namespace
{
    constexpr uint32_t kTerminalControls[]{0x8305d0u, 0x54e110u, 0x832250u, 0x55c990u, 0x54f590u};
    constexpr uint32_t kTerminalControl = kTerminalControls[GA2_DISC];
    constexpr uint32_t kTerminalControlUpper = (kTerminalControl + 0x8000u) & 0xffff0000u;
}
