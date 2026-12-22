// t164: art-free tests of the natives that report through printf (C00782, C04444, C04899, C04900). printf runs for real into
// a buffered stdout; the format and name strings at the slice's data addresses are synthetic and consume the arguments the
// listings pass, so the captured text shows which values printf received and in which order.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t164.h"
#include "w_strtod_env.h"
#include "w_t115_support.h"

#include <cstdio>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kReent = 0x00a00000u, kOut = 0x00a01000u, kBuffer = 0x00a02000u;
        constexpr uint32_t kObj = 0x00a10000u, kTable = 0x00a11000u;

        uint32_t localeAddress164()
        {
            constexpr uint32_t table[]{0x4e5638u, 0x503208u, 0x4e72d8u, 0x511a78u, 0x504698u};
            return table[GA2_DISC];
        }
        void putString(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

        struct Print164
        {
            Env env;
            explicit Print164()
            {
                if (!env.ok)
                    return;
                std::memcpy(mem(kData_Str_Blanks_t151), "                ", 16u);
                std::memcpy(mem(kData_Str_Zeroes_t151), "0000000000000000", 16u);
                putString(kData_Str_HexLower_t151, "0123456789abcdef");
                putString(kData_Str_Null_t151, "(null)");
                putString(kData_Str_Point_t151, ".");
                put32(kData_Word_MbCurMax_t151, 1u);
                put32(kData_Ptr_Reent_t151, kReent);
                put32(localeAddress164(), 0x00a03000u);
                putString(0x00a03000u, ".");
                strtodenv::seedDivisionTables();
                std::memset(mem(kReent), 0, 0x100u);
                put32(kReent + 8u, kOut);
                put32(kReent + 0x38u, 1u);
                std::memset(mem(kBuffer), 0, 0x1000u);
                std::memset(mem(kOut), 0, 0x60u);
                put32(kOut, kBuffer);
                put32(kOut + 8u, 0x1000u);
                put16(kOut + 0xcu, 0x208u);
                put16(kOut + 0xeu, 1u);
                put32(kOut + 0x10u, kBuffer);
                put32(kOut + 0x14u, 0x1000u);

                putString(kData_Str_AssertFmt_t164, "A[%s:%u:%s:%s]");
                putString(kData_Str_AssertFile_t164, "file");
                putString(kData_Str_AssertFunc_t164, "func");
                putString(kData_Str_AssertExpr_t164, "expr");
                putString(kData_Str_WarnFmt_t164, "W(%s)");
                putString(kData_Str_SetHierName_t164, "set");
                putString(kData_Str_GetHierName_t164, "get");
                putString(kData_Str_RangeFmt_t164, "R(%d)");
                putString(kData_Str_StreamFmt_t164, "a%d;");
                putString(kData_Str_BufSizeFmt_t164, "b%u;");
                putString(kData_Str_SpuChFmt_t164, "c%d;");
                putString(kData_Str_SpuAddrFmt_t164, "d%05x;");
                putString(kData_Str_SpuSizeFmt_t164, "e%d;");
                env.prepare();
                env.ctx.cop0_epc = 0u;
                env.ctx.cop0_cause = 0u;
            }
            std::string text() const
            {
                return std::string(reinterpret_cast<const char *>(mem(kBuffer)), get32(kOut) - kBuffer);
            }
        };

        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // The 0x10 byte frame of the four natives: s0 +0, ra +8 (ra is the harness's only for a guest entry).
        void checkFrame(Print164 &p, bool guest)
        {
            GA2T_CHECK(get64(kStack - 0x10u) == pattern(16));
            GA2T_CHECK(get64(kStack - 8u) == kReturn);
            GA2T_CHECK(!guest || p.env.preserved());
            GA2T_CHECK(get(p.env.ctx, 29u) == kStack);
        }
    }

    int runW164FrameGetLocal()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
            for (const uint64_t frame : {uint64_t{0}, uint64_t{0x00900000u}, uint64_t{0x7ffffff0u}, uint64_t{1} << 32})
            {
                Print164 p;
                GA2T_CHECK(p.env.ok);
                if (!p.env.ok)
                    return counters().failures - before;
                const uint64_t got = invoke<&AxlFrameGetLocal>(p.env, guest, kAddr_AxlFrameGetLocal, frame);
                const uint32_t expected = static_cast<uint32_t>(frame) + 0x30u;
                GA2T_CHECK(static_cast<uint32_t>(got) == expected);
                GA2T_CHECK(!guest || got == sx(expected));
                if (frame == 0u)
                {
                    GA2T_CHECK(p.text() == "A[file:534:func:expr]");
                    GA2T_CHECK(p.env.ctx.cop0_epc == kAddr_AxlFrameGetLocal + 0x3cu);
                    GA2T_CHECK(((p.env.ctx.cop0_cause >> 2) & 0x1Fu) == 9u);
                    GA2T_CHECK(p.env.ctx.pc == (guest ? kReturn : 0x00400100u)); // the pc is put back after the break
                }
                else
                {
                    GA2T_CHECK(p.text().empty());
                    GA2T_CHECK(p.env.ctx.cop0_epc == 0u && p.env.ctx.cop0_cause == 0u);
                }
                checkFrame(p, guest);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW164FrameGetLocal);

    int runW164Hierarchy()
    {
        const int before = counters().failures;
        struct Case
        {
            uint64_t index;
            bool ok;
            const char *printed; // the index as %d shows it
        };
        const Case cases[] = {{0u, true, ""},        {2u, true, ""},
                              {3u, false, "3"},      {0x80000000u, false, "-2147483648"},
                              {UINT64_MAX, false, "-1"}, {(uint64_t{1} << 32) | 1u, false, "1"}};
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Print164 p;
                GA2T_CHECK(p.env.ok);
                if (!p.env.ok)
                    return counters().failures - before;
                std::memset(mem(kTable), 0x5a, 0x200u);
                put16(kObj + 8u, 3u);
                put32(kObj + 0x14u, kTable);
                (void)invoke<&AxlAnimSetHierarchyFlag>(p.env, guest, kAddr_AxlAnimSetHierarchyFlag, gptr<void>(kObj), c.index,
                                                       0x80000001u);
                for (uint32_t i = 0; i < 0x200u; i += 4u)
                    GA2T_CHECK(get32(kTable + i) ==
                               (c.ok && i == static_cast<uint32_t>(c.index) * 0x50u ? 0x80000001u : 0x5a5a5a5au));
                GA2T_CHECK(p.text() == (c.ok ? std::string() : std::string("W(set)R(") + c.printed + ")"));
                GA2T_CHECK(p.env.ctx.cop0_epc == 0u);
                checkFrame(p, guest);
            }
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Print164 p;
                GA2T_CHECK(p.env.ok);
                if (!p.env.ok)
                    return counters().failures - before;
                put16(kObj + 8u, 3u);
                put32(kObj + 0x14u, kTable);
                for (uint32_t i = 0; i < 3u; ++i)
                    put32(kTable + 0x50u * i, 0x90000000u + i);
                const uint64_t got = invoke<&AxlAnimGetHierarchyFlag>(p.env, guest, kAddr_AxlAnimGetHierarchyFlag, gptr<void>(kObj),
                                                                       c.index);
                const uint32_t expected = c.ok ? 0x90000000u + static_cast<uint32_t>(c.index) : 0u;
                GA2T_CHECK(static_cast<uint32_t>(got) == expected);
                GA2T_CHECK(!guest || got == sx(expected));
                GA2T_CHECK(p.text() == (c.ok ? std::string() : std::string("W(get)R(") + c.printed + ")"));
                checkFrame(p, guest);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW164Hierarchy);

    int runW164StreamInfo()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            Print164 p;
            GA2T_CHECK(p.env.ok);
            if (!p.env.ok)
                break;
            const uint32_t words[]{0xfffffffeu, 0x80000000u, 7u, 0x1a2u, 0xffffffffu};
            for (uint32_t i = 0; i < 5u; ++i)
                put32(kObj + 4u * i, words[i]);
            (void)invoke<&Axl_PrintStreamInfo_C04444>(p.env, guest, kAddr_Axl_PrintStreamInfo_C04444, gptr<void>(kObj));
            GA2T_CHECK(p.text() == "a-2;b2147483648;c7;d001a2;e-1;");
            checkFrame(p, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW164StreamInfo);
}
GA2_END_DISC_NS
