#pragma once

// Shared entry selection for C06955 and C06967 on Zettai and Mugen-2.
#include "ga2gen.h"
#include "ga2/ee.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace t415 {
// The model-bearing variant shifts the relevant object fields by four bytes.
inline uint32_t selectShotParameters(uint32_t self, uint32_t fieldShift,
                                     uint32_t &slotResult, uint32_t &state)
{
    slotResult=Game_GetSlotResult(::ga2::gptr<void>(::ga2::load<uint32_t>(self+0x80u+fieldShift)));
    const uint32_t parameters=::ga2::load<uint32_t>(self+0x64u+fieldShift);
    const uint32_t selected=parameters+(slotResult?0x20u:8u);
    state=::ga2::load<uint32_t>(self+0x94u+fieldShift);
    ::ga2::store<uint32_t>(self+0xa0u+fieldShift,0);
    ::ga2::store<uint32_t>(self+0x90u+fieldShift,state);
    return selected;
}
}
GA2_END_DISC_NS
