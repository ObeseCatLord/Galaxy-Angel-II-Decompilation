// t131: SetTimerAlarm (C06025, src/sdk/w_t131_sce.cpp). The callees (DIntr, EIntr, AllocTimerCounter, SetTimerHandler,
// StartTimerCounter) run for real on a runtime whose timer 2 registers are written to known values; the expected memory comes
// from their listings (record layout) and from the listing of C06025. Interrupts are enabled or disabled before each case and the
// Status.EIE bit must come back as it was. Each case runs as a guest entry (through the call-in thunk) and as a C++ call.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t27.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSp = 0x00180000u;
        constexpr uint64_t kRa = 0x00123450u;
        constexpr uint32_t kTimer2Count = 0x10001000u, kTimer2Mode = 0x10001010u;
        bool noCheckpoint(PS2Runtime &, R5900Context *) { return true; }

        struct Scope
        {
            PS2Runtime runtime;
            R5900Context initial{};
            R5900Context *ctx = nullptr;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            uint8_t *oldArena = ::ga2::g_arena;
            decltype(::ga2::abi::g_checkpointService) oldService = ::ga2::abi::g_checkpointService;
            bool ready = false;
            Scope()
            {
                ready = runtime.memory().initialize();
                if (!ready)
                    return;
                uint8_t *ram = runtime.memory().getRDRAM();
                auto &scheduler = runtime.eeScheduler();
                scheduler.reset(ram, initial);
                scheduler.bindMainContextForSyscall(initial, ram);
                ctx = scheduler.currentContext();
                if (!ctx)
                    return;
                ::ga2::g_env.runtime = &runtime;
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = ram;
                ::ga2::g_arena = ram;
                ::ga2::abi::g_checkpointService = &noCheckpoint;
            }
            ~Scope()
            {
                ::ga2::abi::g_checkpointService = oldService;
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
        };

        uint64_t reg(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
        void setReg(R5900Context &c, unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(c.r[r], v); }
        uint32_t rd32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void wr32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint64_t rd64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }

        constexpr uint32_t kState = kData_Data_D01288_t27; // counter state: +0xc serial, +0x10 count, +0x14 free list, +0x18 alarm list, +0x1c current id
        constexpr uint32_t kAlarmHead = kData_Word_2d3588_t106, kCurrent = kData_Word_2d358c_t106;
        static_assert(kData_Word_2d3588_t106 == kData_Data_D01288_t27 + 0x18u && kData_Word_2d358c_t106 == kData_Data_D01288_t27 + 0x1cu, "state layout");
        constexpr uint32_t kObj = 0x00c50000u, kObjNext = 0x00c51000u; // timer counter objects (64 byte aligned)
        constexpr uint32_t kRec = 0x00c60000u, kRecNext = 0x00c60010u; // 16 byte alarm records
        constexpr uint32_t kSerial = 0x1feu;
        constexpr uint64_t kCompare = 0x1122334455667788ull;
        constexpr uint32_t kArgument = 0xcafebabeu;
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kHandler = 0x296558u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kHandler = 0x27c418u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kHandler = 0x2a32d8u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kHandler = 0x2975d8u;
#else
        constexpr uint32_t kHandler = 0x27a958u;
#endif

        void checkAddresses()
        {
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(kData_Word_836500_t131 == 0x830000u + 0x6500u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(kData_Word_836500_t131 == 0x550000u + 0x4040u);
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(kData_Word_836500_t131 == 0x840000u - 0x7e80u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(kData_Word_836500_t131 == 0x560000u + 0x28c0u);
#else
            GA2T_CHECK(kData_Word_836500_t131 == 0x550000u + 0x54c0u);
#endif
        }

        void seedRegs(R5900Context &c, bool guest)
        {
            c.pc = guest ? kAddr_SetTimerAlarm : 0x00100000u;
            c.branch_pc = 0x00111110u;
            c.in_delay_slot = false;
            c.r[29] = _mm_set_epi64x(0x1234000000000000ll, kSp);
            c.r[31] = _mm_set_epi64x(0x9876000000000000ll, static_cast<int64_t>(kRa));
            for (unsigned r = 16; r <= 22; ++r)
                c.r[r] = _mm_set_epi64x(0x1111000000000000ll + (static_cast<int64_t>(r) << 48), 0x1122334455667700ll + r);
            c.r[28] = _mm_set_epi64x(0x5555000000000000ll, 0x00bb1230ll);
        }
        void checkPreserved(const R5900Context &c)
        {
            GA2T_CHECK(reg(c, 29) == kSp && reg(c, 31) == kRa && reg(c, 28) == 0x00bb1230u);
            for (unsigned r = 16; r <= 22; ++r)
                GA2T_CHECK(reg(c, r) == 0x1122334455667700ull + r);
        }
        void setTimer(Scope &scope)
        {
            GA2T_CHECK(scope.runtime.memory().writeIORegister(kTimer2Mode, 0xc00u));
            GA2T_CHECK(scope.runtime.memory().writeIORegister(kTimer2Count, 0x2222u));
        }
        // the world of one case: the alarm record pool, the counter state (one free object when `counters`)
        void freshWorld(bool records, bool counters)
        {
            std::memset(::ga2::g_arena, 0, 0x2000000);
            wr32(kData_Word_836500_t131, records ? kRec : 0u);
            wr32(kRec, kRecNext);
            wr32(kRec + 4u, 0x44444444u);
            wr32(kRec + 8u, 0x55555555u);
            wr32(kRec + 0xcu, 0x66666666u);
            wr32(kState + 0xcu, kSerial);
            wr32(kState + 0x10u, 0x7fffffffu);
            wr32(kState + 0x14u, counters ? kObj : 0u);
            wr32(kObj, kObjNext);
            wr32(kCurrent, 5u);
            wr32(kAlarmHead, 0u);
        }
    }

    int runW131SetTimerAlarm()
    {
        const int before = counters().failures;
        checkAddresses();
        for (const bool guest : {true, false})
            for (const bool enabled : {true, false})
            {
                Scope scope;
                GA2T_CHECK(scope.ready && scope.ctx != nullptr);
                if (!scope.ready || !scope.ctx)
                    return counters().failures - before;
                R5900Context &c = *scope.ctx;
                const uint32_t eie = enabled ? 0x10000u : 0u;
                const auto run = [&](uint64_t compare, uint64_t target, uint32_t argument) {
                    seedRegs(c, guest);
                    c.cop0_status = (c.cop0_status & ~0x10000u) | eie;
                    if (guest)
                    {
                        setReg(c, 4u, compare);
                        setReg(c, 5u, target);
                        setReg(c, 6u, argument);
                        ::ga2::abi::callin<&SetTimerAlarm, 0u>(::ga2::g_arena, &c, &scope.runtime);
                        GA2T_CHECK(c.pc == kRa);
                        return static_cast<int32_t>(reg(c, 2u));
                    }
                    return SetTimerAlarm(compare, target, argument);
                };
                // the frame (0x80 below kSp): s0 .. s6 at 0x10 intervals, ra at +0x70 (the callees run below it)
                const auto checkFrame = [&]() {
                    for (unsigned n = 0; n < 7u; ++n)
                        GA2T_CHECK(rd64(kSp - 0x80u + 0x10u * n) == 0x1122334455667700ull + 16u + n);
                    GA2T_CHECK(rd64(kSp - 0x80u + 0x70u) == kRa);
                };
                const auto interruptsBack = [&]() { GA2T_CHECK((c.cop0_status & 0x10000u) == eie); };
                // a zero target (whole register): 0x80000016, nothing touched (not even the interrupt state)
                freshWorld(true, true);
                GA2T_CHECK(run(kCompare, 0u, kArgument) == static_cast<int32_t>(0x80000016u));
                GA2T_CHECK(!guest || reg(c, 2u) == 0xffffffff80000016ull);
                GA2T_CHECK(rd32(kData_Word_836500_t131) == kRec && rd32(kRec + 4u) == 0x44444444u && rd32(kState + 0x14u) == kObj);
                checkPreserved(c);
                checkFrame();
                interruptsBack();
                // an empty free list: 0x80008005, no counter taken
                freshWorld(false, true);
                GA2T_CHECK(run(kCompare, 1u, kArgument) == static_cast<int32_t>(0x80008005u));
                GA2T_CHECK(!guest || reg(c, 2u) == 0xffffffff80008005ull);
                GA2T_CHECK(rd32(kData_Word_836500_t131) == 0u && rd32(kState + 0x14u) == kObj && rd32(kState + 0x10u) == 0x7fffffffu);
                checkPreserved(c);
                checkFrame();
                interruptsBack();
                // no counter available: the record goes back (list head, next word, +4 cleared), the counter's error is returned
                freshWorld(true, false);
                GA2T_CHECK(run(kCompare, 1u, kArgument) == static_cast<int32_t>(0x80008005u));
                GA2T_CHECK(!guest || reg(c, 2u) == 0xffffffff80008005ull);
                GA2T_CHECK(rd32(kData_Word_836500_t131) == kRec && rd32(kRec) == kRecNext && rd32(kRec + 4u) == 0u);
                GA2T_CHECK(rd32(kRec + 8u) == 0x55555555u && rd32(kRec + 0xcu) == 0x66666666u);
                checkPreserved(c);
                checkFrame();
                interruptsBack();
                // success: the target's low word may be zero as long as the whole register is not
                for (const bool armCompare : {false, true})
                {
                    for (const uint64_t target : {0x2000ull, 0x0000000100000000ull, 0xfedcba9876543210ull, 0x80000000ull})
                    {
                        freshWorld(true, true);
                        setTimer(scope);
                        if (armCompare) wr32(kState + 0x1cu, 0xffffffffu);
                        const int32_t got = run(kCompare, target, kArgument);
                        const uint32_t nextSerial = kSerial + 1u;
                        const uint32_t generation = ((nextSerial << 1u) & 0x3feu) | 1u;
                        const uint32_t handle = (kObj << 4u) | generation;
                        const uint32_t expect = (kRec << 4u) | (handle & 0xfeu) | 1u;
                        GA2T_CHECK(static_cast<uint32_t>(got) == expect);
                        GA2T_CHECK(!guest || reg(c, 2u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(expect))));
                        // the record: popped from the list (the list now starts at the next record), counter, target, argument
                        GA2T_CHECK(rd32(kData_Word_836500_t131) == kRecNext);
                        GA2T_CHECK(rd32(kRec + 4u) == handle && rd32(kRec + 8u) == static_cast<uint32_t>(target) && rd32(kRec + 0xcu) == kArgument);
                        // SetTimerHandler(handle, compare, handler, record): handler word, compare, gp, common and mode bit 1 on the counter object
                        GA2T_CHECK(rd32(kObj + 0x28u) == kHandler && rd64(kObj + 0x20u) == kCompare);
                        GA2T_CHECK(rd32(kObj + 0x2cu) == 0x00bb1230u && rd32(kObj + 0x30u) == kRec);
                        // StartTimerCounter(handle): bit 0 on as well, the object joins the alarm list
                        GA2T_CHECK(rd32(kObj + 0xcu) == 3u && rd32(kAlarmHead) == kObj);
                        GA2T_CHECK(rd32(kState + 0x14u) == kObjNext);
                        if (armCompare) GA2T_CHECK(c.cop0_errorepc == kAddr_iStartTimerCounter + 0x94u);
                        checkPreserved(c);
                        checkFrame();
                        interruptsBack();
                    }
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW131SetTimerAlarm);
}
GA2_END_DISC_NS
