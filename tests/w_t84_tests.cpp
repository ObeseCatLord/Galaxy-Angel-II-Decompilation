// Art-free tests of the wave t84 natives (compiled once per disc): the record range copy (C06363, eigou-1 only), the
// multistream slot release (C04414), the AXL state word push (C04604), sceSifRemoveRpcQueue (C05880) and the four repalloc
// container teardowns (C06155, C06157, C06159, C06333; they run on the heap fixture of tests/w_t44_heap_tests.cpp and
// compare against the listing's callee calls in the listing's order on the restored state). sceSnprintf (C05846) wraps
// the guest-state formatter and is checked by the lockstep harness only. Per-disc data addresses are written out below
// from the lui/addiu pairs of each disc's listing and checked against the generated header.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t84.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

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
        // addresses as the listings of each disc compute them
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t eMs = 0x7f6400u, eState = 0x7f8d20u, eRpc = 0x832400u, eHeap = 0x2b6420u, eFile = 0x2d9ed0u,
                           eFile2 = 0x2dee68u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t eMs = 0x513f40u, eState = 0x516860u, eRpc = 0x54ff40u, eHeap = 0x2d2920u, eFile = 0x2f66e0u,
                           eFile2 = 0x2fbbd8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t eMs = 0x7f8080u, eState = 0x7fa9a0u, eRpc = 0x834080u, eHeap = 0x2b7f20u, eFile = 0x2dba50u,
                           eFile2 = 0x2e0b08u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t eMs = 0x5227c0u, eState = 0x5250e0u, eRpc = 0x55e7c0u, eHeap = 0x2e09a0u, eFile = 0x304960u,
                           eFile2 = 0x309fe0u;
#else
        constexpr uint32_t eMs = 0x5153c0u, eState = 0x517ce0u, eRpc = 0x5513c0u, eHeap = 0x2d39a0u, eFile = 0x2f77e0u,
                           eFile2 = 0x2fcfe8u;
#endif
        static_assert(kData_MsState_7f6400 == eMs && kData_AxlState_7f8d20 == eState && kData_RpcQueueHead_832400 == eRpc,
                      "data header");
        static_assert(kData_RepallocHeap_2b6420 == eHeap && kData_RepallocFile_2d9ed0 == eFile &&
                          kData_RepallocFile_2dee68 == eFile2,
                      "data header");

        constexpr uint32_t kStack = 0x01c00000u;
        constexpr uint32_t kEie = 0x10000u;

        uint8_t R8(uint32_t a) { return *mem(a); }
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }
        std::vector<uint8_t> grab(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        bool same(uint32_t a, const std::vector<uint8_t> &e) { return std::memcmp(mem(a), e.data(), e.size()) == 0; }

        R5900Context &begin()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
            return c;
        }

        // ---------------------------------------------------------------------------------------------- C06363
        // Model: byte image of the destination written in the listing's order: per record four doublewords loaded
        // then stored, then the fifth; pointers step with a 32-bit add that sign-extends.
#if GA2_DISC_IS(EIGOU_1)
        void testCopyRecords()
        {
            installArena();
            const uint32_t src = 0x100000u, dst = 0x200000u;
            Rng rng(84);
            auto fillSrc = [&](uint32_t at, uint32_t n) {
                for (uint32_t i = 0; i < n; ++i)
                    *mem(at + i) = static_cast<uint8_t>(rng.next());
            };
            // 1. three records, aligned
            fillSrc(src, 0x28 * 4);
            std::memset(mem(dst), 0xaa, 0x200);
            auto before = grab(dst, 0x200);
            uint64_t r = Game_CopyRecords40_C06363(src, src + 0x78u, dst);
            GA2T_CHECK(r == dst + 0x78u);
            for (uint32_t i = 0; i < 0x200; ++i)
                GA2T_CHECK(R8(dst + i) == (i < 0x78 ? R8(src + i) : before[i]));
            // 2. empty range: v0 is dest as given (whole register), nothing written
            std::memset(mem(dst), 0xaa, 0x200);
            before = grab(dst, 0x200);
            r = Game_CopyRecords40_C06363(src, src, UINT64_C(0xdeadbeef00200000));
            GA2T_CHECK(r == UINT64_C(0xdeadbeef00200000) && same(dst, before));
            // 3. dest 0: the first record is skipped, the destination still advances to 0x28 and the second is copied there
            std::memset(mem(0x28), 0, 0x80);
            r = Game_CopyRecords40_C06363(src, src + 0x50u, 0u);
            GA2T_CHECK(r == 0x50u);
            for (uint32_t i = 0; i < 0x80; ++i)
                GA2T_CHECK(R8(0x28 + i) == (i < 0x28 ? R8(src + 0x28 + i) : 0));
            GA2T_CHECK(R64(0) == 0u && R32(0x20) == 0u);
            // 4. unaligned source and destination, two records
            std::memset(mem(dst), 0x55, 0x100);
            before = grab(dst, 0x100);
            r = Game_CopyRecords40_C06363(src + 3u, src + 3u + 0x50u, dst + 5u);
            GA2T_CHECK(r == dst + 5u + 0x50u);
            for (uint32_t i = 0; i < 0x100; ++i)
                GA2T_CHECK(R8(dst + i) == ((i >= 5 && i < 5 + 0x50) ? R8(src + 3 + (i - 5)) : before[i]));
            // 5. overlapping forward copy (dest = src + 0x10): model on a byte image with the listing's load/store order
            {
                fillSrc(src, 0x100);
                std::vector<uint8_t> img = grab(src, 0x100);
                for (uint32_t rec = 0; rec < 2; ++rec)
                {
                    const uint32_t s = rec * 0x28, d = 0x10 + rec * 0x28;
                    uint8_t t[0x20];
                    std::memcpy(t, &img[s], 0x20);
                    std::memcpy(&img[d], t, 0x20);
                    uint8_t t4[8];
                    std::memcpy(t4, &img[s + 0x20], 8);
                    std::memcpy(&img[d + 0x20], t4, 8);
                }
                r = Game_CopyRecords40_C06363(src, src + 0x50u, src + 0x10u);
                GA2T_CHECK(r == src + 0x10u + 0x50u && same(src, img));
            }
            // 6. whole-register range test: a first pointer with upper bits is not equal to last, copies one record and the
            // addiu then drops the upper bits (so the walk ends at last); the destination with upper bits advances to its
            // sign-extended 32-bit sum
            fillSrc(src, 0x28);
            std::memset(mem(dst), 0, 0x40);
            r = Game_CopyRecords40_C06363(UINT64_C(0x100000000) | src, src + 0x28u, UINT64_C(0x300000000) | dst);
            GA2T_CHECK(r == dst + 0x28u);
            for (uint32_t i = 0; i < 0x40; ++i)
                GA2T_CHECK(R8(dst + i) == (i < 0x28 ? R8(src + i) : 0));
            // a negative (sign-extended) destination sum: dest near 0x7fffffe0 would leave the arena; check the arithmetic
            // on an empty second half instead: last == first + 0x28 and dest 0x7fffffd8 is not reachable in the arena, so the
            // wrap is checked through the return value only with the copy skipped (dest 0)
            r = Game_CopyRecords40_C06363(src, src + 0x28u, 0u);
            GA2T_CHECK(r == 0x28u);
        }
#endif

        // ---------------------------------------------------------------------------------------------- C04414
        struct MsModel
        {
            uint64_t mask;
            int32_t count;
            uint32_t limit, result;
            uint32_t a[0x30], b[0x30];
        };
        MsModel readMs(uint32_t base)
        {
            MsModel m{};
            m.mask = R64(base + 8);
            m.count = static_cast<int32_t>(R32(base + 0x14));
            m.limit = R32(base + 0x18);
            m.result = R32(base + 0x20);
            for (uint32_t i = 0; i < 0x30; ++i)
            {
                m.a[i] = R32(base + 0x24 + 4 * i);
                m.b[i] = R32(base + 0xe4 + 4 * i);
            }
            return m;
        }
        // Model of the Ghidra reading with 64-bit index semantics, written without the native's code
        void modelMs(MsModel &m, int64_t idx)
        {
            if (idx < 0 || idx >= m.count)
                return;
            const unsigned sh = static_cast<unsigned>(idx & 63);
            if (!((m.mask >> sh) & 1))
                return;
            m.mask &= ~(UINT64_C(1) << sh);
            m.a[idx] = 0; // the tests keep idx below 0x30 (the first table ends where the second begins)
            m.b[idx] = 0;
            uint32_t lim = m.limit;
            for (unsigned i = 0; i < 0x30; ++i)
                if ((m.mask >> i) & 1)
                {
                    const uint32_t sum = m.a[i] + m.b[i];
                    if (lim < sum)
                        lim = sum + 0x40;
                }
            m.result = lim;
        }

        void testSlotRelease()
        {
            installArena();
            const uint32_t b = eMs;
            Rng rng(414);
            auto seedBlock = [&](uint64_t mask, int32_t count, uint32_t limit) {
                std::memset(mem(b), 0x77, 0x300);
                W64(b + 8, mask);
                W32(b + 0x14, static_cast<uint32_t>(count));
                W32(b + 0x18, limit);
                W32(b + 0x20, 0x13572468u);
                for (uint32_t i = 0; i < 0x40; ++i)
                {
                    W32(b + 0x24 + 4 * i, rng.below(0x1000));
                    W32(b + 0xe4 + 4 * i, rng.below(0x1000));
                }
            };
            auto check = [&](int64_t idx, bool expectChange) {
                MsModel m = readMs(b);
                const auto img = grab(b, 0x300);
                modelMs(m, idx);
                Axl_ReleaseMsSlot_C04414(idx);
                const MsModel n = readMs(b);
                GA2T_CHECK(n.mask == m.mask && n.limit == m.limit && n.result == m.result);
                for (uint32_t i = 0; i < 0x30; ++i)
                    GA2T_CHECK(n.a[i] == m.a[i] && n.b[i] == m.b[i]);
                if (!expectChange)
                    GA2T_CHECK(same(b, img)); // not one byte written
            };
            // the slot is in use: limit below every sum
            seedBlock(0x0000ffff0000f0f5ull, 0x30, 0u);
            check(2, true);
            GA2T_CHECK(R32(b + 0x20) != 0x13572468u && R32(b + 0x24 + 8) == 0u && R32(b + 0xe4 + 8) == 0u);
            // a high limit stays
            seedBlock(0x00000000000000ffull, 0x30, 0x7fff0000u);
            check(7, true);
            GA2T_CHECK(R32(b + 0x20) == 0x7fff0000u);
            // unsigned compare of the limit and the sums (limit 0x80000000 vs sum 0x7fffffff; sum 0x80000000 vs limit 0x7fffffff)
            seedBlock(0x6ull, 0x30, 0x80000000u);
            W32(b + 0x24 + 4, 0x7fffffffu);
            W32(b + 0xe4 + 4, 0u);
            check(2, true);
            GA2T_CHECK(R32(b + 0x20) == 0x80000000u);
            seedBlock(0x6ull, 0x30, 0x7fffffffu);
            W32(b + 0x24 + 4, 0x7fffffffu);
            W32(b + 0xe4 + 4, 1u);
            check(2, true);
            GA2T_CHECK(R32(b + 0x20) == 0x80000040u);
            // the sum wraps in 32 bits
            seedBlock(0x6ull, 0x30, 5u);
            W32(b + 0x24 + 4, 0xfffffff0u);
            W32(b + 0xe4 + 4, 0x20u);
            check(2, true);
            // all other bits clear: limit unchanged but still stored
            seedBlock(0x4ull, 0x30, 0x1234u);
            check(2, true);
            GA2T_CHECK(R32(b + 0x20) == 0x1234u && R64(b + 8) == 0u);
            // the slot is not in use / out of range: nothing is written
            seedBlock(0x0000ffff0000f0f5ull, 0x30, 0u);
            check(1, false);                          // bit clear
            check(-1, false);                         // negative
            check(0x30, false);                       // index == count
            check(0x31, false);                       // above the count
            check(INT64_C(0x100000003), false);       // 64-bit compare: above the count although the low word is a set bit
            check(INT64_C(0x80000003), false);        // positive as a 64-bit value, above the count
            check(INT64_MIN, false);
            // the count is signed: a negative count admits nothing
            seedBlock(~0ull, -1, 0u);
            check(3, false);
            // shift counts use the low six bits: index 64 + 3 with count 100 tests and clears bit 3 and zeroes entry 67
            seedBlock(0x8ull, 100, 0u);
            Axl_ReleaseMsSlot_C04414(67);
            GA2T_CHECK(R64(b + 8) == 0u && R32(b + 0x24 + 4 * 67) == 0u && R32(b + 0xe4 + 4 * 67) == 0u);
            GA2T_CHECK(R32(b + 0x20) == 0u); // the limit word was seeded with 0 and no bit is left set
            // random blocks
            for (int round = 0; round < 40; ++round)
            {
                const uint64_t mask = (static_cast<uint64_t>(rng.next()) << 32) | rng.next();
                seedBlock(mask, 0x30, rng.below(3) == 0 ? rng.next() : rng.below(0x2000));
                const int64_t idx = static_cast<int64_t>(rng.below(0x30));
                check(idx, true);
            }
        }

        // ---------------------------------------------------------------------------------------------- C04604
        void testPushStateWord()
        {
            installArena();
            begin();
            const uint32_t s = eState;
            auto seed = [&](uint32_t flags) {
                std::memset(mem(s), 0, 0x100);
                W32(s, flags);
                for (uint32_t i = 0; i < 0x10; ++i)
                    *mem(s + 0x60 + i) = static_cast<uint8_t>(0x10 + i);
                for (uint32_t i = 0; i < 0x10; ++i)
                    *mem(s + 0x70 + i) = 0xee;
            };
            // bit 0 clear: the push happens
            seed(0x10u);
            auto old = grab(s + 0x60, 0x10);
            GA2T_CHECK(Axl_PushStateWord_C04604(0xcafe0001u) == 1);
            GA2T_CHECK(R32(s) == 0x13u);
            GA2T_CHECK(R32(s + 0x60) == 0xcafe0001u && R32(s + 0x64) == 0xcafe0001u && R32(s + 0x68) == 0u && R32(s + 0x6c) == 0u);
            // the old words 0x60..0x6f moved to 0x70..0x7f unchanged by the new stores
            GA2T_CHECK(same(s + 0x70, old));
            GA2T_CHECK(R8(s + 0x80) == 0u);
            // flags with the bits already set and a zero value
            seed(0u);
            GA2T_CHECK(Axl_PushStateWord_C04604(0u) == 1 && R32(s) == 3u && R32(s + 0x60) == 0u);
            seed(0xfffffffeu);
            GA2T_CHECK(Axl_PushStateWord_C04604(7u) == 1 && R32(s) == 0xffffffffu);
            // bit 0 set: returns 0 and writes nothing
            seed(0x11u);
            const auto img = grab(s, 0x100);
            GA2T_CHECK(Axl_PushStateWord_C04604(0x1234u) == 0 && same(s, img));
            seed(0xffffffffu);
            const auto img2 = grab(s, 0x100);
            GA2T_CHECK(Axl_PushStateWord_C04604(0x1234u) == 0 && same(s, img2));
        }

        // ---------------------------------------------------------------------------------------------- C05880
        void testRemoveRpcQueue()
        {
            installArena();
            R5900Context &ctx = begin();
            const uint32_t head = eRpc + 0x28u;
            const uint32_t q[5] = {0x100000u, 0x100100u, 0x100200u, 0x100300u, 0x100400u};
            auto chain = [&](int n) {
                for (int i = 0; i < 5; ++i)
                    W32(q[i] + 0x14, i + 1 < n ? q[i + 1] : 0u);
                W32(head, n > 0 ? q[0] : 0u);
            };
            // removing the head: the head takes its next; returns the queue itself
            ctx.cop0_status |= kEie;
            chain(3);
            GA2T_CHECK(sceSifRemoveRpcQueue(q[0]) == static_cast<int32_t>(q[0]));
            GA2T_CHECK(R32(head) == q[1] && R32(q[1] + 0x14) == q[2] && R32(q[0] + 0x14) == q[1]);
            GA2T_CHECK((ctx.cop0_status & kEie) != 0u);
            // removing the second element: the first element is changed and returned
            chain(4);
            GA2T_CHECK(sceSifRemoveRpcQueue(q[1]) == static_cast<int32_t>(q[0]));
            GA2T_CHECK(R32(head) == q[0] && R32(q[0] + 0x14) == q[2] && R32(q[2] + 0x14) == q[3]);
            // removing the last element: its predecessor ends the chain
            chain(4);
            GA2T_CHECK(sceSifRemoveRpcQueue(q[3]) == static_cast<int32_t>(q[2]));
            GA2T_CHECK(R32(q[2] + 0x14) == 0u && R32(head) == q[0] && R32(q[1] + 0x14) == q[2]);
            // a middle element found after several steps
            chain(5);
            GA2T_CHECK(sceSifRemoveRpcQueue(q[3]) == static_cast<int32_t>(q[2]));
            GA2T_CHECK(R32(q[2] + 0x14) == q[4] && R32(q[1] + 0x14) == q[2]);
            // not in the chain: 0 and no write (compare the whole region)
            chain(3);
            auto img = grab(0x100000u, 0x500);
            auto headImg = R32(head);
            GA2T_CHECK(sceSifRemoveRpcQueue(q[4]) == 0);
            GA2T_CHECK(same(0x100000u, img) && R32(head) == headImg);
            // empty chain, queue 0: the head word takes the word at address 0x14 (the original loads it)
            W32(head, 0u);
            W32(0x14u, 0x4321u);
            GA2T_CHECK(sceSifRemoveRpcQueue(0u) == 0);
            GA2T_CHECK(R32(head) == 0x4321u);
            W32(0x14u, 0u);
            // empty chain, queue nonzero
            W32(head, 0u);
            GA2T_CHECK(sceSifRemoveRpcQueue(q[0]) == 0 && R32(head) == 0u);
            // the queue is compared as a whole register: upper bits make it a different value
            chain(3);
            img = grab(0x100000u, 0x500);
            GA2T_CHECK(sceSifRemoveRpcQueue(UINT64_C(0x100000000) | q[0]) == 0);
            GA2T_CHECK(same(0x100000u, img) && R32(head) == q[0]);
            GA2T_CHECK(sceSifRemoveRpcQueue(UINT64_C(0x100000000) | q[1]) == 0 && same(0x100000u, img));
            // interrupts initially disabled: DIntr reports 0 and EIntr still enables them
            ctx.cop0_status &= ~kEie;
            chain(3);
            GA2T_CHECK(sceSifRemoveRpcQueue(q[2]) == static_cast<int32_t>(q[1]) && (ctx.cop0_status & kEie) != 0u);
        }

        // ---------------------------------------------------------------------------------------------- heap trees
        constexpr uint32_t kPool = 0x900000u;
        constexpr uint32_t kGrow = 0xA00u;
        constexpr uint32_t kPoolBytes = 0x1000u + kGrow;
        uint32_t w(uint32_t a) { return ::ga2::load<uint32_t>(a); }
        void put(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }

        template <class F>
        int withHeap(F body)
        {
            const int before = counters().failures;
            auto *oldRam = ::ga2::g_env.rdram;
            auto *oldCtx = ::ga2::g_env.ctx;
            auto *oldArena = ::ga2::g_arena;
            auto *oldRuntime = ::ga2::g_env.runtime;
            PS2Runtime rt;
            GA2T_CHECK(rt.memory().initialize());
            if (rt.memory().getRDRAM())
            {
                auto *ram = rt.memory().getRDRAM();
                R5900Context initial{};
                rt.eeScheduler().reset(ram, initial);
                rt.eeScheduler().bindMainContextForSyscall(initial, ram);
                auto *ctx = rt.eeScheduler().currentContext();
                GA2T_CHECK(ctx != nullptr);
                if (ctx)
                {
                    ::ga2::g_env.rdram = ram;
                    ::ga2::g_env.ctx = ctx;
                    ::ga2::g_env.runtime = &rt;
                    ::ga2::g_arena = ram;
                    auto seed = [&]() {
                        ::ga2::abi::setScalarReg(ctx->r[29], 0x1fc0000u);
                        ::ga2::abi::setScalarReg(ctx->r[31], 0x12345678u);
                        constexpr uint32_t debug[]{0x2b6408u, 0x2d2908u, 0x2b7f08u, 0x2e0988u, 0x2d3988u};
                        const uint32_t h = debug[GA2_DISC] + 0x18u;
                        const uint32_t base = kPool;
                        for (uint32_t o = 0; o < 0x70u; o += 4u) put(h + o, 0u);
                        put(debug[GA2_DISC], UINT32_MAX);
                        put(debug[GA2_DISC] + 4u, 0u);
                        put(debug[GA2_DISC] + 8u, 0u);
                        put(h + 0x20u, base + 0x200u);
                        put(h + 0x24u, 0x1a0u + kGrow);
                        put(h + 0x28u, base + 0x210u);
                        put(h + 0x2cu, 1u);
                        put(h + 0x3cu, 0x180u + kGrow);
                        put(h + 0x40u, 0x190u + kGrow);
                        put(h + 0x44u, 0x180u + kGrow);
                        put(h + 0x48u, 1u);
                        put(h + 0x5cu, 0xffffu);
                        put(h + 0x60u, 0xffffu);
                        put(base + 0x200u, 0u);
                        put(base + 0x204u, 0u);
                        put(base + 0x208u, 3u);
                        put(base + 0x20cu, 0x180u + kGrow);
                        put(base + 0x210u, 0u);
                        put(base + 0x214u, 0u);
                        put(base + 0x218u, 0u);
                        put(base + 0x21cu, 0x180u + kGrow);
                        put(base + 0x390u + kGrow, 0x180u + kGrow);
                        put(base + 0x398u + kGrow, 1u);
                        put(base + 0x39cu + kGrow, 0u);
                    };
                    seed();
                    body(ctx, seed);
                }
            }
            ::ga2::g_env.rdram = oldRam;
            ::ga2::g_env.ctx = oldCtx;
            ::ga2::g_arena = oldArena;
            ::ga2::g_env.runtime = oldRuntime;
            return counters().failures - before;
        }

        enum class Walk { Node06157, Node06159, Node06333 };

        void runTreeWalk(Walk which, uint64_t owner, uint64_t root)
        {
            switch (which)
            {
            case Walk::Node06157: Common_ReleaseTreeNodes_C06157(owner, root); break;
            case Walk::Node06159: Common_ReleaseTreeNodes_C06159(owner, root); break;
            case Walk::Node06333: Common_ReleaseTreeNodes_C06333(owner, root); break;
            }
        }

        // trees: right pointer at +8, left pointer at +0xc, node size 0x60 (the cleanup touches +0x10 and +0x51)
        int runTrees()
        {
            constexpr uint32_t nameStr = 0x00A00300u;
            return withHeap([&](R5900Context *, auto &&seed) {
                put(kData_RepallocName_C03256, nameStr);
                put(nameStr, 0u);
                const uint32_t heap = eHeap;
                auto alloc = [&](uint32_t bytes) {
                    const uint32_t p = C00022(gptr<void>(heap), bytes, 0x10u, gptr<const char>(nameStr),
                                              gptr<const char>(kData_RepallocFile_C03256), 0x7Bu).addr;
                    for (uint32_t o = 0; o < bytes; o += 4)
                        put(p + o, 0u);
                    return p;
                };
                auto grabAll = [&]() {
                    std::vector<uint8_t> v(mem(heap - 0x20), mem(heap - 0x20) + 0xC0);
                    v.insert(v.end(), mem(kPool), mem(kPool) + kPoolBytes);
                    return v;
                };
                auto restore = [&](const std::vector<uint8_t> &s) {
                    std::memcpy(mem(heap - 0x20), s.data(), 0xC0);
                    std::memcpy(mem(kPool), s.data() + 0xC0, kPoolBytes);
                };
                // in-order list of a tree read from guest memory (left first, then the node, then the right subtree)
                struct Order
                {
                    std::vector<uint32_t> nodes;
                    void walk(uint32_t n)
                    {
                        if (n == 0)
                            return;
                        walk(w(n + 0xc));
                        nodes.push_back(n);
                        walk(w(n + 8));
                    }
                };
                const Walk walks[] = {Walk::Node06157, Walk::Node06159, Walk::Node06333};
                for (const Walk which : walks)
                {
                    for (int shape = 0; shape < 6; ++shape)
                    {
                        for (int wide = 0; wide < 2; ++wide)
                        {
                            seed();
                            std::vector<uint32_t> n;
                            const int count = shape == 0 ? 0 : shape == 1 ? 1 : shape == 2 ? 7 : shape == 3 ? 4 : shape == 4 ? 3 : 9;
                            for (int i = 0; i < count; ++i)
                                n.push_back(alloc(0x60));
                            uint32_t root = 0;
                            if (shape == 1)
                                root = n[0];
                            else if (shape == 2) // perfect tree, keys 0..6 in order: root n[3]
                            {
                                put(n[3] + 0xc, n[1]); put(n[3] + 8, n[5]);
                                put(n[1] + 0xc, n[0]); put(n[1] + 8, n[2]);
                                put(n[5] + 0xc, n[4]); put(n[5] + 8, n[6]);
                                root = n[3];
                            }
                            else if (shape == 3) // right chain through +8
                            {
                                for (int i = 0; i + 1 < count; ++i)
                                    put(n[i] + 8, n[i + 1]);
                                root = n[0];
                            }
                            else if (shape == 4) // left chain through +0xc
                            {
                                for (int i = 0; i + 1 < count; ++i)
                                    put(n[i] + 0xc, n[i + 1]);
                                root = n[0];
                            }
                            else if (shape == 5) // an irregular tree
                            {
                                put(n[0] + 0xc, n[1]); put(n[0] + 8, n[2]);
                                put(n[1] + 8, n[3]);
                                put(n[2] + 0xc, n[4]); put(n[4] + 8, n[5]); put(n[5] + 0xc, n[6]);
                                put(n[2] + 8, n[7]); put(n[7] + 0xc, n[8]);
                                root = n[0];
                            }
                            // nonzero cleanup targets so the byte clears can be seen
                            for (uint32_t node : n)
                            {
                                *mem(node + 0x10) = 0x5a;
                                *mem(node + 0x51) = 0xa5;
                            }
                            const auto before = grabAll();
                            Order order;
                            order.walk(root);
                            const uint64_t arg = wide ? (UINT64_C(0x100000000) | root) : root;
                            if (root == 0 && wide)
                                continue; // a zero root has no upper bits
                            runTreeWalk(which, UINT64_C(0xfeedface00000000) | 0x1234u, arg);
                            const auto mine = grabAll();
                            restore(before);
                            for (uint32_t node : order.nodes)
                            {
                                if (which == Walk::Node06333)
                                {
                                    *mem(node + 0x51) = 0;
                                    *mem(node + 0x10) = 0;
                                }
                                else
                                {
                                    C06179(gptr<void>(node + 0x10), 2u);
                                }
                                (void)C00024(gptr<void>(heap), gptr<void>(node), which == Walk::Node06333 ? eFile2 : eFile, 0x86u);
                            }
                            GA2T_CHECK(mine == grabAll());
                            if (root == 0)
                                GA2T_CHECK(mine == before);
                            else
                                GA2T_CHECK(mine != before);
                        }
                    }
                }
                // C06155: a ring of nodes headed by a sentinel (word +0 first node / next, word +4 previous)
                for (int count : {0, 1, 3, 5})
                {
                    seed();
                    const uint32_t self = alloc(0x20);
                    const uint32_t sentinel = alloc(0x20);
                    std::vector<uint32_t> n;
                    for (int i = 0; i < count; ++i)
                        n.push_back(alloc(0x30));
                    put(self + 4, sentinel);
                    for (int i = 0; i < count; ++i)
                    {
                        put(n[i], i + 1 < count ? n[i + 1] : sentinel);
                        put(n[i] + 4, i > 0 ? n[i - 1] : sentinel);
                    }
                    put(sentinel, count ? n[0] : sentinel);
                    put(sentinel + 4, count ? n[count - 1] : sentinel);
                    const auto before = grabAll();
                    Common_ReleaseRingNodes_C06155(gptr<void>(self));
                    const auto mine = grabAll();
                    GA2T_CHECK(w(sentinel) == sentinel && w(sentinel + 4) == sentinel && w(self + 4) == sentinel);
                    restore(before);
                    for (uint32_t node : n)
                        (void)C00024(gptr<void>(heap), gptr<void>(node), eFile, 0x86u);
                    put(sentinel + 4, sentinel);
                    put(sentinel, sentinel);
                    GA2T_CHECK(mine == grabAll());
                }
            });
        }
    } // namespace

    int runW84Small()
    {
        const int before = counters().failures;
        auto *const oldCtx = ::ga2::g_env.ctx;
        auto *const oldRam = ::ga2::g_env.rdram;
        installArena();
        begin();
#if GA2_DISC_IS(EIGOU_1)
        testCopyRecords();
#endif
        testSlotRelease();
        testPushStateWord();
        testRemoveRpcQueue();
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRam;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW84Small);

    int runW84Trees() { return runTrees(); }
    GA2T_REGISTER(runW84Trees);
} // namespace tests
GA2_END_DISC_NS
