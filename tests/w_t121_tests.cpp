// t121: art-free tests of the slice's natives. Each case runs as a guest entry (through the call-in thunk) and as a C++ call.
// Indirect calls and the diagnostic formatter go to stubs/spies in the test function table (tests/w_t115_support.h).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t115_support.h"

#include <cstdio>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kEie = 0x10000u;
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
        constexpr uint32_t kMpegFormats[5] = {0x2ee6e0u, 0x30be80u, 0x2f0380u, 0x31a6f0u, 0x30d310u};

        struct FormatterCall
        {
            uint64_t a0 = 0, a1 = 0, a2 = 0, a3 = 0, t0 = 0, sp = 0;
            uint32_t cursor = 0;
            uint64_t slot[7]{};
        };
        std::vector<FormatterCall> g_calls;
        uint64_t g_left[6]; // what the first formatter call leaves in a2, a3, t0..t3
        constexpr uint64_t kSpyResult = 0x1122334455667788ull;
        void spyFormatter(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            FormatterCall c;
            c.a0 = get(*ctx, 4u);
            c.a1 = get(*ctx, 5u);
            c.a2 = get(*ctx, 6u);
            c.a3 = get(*ctx, 7u);
            c.t0 = get(*ctx, 8u);
            c.sp = get(*ctx, 29u);
            c.cursor = get32(static_cast<uint32_t>(c.a1));
            for (unsigned i = 0; i < 7u; ++i)
                c.slot[i] = static_cast<uint64_t>(get32(static_cast<uint32_t>(c.t0) + i * 8u)) |
                            (static_cast<uint64_t>(get32(static_cast<uint32_t>(c.t0) + i * 8u + 4u)) << 32u);
            if (g_calls.empty())
                for (unsigned i = 0; i < 6u; ++i)
                    set(*ctx, 6u + i, g_left[i]);
            g_calls.push_back(c);
            set(*ctx, 2u, kSpyResult);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        struct Binding
        {
            PS2Runtime &runtime;
            uint32_t address;
            PS2Runtime::RecompiledFunction old;
            Binding(PS2Runtime &rt, uint32_t a, PS2Runtime::RecompiledFunction fn)
                : runtime(rt), address(a), old(rt.hasFunction(a) ? rt.lookupFunction(a) : PS2Runtime::RecompiledFunction{})
            {
                GA2T_CHECK(runtime.registerFunction(address, fn));
            }
            ~Binding() { runtime.registerFunction(address, old); }
        };
    }

    // ------------------------------------------------------------------------------------------------ C05289
    int runW121MpegError1()
    {
        const int before = counters().failures;
        constexpr uint32_t kObject = 0x00900000u, kOwner = 0x00910000u, kTable = 0x00911000u;
        constexpr uint64_t kResult = 0x0102030405060708ull;
        struct Case
        {
            uint64_t mpeg;
            bool dispatch;
        };
        const Case cases[] = {
            {0ull, false},                       // owner word zero: print path
            {0x0000000500000000ull, false},      // whole register nonzero, but the object at address 0 has no owner
            {kObject, true},
            {0xabcd000000000000ull | kObject, true}, // only the low word addresses the object
        };
        const uint64_t format = 0xfedc0000000a0b0cull, arg2 = 0x1111222233334444ull, arg3 = 0x7777888899990000ull;
        const uint64_t t[4] = {0x0badc0de0badc0deull, 0x5555666677778888ull, 0x99aabbccddeeff00ull, 0x0123456789abcdefull};
        for (unsigned i = 0; i < 6u; ++i)
            g_left[i] = 0xc0de000000000000ull + 0x1010101ull * (i + 1u);
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                env.ctx.cop0_status &= ~kEie;
                Binding spy(env.scope.runtime, kAddr_Libc_DiagnosticFormatter_C05841, &spyFormatter);
                g_calls.clear();
                put32(0u + 0x868u, 0u);
                put32(0u + 0xcu, 1u);
                put32(kObject + 0x868u, kOwner);
                put32(kObject + 0xcu, 1u);
                put32(kOwner + 0x40u, kTable);
                put32(kTable + 0xcu, stubAddress(0));
                put32(kTable + 0x10u, 0x90000001u);
                put32(kTable + 0x14u, 0x00123450u);
                stubs().results[0] = {kResult};
                const uint32_t frame = kStack - 0x120u;
                const uint64_t got = invoke<&_sceMpegError1>(env, guest, kAddr__sceMpegError1, c.mpeg, format, arg2, arg3, t[0], t[1],
                                                             t[2], t[3]);
                // the frame: s0 = the whole register mpeg, ra
                GA2T_CHECK(get64(frame + 0x100u) == c.mpeg && get64(frame + 0x110u) == kReturn);
                GA2T_CHECK(!g_calls.empty());
                if (g_calls.empty())
                    continue;
                // sceSnprintf(buffer = frame, 0x100, format, a2, t0..t3): its frame is 0x90 below ours
                const FormatterCall &first = g_calls[0];
                GA2T_CHECK(first.cursor == frame && first.a2 == 0x100u && first.a3 == format);
                GA2T_CHECK(first.slot[0] == arg2 && first.slot[1] == t[0] && first.slot[2] == t[1] && first.slot[3] == t[2] &&
                           first.slot[4] == t[3]);
                const auto &seen = stubs().seen;
                if (c.dispatch)
                {
                    GA2T_CHECK(g_calls.size() == 1u && got == kResult && seen.size() == 1u);
                    GA2T_CHECK(get32(frame - 0x20u) == 0u && get32(frame - 0x20u + 4u) == frame);
                    if (seen.size() == 1u)
                        GA2T_CHECK(seen[0].a0 == sx(kOwner) &&
                                   seen[0].a1 == frame - 0x20u);
                }
                else
                {
                    GA2T_CHECK(seen.empty() && g_calls.size() == 2u && got == kSpyResult);
                    if (g_calls.size() == 2u)
                    {
                        const FormatterCall &second = g_calls[1];
                        GA2T_CHECK(second.a3 == sx(kMpegFormats[GA2_DISC]) && second.slot[0] == frame);
                        for (unsigned i = 0; i < 6u; ++i)
                            GA2T_CHECK(second.slot[i + 1u] == g_left[i]);
                    }
                }
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW121MpegError1);

    // ------------------------------------------------------------------------------------------------ C00098
    int runW121HandleObjectNode()
    {
        const int before = counters().failures;
        constexpr uint32_t kTab = 0x00900000u, kFirst = 0x00910000u, kGen = 0x00911000u, kObject = 0x00920000u, kVt = 0x00922000u;
        constexpr uint64_t kResult = 0x1122334455667788ull;
        constexpr uint32_t kHandle = (0x35u << 16) | 2u;
        struct Case
        {
            uint32_t handle;
            uint32_t word;   // the slot word of index 2
            uint32_t flags;  // the object's word +0x3c
            int kind;        // 0 no slot, 1 empty slot, 2 C00081 skips (bit 1), 3 C00081 queues and notifies
        };
        const Case cases[] = {
            {0u, kObject, 0u, 0},
            {(0x35u << 16) | 4u, kObject, 0u, 0},     // index beyond the table (count 4)
            {(0x36u << 16) | 2u, kObject, 0u, 0},     // wrong generation
            {kHandle, 0u, 0u, 1},
            {kHandle, kObject, 2u, 2},
            {kHandle, kObject, 0u, 3},
            {kHandle, kObject, 4u, 3},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kTab + 4u, kFirst);
                put32(kTab + 8u, kFirst + 16u);
                put32(kTab + 0x14u, kGen);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    put32(kFirst + 4u * i, i == 2u ? c.word : 0x70000000u + i);
                    put32(kGen + 4u * i, 0x30u + i + (i == 2u ? 3u : 0u)); // index 2: generation 0x35
                }
                put32(kTab + 0x1430u, 0u);
                put32(kTab + 0x1434u, 0u);
                put32(kTab + 0x1438u, 0u);
                put32(kObject + 0x3cu, c.flags);
                put32(kObject + 8u, kVt);
                put16(kVt + 0x18u, 0x20u);
                put32(kVt + 0x1cu, stubAddress(0));
                stubs().results[0] = {kResult};
                const uint64_t got = invoke<&Common_QueueHandleObjectNode_C00098>(env, guest, kAddr_Common_QueueHandleObjectNode_C00098,
                                                                                   gptr<void>(kTab), c.handle);
                const auto &seen = stubs().seen;
                switch (c.kind)
                {
                case 0:
                    GA2T_CHECK(got == 0u && seen.empty() && get32(kTab + 0x1438u) == 0u);
                    break;
                case 1:
                    GA2T_CHECK(got == sx(kFirst + 8u) && seen.empty() && get32(kTab + 0x1438u) == 0u);
                    break;
                case 2:
                    GA2T_CHECK(got == 2u && seen.empty() && get32(kTab + 0x1438u) == 0u && get32(kObject + 0x3cu) == c.flags);
                    break;
                default:
                    GA2T_CHECK(got == kResult && seen.size() == 1u && get32(kTab + 0x1438u) == (c.flags == 0u ? 1u : 0u));
                    GA2T_CHECK(get32(kObject + 0x3cu) == (c.flags | 2u));
                    if (seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].a0 == sx(kObject + 0x20u));
                        GA2T_CHECK(seen[0].sp == kStack - 0x20u - 0x30u - kCalloutGap); // C00098's frame, C00081's frame, the call-out gap
                    }
                    break;
                }
                GA2T_CHECK(get32(kStack - 0x20u) == c.handle && get32(kStack - 0x20u + 4u) == c.handle);
                GA2T_CHECK(get64(kStack - 0x20u + 0x10u) == pattern(16) && get64(kStack - 0x20u + 0x18u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW121HandleObjectNode);

    // ------------------------------------------------------------------------------------------------ C01823
    int runW121ReleaseFirstThree()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u, kRecord = 0x00940000u;
        for (bool guest : {true, false})
            for (uint64_t self : std::initializer_list<uint64_t>{kSelf, 0x0000000300000000ull | kSelf})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const uint32_t base = static_cast<uint32_t>(self);
                put32(base + 0x144u, stubAddress(0));
                put32(base + 0x148u, 0xcafe0148u);
                // four entries (0..3), all with a record and a nonzero first word, no slot id: only 0..2 are released
                for (uint32_t n = 0; n < 4u; ++n)
                {
                    const uint32_t e = base + 0x38u * n;
                    put32(e + 0x10u, kRecord + 0x40u * n);
                    put32(e + 0x14u, 1u);
                    put32(e + 0x18u, 0x18181818u);
                    put32(e + 0x1cu, 0x00000a00u + n);
                    put32(e + 0x2cu, 0u);
                    put32(e + 0x20u, 0x80000030u + n);
                }
                stubs().results[0] = {1u, 2u, 3u};
                const uint64_t got = invoke<&Game_ReleaseFirstThreeEntries_C01823>(env, guest, kAddr_Game_ReleaseFirstThreeEntries_C01823,
                                                                                    self);
                const auto &seen = stubs().seen;
                GA2T_CHECK(got == 0u && seen.size() == 3u);
                for (uint32_t n = 0; n < 3u && n < seen.size(); ++n)
                {
                    GA2T_CHECK(seen[n].a1 == 3u && seen[n].a2 == sx(0x00000a00u + n + 0u) && seen[n].a3 == sx(0x80000030u + n));
                    const uint32_t e = base + 0x38u * n;
                    GA2T_CHECK(get32(e + 0x10u) == 0u && get32(e + 0x14u) == 0u && get32(e + 0x18u) == 0u);
                    GA2T_CHECK(get32(e + 0x1cu) == 0x00000b00u + n); // the generation counter in the upper 24 bits is incremented
                }
                {
                    const uint32_t e = base + 0x38u * 3u;
                    GA2T_CHECK(get32(e + 0x10u) == kRecord + 0xc0u && get32(e + 0x14u) == 1u && get32(e + 0x1cu) == 0xa03u);
                }
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW121ReleaseFirstThree);

    // ------------------------------------------------------------------------------------------------ C00089
    int runW121Word30HandleNode()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00880000u, kTab = 0x00900000u, kFirst = 0x00910000u, kGen = 0x00911000u, kObject = 0x00920000u;
        constexpr uint32_t kVt = 0x00922000u, kPool = 0x00a00000u, kPoolSize = 0x10000u;
        constexpr uint64_t kResult = 0x1122334455667788ull;
        // the global's lui / addiu pair of the listing, per disc
        constexpr uint32_t kGlobals[5] = {0x2b0000u + 0x64c0u, 0x2d0000u + 0x29c0u, 0x2b0000u + 0x7fc0u, 0x2e0000u + 0xa40u, 0x2d0000u + 0x3a40u};
        GA2T_CHECK(kData_Ptr_C03487_Handles == kGlobals[GA2_DISC]);
        const auto region = [&]() {
            std::vector<uint8_t> all(mem(kSelf), mem(kSelf) + 0x100u);
            for (auto part : {std::vector<uint8_t>(mem(kTab), mem(kTab) + 0x1500u), std::vector<uint8_t>(mem(kPool), mem(kPool) + kPoolSize),
                              std::vector<uint8_t>(mem(kData_Heap_Default - 0x100u), mem(kData_Heap_Default - 0x100u) + 0x300u),
                              std::vector<uint8_t>(mem(kData_Ptr_C03487_Handles), mem(kData_Ptr_C03487_Handles) + 4u)})
                all.insert(all.end(), part.begin(), part.end());
            return all;
        };
        struct Case
        {
            uint32_t flags;    // self + 0x3c
            uint32_t handle;   // self + 0x30
            uint32_t word;     // the slot word of index 2 (0 = empty)
            uint32_t objFlags; // the object's word +0x3c
            int kind;          // 0 bit 1 set, 1 no slot, 2 empty slot, 3 object (C00081 skips), 4 object (queued and notified)
        };
        const Case cases[] = {
            {2u, (0x35u << 16) | 2u, kObject, 0u, 0},
            {0xfffffff3u, (0x35u << 16) | 2u, kObject, 0u, 0},
            {1u, 0u, kObject, 0u, 1},
            {0xfffffffdu, (0x36u << 16) | 2u, kObject, 0u, 1},
            {0u, (0x35u << 16) | 2u, 0u, 0u, 2},
            {0xfdu, (0x35u << 16) | 2u, kObject, 2u, 3},
            {0u, (0x35u << 16) | 2u, kObject, 0u, 4},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kData_Ptr_C03487_Handles, kTab);
                put32(kSelf + 0x3cu, c.flags);
                put32(kSelf + 0x30u, c.handle);
                put32(kTab + 4u, kFirst);
                put32(kTab + 8u, kFirst + 16u);
                put32(kTab + 0x14u, kGen);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    put32(kFirst + 4u * i, i == 2u ? c.word : 0x70000000u + i);
                    put32(kGen + 4u * i, i == 2u ? 0x35u : 0x30u + i);
                }
                for (uint32_t o = 0x1430u; o < 0x143cu; o += 4u)
                    put32(kTab + o, 0u);
                put32(kObject + 0x3cu, c.objFlags);
                put32(kObject + 8u, kVt);
                put16(kVt + 0x18u, 0x20u);
                put32(kVt + 0x1cu, stubAddress(0));
                stubs().results[0] = {kResult};
                const auto image = region();
                const uint64_t got = invoke<&Common_QueueWord30HandleNode_C00089>(env, guest, kAddr_Common_QueueWord30HandleNode_C00089,
                                                                                   gptr<void>(kSelf));
                const auto &seen = stubs().seen;
                switch (c.kind)
                {
                case 0:
                    GA2T_CHECK(got == 2u && seen.empty() && region() == image);
                    break;
                case 1:
                    GA2T_CHECK(got == 0u && seen.empty() && region() == image);
                    break;
                case 2:
                    GA2T_CHECK(got == sx(kFirst + 8u) && seen.empty() && region() == image);
                    break;
                case 3:
                    GA2T_CHECK(got == 2u && seen.empty() && region() == image);
                    break;
                default:
                    GA2T_CHECK(got == kResult && seen.size() == 1u && get32(kTab + 0x1438u) == 1u && get32(kObject + 0x3cu) == 2u);
                    GA2T_CHECK(get32(kTab + 0x1430u) == kObject + 0x28u && get32(kTab + 0x1434u) == kObject + 0x28u);
                    if (seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].a0 == sx(kObject + 0x20u));
                        GA2T_CHECK(seen[0].sp == kStack - 0x30u - 0x30u - kCalloutGap); // C00089's frame, C00081's frame, the call-out gap
                    }
                    break;
                }
                GA2T_CHECK(get64(kStack - 0x30u + 0x10u) == pattern(16) && get64(kStack - 0x30u + 0x18u) == pattern(17) &&
                           get64(kStack - 0x30u + 0x20u) == pattern(18) && get64(kStack - 0x30u + 0x28u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        // no table yet: created from the default heap (C00059(0x144c), C00077) and stored; the handle then goes to the new table.
        // The expected image is built by the listing's callees in the listing's order on the same starting memory.
        for (bool guest : {true, false})
            for (uint32_t flags : {0u, 2u})
            {
                std::vector<uint8_t> expected, start;
                uint64_t expectedResult = 0u;
                for (int pass = 0; pass < 2; ++pass)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seedHeap(kData_Heap_Default, kPool, kPoolSize);
                    put32(kData_Ptr_C03487_Handles, 0u);
                    put32(kSelf + 0x3cu, flags);
                    put32(kSelf + 0x30u, (0x35u << 16) | 2u);
                    put32(kData_Words_RaNames_C00077, 0x00D74A8u);
                    put32(kData_Words_RaNames_C00077 + 4u, 0x00D74B8u);
                    put32(kData_Words_RaNames_C00077 + 8u, 0x00D74C8u);
                    if (pass == 0)
                    {
                        if ((flags & 2u) == 0u)
                        {
                            const gptr<void> block = C00059(0x144cu);
                            Common_InitRaHandleTables_C00077(block);
                            put32(kData_Ptr_C03487_Handles, block.addr);
                            expectedResult = Common_QueueHandleObjectNode_C00098(block, (0x35u << 16) | 2u);
                        }
                        else
                            expectedResult = 2u;
                        expected = region();
                    }
                    else
                    {
                        const uint64_t got = invoke<&Common_QueueWord30HandleNode_C00089>(env, guest, kAddr_Common_QueueWord30HandleNode_C00089,
                                                                                           gptr<void>(kSelf));
                        GA2T_CHECK(got == expectedResult);
                        GA2T_CHECK(region() == expected);
                        GA2T_CHECK((flags & 2u) != 0u || get32(kData_Ptr_C03487_Handles) != 0u);
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                    }
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW121Word30HandleNode);

    // ------------------------------------------------------------------------------------------------ C01810
    int runW121ClaimEntry()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u, kRecord = 0x00940000u, kObject = 0x00950000u;
        constexpr uint32_t kRequestKey = 0x1357u, kRequestKey2 = 0x2468u;
        constexpr uint64_t kBig = 0x0000000100000005ull;
        struct Slot
        {
            bool used;
            uint32_t k1, k2;
            uint32_t priority;
        };
        struct Case
        {
            const char *name;
            Slot slot[3];
            int64_t priority;
            std::vector<int> released; // indices released, in order
            int chosen;                // -1 = the function returns 0 without filling
            bool untouched;            // nothing changes at all
        };
        constexpr uint32_t kOther = 0x7000u;
        const Case cases[] = {
            {"all free", {{false, 0, 0, 0}, {false, 0, 0, 0}, {false, 0, 0, 0}}, 10, {}, 0, false},
            {"free after a used one", {{true, kOther, kOther, 5}, {false, 0, 0, 0}, {true, kOther + 1, kOther + 1, 6}}, 10, {}, 1, false},
            {"lowest priority replaced", {{true, kOther, kOther, 7}, {true, kOther + 1, kOther + 1, 3}, {true, kOther + 2, kOther + 2, 9}}, 10, {1}, 1, false},
            {"nothing below the request", {{true, kOther, kOther, 12}, {true, kOther + 1, kOther + 1, 11}, {true, kOther + 2, kOther + 2, 10}}, 10, {}, -1, true},
            {"same key replaced and reused", {{true, kOther, kOther, 8}, {true, kRequestKey, kOther + 1, 4}, {true, kOther + 2, kOther + 2, 6}}, 10, {1}, 1, false},
            {"same second key replaced", {{true, kOther, kOther, 8}, {true, kOther + 1, kOther + 1, 4}, {true, kOther + 2, kRequestKey2, 6}}, 10, {2}, 2, false},
            {"same key, priority not below", {{false, 0, 0, 0}, {true, kOther, kOther, 4}, {true, kRequestKey, kOther + 2, 10}}, 10, {}, -1, true},
            {"negative priority", {{true, kOther, kOther, 0xffffffffu}, {true, kOther + 1, kOther + 1, 0xfffffffeu}, {true, kOther + 2, kOther + 2, 0xfffffffdu}}, -1, {2}, 2, false},
            {"whole register priority", {{true, kOther, kOther, 7}, {true, kOther + 1, kOther + 1, 8}, {true, kOther + 2, kOther + 2, 9}}, static_cast<int64_t>(kBig), {0}, 0, false},
            {"equal priorities: the first", {{true, kOther, kOther, 3}, {true, kOther + 1, kOther + 1, 3}, {true, kOther + 2, kOther + 2, 9}}, 10, {0}, 0, false},
            {"free before a match", {{false, 0, 0, 0}, {true, kRequestKey, kOther, 2}, {true, kOther + 2, kOther + 2, 6}}, 10, {1}, 0, false},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kObject + 4u, kRequestKey);
                put32(kSelf + 0x144u, stubAddress(0));
                put32(kSelf + 0x148u, 0xcafe0148u);
                for (uint32_t o = 0; o < 0x140u; o += 4u)
                    if (o < 0x144u && o != 0x144u)
                        put32(kSelf + o, 0u);
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    const uint32_t e = kSelf + 0x10u + 0x38u * i;
                    if (c.slot[i].used)
                    {
                        put32(e, kRecord + 0x40u * i);
                        put32(e + 4u, 1u);
                        put32(e + 0x10u, c.slot[i].k1);
                        put32(e + 0x14u, c.slot[i].k2);
                        put32(e + 0x18u, c.slot[i].priority);
                    }
                    put32(e + 0xcu, 0x0a00u + i);
                    put32(e + 0x1cu, 0u);
                }
                std::vector<uint8_t> image(mem(kSelf), mem(kSelf) + 0x140u);
                stubs().results[0] = {1u, 2u, 3u};
                const uint64_t got = invoke<&Game_ClaimTableEntry_C01810>(env, guest, kAddr_Game_ClaimTableEntry_C01810, kSelf, kObject,
                                                                          kRequestKey2, c.priority, 0xaaaa0001u, 0xbbbb0002u, 0xcccc0003u);
                const auto &seen = stubs().seen;
                bool good = seen.size() == c.released.size();
                for (size_t n = 0; n < seen.size() && n < c.released.size(); ++n)
                    good = good && seen[n].a1 == 3u && seen[n].a2 == sx(0x0a00u + static_cast<uint32_t>(c.released[n]));
                if (!good)
                    std::printf("t121 C01810 case '%s' (%s): release calls differ\n", c.name, guest ? "guest" : "c++");
                GA2T_CHECK(good);
                if (c.chosen < 0)
                {
                    GA2T_CHECK(got == 0u);
                    if (c.untouched)
                        GA2T_CHECK(std::vector<uint8_t>(mem(kSelf), mem(kSelf) + 0x140u) == image);
                }
                else
                {
                    const uint32_t e = kSelf + 0x10u + 0x38u * static_cast<uint32_t>(c.chosen);
                    if (got != sx(e + 0x20u))
                        std::printf("t121 C01810 case '%s' (%s): result %llx\n", c.name, guest ? "guest" : "c++", (unsigned long long)got);
                    GA2T_CHECK(got == sx(e + 0x20u));
                    GA2T_CHECK(get32(e) == kObject && get32(e + 4u) == 1u && get32(e + 8u) == 0u);
                    GA2T_CHECK(get32(e + 0x10u) == kRequestKey && get32(e + 0x14u) == kRequestKey2);
                    GA2T_CHECK(get32(e + 0x18u) == static_cast<uint32_t>(c.priority));
                    GA2T_CHECK(get32(e + 0x1cu) == 0u && get32(e + 0x20u) == 0u);
                    GA2T_CHECK(get32(e + 0x2cu) == 0xaaaa0001u && get32(e + 0x30u) == 0xbbbb0002u && get32(e + 0x34u) == 0xcccc0003u);
                    // the other entries keep their words unless they were released (record, +4, +8 cleared)
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        if (static_cast<int>(i) == c.chosen)
                            continue;
                        const uint32_t o = kSelf + 0x10u + 0x38u * i;
                        bool wasReleased = false;
                        for (int r : c.released)
                            wasReleased = wasReleased || r == static_cast<int>(i);
                        GA2T_CHECK(wasReleased ? get32(o) == 0u : get32(o) == (c.slot[i].used ? kRecord + 0x40u * i : 0u));
                    }
                }
                GA2T_CHECK(get64(kStack - 0x70u + 0x20u) == pattern(16) && get64(kStack - 0x70u + 0x60u) == pattern(30) &&
                           get64(kStack - 0x70u + 0x68u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW121ClaimEntry);
}
GA2_END_DISC_NS
