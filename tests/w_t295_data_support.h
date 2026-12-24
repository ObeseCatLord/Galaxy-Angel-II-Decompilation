// t295: one synthetic named file and one free load record.
#pragma once
#include "w_t181_support.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_n5_a.h"

GA2_BEGIN_DISC_NS
namespace t295test
{
    using namespace ::t115test;
    constexpr uint32_t path = 0x951000u, source = 0x970000u, header = 0x971000u;
    constexpr uint32_t entry = 0x972000u, record = 0x973000u, filename = 0x974000u;
    inline void namedFile()
    {
        std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
        std::memset(mem(record), 0, 0xbcu);
        std::memset(mem(source), 0, 0x190u);
        std::memcpy(mem(path), "map", 4u);
        std::memcpy(mem(filename), "map", 4u);
        put32(kData_NamedTables + 4u, header);
        put32(kData_NamedTables + 8u, entry);
        put32(kData_NamedTables + 0xcu, source);
        put32(kData_NamedTables + 0x24u, 1u);
        put32(header + 4u, 1u);
        put32(entry, filename);
        put32(entry + 4u, 0u);
        put32(entry + 8u, 0x190u);
        put32(entry + 0xcu, 0u);
        put32(source + 4u, 0x100u);
        put32(source + 8u, 1u);
        put32(source + 0x104u, 0x90u);
        put32(source + 0x108u, 2u);
        put32(kData_List_FreeLoads_t216, 1u);
        put32(kData_List_FreeLoads_t216 + 4u, record);
        put32(kData_List_FreeLoads_t216 + 8u, record);
        put32(kData_List_DoneLoads_t216, 0u);
        put32(kData_List_DoneLoads_t216 + 4u, 0u);
        put32(kData_List_DoneLoads_t216 + 8u, 0u);
        put32(kData_Hook_PathLoad_t216, 0u);
        put32(kData_Ptr_FileStream_t237, 0u);
        put32(kData_GlobalObjectPtr, 0u);
        put32(kData_Flag1CC, 0xffffffffu);
        put32(kData_Flag1D0, 0xffffffffu);
        put32(kData_Word_TextFd_t205, 0xffffffffu);
    }
}
GA2_END_DISC_NS
