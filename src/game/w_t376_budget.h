// Repair budget calculation shared by the scene routine and its synthetic checks.
#pragma once
#include "ga2/fpu.h"
#include <cstdint>

namespace t376 {
struct RepairBudget { uint32_t remaining; uint32_t left; uint32_t partial; };
inline RepairBudget applyRepairBudget(int32_t ticks, int32_t total, int32_t left, float rate)
{
    const int32_t difference=static_cast<int32_t>(static_cast<uint32_t>(total)-static_cast<uint32_t>(left));
    const int32_t budget=::ga2::cvtWS(static_cast<float>(difference)*rate);
    if(ticks<budget) {
        const int32_t advance=::ga2::cvtWS(::ga2::fdivS(static_cast<float>(ticks),rate));
        return {0,static_cast<uint32_t>(left)+static_cast<uint32_t>(advance),1};
    }
    return {static_cast<uint32_t>(ticks)-static_cast<uint32_t>(budget),static_cast<uint32_t>(total),0};
}
}
