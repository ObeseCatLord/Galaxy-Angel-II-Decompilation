#include "ga2gen.h"

#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    uint32_t initStackWord(const R5900Context &ctx)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[29]));
    }

    template <auto ClearEventWord>
    void runInitEvent(uint32_t entry, uint32_t callee)
    {
        if (!::ga2::g_env.ctx || ::ga2::g_env.ctx->pc != entry)
        {
            ClearEventWord(1, 0xffff);
            return;
        }
        auto &caller = *::ga2::g_env.ctx;
        const uint32_t frame = initStackWord(caller) - 0x10u;
        ::ga2::abi::setScalarReg(caller.r[29], static_cast<int32_t>(frame));
        ::ga2::abi::setScalarReg(caller.r[4], 1u);
        caller.pc = entry + 8u;
        ::ga2::store<uint64_t>(frame, static_cast<uint64_t>(_mm_cvtsi128_si64(caller.r[31])));

        ::ga2::abi::setScalarReg(caller.r[31], entry + 0x14u);
        caller.branch_pc = entry + 0x0cu;
        caller.pc = entry + 0x10u;
        caller.in_delay_slot = true;
        ::ga2::abi::setScalarReg(caller.r[5], 0xffffu);
        caller.pc = callee;
        caller.in_delay_slot = false;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t before = scheduler.eeCycleCount();
        ::ga2::abi::spin(8u);
        const bool parked = scheduler.eeCycleCount() - before > 8u;
        const auto &entered = *::ga2::g_env.ctx;
        const int64_t a0 = _mm_cvtsi128_si64(entered.r[4]);
        const int64_t a1 = _mm_cvtsi128_si64(entered.r[5]);
        ClearEventWord(a0, a1);

        auto *returned = ::ga2::g_env.ctx;
        returned->pc = entry + 0x14u;
        if (parked)
        {
            // After dispatching the callee the stock scheduler has a separate caller continuation.
            ::ga2::abi::spin(8u);
            returned = ::ga2::g_env.ctx;
        }
        const uint32_t liveFrame = initStackWord(*returned);
        const uint64_t ra = ::ga2::load<uint64_t>(liveFrame);
        ::ga2::abi::setScalarReg(returned->r[31], ra);
        returned->branch_pc = entry + 0x18u;
        returned->pc = entry + 0x1cu;
        returned->in_delay_slot = true;
        ::ga2::abi::setScalarReg(returned->r[29], static_cast<int32_t>(liveFrame + 0x10u));
        returned->in_delay_slot = false;
        returned->pc = static_cast<uint32_t>(ra);
    }
}

// orig zettai 0x13a270, mugen-1 0x13ae10, mugen-2 0x13aa98, eigou-1 0x13af70, eigou-2 0x13bb28; cluster C00991
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C00991()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb380>(kAddr_Game_RunEventInit_C00991, kAddr_Game_ClearWordOnEvent1FFFF_7eb380);
}

// orig zettai 0x13a450, mugen-1 0x13b030, mugen-2 0x13ac98, eigou-1 0x13b190, eigou-2 0x13bd48; cluster C00994
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C00994()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb388>(kAddr_Game_RunEventInit_C00994, kAddr_Game_ClearWordOnEvent1FFFF_7eb388);
}

// orig zettai 0x13c7c0, mugen-1 0x13d9d0, mugen-2 0x13d370, eigou-1 0x13d5e0, eigou-2 0x13e800; cluster C01025
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01025()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb390>(kAddr_Game_RunEventInit_C01025, kAddr_Game_ClearWordOnEvent1FFFF_7eb390);
}

// orig zettai 0x13f288, mugen-1 0x1414c8, mugen-2 0x13fe38, eigou-1 0x1410d8, eigou-2 0x1422f8; cluster C01098
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01098()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb398>(kAddr_Game_RunEventInit_C01098, kAddr_Game_ClearWordOnEvent1FFFF_7eb398);
}

// orig zettai 0x147e50, mugen-1 0x14abf8, mugen-2 0x1486b8, eigou-1 0x14bed0, eigou-2 0x14b780; cluster C01232
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01232()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb3a0>(kAddr_Game_RunEventInit_C01232, kAddr_Game_ClearWordOnEvent1FFFF_7eb3a0);
}

// orig zettai 0x1495b0, mugen-1 0x14c818, mugen-2 0x149e18, eigou-1 0x14dcb8, eigou-2 0x14d430; cluster C01266
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01266()
{
    runInitEvent<&Game_ClearWordsOnEvent1FFFF_7eb3b0>(kAddr_Game_RunEventInit_C01266, kAddr_Game_ClearWordsOnEvent1FFFF_7eb3b0);
}

// orig zettai 0x14da88, mugen-1 0x150fb0, mugen-2 0x14e2f0, eigou-1 0x1528c8, eigou-2 0x151bc8; cluster C01308
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01308()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb3b8>(kAddr_Game_RunEventInit_C01308, kAddr_Game_ClearWordOnEvent1FFFF_7eb3b8);
}

// orig zettai 0x14fbc8, mugen-1 0x1535b8, mugen-2 0x150430, eigou-1 0x155110, eigou-2 0x1541d0; cluster C01338
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01338()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb3c0>(kAddr_Game_RunEventInit_C01338, kAddr_Game_ClearWordOnEvent1FFFF_7eb3c0);
}

// orig zettai 0x153fe8, mugen-1 0x157f00, mugen-2 0x1548e0, eigou-1 0x159ec8, eigou-2 0x158d70; cluster C01389
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01389()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb3c8>(kAddr_Game_RunEventInit_C01389, kAddr_Game_ClearWordOnEvent1FFFF_7eb3c8);
}

// orig zettai 0x156268, mugen-1 0x15a1d8, mugen-2 0x156b60, eigou-1 0x15c1d0, eigou-2 0x15b078; cluster C01434
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01434()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb3d0>(kAddr_Game_RunEventInit_C01434, kAddr_Game_ClearWordOnEvent1FFFF_7eb3d0);
}

// orig zettai 0x1563f0, mugen-1 0x15c080, mugen-2 0x157e88, eigou-1 0x15e0e8, eigou-2 0x15cab0; cluster C01464
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01464()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb3d8>(kAddr_Game_RunEventInit_C01464, kAddr_Game_ClearWordOnEvent1FFFF_7eb3d8);
}

// orig zettai 0x156658, mugen-1 0x15c2e8, mugen-2 0x1580f0, eigou-1 0x15e350, eigou-2 0x15cd18; cluster C01471
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01471()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb3e0>(kAddr_Game_RunEventInit_C01471, kAddr_Game_ClearWordOnEvent1FFFF_7eb3e0);
}

// orig zettai 0x157e80, mugen-1 0x15e2d0, mugen-2 0x159918, eigou-1 0x160330, eigou-2 0x15ed00; cluster C01507
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01507()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb3e8>(kAddr_Game_RunEventInit_C01507, kAddr_Game_ClearWordOnEvent1FFFF_7eb3e8);
}

// orig zettai 0x1587b8, mugen-1 0x15ec08, mugen-2 0x15a250, eigou-1 0x160c68, eigou-2 0x15f638; cluster C01524
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01524()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb3f0>(kAddr_Game_RunEventInit_C01524, kAddr_Game_ClearWordOnEvent1FFFF_7eb3f0);
}

// orig zettai 0x1593a0, mugen-1 0x15f7b0, mugen-2 0x15ae38, eigou-1 0x161830, eigou-2 0x1601e0; cluster C01543
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01543()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb3f8>(kAddr_Game_RunEventInit_C01543, kAddr_Game_ClearWordOnEvent1FFFF_7eb3f8);
}

// orig zettai 0x166008, mugen-1 0x170618, mugen-2 0x167aa8, eigou-1 0x1742e8, eigou-2 0x171138; cluster C01757
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01757()
{
    runInitEvent<&Game_ClearFlagAndCopyWords1685>(kAddr_Game_RunEventInit_C01757, kAddr_Game_ClearFlagAndCopyWords1685);
}

// orig zettai 0x16f180, mugen-1 0x179b40, mugen-2 0x170c20, eigou-1 0x17d808, eigou-2 0x17a660; cluster C01914
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C01914()
{
    runInitEvent<&Game_ClearFlag1906>(kAddr_Game_RunEventInit_C01914, kAddr_Game_ClearFlag1906);
}

// orig zettai 0x1794d8, mugen-1 0x1841d0, mugen-2 0x17af78, eigou-1 0x1880f0, eigou-2 0x184cf0; cluster C02043
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C02043()
{
    runInitEvent<&Game_ClearFlagAndSetFloats2028>(kAddr_Game_RunEventInit_C02043, kAddr_Game_ClearFlagAndSetFloats2028);
}

// orig zettai 0x1ac2d8, mugen-1 0x1bb9d0, mugen-2 0x1add78, eigou-1 0x1c1438, eigou-2 0x1bc568; cluster C02743
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C02743()
{
    runInitEvent<&Game_ClearWordOnEvent1FFFF_7eb7b8>(kAddr_Game_RunEventInit_C02743, kAddr_Game_ClearWordOnEvent1FFFF_7eb7b8);
}

// orig zettai 0x1d9dc0, mugen-1 0x1f2460, mugen-2 0x1db868, eigou-1 0x1fc798, eigou-2 0x1f3040; cluster C03496
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C03496()
{
    runInitEvent<&Game_ClearFlag3492>(kAddr_Game_RunEventInit_C03496, kAddr_Game_ClearFlag3492);
}

// orig zettai 0x1f0368, mugen-1 0x209790, mugen-2 0x1f1e20, eigou-1 0x215db8, eigou-2 0x20a4f0; cluster C03865
// Static event initializer wrapper; the listing sets a0=1 and a1=0xffff before its native call.
void Game_RunEventInit_C03865()
{
    runInitEvent<&Game_ClearFlag3856>(kAddr_Game_RunEventInit_C03865, kAddr_Game_ClearFlag3856);
}

GA2_END_DISC_NS
