// Synthetic branches for the two t267 translations. Guest addresses are test storage.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t165.h"
#include "w_t115_support.h"
#include "w_t185_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t object = 0x00980000u, table = object + 0x1000u;
        constexpr uint32_t names = object + 0x2000u, block = 0x00b00000u;

        void text267(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

        void bgm267(bool guest, bool named, bool sourceFound)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
            t185test::seedStdout(); // sprintf's reentrancy state
            std::memset(mem(object), 0, 0x3000u);
            std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
            const uint32_t file = kData_Str_BgmFile_t201;
            text267(file + 0x18u, "%s%s");
            text267(file + 0x28u, "S%s%s");
            text267(names, "A");
            text267(names + 0x20u, "B");
            text267(names + 0x40u, "BA");
            text267(names + 0x60u, "SBA");
            text267(names + 0x80u, "resolved");
            put32(kData_PathTableBase, table);
            put32(kData_PathTableCount, sourceFound ? 2u : 1u);
            put32(table + 4u, names + 0x40u);
            put32(table + 8u, names + 0x40u);
            put32(table + 0xcu, 12u);
            put32(table + 0x10u, 8u);
            put32(table + 0x18u + 4u, names + 0x60u);
            put32(table + 0x18u + 8u, names + 0x80u);
            put32(table + 0x18u + 0xcu, 7u);
            put32(table + 0x18u + 0x10u, 13u);
            if (named)
            {
                const uint32_t header = table + 0x100u, entry = table + 0x200u, data = table + 0x300u;
                put32(kData_NamedTables + 4u, header);
                put32(kData_NamedTables + 8u, entry);
                put32(kData_NamedTables + 0xcu, data);
                put32(kData_NamedTables + 0x24u, 1u);
                put32(header + 4u, 1u);
                put32(entry, names + 0x40u);
                put32(entry + 8u, 4u);
                put32(data, 0x12345678u);
                ::t36test::seedHeap(kData_Obj_Heap_t201, block, 0x10000u);
            }
            // Zero destination capacity rejects either request before any device access.
            const auto result = invoke<&Common_RequestBgmStream_C00684>(env, guest,
                kAddr_Common_RequestBgmStream_C00684, gptr<void>(object),
                gptr<const char>(names), gptr<const char>(names + 0x20u));
            GA2T_CHECK(result == 0u);
            if (!named)
                GA2T_CHECK(get32(object + 0x9cu) == 3u);
            else
                GA2T_CHECK(get32(object + 0x9cu) == 0u);
            const uint32_t sp = kStack - 0x160u;
            GA2T_CHECK(get64(sp + 0x150u) == pattern(30u));
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(sp + 0x10u)), "BA") == 0);
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(sp + 0x90u)),
                                  sourceFound ? "resolved" : "SBA") == 0);
            GA2T_CHECK(env.preserved());
        }

        void ms267(bool guest, int32_t state, uint32_t now)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
            const uint32_t ms = kData_State_AxlMs_t201;
            std::memset(mem(ms), 0, 0x200u);
            put32(ms + 0x1d4u, static_cast<uint32_t>(state));
            put32(ms + 0x1d8u, 10u);
            put32(kData_Word_2cdc60, now);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            *mem(kData_Byte_SoundLockCount_t165) = 0u;
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            *mem(kData_Byte_SndCmdBusy_t185) = 0u;
            put16(kData_Half_SndCmdFull_t185, 0u);
            // A pending RPC makes the nonblocking flush return immediately.
            put32(kData_Word_SndRpcSent_t185, 1u);
            (void)invoke<&Axl_MsService_C04415>(env, guest, kAddr_Axl_MsService_C04415);
            GA2T_CHECK(get32(ms + 0x1d4u) == static_cast<uint32_t>(state));
            if (state == 1 || state == 2)
                GA2T_CHECK(*mem(kData_Byte_SndCmdBusy_t185) == 1u);
            else
                GA2T_CHECK(*mem(kData_Byte_SndCmdBusy_t185) == 0u);
            GA2T_CHECK(env.preserved());
        }
    }

    int runW267Functions()
    {
        const int before = counters().failures;
        for (bool guest : {false, true})
        {
            bgm267(guest, false, false);
            bgm267(guest, false, true);
            bgm267(guest, true, true);
            ms267(guest, -1, 0u);
            ms267(guest, 3, 0u);
            ms267(guest, 1, 12u);
            ms267(guest, 2, 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW267Functions);
}
GA2_END_DISC_NS
