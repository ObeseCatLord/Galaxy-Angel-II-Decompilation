// t170: art-free tests of sceGsSyncPath (C05122, sdk/w_t170_syncpath.cpp).
// Register model (the runtime's): D1_CHCR 0x10009000 stays busy while it holds STR with DIR = 0, D1_QWC != 0 and the GS
// local->host reader gives nothing (a stalled VIF1 download). VIF1_STAT 0x10003C00 and GIF_STAT 0x10003020 are read back as
// stored (GIF_STAT's low nibble is computed). VPU_STAT is the context's vu0_vpu_stat. D2_CHCR 0x1000A000 never reads busy
// in the runtime: busy values of it (and of the others, for waits that end) are served by the lockstep load handoff, which
// hands the next loads, in order, the scripted values. The D2 timeout is therefore not exercised.
// The VU1 wait that ends after some turns is ended by the checkpoint service.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t170.h"
#include "runtime/ga2_abi.h"
#include "runtime/ga2_diff.h"
#include "w_t113_support.h"

#include <cstdint>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t113test;

    namespace
    {
        // The timeouts run for far more cycles than a time slice and there is no other thread: a due checkpoint is served
        // by holding checkpoints for a fresh budget (a service that leaves it due would make the call-out of the printer
        // loop for ever).
        // VPU_STAT is not a load, so the handoff cannot end the VU1 wait: the checkpoint service does, a number of turns
        // into the wait, when this is set
        bool finishVu170 = false;
        bool holdCheckpoint170(PS2Runtime &runtime, R5900Context *ctx)
        {
            if (finishVu170)
                ctx->vu0_vpu_stat = 0u;
            runtime.eeScheduler().holdCheckpoints(false);
            runtime.eeScheduler().holdCheckpoints(true);
            return true;
        }
    }

    int runW170SyncPath()
    {
        const int before = counters().failures;
        installArena();
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        auto &memory = scope.runtime.memory();
        const auto oldService = ::ga2::abi::g_checkpointService;
        ::ga2::abi::g_checkpointService = &holdCheckpoint170;
        memory.setLocalToHostReader([](uint8_t *, uint32_t) -> uint32_t { return 0u; });
        constexpr uint32_t kStack = 0x01fc0000u, kReturn = 0x00401230u;
        constexpr uint32_t kD1 = 0x10009000u, kD2 = 0x1000A000u, kVif = 0x10003C00u, kGif = 0x10003020u;
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;

        std::vector<std::pair<uint32_t, uint64_t>> prints; // format, first argument
        StubTable table(scope.runtime);
        GA2T_CHECK(table.add<0>(kFormatter));
        stubs().result[0] = 0u;
        stubs().hook = [&](unsigned, const Seen &s) {
            const uint32_t va = static_cast<uint32_t>(get(*::ga2::g_env.ctx, 8u));
            prints.emplace_back(static_cast<uint32_t>(s.a[3]), ::ga2::load<uint64_t>(va));
        };

        const auto idle = [&] {
            memory.writeIORegister(0x1000E000u, 1u);
            memory.writeIORegister(0x10009020u, 0u);
            memory.writeIORegister(kD1, 0u);
            memory.writeIORegister(kD2, 0u);
            memory.writeIORegister(kVif, 0u);
            memory.writeIORegister(kGif, 0u);
            ctx.vu0_vpu_stat = 0u;
        };
        const auto call = [&](bool guest, uint64_t mode) {
            prints.clear();
            fillRegisters(ctx);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            ctx.pc = guest ? kAddr_sceGsSyncPath : 0x00400100u;
            const int32_t result = sceGsSyncPath(mode);
            GA2T_CHECK(static_cast<uint32_t>(get(ctx, 29u)) == kStack);
            if (guest)
                GA2T_CHECK(ctx.pc == kReturn && get(ctx, 2u) == sx(static_cast<uint32_t>(result)));
            return result;
        };
        const auto script = [](const std::vector<std::pair<uint32_t, uint32_t>> &loads) {
            auto &q = ::ga2::diff::g_handoff;
            q = {};
            for (const auto &[address, value] : loads)
            {
                q.items[q.count].addr = address;
                q.items[q.count].bytes = 4u;
                q.items[q.count].lo = value;
                ++q.count;
            }
            ::ga2::diff::armHandoff(0u);
        };

        for (const bool guest : {true, false})
        {
            // nothing busy
            idle();
            GA2T_CHECK(call(guest, 0u) == 0);
            GA2T_CHECK(prints.empty());
            GA2T_CHECK(call(guest, 1u) == 0);

            // mode != 0: one bit per unit, without waiting; the whole register is tested
            for (uint32_t units = 0u; units < 32u; ++units)
            {
                idle();
                if (units & 4u)
                    memory.writeIORegister(kVif, units & 1u ? 0x1F000000u : 2u);
                if (units & 8u)
                    ctx.vu0_vpu_stat = 0x100u;
                if (units & 16u)
                    memory.writeIORegister(kGif, units & 1u ? 0x400u : 0x800u);
                const uint32_t stat = ctx.vu0_vpu_stat;
                script({{kD1, units & 1u ? 0x100u : ~0x100u},
                        {kD2, units & 2u ? 0x100u : ~0x100u},
                        {kVif, (units & 4u) ? (units & 1u ? 0x1F000000u : 2u) : ~0x1F000003u},
                        {kGif, (units & 16u) ? (units & 1u ? 0x400u : 0x800u) : ~0xC00u}});
                ctx.vu0_vpu_stat = stat;
                GA2T_CHECK(call(guest, units & 1u ? 1u : 0x100000000ull) == static_cast<int32_t>(units));
                GA2T_CHECK(::ga2::diff::handoffRemaining() == 0u);
                ::ga2::diff::disarmHandoff();
                GA2T_CHECK(prints.empty());
            }

            // waits that end
            idle();
            script({{kD1, 0x100u}, {kD1, 0x100u}, {kD1, 0u}, {kD2, 0x100u}, {kD2, 0u}, {kVif, 0u}, {kGif, 0u}});
            GA2T_CHECK(call(guest, 0u) == 0);
            GA2T_CHECK(::ga2::diff::handoffRemaining() == 0u);
            ::ga2::diff::disarmHandoff();
            script({{kD1, 0u}, {kD2, 0u}, {kVif, 0x01000000u}, {kVif, 0u}, {kGif, 0x400u}, {kGif, 0u}});
            GA2T_CHECK(call(guest, 0u) == 0);
            GA2T_CHECK(::ga2::diff::handoffRemaining() == 0u);
            ::ga2::diff::disarmHandoff();
            GA2T_CHECK(prints.empty());

            idle();
            ctx.vu0_vpu_stat = 0x100u;
            finishVu170 = true;
            GA2T_CHECK(call(guest, 0u) == 0);
            finishVu170 = false;
            GA2T_CHECK(ctx.vu0_vpu_stat == 0u);
            GA2T_CHECK(prints.empty());
        }

        // timeouts: the message of the stuck unit, then the ten registers
        const uint32_t messages[] = {kData_Str_StuckD1_C05122, kData_Str_StuckVif1_C05122, kData_Str_StuckVu1_C05122,
                                     kData_Str_StuckGif_C05122};
        const uint32_t formats[] = {kData_Str_D1Chcr_C05122,  kData_Str_D1Tadr_C05122, kData_Str_D1Madr_C05122,
                                    kData_Str_D1Qwc_C05122,   kData_Str_D2Chcr_C05122, kData_Str_D2Tadr_C05122,
                                    kData_Str_D2Madr_C05122,  kData_Str_D2Qwc_C05122,  kData_Str_Vif1Stat_C05122,
                                    kData_Str_GifStat_C05122};
        const uint32_t addresses[] = {kD1, 0x10009030u, 0x10009010u, 0x10009020u, kD2,
                                      0x1000A030u, 0x1000A010u, 0x1000A020u, kVif, kGif};
        for (unsigned unit = 0; unit < 4u; ++unit)
        {
            idle();
            memory.writeIORegister(0x10009010u, 0x00912340u);
            memory.writeIORegister(0x10009030u, 0x80923450u);
            memory.writeIORegister(0x1000A010u, 0x00934560u);
            memory.writeIORegister(0x1000A030u, 0x00945670u);
            memory.writeIORegister(0x1000A020u, 0x77u);
            if (unit == 0u)
            {
                memory.writeIORegister(0x10009020u, 4u);
                memory.writeIORegister(kD1, 0x100u);
                GA2T_CHECK(memory.readIORegister(kD1) == 0x100u);
            }
            else if (unit == 1u)
                memory.writeIORegister(kVif, 0x01000001u);
            else if (unit == 2u)
                ctx.vu0_vpu_stat = 0x100u;
            else
                memory.writeIORegister(kGif, 0xC00u);
            std::vector<uint64_t> values;
            for (const uint32_t address : addresses)
                values.push_back(sx(memory.readIORegister(address)));
            const bool guest = unit % 2u == 0u;
            GA2T_CHECK(call(guest, 0u) == -1);
            GA2T_CHECK(prints.size() == 11u);
            if (prints.size() != 11u)
                continue;
            GA2T_CHECK(prints[0].first == messages[unit]);
            GA2T_CHECK(prints[0].second == 0x1000002u);
            for (unsigned i = 0; i < 10u; ++i)
                GA2T_CHECK(prints[i + 1u].first == formats[i] && prints[i + 1u].second == values[i]);
        }
        ::ga2::abi::g_checkpointService = oldService;
        scope.runtime.eeScheduler().holdCheckpoints(false);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW170SyncPath);
}
GA2_END_DISC_NS
