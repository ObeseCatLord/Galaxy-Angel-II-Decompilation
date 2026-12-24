#include "ga2gen.h"
#include "w_t244_ms_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    int runW244MsRead()
    {
        using namespace ms244test;
        const int before = counters().failures;
        struct Case { uint32_t capacity; uint64_t offset, count; int32_t result; };
        // Words6 supplies the synthetic file information; its size word is at +4.
        const Case cases[] = {
            {0x20u, 0u, 0x21u, 0}, {0x20u, 0u, 0x100000001ull, 0},
            {0x80u, 0u, 0u, 1}, {0x20u, 0u, 0u, 0},
            {0x80u, 0x20u, 0x40u, 1}, {0x80u, 0x70u, 0x40u, 0},
            {0x80u, 0x100000020ull, 0x40u, 1}
        };
        for (const Case &k : cases)
        {
            World world;
            readOnly();
            seedOpen(1u);
            // Use an idle stream and the same immediate RPC completion path as the C04419 tests.
            put32(kData_State_AxlMs_t205 + 0x1b4u, 2u);
            *mem(kData_Bytes_7ed708_t85 + 2u) = 0u;
            put32(kData_Obj_SifRpcPackets_t175 + 8u, 0u);
            putText(kPath, "dir/a.bin");
            put32(kSelf + 0x94u, kData);
            put32(kSelf + 0x98u, k.capacity);
            put32(kData_Words6, 0x31415926u);
            put32(kData_Words6 + 4u, 0x60u);
            // Synchronous open waits for the IOP to echo the command serial.
            put32(kData_Words6 + 0xcu, 5u);
            int32_t result = -99;
            runServed(world, [&](R5900Context &c, PS2Runtime &rt) {
                result = static_cast<int32_t>(enter<&Axl_MsReadRequest_C04427>(
                    kAddr_Axl_MsReadRequest_C04427, c, rt, {kSelf, kPath, k.offset, k.count}));
            });
            GA2T_CHECK(result == k.result);
            GA2T_CHECK(get32(kEntries + 0x80u) == 0u);
            GA2T_CHECK(get32(kSelf + 0x98u) == k.capacity);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW244MsRead);
}
GA2_END_DISC_NS
