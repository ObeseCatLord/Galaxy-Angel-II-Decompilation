// Art-free tests of iStartTimerCounter (C06009) and iSetTimerHandler (C06018), src/sdk/w_t113_sce.cpp. Each native is entered as the
// guest function (ctx->pc at its entry, sp and ra seeded; the guest return state is checked) and as a C++ call, on a runtime whose
// timer 2 registers are written to known values. The expected system time is computed from the counter state and the timer
// registers as the listing of iGetTimerSystemTime has it; the alarm list is checked against hand-built orders.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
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
        constexpr uint32_t kSp113 = 0x00180000u;
        constexpr uint64_t kRa113 = 0x00123450u;
        constexpr uint32_t kTimer2Count = 0x10001000u, kTimer2Mode = 0x10001010u;
        bool g_guest113 = true;

        bool noCheckpoint113(PS2Runtime &, R5900Context *) { return true; }

        struct Scope113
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

            Scope113()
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
                ::ga2::abi::g_checkpointService = &noCheckpoint113;
            }
            ~Scope113()
            {
                ::ga2::abi::g_checkpointService = oldService;
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
            R5900Context &c() { return *ctx; }
        };

        uint64_t reg113(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
        void set113(R5900Context &c, unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(c.r[r], v); }
        uint64_t sx113(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        uint32_t rd32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void wr32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint64_t rd64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void wr64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }

        void seed113(R5900Context &c, uint32_t entry)
        {
            c.pc = g_guest113 ? entry : 0x00100000u;
            c.branch_pc = 0x00111110u;
            c.in_delay_slot = false;
            c.r[29] = _mm_set_epi64x(0x1234000000000000ll, kSp113);
            c.r[31] = _mm_set_epi64x(0x9876000000000000ll, static_cast<int64_t>(kRa113));
            c.r[16] = _mm_set_epi64x(0x1111000000000000ll, 0x1122334455667788ll);
            c.r[17] = _mm_set_epi64x(0x2222000000000000ll, 0x0102030405060708ll);
            c.r[18] = _mm_set_epi64x(0x3333000000000000ll, 0x1112131415161718ll);
            c.r[19] = _mm_set_epi64x(0x4444000000000000ll, 0x2122232425262728ll);
            c.r[28] = _mm_set_epi64x(0x5555000000000000ll, 0x00bb1230ll); // gp
        }
        void checkReturn113(const R5900Context &c, uint32_t entry, uint32_t jrOffset)
        {
            if (g_guest113)
                GA2T_CHECK(c.pc == kRa113 && c.branch_pc == entry + jrOffset && !c.in_delay_slot);
            GA2T_CHECK(reg113(c, 29) == kSp113 && reg113(c, 31) == kRa113);
            GA2T_CHECK(reg113(c, 16) == 0x1122334455667788ull && reg113(c, 17) == 0x0102030405060708ull &&
                       reg113(c, 18) == 0x1112131415161718ull && reg113(c, 19) == 0x2122232425262728ull);
        }

        constexpr uint32_t kCounter = kData_Data_D01288_t27;
        constexpr uint32_t kCur = kData_Word_2d358c_t106, kHead = kData_Word_2d3588_t106;
        static_assert(kData_Word_2d358c_t106 == kData_Data_D01288_t27 + 0x1cu && kData_Word_2d3588_t106 == kData_Data_D01288_t27 + 0x18u,
                      "the current id word and the alarm list head are at +0x1c and +0x18 of the counter state");
        constexpr uint32_t record = 0x00c50000u, nodeB = 0x00c51000u, tag = 0x15u;
        constexpr int64_t id = static_cast<int64_t>(((record >> 6) << 10) | tag);

        // the timer 2 registers and the counter state as iGetTimerSystemTime reads them; returns the time it computes
        uint64_t setTimer(Scope113 &scope, uint32_t count, uint64_t counter)
        {
            GA2T_CHECK(scope.runtime.memory().writeIORegister(kTimer2Mode, 0xc00u));
            GA2T_CHECK(scope.runtime.memory().writeIORegister(kTimer2Count, count));
            wr64(kCounter, counter);
            const uint32_t timerMode = scope.runtime.memory().readIORegister(kTimer2Mode);
            const uint32_t timerCount = scope.runtime.memory().readIORegister(kTimer2Count);
            return (static_cast<uint64_t>(timerCount) | ((counter + ((timerMode & 0x800u) != 0u ? 1u : 0u)) << 16)) << ((timerMode & 3u) == 0u ? 0u : (2u << (timerMode & 3u)));
        }
        void clearRam113() { std::memset(::ga2::g_arena, 0, 0x2000000); }
        // a second alarm node whose key (+0x20 + +0x10 - +0x18) is `key`
        void makeNodeB(uint64_t key)
        {
            wr64(nodeB + 0x10u, 0u);
            wr64(nodeB + 0x18u, 0u);
            wr64(nodeB + 0x20u, key);
        }
    }

    // ------------------------------------------------------------------------------------------------ C06009
    int startTimerCounterBody113()
    {
        Scope113 scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return 1;
        const int before = counters().failures;
        constexpr uint32_t entry = kAddr_iStartTimerCounter;
        auto fresh = [&](uint32_t mode, int32_t current) {
            clearRam113();
            wr32(record + 8u, tag);
            wr32(record + 0xcu, mode);
            wr64(record + 0x10u, 0xffffffffffffff00ull);
            wr64(record + 0x18u, 0x10ull);
            wr64(record + 0x20u, 0x1000ull);
            wr32(kCur, static_cast<uint32_t>(current));
            seed113(scope.c(), entry);
        };
        auto call = [&](int64_t value) { return iStartTimerCounter(value); };
        auto untouched = [&]() {
            GA2T_CHECK(rd64(record + 0x10u) == 0xffffffffffffff00ull && rd32(kHead) == 0u);
        };
        // a negative id (the whole register), also with a matching low word
        fresh(0u, -1);
        GA2T_CHECK(call(id | (int64_t{1} << 63)) == static_cast<int32_t>(0x80008002u));
        checkReturn113(scope.c(), entry, 0xa4u);
        GA2T_CHECK(!g_guest113 || reg113(scope.c(), 2u) == sx113(0x80008002u));
        untouched();
        // the low ten bits differ from the word at +8
        fresh(0u, -1);
        GA2T_CHECK(call(id + 1) == static_cast<int32_t>(0x80008002u));
        GA2T_CHECK(call(id ^ 0x200) == static_cast<int32_t>(0x80008002u));
        untouched();
        // upper bits set (positive): the record comes from the low word; the whole-register compare with the current id fails
        fresh(0u, static_cast<int32_t>(id));
        setTimer(scope, 0x100u, 1u);
        GA2T_CHECK(call(id | (int64_t{1} << 32)) == 0);
        // the id equals the current id word: 0x80000010, nothing changes
        fresh(3u, static_cast<int32_t>(id));
        GA2T_CHECK(call(id) == static_cast<int32_t>(0x80000010u));
        checkReturn113(scope.c(), entry, 0xa4u);
        GA2T_CHECK((!g_guest113 || reg113(scope.c(), 2u) == sx113(0x80000010u)) && rd32(record + 0xcu) == 3u);
        untouched();
        // already running (bit 0): 1, nothing changes
        for (uint32_t mode : {1u, 3u, 0xffffffffu, 0x81u})
        {
            fresh(mode, -1);
            GA2T_CHECK(call(id) == 1);
            checkReturn113(scope.c(), entry, 0xa4u);
            GA2T_CHECK((!g_guest113 || reg113(scope.c(), 2u) == 1u) && rd32(record + 0xcu) == mode);
            untouched();
        }
        // not running, bit 1 clear: the time becomes the start, bit 0 is set, the alarm list stays untouched
        for (uint32_t mode : {0u, 0x80u, 0xfffffffcu})
        {
            fresh(mode, -1);
            const uint64_t now = setTimer(scope, 0x1234u, 0x42u);
            GA2T_CHECK(call(id) == 0);
            checkReturn113(scope.c(), entry, 0xa4u);
            GA2T_CHECK(!g_guest113 || reg113(scope.c(), 2u) == 0u);
            GA2T_CHECK(rd64(record + 0x10u) == now && rd64(record + 0x18u) == 0x10ull && rd64(record + 0x20u) == 0x1000ull);
            GA2T_CHECK(rd32(record + 0xcu) == (mode | 1u) && rd32(kHead) == 0u && rd32(record) == 0u && rd32(record + 4u) == 0u);
        }
        // bit 1 set: the record goes into the alarm list and SetNextComp(now) runs (a non-negative current id word makes it return
        // at once, leaving the time in a3 and the status word in v1)
        for (uint32_t mode : {2u, 0xfffffffeu, 0x82u})
        {
            for (int where = 0; where < 3; ++where) // 0: empty list, 1: a node with a larger key, 2: a node with a smaller key
            {
                fresh(mode, 5);
                const uint64_t now = setTimer(scope, 0x2222u, 0x10ull);
                const uint64_t key = now + 0x1000ull - 0x10ull; // (+0x20 + +0x10) - +0x18 with the new start
                if (where != 0)
                {
                    makeNodeB(where == 1 ? key + 1u : key - 1u);
                    wr32(nodeB, 0u);
                    wr32(nodeB + 4u, 0u);
                    wr32(kHead, nodeB);
                }
                GA2T_CHECK(call(id) == 0);
                checkReturn113(scope.c(), entry, 0xa4u);
                GA2T_CHECK(rd64(record + 0x10u) == now && rd32(record + 0xcu) == (mode | 1u));
                if (where == 0)
                    GA2T_CHECK(rd32(kHead) == record && rd32(record) == 0u && rd32(record + 4u) == 0u);
                else if (where == 1)
                    GA2T_CHECK(rd32(kHead) == record && rd32(record) == nodeB && rd32(record + 4u) == 0u && rd32(nodeB + 4u) == record);
                else
                    GA2T_CHECK(rd32(kHead) == nodeB && rd32(nodeB) == record && rd32(record + 4u) == nodeB && rd32(record) == 0u);
                GA2T_CHECK(reg113(scope.c(), 7u) == now); // SetNextComp(now): a3
                GA2T_CHECK(reg113(scope.c(), 3u) == 5u);  // the status word it loaded
            }
        }
        return counters().failures - before;
    }

    int runW113StartTimerCounter()
    {
        int failures = 0;
        for (const bool guest : {true, false})
        {
            g_guest113 = guest;
            failures += startTimerCounterBody113();
        }
        g_guest113 = true;
        return failures;
    }
    GA2T_REGISTER(runW113StartTimerCounter);

    // ------------------------------------------------------------------------------------------------ C06018
    int setTimerHandlerBody113()
    {
        Scope113 scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return 1;
        const int before = counters().failures;
        constexpr uint32_t entry = kAddr_iSetTimerHandler;
        constexpr uint64_t compare = 0x1122334455667788ull;
        constexpr uint32_t common = 0x12345678u;
        auto fresh = [&](uint32_t mode, int32_t current) {
            clearRam113();
            wr32(record + 8u, tag);
            wr32(record + 0xcu, mode);
            wr64(record + 0x10u, 0x1000ull);
            wr64(record + 0x18u, 0x10ull);
            wr64(record + 0x20u, 0xaaaabbbbccccddddull);
            wr32(record + 0x28u, 0x5a5a5a5au);
            wr32(record + 0x2cu, 0x6b6b6b6bu);
            wr32(record + 0x30u, 0x7c7c7c7cu);
            wr32(kCur, static_cast<uint32_t>(current));
            seed113(scope.c(), entry);
        };
        auto call = [&](int64_t value, uint64_t handler) { return iSetTimerHandler(value, compare, handler, common); };
        auto untouchedFields = [&]() {
            GA2T_CHECK(rd64(record + 0x20u) == 0xaaaabbbbccccddddull && rd32(record + 0x28u) == 0x5a5a5a5au);
            GA2T_CHECK(rd32(record + 0x2cu) == 0x6b6b6b6bu && rd32(record + 0x30u) == 0x7c7c7c7cu);
        };
        // negative id (whole register), low bits differing from the word at +8
        fresh(0u, 5);
        GA2T_CHECK(call(id | (int64_t{1} << 63), 0x2000u) == static_cast<int32_t>(0x80008002u));
        checkReturn113(scope.c(), entry, 0xecu);
        GA2T_CHECK(!g_guest113 || reg113(scope.c(), 2u) == sx113(0x80008002u));
        untouchedFields();
        GA2T_CHECK(call(id + 1, 0x2000u) == static_cast<int32_t>(0x80008002u));
        GA2T_CHECK(call(id ^ 0x200, 0x2000u) == static_cast<int32_t>(0x80008002u));
        untouchedFields();
        GA2T_CHECK(rd32(record + 0xcu) == 0u);
        // the id equals the current id word
        fresh(2u, static_cast<int32_t>(id));
        GA2T_CHECK(call(id, 0x2000u) == static_cast<int32_t>(0x80000010u));
        checkReturn113(scope.c(), entry, 0xecu);
        GA2T_CHECK((!g_guest113 || reg113(scope.c(), 2u) == sx113(0x80000010u)) && rd32(record + 0xcu) == 2u);
        untouchedFields();
        // handler 0 (no handler record): bit 1 cleared, the handler word zeroed; nothing else of the record changes. SetNextComp(now) runs.
        for (uint32_t mode : {0u, 1u, 0xfffffffcu, 0x81u})
        {
            fresh(mode, 5);
            const uint64_t now = setTimer(scope, 0x3333u, 0x20ull);
            GA2T_CHECK(call(id, 0u) == 0);
            checkReturn113(scope.c(), entry, 0xecu);
            GA2T_CHECK(!g_guest113 || reg113(scope.c(), 2u) == 0u);
            GA2T_CHECK(rd32(record + 0xcu) == (mode & 0xfffffffdu) && rd32(record + 0x28u) == 0u);
            GA2T_CHECK(rd64(record + 0x20u) == 0xaaaabbbbccccddddull && rd32(record + 0x2cu) == 0x6b6b6b6bu && rd32(record + 0x30u) == 0x7c7c7c7cu);
            GA2T_CHECK(rd32(kHead) == 0u);
            GA2T_CHECK(reg113(scope.c(), 7u) == now && reg113(scope.c(), 3u) == 5u);
        }
        // with a handler (also one whose low word is zero but whose whole register is not): fields stored, gp stored; a running record
        // (bit 0) joins the alarm list
        for (const uint64_t handler : {0x2000ull, 0x0000000100000000ull, 0xfedcba9876543210ull})
        {
            for (uint32_t mode : {0u, 1u, 0x80000001u, 0xfffffffcu})
            {
                for (int where = 0; where < 3; ++where)
                {
                    fresh(mode, 5);
                    const uint64_t now = setTimer(scope, 0x4444u, 0x30ull);
                    const uint64_t key = compare + 0x1000ull - 0x10ull; // (+0x20 + +0x10) - +0x18 with the new compare
                    if (where != 0 && (mode & 1u) != 0u)
                    {
                        makeNodeB(where == 1 ? key + 1u : key - 1u);
                        wr32(nodeB, 0u);
                        wr32(nodeB + 4u, 0u);
                        wr32(kHead, nodeB);
                    }
                    GA2T_CHECK(call(id, handler) == 0);
                    checkReturn113(scope.c(), entry, 0xecu);
                    GA2T_CHECK(!g_guest113 || reg113(scope.c(), 2u) == 0u);
                    GA2T_CHECK(rd64(record + 0x20u) == compare && rd32(record + 0x28u) == static_cast<uint32_t>(handler));
                    GA2T_CHECK(rd32(record + 0xcu) == (mode | 2u) && rd32(record + 0x2cu) == 0x00bb1230u && rd32(record + 0x30u) == common);
                    GA2T_CHECK(rd64(record + 0x10u) == 0x1000ull && rd64(record + 0x18u) == 0x10ull);
                    if ((mode & 1u) == 0u || where == 0)
                    {
                        if ((mode & 1u) != 0u)
                            GA2T_CHECK(rd32(kHead) == record && rd32(record) == 0u && rd32(record + 4u) == 0u);
                        else
                            GA2T_CHECK(rd32(kHead) == 0u);
                    }
                    else if (where == 1)
                        GA2T_CHECK(rd32(kHead) == record && rd32(record) == nodeB && rd32(record + 4u) == 0u && rd32(nodeB + 4u) == record);
                    else
                        GA2T_CHECK(rd32(kHead) == nodeB && rd32(nodeB) == record && rd32(record + 4u) == nodeB && rd32(record) == 0u);
                    GA2T_CHECK(reg113(scope.c(), 7u) == now && reg113(scope.c(), 3u) == 5u);
                }
            }
        }
        // a record that already has a handler (bit 1) is unlinked first (C05999: the head moves to the next node, the previous link
        // of the record is cleared), then the mode word is read again; here the record is the head with a second node behind it
        for (const uint32_t mode : {2u, 3u, 0xfffffffeu})
        {
            for (const uint64_t handler : {0ull, 0x2000ull})
            {
                fresh(mode, 5);
                const uint64_t now = setTimer(scope, 0x5555u, 0x40ull);
                makeNodeB(compare + 0x1000ull - 0x10ull + 1u); // after the unlink and the re-insert of a running record: before nodeB
                wr32(record, nodeB);
                wr32(record + 4u, 0u);
                wr32(nodeB, 0u);
                wr32(nodeB + 4u, record);
                wr32(kHead, record);
                GA2T_CHECK(call(id, handler) == 0);
                checkReturn113(scope.c(), entry, 0xecu);
                GA2T_CHECK(rd32(record + 0x28u) == static_cast<uint32_t>(handler));
                if (handler == 0u)
                {
                    GA2T_CHECK(rd32(record + 0xcu) == (mode & 0xfffffffdu));
                    GA2T_CHECK(rd32(kHead) == nodeB && rd32(nodeB + 4u) == 0u && rd32(record + 4u) == 0u && rd32(record) == nodeB);
                }
                else
                {
                    GA2T_CHECK(rd32(record + 0xcu) == (mode | 2u));
                    if ((mode & 1u) != 0u)
                        GA2T_CHECK(rd32(kHead) == record && rd32(record) == nodeB && rd32(record + 4u) == 0u && rd32(nodeB + 4u) == record);
                    else
                        GA2T_CHECK(rd32(kHead) == nodeB && rd32(nodeB + 4u) == 0u && rd32(record + 4u) == 0u);
                }
                GA2T_CHECK(reg113(scope.c(), 7u) == now && reg113(scope.c(), 3u) == 5u);
            }
        }
        return counters().failures - before;
    }

    int runW113SetTimerHandler()
    {
        int failures = 0;
        for (const bool guest : {true, false})
        {
            g_guest113 = guest;
            failures += setTimerHandlerBody113();
        }
        g_guest113 = true;
        return failures;
    }
    GA2T_REGISTER(runW113SetTimerHandler);
}
GA2_END_DISC_NS
