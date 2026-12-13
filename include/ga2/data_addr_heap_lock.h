#pragma once

#include "ga2/disc.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI)
inline constexpr uint32_t kData_HeapLockOwner = 0x002d2500u;
#elif GA2_DISC_IS(MUGEN_1)
inline constexpr uint32_t kData_HeapLockOwner = 0x002eeb00u;
#elif GA2_DISC_IS(MUGEN_2)
inline constexpr uint32_t kData_HeapLockOwner = 0x002d4000u;
#elif GA2_DISC_IS(EIGOU_1)
inline constexpr uint32_t kData_HeapLockOwner = 0x002fcc00u;
#else
inline constexpr uint32_t kData_HeapLockOwner = 0x002efbc0u;
#endif
inline constexpr uint32_t kData_HeapLockDepth = kData_HeapLockOwner + 4u;
inline constexpr uint32_t kData_HeapLockSema = kData_HeapLockOwner + 0xf8u;
GA2_END_DISC_NS
