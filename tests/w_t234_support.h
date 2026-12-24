#pragma once
// t234 test support: the fixed addresses, the per-case reset and the handle tables.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t183.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t234.h"
#include "w_t213_support.h"

#include <cstring>
#include <functional>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace t234test
{
    using ::ga2::gptr;
    using namespace t213test;

    constexpr uint32_t kW = 0x00630000u;
    constexpr uint32_t kList = kW + 0x100u, kSentinel = kW + 0x200u, kObject = kW + 0x300u, kVt = kW + 0x400u,
                       kRecord = kW + 0x1000u, kClumpA = kW + 0x3000u, kClumpB = kW + 0x3100u, kHeadA = kW + 0x3200u,
                       kRecA = kW + 0x3300u, kRecB = kW + 0x3380u, kPoolA = kW + 0x4000u, kPoolB = kW + 0x5000u,
                       kFlagged = kW + 0x6000u, kTreeSelf = kW + 0x7000u, kTab = kW + 0x8000u, kFirst = kW + 0xa000u,
                       kGens = kW + 0xa100u, kTreeObject = kW + 0xa200u, kTreeNode = kW + 0xa300u,
                       kTreeVt = kW + 0xa400u, kTaskWord = kW + 0xb000u, kTables = kW + 0xc000u,
                       kOther = kW + 0xf000u;

    inline uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // Every seed starts here: origcheck's run of the original gets the program's read-only data, on both sides.
    inline void begin()
    {
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        std::memset(mem(kW), 0, 0x10000u);
    }

    inline void seedHandles()
    {
        put32(kTables + 4u, kTables + 0x1000u);
        put32(kTables + 8u, kTables + 0x1010u);
        put32(kTables + 0x14u, kTables + 0x1100u);
        put32(kTables + 0x18u, kTables + 0x1110u);
        put32(kTables + 0x20u, kTables + 0x1200u);
        put32(kTables + 0x24u, kTables + 0x1200u);
        put32(kTables + 0x28u, kTables + 0x1210u);
        put32(kTables + 0x2cu, kTables + 0x1220u);
        put32(kData_Ptr_HandleTables_t105, kTables);
        put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
    }

    constexpr uint32_t kNodeOwner = kW + 0xf800u; // owner word given with CG nodes
}
GA2_END_DISC_NS
