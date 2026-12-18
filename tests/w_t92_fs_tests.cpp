// Art-free tests of _sceFs_Rcv_Intr (C05889, wave t92, compiled once per disc). It runs on a runtime scheduler (as
// tests/w_t88_sce_tests.cpp) with real semaphores whose counts the checks read; the data addresses are the literals of each disc's
// listing (lui + immediate). The expected memory images are made by direct byte-vector models of what each type does.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t92.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kFlag = 0x2d25c0u, kSlot = 0x2d25b8u, kArray = 0x2d2538u, kRecords = 0x833100u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kFlag = 0x2eebc0u, kSlot = 0x2eebb8u, kArray = 0x2eeb38u, kRecords = 0x550c40u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFlag = 0x2d40c0u, kSlot = 0x2d40b8u, kArray = 0x2d4038u, kRecords = 0x834d80u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlag = 0x2fccc0u, kSlot = 0x2fccb8u, kArray = 0x2fcc38u, kRecords = 0x55f4c0u;
#else
        constexpr uint32_t kFlag = 0x2efc80u, kSlot = 0x2efc78u, kArray = 0x2efbf8u, kRecords = 0x5520c0u;
#endif
        static_assert(kData_Word_2d25c0_t92 == kFlag && kData_Word_2d25b8_t92 == kSlot);
        static_assert(kData_Words_2d2538_t92 == kArray && kData_Records_833100_t92 == kRecords);

        constexpr uint32_t kEie = 0x00010000u;

        struct Scope92
        {
            PS2Runtime runtime;
            R5900Context initial{};
            R5900Context *ctx = nullptr;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            uint8_t *oldArena = ::ga2::g_arena;
            bool ready = false;

            Scope92()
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
            }
            ~Scope92()
            {
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
        };

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }

        constexpr uint32_t kArg = 0x00900000u, kDest = 0x00A00000u, kWindowSize = 0x3000u, kSpan = 0x440u;

        std::vector<uint8_t> bytes(uint32_t address, uint32_t size) { return std::vector<uint8_t>(mem(address), mem(address) + size); }

        // What the function may change: the records, the destination window and the semaphore id table
        struct Snap
        {
            std::vector<uint8_t> records, window, table;
            Snap() : records(bytes(kRecords, 6 * kSpan)), window(bytes(kDest, kWindowSize)), table(bytes(kArray, 0x80)) {}
            void put32(std::vector<uint8_t> &v, uint32_t off, uint32_t w) { std::memcpy(&v[off], &w, 4); }
        };

        struct Fixture
        {
            Scope92 scope;
            Rng rng{0x5889u};
            int semaphore = 0;
            // Fills everything with random bytes, makes a fresh semaphore and sets the header of the record the call will pick.
            void begin(uint32_t flag, uint32_t argWord)
            {
                scope.ctx->cop0_status |= kEie;
                for (uint32_t i = 0; i < 6 * kSpan; ++i)
                    *mem(kRecords + i) = static_cast<uint8_t>(rng.next());
                for (uint32_t i = 0; i < kWindowSize; ++i)
                    *mem(kDest + i) = static_cast<uint8_t>(rng.next());
                for (uint32_t i = 0; i < 0x20; ++i)
                    W32(kArray + 4 * i, 0x100u + i);
                W32(kFlag, flag);
                W32(kSlot, 0xDEADBEEFu);
                W32(kArg + 0xC, argWord);
                semaphore = scope.runtime.eeScheduler().createSemaphore(0, 8, 0u, 0u);
            }
            void header(uint32_t record, uint32_t code, uint32_t type, uint32_t destination, uint32_t count)
            {
                W32(record, code);
                W32(record + 4, type);
                W32(record + 8, destination);
                W32(record + 0xC, count);
            }
            int signals() { return scope.runtime.eeScheduler().semaphore(semaphore)->count; }
        };

        // the record the call picks: number * 0x440 above the table, the number being the argument word only with the flag set
        uint32_t recordOf(uint32_t flag, uint32_t number) { return kRecords + (flag != 0u ? number : 0u) * kSpan; }
    }

    int runW92FsRcvIntr()
    {
        const int before = counters().failures;
        Fixture fx;
        GA2T_CHECK(fx.scope.ready && fx.scope.ctx != nullptr);
        if (!fx.scope.ready || !fx.scope.ctx)
            return counters().failures - before;
        auto verify = [&](const Snap &want, uint32_t expectedSlot, int expectedSignals, const char *) {
            const Snap got;
            GA2T_CHECK(got.records == want.records);
            GA2T_CHECK(got.window == want.window);
            GA2T_CHECK(got.table == want.table);
            GA2T_CHECK(R32(kSlot) == expectedSlot);
            GA2T_CHECK(fx.signals() == expectedSignals);
        };
        auto overwrite = [](std::vector<uint8_t> &image, uint32_t at, const uint8_t *from, uint32_t count) {
            if (count != 0u)
                std::memcpy(&image[at], from, count);
        };

        // --- the record choice, the first copy and the signal, with types that have no handling ---------------------------------
        for (const uint32_t flag : {0u, 1u, 0x80u})
            for (const uint32_t type : {0u, 1u, 3u, 5u, 0x1Bu, 0x20u, 0xFFFFFFFFu, 0x80000002u})
                for (const uint32_t count : {0u, 1u, 7u, 0x40u})
                {
                    const uint32_t number = 3u;
                    fx.begin(flag, number);
                    const uint32_t record = recordOf(flag, number);
                    fx.header(record, static_cast<uint32_t>(fx.semaphore), type, kDest + 0x13u, count);
                    Snap want;
                    overwrite(want.window, 0x13u, &want.records[record - kRecords + 0x10u], count);
                    _sceFs_Rcv_Intr(gptr<void>(kArg));
                    verify(want, flag != 0u ? number : 0u, 1, "plain");
                }

        // --- type 2: two byte lists, each stored once for the cached and the uncached view, only for a positive count ------------
        const int32_t counts[][2] = {{3, 2}, {0, 4}, {-1, 5}, {4, 0}, {0, 0}, {1, 1}, {0x30, 0x40}, {5, -7}, {static_cast<int32_t>(0x80000000u), 2}};
        for (const auto &c : counts)
        {
            fx.begin(1u, 2u);
            const uint32_t record = recordOf(1u, 2u);
            fx.header(record, static_cast<uint32_t>(fx.semaphore), 2u, kDest, 0u);
            W32(record + 0x14, static_cast<uint32_t>(c[0]));
            W32(record + 0x18, static_cast<uint32_t>(c[1]));
            W32(record + 0x1C, kDest + 0x101u);
            W32(record + 0x20, kDest + 0x240u);
            Snap want;
            if (c[0] > 0)
                overwrite(want.window, 0x101u, &want.records[record - kRecords + 0x24u], static_cast<uint32_t>(c[0]));
            if (c[1] > 0)
                overwrite(want.window, 0x240u, &want.records[record - kRecords + 0x64u], static_cast<uint32_t>(c[1]));
            _sceFs_Rcv_Intr(gptr<void>(kArg));
            verify(want, 2u, 1, "type 2");
        }

        // --- type 0xb: with the word at the destination pointer positive, 0x144 bytes of +0x18 go to the pointer at +0x14 ---------
        struct BlockCase
        {
            uint32_t pointerValue, count, offset;
            bool copies;
        };
        const BlockCase blocks[] = {{1u, 0u, 0u, true}, {0x7FFFFFFFu, 0u, 3u, true}, {0u, 0u, 0u, false}, {0xFFFFFFFFu, 0u, 0u, false},
                                    {0x80000000u, 0u, 5u, false}, {0u, 4u, 0u, true}};
        for (const BlockCase &b : blocks)
        {
            fx.begin(1u, 4u);
            const uint32_t record = recordOf(1u, 4u);
            fx.header(record, static_cast<uint32_t>(fx.semaphore), 0xBu, kDest + 0x40u, b.count);
            W32(kDest + 0x40u, b.pointerValue);
            W32(record + 0x14, kDest + 0x500u + b.offset);
            W32(record + 0x10, 5u); // the first copy (count 4) makes the pointed-to word positive before the test
            Snap want;
            if (b.count != 0u)
                overwrite(want.window, 0x40u, &want.records[record - kRecords + 0x10u], b.count);
            if (b.copies)
                overwrite(want.window, 0x500u + b.offset, &want.records[record - kRecords + 0x18u], 0x144u);
            _sceFs_Rcv_Intr(gptr<void>(kArg));
            verify(want, 4u, 1, "type 0xb");
        }

        // --- type 0xc: 0x40 bytes of +0x18 to the pointer at +0x14 -----------------------------------------------------------------
        for (const uint32_t offset : {0u, 5u, 8u})
        {
            fx.begin(1u, 1u);
            const uint32_t record = recordOf(1u, 1u);
            fx.header(record, static_cast<uint32_t>(fx.semaphore), 0xCu, kDest + 0x10u, 0u);
            W32(record + 0x14, kDest + 0x700u + offset);
            Snap want;
            overwrite(want.window, 0x700u + offset, &want.records[record - kRecords + 0x18u], 0x40u);
            _sceFs_Rcv_Intr(gptr<void>(kArg));
            verify(want, 1u, 1, "type 0xc");
        }

        // --- types 0x17, 0x19, 0x1a: the count at +0x18 (unsigned, at most 0x400) bytes of +0x1c ---------------------------------
        for (const uint32_t type : {0x17u, 0x19u, 0x1Au, 0x18u, 0x16u, 0x1Bu})
            for (const uint32_t n : {0u, 5u, 0x400u, 0x401u, 0xFFFFFFFFu, 0x80000000u, 0x3FFu})
            {
                fx.begin(1u, 5u);
                const uint32_t record = recordOf(1u, 5u);
                fx.header(record, static_cast<uint32_t>(fx.semaphore), type, kDest + 0x20u, 0u);
                W32(record + 0x14, kDest + 0x900u);
                W32(record + 0x18, n);
                Snap want;
                const bool handled = type == 0x17u || type == 0x19u || type == 0x1Au;
                if (handled)
                    overwrite(want.window, 0x900u, &want.records[record - kRecords + 0x1Cu], n > 0x400u ? 0x400u : n);
                _sceFs_Rcv_Intr(gptr<void>(kArg));
                verify(want, 5u, 1, "copy");
            }

        // --- a negative code: no signal, the id -code is cleared in the table (the first equal entry only) --------------------------
        struct IdCase
        {
            uint32_t code;       // negative
            int32_t clearedEntry; // -1: none
        };
        const IdCase ids[] = {{static_cast<uint32_t>(-0x100), 0}, {static_cast<uint32_t>(-0x105), 5}, {static_cast<uint32_t>(-0x11F), 31},
                              {static_cast<uint32_t>(-0x120), -1}, {0x80000000u, 7}, {0xFFFFFFFFu, -1}, {static_cast<uint32_t>(-0x103), 3}};
        for (const IdCase &c : ids)
            for (const uint32_t type : {5u, 0xCu})
            {
                fx.begin(1u, 2u);
                const uint32_t record = recordOf(1u, 2u);
                fx.header(record, c.code, type, kDest + 0x60u, 3u);
                W32(kArray + 4 * 7, 0x80000000u);
                W32(kArray + 4 * 9, 0x103u); // a second entry with the id of entry 3: only the first changes
                W32(kArray + 4 * 31, 0x11Fu);
                if (c.code == 0xFFFFFFFFu)
                    W32(kArray + 4 * 12, 1u); // the id 1
                W32(record + 0x14, kDest + 0xB00u);
                Snap want;
                // the first copy still happens (the code is negative: no, the copy needs a non-negative code)
                if (type == 0xCu)
                    overwrite(want.window, 0xB00u, &want.records[record - kRecords + 0x18u], 0x40u);
                int cleared = c.clearedEntry;
                if (c.code == 0xFFFFFFFFu)
                    cleared = 12;
                if (cleared >= 0)
                    want.put32(want.table, 4u * static_cast<uint32_t>(cleared), 0xFFFFFFFFu);
                _sceFs_Rcv_Intr(gptr<void>(kArg));
                verify(want, 2u, 0, "negative");
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW92FsRcvIntr);
}
GA2_END_DISC_NS
