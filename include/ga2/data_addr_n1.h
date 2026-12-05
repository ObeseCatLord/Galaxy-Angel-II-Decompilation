#pragma once
// Guest addresses of the program's data objects that the first batch of leaf utilities (N1) names, per disc (see
// data_addr.h for the idea: the code is the same on every disc, the data is not). Read from the programs' own address
// loads (lui / addiu pairs) in the functions that use them; the offsets of the members inside each block are the same
// on all five discs (checked against every use), so a block has one address per disc and members are offsets.
//
//   kData_AxlBss         the Axl library's block of static state (flags, vectors, the random generator, slot tables);
//                        members: see src/axl/axl_state.cpp
//   kData_AxlTab         the Axl library's block of static tables (matrices, the screen rectangle)
//   kData_EventModeDefault  the word a bounds-checked accessor returns for an index out of range
//   kData_CurveTable     a table of 16-bit samples read by the interpolating lookup (100 samples per curve)
//   kVtbl_*              virtual tables written into objects by constructors
#include "ga2/disc.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI)
inline constexpr uint32_t kData_AxlBss = 0x007fbaf0u;
inline constexpr uint32_t kData_AxlTab = 0x002cef90u;
inline constexpr uint32_t kData_EventModeDefault = 0x007eb960u;
inline constexpr uint32_t kData_CurveTable = 0x002da408u;
inline constexpr uint32_t kVtbl_CIdxRead = 0x002d3d50u;
inline constexpr uint32_t kVtbl_CEventMode = 0x002d61c0u;
inline constexpr uint32_t kVtbl_CSpaceSoundSourceControlImp = 0x002d4278u;
#elif GA2_DISC_IS(MUGEN_1)
inline constexpr uint32_t kData_AxlBss = 0x00519630u;
inline constexpr uint32_t kData_AxlTab = 0x002eb590u;
inline constexpr uint32_t kData_EventModeDefault = 0x00509480u;
inline constexpr uint32_t kData_CurveTable = 0x002f6c18u;
inline constexpr uint32_t kVtbl_CIdxRead = 0x002f0350u;
inline constexpr uint32_t kVtbl_CEventMode = 0x002f29d8u;
inline constexpr uint32_t kVtbl_CSpaceSoundSourceControlImp = 0x002f0878u;
#elif GA2_DISC_IS(MUGEN_2)
inline constexpr uint32_t kData_AxlBss = 0x007fd770u;
inline constexpr uint32_t kData_AxlTab = 0x002d0a90u;
inline constexpr uint32_t kData_EventModeDefault = 0x007ed5f0u;
inline constexpr uint32_t kData_CurveTable = 0x002dbf88u;
inline constexpr uint32_t kVtbl_CIdxRead = 0x002d5850u;
inline constexpr uint32_t kVtbl_CEventMode = 0x002d7d08u;
inline constexpr uint32_t kVtbl_CSpaceSoundSourceControlImp = 0x002d5d78u;
#elif GA2_DISC_IS(EIGOU_1)
inline constexpr uint32_t kData_AxlBss = 0x00527eb0u;
inline constexpr uint32_t kData_AxlTab = 0x002f9690u;
inline constexpr uint32_t kData_EventModeDefault = 0x00517d10u;
inline constexpr uint32_t kData_CurveTable = 0x00304e98u;
inline constexpr uint32_t kVtbl_CIdxRead = 0x002fe450u;
inline constexpr uint32_t kVtbl_CEventMode = 0x00300c18u;
inline constexpr uint32_t kVtbl_CSpaceSoundSourceControlImp = 0x002fe978u;
#else // EIGOU_2
inline constexpr uint32_t kData_AxlBss = 0x0051aab0u;
inline constexpr uint32_t kData_AxlTab = 0x002ec650u;
inline constexpr uint32_t kData_EventModeDefault = 0x0050a900u;
inline constexpr uint32_t kData_CurveTable = 0x002f7d18u;
inline constexpr uint32_t kVtbl_CIdxRead = 0x002f1410u;
inline constexpr uint32_t kVtbl_CEventMode = 0x002f3a98u;
inline constexpr uint32_t kVtbl_CSpaceSoundSourceControlImp = 0x002f1938u;
#endif
GA2_END_DISC_NS
