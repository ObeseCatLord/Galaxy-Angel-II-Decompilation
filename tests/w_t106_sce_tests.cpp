// Art-free tests of the wave t106 sdk natives (compiled once per disc): _sceFsIobSemaMK C05884, InsertAlarm C05998 and
// iFreeTimerCounter C06005 (src/sdk/w_t106_sce.cpp). The per-disc data addresses are checked against the lui / addiu pairs of the
// listings; the expected memory is built by hand from the listings (a sorted insertion model, the free list and unlink steps).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "test_support.h"
#include "w_t36_support.h"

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
        constexpr uint32_t L106(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Word_2d25c8_t106 == L106(0x2D, 0x25C8) && kData_Word_2d25cc_t106 == L106(0x2D, 0x25CC));
        static_assert(kData_Str_4e5a80_t106 == L106(0x4E, 0x5A80) && kData_Str_4e5a90_t106 == L106(0x4E, 0x5A90));
        static_assert(kData_Word_2d3580_t106 == L106(0x2D, 0x3570) + 0x10u && kData_Word_2d358c_t106 == L106(0x2D, 0x3570) + 0x1Cu);
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Word_2d25c8_t106 == L106(0x2F, -0x1438) && kData_Word_2d25cc_t106 == L106(0x2F, -0x1434));
        static_assert(kData_Str_4e5a80_t106 == L106(0x50, 0x3650) && kData_Str_4e5a90_t106 == L106(0x50, 0x3660));
        static_assert(kData_Word_2d3580_t106 == L106(0x2F, -0x490) + 0x10u && kData_Word_2d358c_t106 == L106(0x2F, -0x490) + 0x1Cu);
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Word_2d25c8_t106 == L106(0x2D, 0x40C8) && kData_Word_2d25cc_t106 == L106(0x2D, 0x40CC));
        static_assert(kData_Str_4e5a80_t106 == L106(0x4E, 0x7720) && kData_Str_4e5a90_t106 == L106(0x4E, 0x7730));
        static_assert(kData_Word_2d3580_t106 == L106(0x2D, 0x5070) + 0x10u && kData_Word_2d358c_t106 == L106(0x2D, 0x5070) + 0x1Cu);
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Word_2d25c8_t106 == L106(0x30, -0x3338) && kData_Word_2d25cc_t106 == L106(0x30, -0x3334));
        static_assert(kData_Str_4e5a80_t106 == L106(0x51, 0x1EC0) && kData_Str_4e5a90_t106 == L106(0x51, 0x1ED0));
        static_assert(kData_Word_2d3580_t106 == L106(0x30, -0x2390) + 0x10u && kData_Word_2d358c_t106 == L106(0x30, -0x2390) + 0x1Cu);
#else
        static_assert(kData_Word_2d25c8_t106 == L106(0x2F, -0x378) && kData_Word_2d25cc_t106 == L106(0x2F, -0x374));
        static_assert(kData_Str_4e5a80_t106 == L106(0x50, 0x4AE0) && kData_Str_4e5a90_t106 == L106(0x50, 0x4AF0));
        static_assert(kData_Word_2d3580_t106 == L106(0x2F, 0xC30) + 0x10u && kData_Word_2d358c_t106 == L106(0x2F, 0xC30) + 0x1Cu);
#endif
        static_assert(kData_Word_2d3584_t106 == kData_Word_2d3580_t106 + 4u && kData_Word_2d3588_t106 == kData_Word_2d3580_t106 + 8u &&
                      kData_Word_2d358c_t106 == kData_Word_2d3580_t106 + 0xCu);

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }

        // A runtime of its own whose scheduler works on its RDRAM (the guest memory of the test), as the m3 tests have it.
        struct SemaScope
        {
            PS2Runtime runtime;
            R5900Context initial{};
            R5900Context *ctx = nullptr;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            uint8_t *oldArena = ::ga2::g_arena;
            bool ready = false;
            SemaScope()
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
            ~SemaScope()
            {
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
        };
    } // namespace

    // ------------------------------------------------------------------------------------------------ C05884
    int runW106StdioSemaphores()
    {
        const int before = counters().failures;
        SemaScope scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return counters().failures - before;
        auto &ctx = *scope.ctx;
        auto &scheduler = scope.runtime.eeScheduler();
        uint8_t *const ram = scope.runtime.memory().getRDRAM();
        constexpr uint32_t stack = 0x01ff0000u, returnPc = 0x00100400u;
        auto prepare = [&]() {
            ctx.r[29] = _mm_cvtsi64_si128(stack);
            ctx.r[31] = _mm_cvtsi64_si128(returnPc);
            ctx.pc = kAddr__sceFsIobSemaMK;
        };
        // an id word that is not -1 (0, a created id, 0xfffffffe, the upper half of the -1 pattern): nothing is created or written
        for (const uint32_t word : {0u, 1u, 7u, 0xFFFFFFFEu, 0x7FFFFFFFu, 0x80000000u})
        {
            W32(kData_Word_2d25c8_t106, word);
            W32(kData_Word_2d25cc_t106, 0x55AA55AAu);
            std::memset(mem(stack - 0x40u), 0x3C, 0x40);
            prepare();
            ::ga2::abi::callin<&_sceFsIobSemaMK, 0u>(ram, &ctx, &scope.runtime);
            GA2T_CHECK(R32(kData_Word_2d25c8_t106) == word && R32(kData_Word_2d25cc_t106) == 0x55AA55AAu);
            for (uint32_t i = 0; i < 0x40u; ++i)
                GA2T_CHECK(*mem(stack - 0x40u + i) == 0x3C);
            GA2T_CHECK(ctx.pc == returnPc);
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29])) == stack);
        }
        // -1: two semaphores (initial count 1, maximum 1) are created in that order; the first id goes to the first word, the
        // second to the second word, and the descriptor words +4 / +8 hold 1 and +0x14 the last name string
        W32(kData_Word_2d25c8_t106, 0xFFFFFFFFu);
        W32(kData_Word_2d25cc_t106, 0x1234u);
        std::memset(mem(stack - 0x40u), 0x3C, 0x40);
        prepare();
        ::ga2::abi::callin<&_sceFsIobSemaMK, 0u>(ram, &ctx, &scope.runtime);
        const int32_t first = static_cast<int32_t>(R32(kData_Word_2d25c8_t106));
        const int32_t next = static_cast<int32_t>(R32(kData_Word_2d25cc_t106));
        GA2T_CHECK(first > 0 && next > 0 && first != next);
        const auto *a = scheduler.semaphore(first);
        const auto *b = scheduler.semaphore(next);
        GA2T_CHECK(a != nullptr && b != nullptr);
        if (a)
        {
            GA2T_CHECK(a->count == 1 && a->maxCount == 1);
            GA2T_CHECK(a->option == kData_Str_4e5a80_t106);
        }
        if (b)
        {
            GA2T_CHECK(b->count == 1 && b->maxCount == 1);
            GA2T_CHECK(b->option == kData_Str_4e5a90_t106);
        }
        GA2T_CHECK(R32(stack - 0x40u + 4u) == 1u && R32(stack - 0x40u + 8u) == 1u);
        GA2T_CHECK(R32(stack - 0x40u + 0x14u) == kData_Str_4e5a90_t106);
        // the block sits at the original's sp - 0x40: the words it does not write (+0x10 here) reach CreateSema as they were
        GA2T_CHECK(a != nullptr && b != nullptr && a->attr == 0x3C3C3C3Cu && b->attr == 0x3C3C3C3Cu);
        GA2T_CHECK(ctx.pc == returnPc && static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29])) == stack);
        // a second call, the first word now set, creates nothing more
        prepare();
        ::ga2::abi::callin<&_sceFsIobSemaMK, 0u>(ram, &ctx, &scope.runtime);
        GA2T_CHECK(static_cast<int32_t>(R32(kData_Word_2d25c8_t106)) == first && static_cast<int32_t>(R32(kData_Word_2d25cc_t106)) == next);
        GA2T_CHECK(scheduler.semaphore(next + 1) == nullptr);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW106StdioSemaphores);

    // ------------------------------------------------------------------------------------------------ C05998
    int runW106InsertAlarm()
    {
        const int before = counters().failures;
        installArena();
        constexpr uint32_t kNodes = 0x00300000u, kStride = 0x40u;
        auto node = [&](uint32_t k) { return kNodes + kStride * k; };
        // a node whose key (dword +0x20 + dword +0x10 - dword +0x18, wrapping) is `key`; the other two dwords are arbitrary
        auto makeNode = [&](uint32_t k, uint64_t key, uint64_t a, uint64_t b) {
            std::memset(mem(node(k)), 0xA7, kStride);
            W64(node(k) + 0x10u, a);
            W64(node(k) + 0x18u, b);
            W64(node(k) + 0x20u, key - a + b);
        };
        Rng rng(0x5998u);
        const uint64_t specials[] = {0ull, 1ull, 2ull, 3ull, 0x7FFFFFFFull, 0x80000000ull, 0xFFFFFFFFull, 0x100000000ull,
                                     0x7FFFFFFFFFFFFFFFull, 0x8000000000000000ull, 0xFFFFFFFFFFFFFFFEull, 0xFFFFFFFFFFFFFFFFull};
        for (unsigned round = 0; round < 600; ++round)
        {
            const unsigned length = round % 6;
            std::vector<uint64_t> keys(length);
            for (auto &k : keys)
                k = (round % 3 == 0) ? specials[rng.below(12)] : rng.below(5);
            const uint64_t newKey = (round % 3 == 0) ? specials[rng.below(12)] : rng.below(5);
            // the list holds nodes 1..length in the given order (not necessarily sorted); node 0 is the new one
            for (unsigned i = 0; i < length; ++i)
            {
                makeNode(i + 1, keys[i], (static_cast<uint64_t>(rng.next()) << 32) | rng.next(), (static_cast<uint64_t>(rng.next()) << 32) | rng.next());
                W32(node(i + 1), i + 1 < length ? node(i + 2) : 0u);
                W32(node(i + 1) + 4u, i > 0 ? node(i) : 0u);
            }
            W32(kData_Word_2d3588_t106, length ? node(1) : 0u);
            makeNode(0, newKey, (static_cast<uint64_t>(rng.next()) << 32) | rng.next(), (static_cast<uint64_t>(rng.next()) << 32) | rng.next());
            W32(node(0), 0x11111111u);
            W32(node(0) + 4u, 0x22222222u);
            std::vector<uint8_t> expected(mem(kNodes), mem(kNodes) + kStride * 8u);
            // the new node goes in front of the first entry whose key is greater (unsigned); equal keys stay in front of it
            std::vector<uint32_t> order;
            bool placed = false;
            for (unsigned i = 0; i < length; ++i)
            {
                if (!placed && newKey < keys[i])
                {
                    order.push_back(0);
                    placed = true;
                }
                order.push_back(i + 1);
            }
            if (!placed)
                order.push_back(0);
            auto put = [&](uint32_t addr, uint32_t value) { std::memcpy(expected.data() + (addr - kNodes), &value, 4); };
            for (size_t i = 0; i < order.size(); ++i)
            {
                put(node(order[i]), i + 1 < order.size() ? node(order[i + 1]) : 0u);
                put(node(order[i]) + 4u, i > 0 ? node(order[i - 1]) : 0u);
            }
            InsertAlarm(gptr<void>(node(0)));
            GA2T_CHECK(std::memcmp(mem(kNodes), expected.data(), expected.size()) == 0);
            GA2T_CHECK(R32(kData_Word_2d3588_t106) == node(order[0]));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW106InsertAlarm);

    // ------------------------------------------------------------------------------------------------ C06005
    int runW106FreeTimerCounter()
    {
        const int before = counters().failures;
        installArena();
        constexpr uint32_t kImage = 0x00600000u;
        constexpr uint32_t kPrev = 0x00060000u, kNext = 0x00070000u, kOld = 0x00500000u, kTail = 0x00510000u;
        const uint32_t entries[] = {0x1000u, 0x1234u, 0x2000u}; // entry address = index * 0x40
        auto snapshot = [&]() { return std::vector<uint8_t>(mem(0), mem(0) + kImage); };
        auto patch = [&](std::vector<uint8_t> &img, uint32_t addr, uint32_t value) { std::memcpy(img.data() + addr, &value, 4); };
        constexpr uint32_t kBad = 0x80008002u, kCurrent = 0x80000010u;
        for (const uint32_t index : entries)
            for (const uint32_t stamp : {0u, 5u, 0x3FFu})
                for (unsigned variant = 0; variant < 16; ++variant)
                {
                    const uint32_t entry = index * 0x40u;
                    const uint32_t id = (index << 10) | stamp;
                    W32(kData_Word_2d3580_t106, variant == 5 ? 0u : 9u);
                    W32(kData_Word_2d3584_t106, kOld);
                    W32(kData_Word_2d3588_t106, entry);
                    W32(kData_Word_2d358c_t106, 0x1234u);
                    W32(kOld, kTail);
                    W32(kOld + 4u, 0x7777u);
                    W32(entry, 0xE0E0E0E0u);
                    W32(entry + 4u, 0xE1E1E1E1u);
                    W32(entry + 8u, stamp);
                    W32(entry + 0xCu, 0u);
                    int64_t arg = static_cast<int64_t>(id);
                    uint32_t expectResult = 0u;
                    bool freed = false;
                    bool unlink = false;
                    uint32_t prev = 0u, next = 0u;
                    switch (variant)
                    {
                    case 0: arg = -1; expectResult = kBad; break;
                    case 1: arg = static_cast<int64_t>(0x8000000000000000ull | id); expectResult = kBad; break;           // negative, low word valid
                    case 2: arg = static_cast<int64_t>(0xFFFFFFFF00000000ull | id); expectResult = kBad; break;
                    case 3: W32(entry + 8u, stamp ^ 1u); expectResult = kBad; break;                                       // another stamp
                    case 4: W32(entry + 8u, stamp | 0x400u); expectResult = kBad; break;
                    case 5: freed = true; break;                                                                           // count 0 wraps
                    case 6: W32(kData_Word_2d358c_t106, id); expectResult = kCurrent; break;                               // the current word
                    case 7: arg = static_cast<int64_t>((uint64_t{1} << 32) | id); W32(kData_Word_2d358c_t106, id); freed = true; break; // not the current word
                    case 8: W32(entry + 0xCu, 2u); unlink = true; prev = kPrev; next = kNext; freed = true; break;
                    case 9: W32(entry + 0xCu, 0xFFFFFFFDu); freed = true; break;                                           // bit 1 clear: no unlink
                    case 10: W32(entry + 0xCu, 3u); unlink = true; prev = 0u; next = kNext; freed = true; break;
                    case 11: W32(entry + 0xCu, 2u); unlink = true; prev = kPrev; next = 0u; freed = true; break;
                    case 12: W32(entry + 0xCu, 0x80000002u); unlink = true; prev = 0u; next = 0u; freed = true; break;
                    case 13: W32(entry + 0xCu, 0x10u); freed = true; break;
                    case 14: W32(entry + 0xCu, 0xFFFFFFFFu); unlink = true; prev = kPrev; next = kNext; freed = true; break;
                    default: W32(entry + 0xCu, 6u); unlink = true; prev = kPrev; next = kNext; freed = true; break;
                    }
                    if (unlink)
                    {
                        W32(entry, next);
                        W32(entry + 4u, prev);
                        W32(kPrev, entry);
                        W32(kNext, 0xF0F0F0F0u);
                        W32(kNext + 4u, entry);
                    }
                    auto expected = snapshot();
                    if (freed)
                    {
                        // C05999 first when the flag bit 1 is set: the previous entry (or the head word) gets the next one, the next
                        // entry gets the previous one, the previous link is cleared
                        if (unlink)
                        {
                            patch(expected, prev != 0u ? prev : kData_Word_2d3588_t106, next);
                            if (next != 0u)
                                patch(expected, next + 4u, prev);
                            patch(expected, entry + 4u, 0u);
                        }
                        patch(expected, entry + 8u, 0u);
                        patch(expected, entry + 0xCu, 0u);
                        patch(expected, entry, kOld);
                        patch(expected, kData_Word_2d3584_t106, entry);
                        patch(expected, kData_Word_2d3580_t106, variant == 5 ? 0xFFFFFFFFu : 8u);
                    }
                    const int32_t result = iFreeTimerCounter(arg);
                    GA2T_CHECK(static_cast<uint32_t>(result) == expectResult);
                    GA2T_CHECK(std::memcmp(mem(0), expected.data(), kImage) == 0);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW106FreeTimerCounter);
} // namespace tests
GA2_END_DISC_NS
