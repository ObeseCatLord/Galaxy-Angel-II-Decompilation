// t198: the diagnostic paths of the two stream routines, with the real printf.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t198.h"
#include "w_t162_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t162test;

    int runW198StreamErrors()
    {
        const int before = counters().failures;
        constexpr uint32_t kEntries = 0x00a00000u;
        const uint32_t state = kData_MsState_t162;
        // AxlMsFileAbortRead: unknown handles
        for (const uint64_t handle : {0x00050003ull, 0x00060002ull, 0x0000000100050002ull, 0x0000000080000002ull})
            for (const bool guest : {true, false})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    break;
                put32(state + 0x1a8u, kEntries);
                put32(state + 0x1acu, 3u);
                put32(kEntries + 2u * 0xb8u + 0x84u, handle == 0x80000002ull ? 0x80000002u : 0x00050002u);
                put32(kEntries + 2u * 0xb8u + 0x80u, 4u);
                put32(kEntries + 3u * 0xb8u + 0x84u, 0x00050003u); // past the count
                text(kData_Str_ErrFmtMs_t162, "E[%x]");
                text(kData_Str_NoHandle_t162, "H[%x]");
                const uint64_t got = invoke<&Game_SoundAbortFileRead_C04441>(w.env, guest,
                                                                             kAddr_Game_SoundAbortFileRead_C04441, handle);
                GA2T_CHECK(static_cast<int32_t>(got) == 0);
                GA2T_CHECK(w.out() == format("E[%x]", kData_Str_MsAbortRead_t198) +
                                          format("H[%x]", static_cast<uint32_t>(handle)));
                GA2T_CHECK(lastArgument(0x20u, 1u) == handle);
                GA2T_CHECK(get32(kEntries + 2u * 0xb8u + 0x80u) == 4u);
            }
        // AxlMsFileOpenLogicalFileInfo: no free entry (also with no entries and a negative count)
        for (const int32_t count : {3, 0, -1})
            for (const bool guest : {true, false})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    break;
                put32(state + 0x1a8u, kEntries);
                put32(state + 0x1acu, static_cast<uint32_t>(count));
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(kEntries + i * 0xb8u + 0x80u, count == 3 && i < 3u ? 1u : 0u);
                text(kData_Str_ErrFmtMs_t162, "E[%x]");
                text(kData_Str_MsOpenedMax_t198, "full");
                const uint64_t got = invoke<&Game_SoundOpenLogicalFile_C04421>(
                    w.env, guest, kAddr_Game_SoundOpenLogicalFile_C04421, ::ga2::gptr<uint32_t>(0x00a01000u));
                GA2T_CHECK(static_cast<int32_t>(got) == 0);
                GA2T_CHECK(w.out() == format("E[%x]", kData_Str_MsOpenLogical_t198) + "full");
                GA2T_CHECK(get32(kEntries + 3u * 0xb8u + 0x80u) == 0u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW198StreamErrors);
}
GA2_END_DISC_NS
