#pragma once
// Guest addresses of the program's data objects that decompiled functions name, per disc. A function's code is the same
// on every disc, its data is not (T1 data map): these are the constants the recompiled code loads with lui/addiu pairs,
// read from the programs. Add an object here when a decompiled function needs it; nothing else holds an address.
//
//   kData_CtypeTable      the C library's character class table, indexed by (signed) character; the bit values are the
//                         usual ones (1 upper, 2 lower, 4 digit, 8 space, 0x10 punct, 0x20 control, 0x40 hex digit,
//                         0x80 blank). The address is table + 1, as the library's functions index it
//   kData_ReentVar        the word holding the pointer to the library's global reentrancy structure (its first word
//                         is errno)
//   kData_EmptyString     a NUL byte used as the "no value" string
//   kData_EmptyStringVar  the word holding that string's address
#include "ga2/disc.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI)
inline constexpr uint32_t kData_CtypeTable = 0x004e51e9u;
inline constexpr uint32_t kData_ReentVar = 0x002d20a0u;
inline constexpr uint32_t kData_EmptyString = 0x002d9678u;
inline constexpr uint32_t kData_EmptyStringVar = 0x002b6538u;
#elif GA2_DISC_IS(MUGEN_1)
inline constexpr uint32_t kData_CtypeTable = 0x00502db9u;
inline constexpr uint32_t kData_ReentVar = 0x002ee6a0u;
inline constexpr uint32_t kData_EmptyString = 0x002f5e88u;
inline constexpr uint32_t kData_EmptyStringVar = 0x002d2a38u;
#elif GA2_DISC_IS(MUGEN_2)
inline constexpr uint32_t kData_CtypeTable = 0x004e6e89u;
inline constexpr uint32_t kData_ReentVar = 0x002d3ba0u;
inline constexpr uint32_t kData_EmptyString = 0x002db1f8u;
inline constexpr uint32_t kData_EmptyStringVar = 0x002b8038u;
#elif GA2_DISC_IS(EIGOU_1)
inline constexpr uint32_t kData_CtypeTable = 0x00511629u;
inline constexpr uint32_t kData_ReentVar = 0x002fc7a0u;
inline constexpr uint32_t kData_EmptyString = 0x00304108u;
inline constexpr uint32_t kData_EmptyStringVar = 0x002e0ab8u;
#else // EIGOU_2
inline constexpr uint32_t kData_CtypeTable = 0x00504249u;
inline constexpr uint32_t kData_ReentVar = 0x002ef760u;
inline constexpr uint32_t kData_EmptyString = 0x002f6f88u;
inline constexpr uint32_t kData_EmptyStringVar = 0x002d3ab8u;
#endif
GA2_END_DISC_NS
