#include "ga2gen.h"
#include "ga2/data_addr_n6_f.h"
#include "w_t162_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    int runW244MsInfo()
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        using ::ga2::load;
        const int before = counters().failures;
        t162test::World world;
        GA2T_CHECK(world.env.ok);
        if (!world.env.ok)
            return counters().failures - before;
        constexpr uint32_t table = 0xa10000u, entry = table + 0xb8u, dst = 0xa11000u;
        constexpr uint64_t handle = 0xffffffff80010001ull;
        const gptr<void> out(dst);
        put32(kData_MsFileBlock_7f6400 + 0x1a8u, table);
        put32(kData_MsFileBlock_7f6400 + 0x1acu, 2u);
        put32(entry + 0x84u, 0x80010001u);
        put32(entry + 0x80u, 4u);
        put32(dst, 77u);
        GA2T_CHECK(Axl_CopyMsFileInfo_C04437(handle, out) == 0u);
        GA2T_CHECK(Axl_CopyMsFileInfo_C04437(2u, out) == 0u);
        GA2T_CHECK(load<uint32_t>(dst) == 77u);
        put32(entry + 0x80u, 3u);
        put32(entry, 0x00636261u);
        put32(entry + 0x88u, 0xabcdef01u);
        put32(entry + 0x8cu, 0x80000002u);
        put32(entry + 0xa4u, 0u);
        put32(dst + 4u, 0xffffffffu);
        put32(dst + 8u, 23u);
        put32(dst + 0x84u, 99u);
        GA2T_CHECK(Axl_CopyMsFileInfo_C04437(handle, out) == 1u);
        GA2T_CHECK(load<uint32_t>(dst) == 1u && load<uint32_t>(dst + 4u) == 0x00636261u);
        GA2T_CHECK(load<uint32_t>(dst + 8u) == 23u && load<uint32_t>(dst + 0x84u) == 0u);
        GA2T_CHECK(load<uint32_t>(dst + 0x88u) == 0x80000002u);
        put32(entry + 0xa4u, 2u);
        put32(dst + 0x84u, 7u);
        put32(dst + 0x88u, 9u);
        GA2T_CHECK(Axl_CopyMsFileInfo_C04437(handle, out) == 1u);
        GA2T_CHECK(load<uint32_t>(dst) == 0u && load<uint32_t>(dst + 4u) == 0xabcdef01u);
        GA2T_CHECK(load<uint32_t>(dst + 0x84u) == 0u && load<uint32_t>(dst + 0x88u) == 0x80000002u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW244MsInfo);
}
GA2_END_DISC_NS
