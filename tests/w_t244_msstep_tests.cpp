#include "ga2gen.h"
#include "w_t244_ms_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    int runW244MsStep()
    {
        using namespace ms244test;
        const int before = counters().failures;
        struct Case
        {
            uint32_t state, entryState, flags, canOpen, pending, mode, size, capacity;
            uint32_t expected, written;
        };
        const Case cases[] = {
            {0u, 0u, 0u, 0u, 0u, 2u, 0u, 0x80u, 0u, 1u},
            {0u, 0u, 0u, 1u, 0u, 2u, 0u, 0x80u, 1u, 1u},
            {1u, 2u, 0u, 1u, 0u, 2u, 0u, 0x80u, 1u, 1u},
            {1u, 3u, 0u, 1u, 1u, 2u, 0u, 0x80u, 2u, 1u},
            {1u, 3u, 0u, 1u, 1u, 2u, 0x90u, 0x80u, 7u, 3u},
            {1u, 1u, 1u, 1u, 0u, 2u, 0u, 0x80u, 0u, 1u},
            {1u, 1u, 0u, 1u, 0u, 2u, 0u, 0x80u, 7u, 3u},
            {2u, 3u, 0u, 1u, 1u, 2u, 0x40u, 0x80u, 2u, 1u},
            {2u, 3u, 0u, 1u, 0u, 2u, 0x40u, 0x80u, 3u, 1u},
            {3u, 4u, 0u, 1u, 1u, 2u, 0x40u, 0x80u, 3u, 1u},
            {3u, 1u, 0u, 0u, 0u, 2u, 0x40u, 0x80u, 4u, 1u},
            {4u, 0u, 0u, 0u, 0u, 2u, 0x40u, 0x80u, 4u, 1u},
            {4u, 0u, 0u, 1u, 0u, 2u, 0x40u, 0x80u, 5u, 1u},
            {5u, 2u, 0u, 1u, 0u, 2u, 0x40u, 0x80u, 5u, 1u},
            {5u, 3u, 0u, 1u, 0u, 0u, 0u, 0x80u, 6u, 2u},
            {5u, 3u, 0u, 1u, 0u, 2u, 0x40u, 0x80u, 6u, 2u},
            {5u, 1u, 1u, 1u, 0u, 2u, 0u, 0x80u, 4u, 1u},
            {5u, 1u, 0u, 1u, 0u, 2u, 0u, 0x80u, 7u, 3u},
            {6u, 0u, 0u, 1u, 0u, 2u, 0u, 0x80u, 6u, 2u},
            {7u, 0u, 0u, 1u, 0u, 2u, 0u, 0x80u, 7u, 3u},
            {8u, 0u, 0u, 1u, 0u, 2u, 0u, 0x80u, 8u, 1u},
            {0xffffffffu, 0u, 0u, 1u, 0u, 2u, 0u, 0x80u, 0xffffffffu, 1u}
        };
        for (const Case &k : cases)
        {
            World world;
            readOnly();
#ifdef runNative
            for (uint32_t i = 0u; i < 8u; ++i)
                GA2T_CHECK(get32(kTables[GA2_DISC] + i * 4u) == kSteps[GA2_DISC] + kTargets[i]);
#endif
            seedOpen(1u);
            seedTable();
            GA2T_CHECK(kData_MsStepTable_t244 == kTables[GA2_DISC]);
            put32(kSelf, k.flags);
            put32(kSelf + 4u, k.state);
            put32(kSelf + 8u, k.mode);
            put32(kSelf + 0xcu, 0x00070000u);
            put32(kSelf + 0x10u, kOut);
            putText(kSelf + 0x14u, "dir/a.bin");
            putText(kSelf + 0x9cu, "dir/b.bin");
            put32(kSelf + 0x94u, 0x20u);
            put32(kSelf + 0x98u, k.size);
            put32(kSelf + 0x11cu, 0x20u);
            put32(kSelf + 0x120u, k.size);
            put32(kOut + 0x94u, kData);
            put32(kOut + 0x98u, k.capacity);
            put32(kOut + 0x9cu, 0xdeadbeefu);
            put32(kEntries + 0x80u, k.entryState);
            put32(kEntries + 0x88u, 0x31415926u);
            put32(kEntries + 0x8cu, 0x60u);
            put32(kData_State_AxlMs_t205 + 0x1ccu, k.canOpen ? 0xffffffffu : 0u);
            put32(kData_State_AxlMs_t205 + 0x1d0u, k.pending ? 0u : 0xffffffffu);
            putText(kData_MsStepOpenMessage_t244, "O[%s];");
            uint32_t result = 0xdeadbeefu;
            runServed(world, [&](R5900Context &c, PS2Runtime &rt) {
                result = static_cast<uint32_t>(enter<&Axl_MsStepRequest_C04426>(
                    kAddr_Axl_MsStepRequest_C04426, c, rt, {kSelf}));
            });
            GA2T_CHECK(result == k.expected);
            GA2T_CHECK(get32(kOut + 0x9cu) == k.written);
            if (k.state != 0xffffffffu)
                GA2T_CHECK(get32(kSelf + 4u) == k.expected);
            if (k.state == 1u && k.entryState == 3u && k.size == 0u)
                GA2T_CHECK(get32(kSelf + 0x94u) == 0u && get32(kSelf + 0x98u) == 0x60u);
            if (k.state == 5u && k.entryState == 3u)
            {
                GA2T_CHECK(get32(kOut) == (k.mode == 0u ? 1u : 0u));
                GA2T_CHECK(get32(kOut + 0x84u) == 0u && get32(kOut + 0x88u) == 0x60u);
                GA2T_CHECK(get32(kOut + 0x8cu) == (k.size ? 0x20u : 0u));
                GA2T_CHECK(get32(kOut + 0x90u) == (k.size ? k.size : 0x60u));
                if (k.mode == 0u)
                    GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(kOut + 4u)), "dir/b.bin") == 0);
                else
                    GA2T_CHECK(get32(kOut + 4u) == 0x31415926u);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW244MsStep);
}
GA2_END_DISC_NS
