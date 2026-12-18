// Art-free tests of the wave t107 natives that run on a runtime scheduler (compiled once per disc): the RTTI initializer C06220,
// _sceFsWaitS (C05891), cmd_sem_init (C05200) and iStopTimerCounter (C06011). Each native is entered as the guest function
// (ctx->pc at its entry, sp and ra seeded) and the guest return state is checked. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t107.h"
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
        constexpr uint32_t kSp107 = 0x00180000u;
        constexpr uint64_t kRa107 = 0x00123450u;
        constexpr uint64_t kS0Marker = 0x1122334455667788ull;
        constexpr uint32_t kEie107 = 0x00010000u;

        bool g_guest107 = true; // true: entered as the guest function (pc at the entry); false: called from C++

        bool noCheckpoint107(PS2Runtime &, R5900Context *) { return true; }

        struct Scope107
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

            Scope107()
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
                ::ga2::abi::g_checkpointService = &noCheckpoint107;
            }
            ~Scope107()
            {
                ::ga2::abi::g_checkpointService = oldService;
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
            R5900Context &c() { return *ctx; }
        };

        uint64_t reg107(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
        void set107(R5900Context &c, unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(c.r[r], v); }
        uint64_t sx107(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        uint32_t rd32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void wr32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint64_t rd64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void wr64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }

        void clearRam107() { std::memset(::ga2::g_arena, 0, 0x2000000); }

        void seed107(R5900Context &c, uint32_t entry)
        {
            c.pc = g_guest107 ? entry : 0x00100000u;
            c.branch_pc = 0x00111110u;
            c.in_delay_slot = false;
            c.r[29] = _mm_set_epi64x(0x1234000000000000ll, kSp107);
            c.r[31] = _mm_set_epi64x(0x9876000000000000ll, static_cast<int64_t>(kRa107));
            c.r[16] = _mm_set_epi64x(0x1111000000000000ll, static_cast<int64_t>(kS0Marker));
            c.r[17] = _mm_set_epi64x(0x2222000000000000ll, 0x0102030405060708ll);
            c.r[18] = _mm_set_epi64x(0x3333000000000000ll, 0x1112131415161718ll);
        }
        // the guest return state: jr at entry + jrOffset, sp, ra and the saved registers restored
        void checkReturn107(const R5900Context &c, uint32_t entry, uint32_t jrOffset)
        {
            if (g_guest107)
                GA2T_CHECK(c.pc == kRa107 && c.branch_pc == entry + jrOffset && !c.in_delay_slot);
            GA2T_CHECK(reg107(c, 29) == kSp107 && reg107(c, 31) == kRa107);
            GA2T_CHECK(reg107(c, 16) == static_cast<uint64_t>(kS0Marker) && reg107(c, 17) == 0x0102030405060708ull &&
                       reg107(c, 18) == 0x1112131415161718ull);
        }
    }

    // ------------------------------------------------------------------------------------------------ C06220
    int runW107RttiC06220()
    {
        Scope107 scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return 1;
        const int before = counters().failures;
        // the parents' objects (guard word at +0, the name they store) as the listings of C06222 and C06224 have them
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t p1 = 0x004e6548u, p1Name = 0x002dc018u, p2 = 0x004e6550u, p2Name = 0x002dc048u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t p1 = 0x005040c8u, p1Name = 0x002f8828u, p2 = 0x005040d0u, p2Name = 0x002f8858u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t p1 = 0x004e81c8u, p1Name = 0x002ddb98u, p2 = 0x004e81d0u, p2Name = 0x002ddbc8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t p1 = 0x00512948u, p1Name = 0x00306aa8u, p2 = 0x00512950u, p2Name = 0x00306ad8u;
#else
        constexpr uint32_t p1 = 0x00505548u, p1Name = 0x002f9928u, p2 = 0x00505550u, p2Name = 0x002f9958u;
#endif
        constexpr uint32_t own = kData_Obj_C06220_t107, ownName = kData_Str_C06220_Name_t107, ownBases = kData_Str_C06220_Bases_t107;
        constexpr uint32_t entry = kAddr___tf17CSpaceSoundSource_C06220;
        struct Case { uint32_t ownGuard, p1Guard, p2Guard; };
        const Case cases[] = {{0xdeadbeefu, 0u, 0u},   {0x80000000u, 1u, 1u}, {0xffffffffu, 0u, 1u}, {0u, 0x7fffffffu, 0xffffffffu},
                              {0u, 0u, 5u},            {0u, 5u, 0u},          {0u, 0u, 0u},           {1u, 0u, 0u}};
        for (const Case &k : cases)
        {
            clearRam107();
            wr32(own, k.ownGuard);
            wr32(own + 4u, 0xa5a5a5a5u);
            wr32(own + 8u, 0xa5a5a5a5u);
            wr32(own + 0xcu, 0xa5a5a5a5u);
            for (uint32_t p : {p1, p2})
            {
                wr32(p + 4u, 0xa5a5a5a5u);
                wr32(p + 8u, 0xa5a5a5a5u);
            }
            wr32(p1, k.p1Guard);
            wr32(p2, k.p2Guard);
            seed107(scope.c(), entry);
            set107(scope.c(), 2u, 0x76543210fedcba98ull);
            const uint64_t cyclesBefore = scope.runtime.eeScheduler().eeCycleCount();
            const ::ga2::gptr<void> result = __tf17CSpaceSoundSource_C06220();
            const uint64_t cycles = scope.runtime.eeScheduler().eeCycleCount() - cyclesBefore;
            GA2T_CHECK(result.addr == own && reg107(scope.c(), 2u) == own);
            checkReturn107(scope.c(), entry, 0x54u);
            GA2T_CHECK(rd64(kSp107 - 0x10u) == kS0Marker && rd64(kSp107 - 8u) == kRa107); // the saved s0 and ra
            const bool run = k.ownGuard == 0u;
            if (!run)
            {
                GA2T_CHECK(rd32(own) == k.ownGuard && rd32(own + 4u) == 0xa5a5a5a5u && rd32(own + 8u) == 0xa5a5a5a5u);
                GA2T_CHECK(rd32(p1) == k.p1Guard && rd32(p2) == k.p2Guard && cycles == 0u);
                continue;
            }
            // the class object: name, vtable word, bases string, base count 2
            GA2T_CHECK(rd32(own) == ownName && rd32(own + 8u) == ownBases && rd32(own + 0xcu) == 2u && rd32(own + 4u) != 0xa5a5a5a5u);
            // a parent with a zero guard has been made (its name stored), the other one is untouched
            if (k.p1Guard == 0u)
                GA2T_CHECK(rd32(p1) == p1Name && rd32(p1 + 4u) != 0xa5a5a5a5u);
            else
                GA2T_CHECK(rd32(p1) == k.p1Guard && rd32(p1 + 4u) == 0xa5a5a5a5u);
            if (k.p2Guard == 0u)
                GA2T_CHECK(rd32(p2) == p2Name && rd32(p2 + 4u) != 0xa5a5a5a5u);
            else
                GA2T_CHECK(rd32(p2) == k.p2Guard && rd32(p2 + 4u) == 0xa5a5a5a5u);
            // eight cycles per JAL: the two parents and the constructor, plus one inside every parent that built its object
            GA2T_CHECK(cycles == 8u * (3u + (k.p1Guard == 0u ? 1u : 0u) + (k.p2Guard == 0u ? 1u : 0u)));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW107RttiC06220);

    // ------------------------------------------------------------------------------------------------ C05891
    int fsWaitSBody107()
    {
        Scope107 scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return 1;
        const int before = counters().failures;
        auto &scheduler = scope.runtime.eeScheduler();
        constexpr uint32_t entry = kAddr__sceFsWaitS;
        // the semaphore exists (the word holds its id): one WaitSema takes the count, C05890 changes nothing
        clearRam107();
        const int sema = scheduler.createSemaphore(2, 4, 0u, 0u);
        GA2T_CHECK(sema > 0);
        wr32(kData_Word_FsSema_t107, static_cast<uint32_t>(sema));
        seed107(scope.c(), entry);
        GA2T_CHECK(_sceFsWaitS() == 0);
        GA2T_CHECK(scheduler.semaphore(sema)->count == 1 && rd32(kData_Word_FsSema_t107) == static_cast<uint32_t>(sema));
        checkReturn107(scope.c(), entry, 0x24u);
        if (g_guest107)
            GA2T_CHECK(reg107(scope.c(), 2u) == 0u);
        seed107(scope.c(), entry);
        GA2T_CHECK(_sceFsWaitS() == 0);
        GA2T_CHECK(scheduler.semaphore(sema)->count == 0);
        checkReturn107(scope.c(), entry, 0x24u);
        // the word is still -1: C05890 creates the semaphore (count 1, maximum 1) and the wait takes it
        clearRam107();
        wr32(kData_Word_FsSema_t107, 0xffffffffu);
        seed107(scope.c(), entry);
        GA2T_CHECK(_sceFsWaitS() == 0);
        const uint32_t id = rd32(kData_Word_FsSema_t107);
        GA2T_CHECK(id != 0xffffffffu && scheduler.semaphore(static_cast<int>(id)) != nullptr);
        if (scheduler.semaphore(static_cast<int>(id)) != nullptr)
            GA2T_CHECK(scheduler.semaphore(static_cast<int>(id))->count == 0 && scheduler.semaphore(static_cast<int>(id))->maxCount == 1);
        checkReturn107(scope.c(), entry, 0x24u);
        // a word that names no semaphore: the wait fails at once, the result is still 0
        clearRam107();
        wr32(kData_Word_FsSema_t107, 0x7ffffff0u);
        seed107(scope.c(), entry);
        GA2T_CHECK(_sceFsWaitS() == 0);
        GA2T_CHECK(rd32(kData_Word_FsSema_t107) == 0x7ffffff0u);
        checkReturn107(scope.c(), entry, 0x24u);
        return counters().failures - before;
    }

    int runW107FsWaitS()
    {
        int failures = 0;
        for (const bool guest : {true, false})
        {
            g_guest107 = guest;
            failures += fsWaitSBody107();
        }
        g_guest107 = true;
        return failures;
    }
    GA2T_REGISTER(runW107FsWaitS);

    // ------------------------------------------------------------------------------------------------ C05200
    int cmdSemInitBody107()
    {
        Scope107 scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return 1;
        const int before = counters().failures;
        auto &scheduler = scope.runtime.eeScheduler();
        constexpr uint32_t entry = kAddr_cmd_sem_init;
        constexpr uint32_t frame = kSp107 - 0x60u;
        const uint32_t words[3] = {kData_Word_CdNcmdSema_t107, kData_Word_CdScmdSema_t107, kData_Word_CdRcmdSema_t107};
        const uint32_t names[4] = {kData_Str_CdNcmdSema_t107, kData_Str_CdScmdSema_t107, kData_Str_CdRcmdSema_t107, kData_Str_CdCallbackSema_t107};
        // which of the three words are -1 (bit 0..2): any one of them makes all four semaphores
        for (unsigned mask = 0; mask < 8u; ++mask)
        {
            clearRam107();
            const int probe = scheduler.createSemaphore(0, 1, 0u, 0u); // the id allocator's position
            for (unsigned i = 0; i < 3u; ++i)
                wr32(words[i], (mask >> i) & 1u ? 0xffffffffu : 0x00001000u + i);
            wr32(kData_Word_CdCallbackSema_t107, 0xcafe0001u);
            wr32(kData_Word_CdSemaFlag_t107, 0x77777777u);
            // the descriptor words the function does not write keep what the stack held
            for (uint32_t off : {0x00u, 0x0cu, 0x10u, 0x18u, 0x1cu})
                wr32(frame + off, 0xa5a5a500u + off);
            seed107(scope.c(), entry);
            cmd_sem_init();
            checkReturn107(scope.c(), entry, 0xdcu);
            const int next = scheduler.createSemaphore(0, 1, 0u, 0u);
            if (mask == 0u)
            {
                GA2T_CHECK(next == probe + 1); // nothing was created
                GA2T_CHECK(rd32(words[0]) == 0x1000u && rd32(words[1]) == 0x1001u && rd32(words[2]) == 0x1002u);
                GA2T_CHECK(rd32(kData_Word_CdCallbackSema_t107) == 0xcafe0001u && rd32(kData_Word_CdSemaFlag_t107) == 0x77777777u);
                GA2T_CHECK(rd32(frame + 4u) == 0u && rd32(frame + 8u) == 0u && rd32(frame + 0x14u) == 0u); // not written
                continue;
            }
            GA2T_CHECK(next == probe + 5); // four created
            const uint32_t ids[4] = {rd32(words[0]), rd32(words[1]), rd32(words[2]), rd32(kData_Word_CdCallbackSema_t107)};
            for (unsigned i = 0; i < 4u; ++i)
            {
                GA2T_CHECK(ids[i] == static_cast<uint32_t>(probe + 1 + static_cast<int>(i)));
                const EeSemaphore *sema = scheduler.semaphore(static_cast<int>(ids[i]));
                GA2T_CHECK(sema != nullptr);
                if (sema != nullptr)
                    GA2T_CHECK(sema->maxCount == 1 && sema->initCount == (i < 3u ? 1 : 0) && sema->count == (i < 3u ? 1 : 0));
            }
            GA2T_CHECK(rd32(kData_Word_CdSemaFlag_t107) == 0u);
            // the descriptor at sp - 0x60 after the last call: +4 = 1, +8 = 0, +0x14 = the callback name; the others are untouched
            GA2T_CHECK(rd32(frame + 4u) == 1u && rd32(frame + 8u) == 0u && rd32(frame + 0x14u) == names[3]);
            for (uint32_t off : {0x00u, 0x0cu, 0x10u, 0x18u, 0x1cu})
                GA2T_CHECK(rd32(frame + off) == 0xa5a5a500u + off);
        }
        return counters().failures - before;
    }

    int runW107CmdSemInit()
    {
        int failures = 0;
        for (const bool guest : {true, false})
        {
            g_guest107 = guest;
            failures += cmdSemInitBody107();
        }
        g_guest107 = true;
        return failures;
    }
    GA2T_REGISTER(runW107CmdSemInit);

    // ------------------------------------------------------------------------------------------------ C06011
    int stopTimerCounterBody107()
    {
        Scope107 scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return 1;
        const int before = counters().failures;
        constexpr uint32_t entry = kAddr_iStopTimerCounter;
        constexpr uint32_t record = 0x00c50000u, nodeB = 0x00c51000u;
        constexpr uint32_t kCur = kData_Word_TimerSysCur_t107, kHead = kData_Word_TimerSysCur_t107 - 4u;
        constexpr uint32_t kCounter = kData_Data_D01288_t27;
        static_assert(kData_Word_TimerSysCur_t107 == kData_Data_D01288_t27 + 0x1cu, "the current id word is at +0x1c of the counter state");
        constexpr uint32_t tag = 0x15u;
        constexpr int64_t id = static_cast<int64_t>(((record >> 6) << 10) | tag);
        constexpr uint32_t kTimer2Count = 0x10001000u, kTimer2Mode = 0x10001010u;
        auto fresh = [&](uint32_t mode, int32_t current) {
            clearRam107();
            wr32(record + 8u, tag);
            wr32(record + 0xcu, mode);
            wr64(record + 0x10u, 0xffffffffffffff00ull);
            wr64(record + 0x18u, 0x0123456789abcdefull);
            wr32(kCur, static_cast<uint32_t>(current));
            wr32(record, nodeB);
            wr32(record + 4u, 0u);
            wr32(nodeB + 4u, record);
            wr32(nodeB, 0u);
            wr32(kHead, record);
            seed107(scope.c(), entry);
        };
        auto call = [&](int64_t value) { return iStopTimerCounter(value); };
        auto untouched = [&]() {
            GA2T_CHECK(rd64(record + 0x10u) == 0xffffffffffffff00ull && rd64(record + 0x18u) == 0x0123456789abcdefull);
            GA2T_CHECK(rd32(kHead) == record && rd32(nodeB + 4u) == record && rd32(record + 4u) == 0u);
        };

        // a negative id (the whole register), also with a matching low word
        fresh(1u, -1);
        GA2T_CHECK(call(id | (int64_t{1} << 63)) == static_cast<int32_t>(0x80008002u));
        checkReturn107(scope.c(), entry, 0xbcu);
        GA2T_CHECK(!g_guest107 || reg107(scope.c(), 2u) == sx107(0x80008002u));
        untouched();
        // the low ten bits differ from the word at +8
        fresh(1u, -1);
        GA2T_CHECK(call(id + 1) == static_cast<int32_t>(0x80008002u));
        GA2T_CHECK(call(id ^ 0x200) == static_cast<int32_t>(0x80008002u));
        untouched();
        // upper bits set (positive): the record comes from the low word, the id compare with the current id fails
        fresh(1u, static_cast<int32_t>(id));
        GA2T_CHECK(call(id | (int64_t{1} << 32)) != static_cast<int32_t>(0x80000010u));
        // the id equals the current id word: 0x80000010, nothing changes
        fresh(3u, static_cast<int32_t>(id));
        GA2T_CHECK(call(id) == static_cast<int32_t>(0x80000010u));
        checkReturn107(scope.c(), entry, 0xbcu);
        GA2T_CHECK((!g_guest107 || reg107(scope.c(), 2u) == sx107(0x80000010u)) && rd32(record + 0xcu) == 3u);
        untouched();
        // mode bit 0 clear: not running, 0
        for (uint32_t mode : {0u, 2u, 0xfffffffeu})
        {
            fresh(mode, -1);
            GA2T_CHECK(call(id) == 0);
            checkReturn107(scope.c(), entry, 0xbcu);
            GA2T_CHECK(rd32(record + 0xcu) == mode && (!g_guest107 || reg107(scope.c(), 2u) == 0u));
            untouched();
        }
        // running: timer 2 in clock mode 0 (bus clock), no overflow
        auto setTimer = [&](uint32_t count) {
            GA2T_CHECK(scope.runtime.memory().writeIORegister(kTimer2Mode, 0xc00u));
            GA2T_CHECK(scope.runtime.memory().writeIORegister(kTimer2Count, count));
        };
        for (uint32_t mode : {1u, 0xfffffff1u, 0x00000081u})
        {
            fresh(mode, -1);
            setTimer(0x1234u);
            const uint64_t counter = 0x0000000000000042ull;
            wr64(kCounter, counter);
            const uint32_t timerMode = scope.runtime.memory().readIORegister(kTimer2Mode);
            const uint32_t timerCount = scope.runtime.memory().readIORegister(kTimer2Count);
            const uint64_t now = (static_cast<uint64_t>(timerCount) | ((counter + ((timerMode & 0x800u) != 0u ? 1u : 0u)) << 16)) << ((timerMode & 3u) == 0u ? 0u : (2u << (timerMode & 3u)));
            GA2T_CHECK(call(id) == 1);
            checkReturn107(scope.c(), entry, 0xbcu);
            GA2T_CHECK(!g_guest107 || reg107(scope.c(), 2u) == 1u);
            GA2T_CHECK(rd64(record + 0x18u) == 0x0123456789abcdefull + (now - 0xffffffffffffff00ull)); // 64 bit wrap
            GA2T_CHECK(rd64(record + 0x10u) == 0xffffffffffffff00ull);
            GA2T_CHECK(rd32(record + 0xcu) == (mode & 0xfffffffeu) && rd32(record + 8u) == tag);
            // bit 1 clear in these modes (0xfffffff1 has bit 1 clear; 0x81 too): the record stays linked
            GA2T_CHECK(rd32(kHead) == record && rd32(nodeB + 4u) == record);
        }
        // running with bit 1 set: the record is unlinked (C05999) and SetNextComp(now) runs (a non-negative current id word
        // makes it return at once, leaving the time in a3 and the status word in v1)
        for (uint32_t mode : {3u, 0xffffffffu})
        {
            fresh(mode, 5);
            setTimer(0x2222u);
            wr64(kCounter, 0x10ull);
            const uint32_t timerMode = scope.runtime.memory().readIORegister(kTimer2Mode);
            const uint32_t timerCount = scope.runtime.memory().readIORegister(kTimer2Count);
            const uint64_t now = (static_cast<uint64_t>(timerCount) | ((0x10ull + ((timerMode & 0x800u) != 0u ? 1u : 0u)) << 16)) << ((timerMode & 3u) == 0u ? 0u : (2u << (timerMode & 3u)));
            GA2T_CHECK(call(id) == 1);
            checkReturn107(scope.c(), entry, 0xbcu);
            GA2T_CHECK(rd64(record + 0x18u) == 0x0123456789abcdefull + (now - 0xffffffffffffff00ull));
            GA2T_CHECK(rd32(record + 0xcu) == (mode & 0xfffffffeu));
            GA2T_CHECK(rd32(kHead) == nodeB && rd32(nodeB + 4u) == 0u && rd32(record + 4u) == 0u); // unlinked
            GA2T_CHECK(reg107(scope.c(), 7u) == now);       // SetNextComp(now): a3
            GA2T_CHECK(reg107(scope.c(), 3u) == 5u);        // the status word it loaded
        }
        return counters().failures - before;
    }

    int runW107StopTimerCounter()
    {
        int failures = 0;
        for (const bool guest : {true, false})
        {
            g_guest107 = guest;
            failures += stopTimerCounterBody107();
        }
        g_guest107 = true;
        return failures;
    }
    GA2T_REGISTER(runW107StopTimerCounter);
} // namespace tests
GA2_END_DISC_NS
