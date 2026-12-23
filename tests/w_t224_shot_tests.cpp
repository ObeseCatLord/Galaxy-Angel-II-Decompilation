// t224: AxlFBufSaveScreenShot (C04658): the two refusals with their messages, and the saved buffer. The writer (C04656,
// its own suite in t206) is run for real, and its output compared with a direct call with the arguments of the listing.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t179.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t206.h"
#include "ga2/data_addr_wave_t224.h"
#include "ga2/data_addr_wave_t83.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace shot224
    {
        using namespace t194test;

        constexpr uint32_t kWords = 0x00a03000u, kWork = 0x00a10000u, kSize = 0x8000u;
        constexpr uint32_t kDisplay[]{0x007f9640u, 0x00517180u, 0x007fb2c0u, 0x00525a00u, 0x00518600u};

        void seedShot(World &world)
        {
            seedPrinter(world.runtime);
            t185test::seedStdout();
            putText(kData_Str_ShotName_t224, "shot224");
            putText(kData_Str_ShotAlignment_t224, "align|");
            putText(kData_Str_ShotTooSmall_t224, "small %d|");
            // one string for both: the writer's warning format (C04656) is this function's error prefix
            putText(kData_Str_ErrorPrefix_t224, "E:%s|");
            putText(kData_Str_ShotOpenFailed_t206, "open");
            putText(kData_Str_ShotOpenPath_t206, "path %s|");
            putText(kData_Str_ShotExecFailedA_t206, "exec");
            putText(kData_Str_ShotExecFailedB_t206, "store|");
            putText(kData_Str_ShotNameFmt_t206, "%s%d");
            putText(kData_Str_ShotPrefix_t206, "shot");
            putText(kData_Str_ShotInfo_t206, "%s %d %d %d %d %d|");
            putText(kData_Str_ShotDone_t206, "done|");
            putText(kData_Str_StoreImageDma1_t179, "[dma1]");
            putText(kData_Str_StoreImageDma2_t179, "[dma2]");
            putText(kData_Str_StoreImageGs_t179, "[gs]");
            putText(kData_Str_StoreImageVif_t179, "[vif]");
            // the file service refuses at once
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_FsSema_t107, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioIobSema_t201, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioInit_t201, 1u);
            std::memset(mem(kWords), 0, 0x40u);
            put32(kData_Word_833ba8_t83, 1u);
            put32(kData_Word_2d2518_t83, 2u);
            put32(kData_Ptr_2d25d0_t83, kWords);
            put32(kWords, 3u);
            put32(kData_Word_ShotCounter_t206, 4u);
            std::memset(mem(kWork), 0, kSize);
            GA2T_CHECK(world.runtime.syncCoreSubsystems());
            for (uint32_t i = 0; i < 0x100000u; ++i)
                world.runtime.memory().getGSVRAM()[i] = static_cast<uint8_t>(i * 7u + (i >> 8) + 1u);
        }

        struct State
        {
            uint32_t psm, width, height;
        };
        constexpr State kFirst{2u, 8u, 64u}, kSecond{0u, 8u, 128u};

        void seedState(uint32_t status, uint32_t field)
        {
            const uint32_t state = Axl_GetStateMember().addr;
            put32(state + 4u, kFirst.psm);
            put32(state + 8u, kFirst.width);
            put32(state + 0xcu, kFirst.height);
            put32(state + 0x14u, kSecond.psm);
            put32(state + 0x18u, kSecond.width);
            put32(state + 0x1cu, kSecond.height);
            put32(state + 0x20u, 1u);
            put32(state + 0x24u, 5u);
            put32(kDisplay[GA2_DISC] + 0x50u, status);
            put32(kDisplay[GA2_DISC] + 0x84u, field);
        }

        struct Out
        {
            int32_t result = 1234;
            std::string text;
            std::vector<uint8_t> work;
        };
        Out run(uint32_t status, uint32_t field, const std::function<int32_t(World &, R5900Context &)> &body)
        {
            World world;
            seedShot(world);
            Out out;
            onThread(world, [&](R5900Context &c, PS2Runtime &) {
#ifdef runNative
                ::origcheck::readOnlyData();
#endif
                ::ga2::g_env.ctx = &c;
                set(c, 29u, kSp);
                seedState(status, field);
                out.result = body(world, c);
            });
            out.text = t185test::printed();
            out.work.assign(mem(kWork), mem(kWork) + kSize);
            return out;
        }
        std::function<int32_t(World &, R5900Context &)> shot(bool guest, uint64_t second, uint32_t buffer, uint64_t size)
        {
            return [=](World &world, R5900Context &c) {
                if (guest)
                    return static_cast<int32_t>(enter<&AxlFBufSaveScreenShot>(kAddr_AxlFBufSaveScreenShot, c,
                                                                             world.runtime, {second, buffer, size}));
                return AxlFBufSaveScreenShot(second, buffer, size);
            };
        }

        // the bytes the writer needs for a picture of the state (C04657)
        uint32_t needed(const State &s)
        {
            const uint32_t pixels = s.width * s.height * (s.psm == 0u ? 3u : 2u);
            const uint32_t rows = (((s.width * 3u + 3u) >> 2) * s.height) * 4u + 0x75u;
            return (((pixels + 63u) >> 6) + (rows >> 6)) << 6;
        }

        void cases()
        {
            for (const bool guest : {false, true})
            {
                // alignment is looked at first
                Out out = run(0u, 0u, shot(guest, 0u, kWork + 0x20u, 0u));
                GA2T_CHECK(out.result == 0 && out.text == "E:shot224|align|");
                // too small, unsigned: the message carries the size needed
                for (const uint64_t second : {uint64_t{0}, uint64_t{0x100000000}})
                {
                    const State &s = second == 0u ? kFirst : kSecond;
                    out = run(0u, 0u, shot(guest, second, kWork, needed(s) - 1u));
                    GA2T_CHECK(out.result == 0 && out.text == "E:shot224|small " + std::to_string(needed(s)) + "|");
                    GA2T_CHECK(out.work == std::vector<uint8_t>(kSize, 0u));
                }
            }
            struct Case
            {
                uint64_t second;
                uint32_t status, field, page;
            };
            // second == 0: the page at +0x20 when C04653 is not 0, else at +0x24; second != 0: at +0x20 + 4 * C04653
            const Case all[] = {{0u, 0u, 1u, 1u},   {0u, 0u, 0u, 5u},  {0u, 0x10u, 1u, 5u},
                                {1u, 0u, 0u, 1u},   {1u, 0u, 1u, 5u},  {0x100000000ull, 0x10u, 1u, 1u}};
            for (const Case &k : all)
            {
                const State &s = k.second == 0u ? kFirst : kSecond;
                const uint64_t size = 0x100000000ull; // compared as a whole register
                const Out want = run(k.status, k.field, [&](World &, R5900Context &) {
                    return Game_SaveScreenShot_C04656(k.page << 5u, s.width, s.height, s.psm, kWork, size);
                });
                GA2T_CHECK(want.result == 1 && want.work != std::vector<uint8_t>(kSize, 0u));
                for (const bool guest : {false, true})
                {
                    const Out out = run(k.status, k.field, shot(guest, k.second, kWork, size));
                    GA2T_CHECK(out.result == 1 && out.work == want.work && out.text == want.text);
                }
            }
        }
    }

    int runW224Shot()
    {
        const int before = ::ga2test::counters().failures;
        shot224::cases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW224Shot);
} // namespace tests
GA2_END_DISC_NS
