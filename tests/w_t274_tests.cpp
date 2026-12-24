// t274: synthetic file lists and idle service states.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include "w_t185_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        constexpr uint32_t kName274 = 0x00940000u, kOther274 = 0x00940100u;

        void lookup274(bool guest, unsigned which)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            const uint32_t table = kData_Table_MsNames_t237;
            std::memset(mem(table), 0, 16u * 0x84u);
            std::memcpy(mem(kName274), "target", 7u);
            std::memcpy(mem(table + 0x84u), "target", 7u);
            put32(table + 0x104u, which == 0u ? 0x12345678u : 0u);
            put32(kOther274, 0x55555555u);
            const auto result = invoke<&Common_FindOrOpenMsFile_C00147>(
                env, guest, kAddr_Common_FindOrOpenMsFile_C00147, gptr<const char>(kName274),
                static_cast<int32_t>(which), gptr<uint32_t>(which == 2u ? 0u : kOther274));
            GA2T_CHECK(static_cast<uint32_t>(result) == (which == 0u ? 0x12345678u : 0u));
            GA2T_CHECK(get32(kOther274) == (which == 2u ? 0x55555555u : 1u));
            GA2T_CHECK(get32(table + 0x104u) == (which == 0u ? 0x12345678u : 0u));
        }

        void missing274(bool guest, int32_t create, bool report)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            t185test::seedStdout();
            const auto text = [](uint32_t addr, const char *s) { std::memcpy(mem(addr), s, std::strlen(s) + 1u); };
            text(kData_Str_AxlMsErrHead_t201, "E[%s]");
            text(kData_Str_AxlMsOpenName_t201, "N");
            text(kData_Str_AxlMsNoSlot_t201, "S;");
            text(kName274, "missing");
            std::memset(mem(kData_Table_MsNames_t237), 0, 16u * 0x84u);
            std::memset(mem(kData_State_AxlMs_t201), 0, 0x200u);
            put32(kData_State_AxlMs_t201 + 0x1ccu, 0xffffffffu);
            put32(kData_Flag1CC, 0xffffffffu);
            put32(kOther274, 0x55555555u);
            const auto result = invoke<&Common_FindOrOpenMsFile_C00147>(
                env, guest, kAddr_Common_FindOrOpenMsFile_C00147, gptr<const char>(kName274),
                create, gptr<uint32_t>(report ? kOther274 : 0u));
            GA2T_CHECK(result == 0u && get32(kOther274) == (report ? 0u : 0x55555555u));
            GA2T_CHECK(*mem(kData_Table_MsNames_t237) == 0u);
            GA2T_CHECK(t185test::printed() == "E[N]S;");
        }

        void cancel274(bool guest, unsigned which)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            const uint32_t queue = kData_Obj_FileQueue_t237, done = kData_Obj_FileDone_t237;
            const uint32_t req = kData_Pool_4e7108 + 2u * 0xbcu;
            const uint32_t other = 0x00941000u;
            std::memset(mem(queue), 0, 0x1cu);
            std::memset(mem(req), 0, 0xbcu);
            std::memset(mem(other), 0, 0xbcu);
            const uint32_t id = 0x12340002u;
            put32(req, id);
            put32(req + 4u, which == 2u ? 4u : 1u);
            put32(req + 8u, which == 1u ? stubAddress(0) : 0u);
            put32(req + 0xcu, 0x89abcdefu);
            put32(queue, 2u);
            put32(queue + 4u, which == 1u ? req : other);
            put32(queue + 8u, which == 1u ? other : req);
            put32(other + 0xb8u, which == 1u ? 0u : req);
            put32(req + 0xb8u, which == 1u ? other : 0u);
            const uint32_t arg = which == 3u ? 0x12340020u : id;
            const auto result = invoke<&Common_CancelFileRequest_C00154>(
                env, guest, kAddr_Common_CancelFileRequest_C00154, static_cast<int32_t>(arg));
            if (which == 3u)
            {
                GA2T_CHECK(result == 2u && get32(queue) == 2u);
            }
            else if (which == 2u)
            {
                GA2T_CHECK(result == 0u && get32(queue) == 2u && get32(req + 4u) == 4u);
            }
            else
            {
                GA2T_CHECK(result == 0u && get32(queue) == 1u && get32(queue + 4u) == other);
                GA2T_CHECK(get32(queue + 8u) == other && get32(other + 0xb8u) == 0u);
                GA2T_CHECK(get32(done) == 1u && get32(done + 4u) == req && get32(done + 8u) == req);
                GA2T_CHECK(get32(req + 4u) == 7u && get32(req + 0xb8u) == 0u);
                if (which == 1u)
                {
                    const auto &seen = stubs().seen;
                    GA2T_CHECK(seen.size() == 1u);
                    if (!seen.empty())
                    {
                        GA2T_CHECK(seen[0].a0 == 2u);
                        GA2T_CHECK(seen[0].a1 == 0u);
                        // The callback argument is loaded with LW, which sign-extends the word.
                        GA2T_CHECK(seen[0].a2 == 0xffffffff89abcdefull);
                        GA2T_CHECK(seen[0].a3 == 1u);
                    }
                }
            }
        }

        void idle274(bool guest)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            put32(kData_GlobalObjectPtr, 0u);
            put32(kData_Flag1CC, 0xffffffffu);
            put32(kData_Flag1D0, 0xffffffffu);
            (void)invoke<&Common_WaitFileRequests_C00163>(env, guest, kAddr_Common_WaitFileRequests_C00163);
            (void)invoke<&Common_WaitFileRequests_C00167>(env, guest, kAddr_Common_WaitFileRequests_C00167);
            GA2T_CHECK(get32(kData_GlobalObjectPtr) == 0u && get32(kData_Flag1D0) == 0xffffffffu);

            const uint32_t ms = kData_State_AxlMs_t201;
            std::memset(mem(ms), 0, 0x200u);
            put32(ms + 0x1d4u, 3u);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            *mem(kData_Byte_SoundLockCount_t165) = 0u;
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            *mem(kData_Byte_SndCmdBusy_t185) = 0u;
            put32(kData_Word_SndRpcSent_t185, 1u);
            put32(kData_Word_RpcPending_t159, 0u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
            put32(kData_Word_QueueIndex_t186, 0u);
            put32(kData_Ptr_QueueSend_t186, kOther274);
            put32(kOther274, 0u);
            const auto answer = invoke<&Common_ServiceAndPoll_C00621>(env, guest, kAddr_Common_ServiceAndPoll_C00621);
            GA2T_CHECK(answer == 0u && get32(ms + 0x1d4u) == 3u);
        }
    }

    int runW274()
    {
        const int before = ::ga2test::counters().failures;
        for (bool guest : {false, true})
        {
            for (unsigned i = 0; i < 3u; ++i) lookup274(guest, i);
            missing274(guest, 0, false);
            missing274(guest, 1, true);
            for (unsigned i = 0; i < 4u; ++i) cancel274(guest, i);
            idle274(guest);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW274);
}
GA2_END_DISC_NS
