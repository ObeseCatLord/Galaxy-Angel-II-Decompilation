// t244: selector branches and the pool semaphore descriptor.
#include "ga2gen.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t6.h"
#include "test_support.h"
#include "w_t169_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kStackState244 = 0x01f00000u, kBufState244 = 0x00c00000u;
        constexpr uint32_t multiStates[] = {0x2cf840u, 0x2ebe40u, 0x2d1340u, 0x2f9f40u, 0x2ecf00u};
        constexpr uint32_t multiTables[] = {0x2ecef0u, 0x30a690u, 0x2eeb90u, 0x318f00u, 0x30bb20u};
        constexpr uint32_t multiFlags[] = {0x2cef90u, 0x2eb590u, 0x2d0a90u, 0x2f9690u, 0x2ec650u};
        constexpr uint32_t skinStates[] = {0x2cf8c0u, 0x2ebec0u, 0x2d13c0u, 0x2f9fc0u, 0x2ecf80u};
        constexpr uint32_t skinTables[] = {0x2ed5c0u, 0x30ad60u, 0x2ef260u, 0x3195d0u, 0x30c1f0u};
        constexpr uint32_t skinCompare[] = {0x2cf7ccu, 0x2ebdccu, 0x2d12ccu, 0x2f9eccu, 0x2ece8cu};
        constexpr uint32_t poolHandlers[] = {0x2cf778u, 0x2ebd78u, 0x2d1278u, 0x2f9e78u, 0x2ece38u};
        constexpr uint32_t poolAs[] = {0x7fe0b8u, 0x51bbf8u, 0x7ffd38u, 0x52a478u, 0x51d078u};
        constexpr uint32_t poolBs[] = {0x7fe0c0u, 0x51bc00u, 0x7ffd40u, 0x52a480u, 0x51d080u};

        uint32_t readState244(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, mem(a), 4);
            return v;
        }
        void writeState244(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }

        void setupState244()
        {
            installArena();
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(kStackState244);
            writeState244(kData_StateBlock_7f8d20 + 0x30u, 0u);
            writeState244(kData_StateBlock_7f8d20 + 0x64u, kBufState244);
        }

        void checkSelector244(bool skin, uint32_t row, uint32_t cached, uint32_t expected, bool submit)
        {
            setupState244();
            const uint32_t state = skin ? skinStates[GA2_DISC] : multiStates[GA2_DISC];
            const uint32_t table = skin ? skinTables[GA2_DISC] : multiTables[GA2_DISC];
            const uint32_t flags = multiFlags[GA2_DISC];
            writeState244(table, 0x00123450u);
            writeState244(table + 4u, 0x006789a0u);
            writeState244(table + 8u, 0x00abcde0u);
            writeState244(kStackState244 - 0x30u + 8u, 0x00fedcb0u);
            writeState244(state + 8u, row);
            writeState244(state + 0xcu, skin ? 0x11223344u : cached);
            if (skin)
                writeState244(skinCompare[GA2_DISC], cached);
            writeState244(flags, 0xffffffffu);
            writeState244(kData_Word_7fb7c8, 0x55667788u);
            writeState244(kData_AxlBss - 0x20u, 0x11111111u);
            writeState244(kData_AxlBss - 0x1cu, 0x22222222u);
            const int32_t result = skin ? Axl_SelectSkinPacket_C04979() : Axl_SelectMultiTexPacket_C04955();
            GA2T_CHECK(result == 1);
            GA2T_CHECK(readState244(state + 0xcu) == (submit ? expected : (skin ? 0x11223344u : cached)));
            GA2T_CHECK(readState244(kData_Word_7fb7c8) == (submit ? 0u : 0x55667788u));
            GA2T_CHECK(readState244(kData_AxlBss - 0x20u) == (submit ? 0u : 0x11111111u));
            GA2T_CHECK(readState244(kData_AxlBss - 0x1cu) == (submit ? 0xffffffffu : 0x22222222u));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t keep = 0xfffffff3u;
#else
            constexpr uint32_t keep = 0xffffffe3u;
#endif
            GA2T_CHECK(readState244(flags) == (submit && !skin ? keep : 0xffffffffu));
            if (submit)
            {
                GA2T_CHECK(readState244(kBufState244) == 0x50000000u);
                GA2T_CHECK(readState244(kBufState244 + 4u) == expected);
                GA2T_CHECK(readState244(kData_StateBlock_7f8d20 + 0x64u) == kBufState244 + 0x10u);
            }
            else
                GA2T_CHECK(readState244(kData_StateBlock_7f8d20 + 0x64u) == kBufState244);
        }
    }

    int runW244Selectors()
    {
        const int before = counters().failures;
        checkSelector244(false, 0u, 0x00123450u, 0x00123450u, false);
        checkSelector244(false, 1u, 0u, 0x006789a0u, true);
        checkSelector244(false, 2u, 0u, 0x00abcde0u, true);
        checkSelector244(false, 3u, 0u, 0u, false);
        checkSelector244(true, 0u, 0x00123450u, 0x00123450u, false);
        checkSelector244(true, 1u, 0u, 0x006789a0u, true);
        // The third skin word comes from the existing stack, not the table.
        checkSelector244(true, 2u, 0u, 0x00fedcb0u, true);
        checkSelector244(true, 3u, 0u, 0u, false);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW244Selectors);

    int runW244PoolInterrupt()
    {
        const int before = counters().failures;
        setupState244();
        writeState244(poolHandlers[GA2_DISC], 0u);
        writeState244(poolAs[GA2_DISC], 0x12345678u);
        Axl_InitPoolInterrupt_C04832();
        GA2T_CHECK(readState244(poolAs[GA2_DISC]) == 0x12345678u);
        GA2T_CHECK(readState244(poolHandlers[GA2_DISC]) == 0u);

        // Use the kernel's synthetic runtime for the initialization path.
        const ::ga2::Env oldEnv = ::ga2::g_env;
        uint8_t *const oldArena = ::ga2::g_arena;
        {
            PS2Runtime runtime;
            const bool ready = runtime.memory().initialize();
            GA2T_CHECK(ready);
            if (ready)
            {
                uint8_t *const ram = runtime.memory().getRDRAM();
                R5900Context initial{};
                auto &scheduler = runtime.eeScheduler();
                scheduler.reset(ram, initial);
                scheduler.bindMainContextForSyscall(initial, ram);
                R5900Context *const ctx = scheduler.currentContext();
                GA2T_CHECK(ctx != nullptr);
                if (ctx)
                {
                    ::ga2::g_arena = ram;
                    ::ga2::g_env.rdram = ram;
                    ::ga2::g_env.runtime = &runtime;
                    ::ga2::g_env.ctx = ctx;
                    ctx->r[29] = _mm_cvtsi64_si128(kStackState244);
                    ctx->cop0_status = 0u;
                    const uint32_t h = poolHandlers[GA2_DISC];
                    writeState244(h, 0xffffffffu);
                    writeState244(h - 8u, 0x55555555u);
                    writeState244(h + 4u, 0xffffffffu);
                    writeState244(poolAs[GA2_DISC], 0x77777777u);
                    writeState244(poolBs[GA2_DISC], 0x88888888u);
                    writeState244(kStackState244 - 0x30u, 0u); // semaphore attribute
                    Axl_InitPoolInterrupt_C04832();
                    const int32_t sema = static_cast<int32_t>(readState244(h + 4u));
                    const auto *entry = scheduler.semaphore(sema);
                    GA2T_CHECK(entry != nullptr);
                    if (entry)
                        GA2T_CHECK(entry->maxCount == 1 && entry->count == 0);
                    GA2T_CHECK(readState244(h - 8u) == 0u);
                    GA2T_CHECK(readState244(poolAs[GA2_DISC]) == 0u);
                    GA2T_CHECK(readState244(poolBs[GA2_DISC]) == 0u);
                    const uint32_t handler = readState244(h);
                    GA2T_CHECK(static_cast<int32_t>(handler) >= 0);
                    if (static_cast<int32_t>(handler) >= 0)
                    {
                        Axl_InitPoolInterrupt_C04832();
                        GA2T_CHECK(readState244(h) == handler && readState244(h + 4u) == static_cast<uint32_t>(sema));
                    }
                }
            }
            ::ga2::g_env = oldEnv;
            ::ga2::g_arena = oldArena;
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW244PoolInterrupt);
}
GA2_END_DISC_NS
