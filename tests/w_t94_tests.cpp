// Art-free tests of the wave t94 natives (compiled once per disc): the inverse view setters C02751 / C02946, the Cg start wrappers
// C01196 / C01182, the indexed post effect pick C01815, the stream seek C02925, the reference pair C06782 and the SOUND_ routines
// C04323 / C04334 / C04352 plus the byte event ring C05824. Expected values are worked out from the instruction listings (dossiers)
// with different arithmetic from the natives; the callees run for real on the same memory image, with their documented effects
// checked (Cg_Start: flags / time words; Common_ReplaceReference_C00617: the value stored at +0x28 and +0x18 of the value incremented).
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t29.h"
#include "ga2/data_addr_wave_t76.h"
#include "ga2/data_addr_wave_t94.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSp = 0x00F00000u;
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        uint32_t fb(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        R5900Context &begin94()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
            return c;
        }

        // ------------------------------------------------------------------------------------------------ C02751 / C02946
        void checkInverseView(void (*fn)(gptr<void>), uint32_t seed)
        {
            Rng rng(seed);
            const uint32_t self = 0x00800000u;
            for (int iter = 0; iter < 40; ++iter)
            {
                begin94();
                for (uint32_t i = 0; i < 0x200u / 4u; ++i)
                    W32(self + 4 * i, 0xEEEEEEEEu);
                float M[4][4];
                for (uint32_t r = 0; r < 4; ++r)
                    for (uint32_t k = 0; k < 4; ++k)
                    {
                        const float v = static_cast<float>(static_cast<int32_t>(rng.below(20001)) - 10000) / 64.0f;
                        M[r][k] = iter == 0 ? static_cast<float>(r * 4 + k) : v;
                        W32(self + 0x20 + 0x10 * r + 4 * k, fb(M[r][k]));
                    }
                fn(gptr<void>(self));
                // the source rows are only read
                for (uint32_t r = 0; r < 4; ++r)
                    for (uint32_t k = 0; k < 4; ++k)
                        GA2T_CHECK(R32(self + 0x20 + 0x10 * r + 4 * k) == fb(M[r][k]));
                GA2T_CHECK(R32(self + 0xA0) == 0xEEEEEEEEu && R32(self + 0x1C) == 0xEEEEEEEEu && R32(self + 0x1FC) == 0xEEEEEEEEu);
                // rows 0x60 .. 0x80: the transposed 3x3 part with w = 0
                for (uint32_t i = 0; i < 3; ++i)
                {
                    GA2T_CHECK(R32(self + 0x60 + 0x10 * i + 0) == fb(M[0][i]));
                    GA2T_CHECK(R32(self + 0x60 + 0x10 * i + 4) == fb(M[1][i]));
                    GA2T_CHECK(R32(self + 0x60 + 0x10 * i + 8) == fb(M[2][i]));
                    GA2T_CHECK(R32(self + 0x60 + 0x10 * i + 12) == 0u);
                }
                // row 0x90: 0 - ((M[k][0] * Tx + M[k][1] * Ty) + M[k][2] * Tz) (the lanes of the new rows are the columns of the source) for k = x, y, z; w = M[3][3]
                const float T[3] = {M[3][0], M[3][1], M[3][2]};
                for (uint32_t k = 0; k < 3; ++k)
                {
                    float acc = M[k][0] * T[0];
                    acc = acc + M[k][1] * T[1];
                    const float v = acc + M[k][2] * T[2];
                    GA2T_CHECK(R32(self + 0x90 + 4 * k) == fb(0.0f - v));
                }
                GA2T_CHECK(R32(self + 0x9C) == fb(M[3][3]));
                // the registers the original leaves: vf5 = the translation row, vf6 .. vf8 = the new rows, vf9 = zero with w
                float lanes[4];
                const auto vf = [&](unsigned n, unsigned lane) {
                    _mm_storeu_ps(lanes, ::ga2::g_env.ctx->vu0_vf[n]);
                    return fb(lanes[lane]);
                };
                for (uint32_t k = 0; k < 4; ++k)
                {
                    GA2T_CHECK(vf(5, k) == fb(M[3][k]));
                    GA2T_CHECK(vf(6, k) == R32(self + 0x60 + 4 * k));
                    GA2T_CHECK(vf(7, k) == R32(self + 0x70 + 4 * k));
                    GA2T_CHECK(vf(8, k) == R32(self + 0x80 + 4 * k));
                    GA2T_CHECK(vf(4, k) == R32(self + 0x90 + 4 * k));
                }
                GA2T_CHECK(vf(9, 0) == 0u && vf(9, 1) == 0u && vf(9, 2) == 0u && vf(9, 3) == fb(M[3][3]));
            }
        }
    } // namespace

    int runWT94InverseView()
    {
        const int before = counters().failures;
        checkInverseView(&Game_StoreInverseView_C02751, 2751);
        checkInverseView(&Game_StoreInverseView_C02946, 2946);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT94InverseView);

    // ---------------------------------------------------------------------------------------------------- C01196 / C01182
    namespace
    {
        // Cg_Start(0.0, manager, object, mode) on a kind 0 object, then the callee's effect on a second object whose bit 30 is cleared.
        struct CgCase
        {
            uint32_t modeWord;
            uint32_t flagsBefore;
            bool objectPresent;
        };
        template <typename Fn>
        void runCgCase(Fn fn, uint32_t bitObjectOffset, const CgCase &c)
        {
            constexpr uint32_t self = 0x00800000u, obj = 0x00810000u, bitObj = 0x00811000u;
            begin94();
            // the low words the percentage of the selection updater divides by (see C01128; harmless for the other callee)
            W32(0xC, 3u);
            W32(0x10, 4u);
            W32(0x2C, 3u);
            W32(0x30, 4u);
            W32(self + 4, 0x00005000u);
            W32(self + 0xC, c.modeWord);
            W32(self + 0x14, c.objectPresent ? obj : 0u);
            W32(self + bitObjectOffset, bitObj);
            W32(bitObj + 0x10, 0x40000005u);
            W32(obj + 8, 0u); // kind 0
            W32(obj + 0x10, c.flagsBefore);
            W32(obj + 0x38, 0x12345678u);
            W32(obj + 0x70, 0xAAAAAAAAu);
            W32(obj + 0x74, 0xBBBBBBBBu);
            fn(gptr<void>(self));
            GA2T_CHECK(R32(bitObj + 0x10) == 0x00000005u); // the second callee ran: bit 30 cleared
            if (!c.objectPresent)
            {
                GA2T_CHECK(R32(obj + 0x10) == c.flagsBefore && R32(obj + 0x38) == 0x12345678u && R32(obj + 0x70) == 0xAAAAAAAAu);
                return;
            }
            if (c.modeWord == 0u)
            {
                // mode 2: needs bit 29 set and bit 1 clear
                if ((c.flagsBefore & 0x20000000u) != 0u && (c.flagsBefore & 2u) == 0u)
                {
                    GA2T_CHECK(R32(obj + 0x10) == ((c.flagsBefore & 0xFFFFFFFAu) | 2u));
                    GA2T_CHECK(R32(obj + 0x38) == 0xFF345678u && R32(obj + 0x70) == 0u && R32(obj + 0x74) == fb(0.0f));
                }
                else
                {
                    GA2T_CHECK(R32(obj + 0x10) == c.flagsBefore && R32(obj + 0x38) == 0x12345678u && R32(obj + 0x70) == 0xAAAAAAAAu);
                }
            }
            else
            {
                // mode 1
                GA2T_CHECK(R32(obj + 0x10) == ((c.flagsBefore & 0xFFFFFFFDu) | 0x20000001u));
                GA2T_CHECK(R32(obj + 0x38) == 0x00345678u && R32(obj + 0x70) == 0u && R32(obj + 0x74) == fb(0.0f));
            }
        }
        const CgCase kCgCases[] = {
            {0u, 0x20000000u, true},    {0u, 0x20000001u, true},  {0u, 0x00000000u, true},  {0u, 0x20000002u, true},
            {1u, 0x20000000u, true},    {1u, 0x00000002u, true},  {5u, 0x20000000u, true},  {0x80000000u, 0u, true},
            {0xFFFFFFFFu, 0x20000002u, true}, {0u, 0x20000000u, false}, {1u, 0u, false},
        };
    } // namespace

    int runWT94CgStart()
    {
        const int before = counters().failures;
        for (const CgCase &c : kCgCases)
        {
            runCgCase([](gptr<void> self) { Game_StartCgByFlagAndUpdateSelection_C01196(self); }, 0x48u, c);
#if GA2_DISC_IS(EIGOU_1)
            runCgCase([](gptr<void> self) { (void)Game_StartCgByFlagAndRefresh_C01182(self); }, 0x38u, c);
#endif
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT94CgStart);

#if GA2_DISC_IS(EIGOU_1)
    // ---------------------------------------------------------------------------------------------------- C01815
    int runWT94PickByIndex()
    {
        const int before = counters().failures;
        constexpr uint32_t self = 0x00810000u, elements = 0x00820000u, records = 0x00830000u, out = 0x00840000u;
        const int64_t indices[] = {0, 1, 2, 3, 4, -1, -2, 0x100000000ll, 0x100000001ll, static_cast<int64_t>(0xFFFFFFFF00000001ull),
                                   static_cast<int64_t>(0x8000000000000000ull), 0x7FFFFFFFFFFFFFFFll};
        for (const int64_t index : indices)
        {
            begin94();
            W32(self + 8, elements);
            W32(self + 0xC, elements + 3u * 0x18u);
            W32(kData_Thresholds_C01799 + 4, 4);
            for (uint32_t k = 0; k < 3; ++k)
            {
                const uint32_t element = elements + 0x18u * k;
                const uint32_t record = records + 0x100u * k;
                W32(element, 0xCAFE0000u + k);
                W32(element + 0xC, record);
                W32(element + 0x10, record + 0x24u);
                mem(record)[0x20] = 2; // bit 1: taken at once
                mem(record)[0x1F] = 0;
                W16(record + 0x1C, 5);
                W32(record + 0x10, 7u + k);
            }
            W32(out, 0xDEADBEEFu);
            W32(kData_RngState_7fd890, 3);
            W32(kData_RngState_7fd890 + 4 * 5, 5u << 1);
            W32(kData_RngState_7fd890 + 4 * 6, 9u << 1);
            const gptr<void> got = Game_PickWeightedPostEffectEntryByIndex_C01815(gptr<void>(self), index, 1u, gptr<uint32_t>(out), 0u);
            if (index >= 0 && index < 3)
            {
                const uint32_t k = static_cast<uint32_t>(index);
                GA2T_CHECK(got.addr == records + 0x100u * k);
                GA2T_CHECK(R32(out) == 0xCAFE0000u + k);
                for (uint32_t j = 0; j < 3; ++j)
                    GA2T_CHECK(R32(records + 0x100u * j + 0x10) == 7u + j + (j == k ? 1u : 0u));
            }
            else
            {
                GA2T_CHECK(got.addr == 0u);
                GA2T_CHECK(R32(out) == 0xDEADBEEFu);
                GA2T_CHECK(R32(kData_RngState_7fd890) == 3u);
                for (uint32_t j = 0; j < 3; ++j)
                    GA2T_CHECK(R32(records + 0x100u * j + 0x10) == 7u + j);
            }
        }
        // a count that is not a plain multiple: 4 elements; 0x18 byte stride up to the last one
        {
            begin94();
            W32(self + 8, elements);
            W32(self + 0xC, elements + 4u * 0x18u);
            W32(kData_Thresholds_C01799 + 4, 4);
            const uint32_t element = elements + 0x18u * 3u, record = records;
            W32(element, 0xBEEF0003u);
            W32(element + 0xC, record);
            W32(element + 0x10, record + 0x24u);
            mem(record)[0x20] = 2;
            W32(kData_RngState_7fd890, 3);
            W32(kData_RngState_7fd890 + 4 * 5, 10u);
            W32(kData_RngState_7fd890 + 4 * 6, 18u);
            const gptr<void> got = Game_PickWeightedPostEffectEntryByIndex_C01815(gptr<void>(self), 3, 1u, gptr<uint32_t>(out), 0u);
            GA2T_CHECK(got.addr == record && R32(out) == 0xBEEF0003u);
            GA2T_CHECK(Game_PickWeightedPostEffectEntryByIndex_C01815(gptr<void>(self), 4, 1u, gptr<uint32_t>(out), 0u).addr == 0u);
        }
        // a span of 8 bytes: the count is the signed 0xAAAAAAAB, negative, so even index 0 is out of range and nothing is drawn
        {
            begin94();
            W32(self + 8, elements);
            W32(self + 0xC, elements + 8u);
            W32(kData_RngState_7fd890, 3);
            GA2T_CHECK(Game_PickWeightedPostEffectEntryByIndex_C01815(gptr<void>(self), 0, 1u, gptr<uint32_t>(out), 0u).addr == 0u);
            GA2T_CHECK(R32(kData_RngState_7fd890) == 3u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT94PickByIndex);
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    // ---------------------------------------------------------------------------------------------------- C02925
    int runWT94SeekIfByte()
    {
        const int before = counters().failures;
        constexpr uint32_t self = 0x00810000u, inner = 0x00811000u, block = 0x00812000u, holder = 0x00820000u, slots = 0x00830000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kUsed = 0x3ECu, kCount = 0x208u;
#else
        constexpr uint32_t kUsed = 0x3BCu, kCount = 0x204u;
#endif
        const int8_t bytes[] = {-128, -1, 0, 1, 2, 3, 126, 127};
        for (uint32_t active = 0; active < 4; ++active)
        {
            for (const int8_t byte0 : bytes)
            {
                begin94();
                W32(kData_Holder_t76, holder);
                for (uint32_t s = 0; s < active; ++s)
                {
                    const uint32_t slot = slots + 0x1000u * s;
                    W32(holder + 0x178u + 4u * s, slot);
                    W32(slot + kUsed, 1u);
                    W32(slot + kCount, 1u + s);
                    W32(slot + 0x174, 0u);
                }
                // one slot that does not count: the words +0x174 non zero
                W32(holder + 0x178u + 4u * 10u, slots + 0x8000u);
                W32(slots + 0x8000u + kUsed, 1u);
                W32(slots + 0x8000u + kCount, 3u);
                W32(slots + 0x8000u + 0x174, 1u);
                W32(self, inner);
                W32(inner + 4, 0x00900000u);
                W32(inner + 8, block);
                W32(inner + 0x10, 0x77u);
                mem(block)[2] = static_cast<uint8_t>(byte0);
                mem(block)[3] = 9;
                W32(block + 4, 0x40u);
                const uint32_t result = Game_SeekStreamIfByteNotBelowActiveSlots_C02925(gptr<void>(self));
                GA2T_CHECK(result == 0u);
                if (!(static_cast<int32_t>(byte0) < static_cast<int32_t>(active)))
                {
                    GA2T_CHECK(R32(inner + 0x10) == 0u && R32(inner + 8) == 0x00900040u);
                }
                else
                {
                    GA2T_CHECK(R32(inner + 0x10) == 0x77u && R32(inner + 8) == block);
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT94SeekIfByte);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ---------------------------------------------------------------------------------------------------- C06782
    int runWT94ReplacePair()
    {
        const int before = counters().failures;
        constexpr uint32_t self = 0x00810000u, objA = 0x00820000u, objB = 0x00821000u, valA = 0x00830000u, valB = 0x00831000u;
        struct Case
        {
            uint32_t word1F4;
            bool objBPresent;
            bool objBBlocked; // word +8 of the second object not zero
        };
        const Case cases[] = {{0u, true, false}, {1u, true, false}, {0x80000000u, true, false}, {0x100u, true, false}, {0xFFFFFFFFu, true, false},
                              {0u, false, false}, {1u, false, false}, {0u, true, true}, {5u, true, true}};
        for (const Case &c : cases)
        {
            begin94();
            W32(self + 0x1F4, c.word1F4);
            W32(self + 0x48, 0x00005000u);
            W32(self + 0x50, objA);
            W32(self + 0x54, c.objBPresent ? objB : 0u);
            W32(self + 0x5C, valA);
            W32(self + 0x60, valB);
            W32(valA + 0x18, 10u);
            W32(valB + 0x18, 20u);
            if (c.objBBlocked)
                W32(objB + 8, 1u);
            const uint32_t result = Game_ReplaceReferencePairByWord1F4_C06782(gptr<void>(self));
            const bool swapped = c.word1F4 != 0u;
            GA2T_CHECK(R32(objA + 0x28) == (swapped ? valA : valB));
            const bool stored = c.objBPresent && !c.objBBlocked;
            GA2T_CHECK(R32(objB + 0x28) == (stored ? (swapped ? valB : valA) : 0u));
            GA2T_CHECK(result == (stored ? 1u : 0u));
            GA2T_CHECK(R32(valA + 0x18) == 10u + ((swapped ? 1u : 0u) + (stored && !swapped ? 1u : 0u)));
            GA2T_CHECK(R32(valB + 0x18) == 20u + ((swapped ? 0u : 1u) + (stored && swapped ? 1u : 0u)));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT94ReplacePair);
#endif

    // ---------------------------------------------------------------------------------------------------- SOUND_ routines
    namespace
    {
        constexpr uint32_t kFormatTables94[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter94 = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kEmit94 = kAddr_Libc_EmitBufferedDiagnosticChar_C05842;
        std::vector<uint32_t> g_chars94;

        // The output callback of the formatter: records the character (a2) and returns 1.
        void captureEmit94(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_chars94.push_back(static_cast<uint32_t>(::t36test::get(*ctx, 6u)) & 0xffu);
            ::t36test::set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(::t36test::get(*ctx, 31u));
        }

        // The formatter's dispatch table of the t80 / t87 tests: the conversions the messages use.
        void seedFormatTable94()
        {
            const uint32_t base = kFormatTables94[GA2_DISC];
            for (unsigned index = 0u; index < 89u; ++index)
                ::t36test::put32(base + index * 4u, kFormatter94 + 0x7ccu);
            const auto bind = [&](const char *chars, uint32_t offset) {
                for (; *chars; ++chars)
                    ::t36test::put32(base + 4u * static_cast<uint32_t>(*chars - ' '), kFormatter94 + offset);
            };
            bind("-", 0xbc); bind("+", 0xc4); bind("0", 0xcc); bind("123456789", 0xd4);
            bind(".", 0x11c); bind(" ", 0x1a4); bind("#", 0x1ac); bind("l", 0x1b4); bind("h", 0x1bc);
            bind("o", 0x1c4); bind("x", 0x278); bind("X", 0x2a4); bind("di", 0x364); bind("u", 0x47c);
            bind("ef", 0x540); bind("s", 0x5a4); bind("c", 0x6e8); bind("p", 0x720);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            std::memcpy(mem(base - 0x18u), "0123456789ABCDEF", 16u);
        }

        std::vector<uint32_t> expectChars(const std::vector<std::string> &messages)
        {
            std::vector<uint32_t> chars;
            for (const std::string &m : messages)
            {
                for (const char ch : m)
                    chars.push_back(static_cast<uint8_t>(ch));
                chars.push_back(0u);
            }
            return chars;
        }

        // Runs `body` with the formatter's output captured; `messages` are written to the given format string addresses first.
        template <typename Body>
        void withDiagnostics(Body body)
        {
            R5900Context &ctx = begin94();
            ::t36test::RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            auto &runtime = scope.runtime;
            const auto previous = [&](uint32_t address) {
                return runtime.hasFunction(address) ? runtime.lookupFunction(address) : PS2Runtime::RecompiledFunction{};
            };
            const auto oldFormatter = previous(kFormatter94), oldEmit = previous(kEmit94), oldProbe = previous(kFormatter94 + 0x59cu);
            GA2T_CHECK(runtime.registerFunction(kFormatter94 + 0x59cu, &captureEmit94));
            GA2T_CHECK(runtime.registerFunction(kFormatter94, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>));
            GA2T_CHECK(runtime.registerFunction(kEmit94, &captureEmit94));
            g_chars94.clear();
            seedFormatTable94();
            for (unsigned reg = 1u; reg < 32u; ++reg)
                ::t36test::set(ctx, reg, 0x4b5a690000000000ull + reg);
            ::t36test::set(ctx, 29u, 0x01fc0000u);
            ::t36test::set(ctx, 31u, 0x00401230u);
            ctx.pc = 0x00400100u; // not an entry: C++ calls
            std::memset(mem(0x01fc0000u - 0x400u), 0xa5, 0x800);
            body(ctx);
            GA2T_CHECK(::t36test::get(ctx, 29u) == 0x01fc0000u);
            GA2T_CHECK(runtime.registerFunction(kFormatter94, oldFormatter));
            GA2T_CHECK(runtime.registerFunction(kEmit94, oldEmit));
            GA2T_CHECK(runtime.registerFunction(kFormatter94 + 0x59cu, oldProbe));
        }
        void putString(uint32_t address, const char *text) { std::memcpy(mem(address), text, std::strlen(text) + 1u); }
    } // namespace

    namespace
    {
        // The lui / immediate pairs of each disc's listing (the addresses the natives name through the t94 data header).
        constexpr uint32_t L(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Str_2e75a0_t94 == L(0x2E, 0x75A0));
        static_assert(kData_Str_2e72f8_t94 == L(0x2E, 0x72F8));
        static_assert(kData_Str_2e7318_t94 == L(0x2E, 0x7318));
        static_assert(kData_Half_2ce120_t94 == L(0x2D, -0x1EE0));
        static_assert(kData_Word_2ce3e0_t94 == L(0x2D, -0x1C20));
        static_assert(kData_Buf_7ec200_t94 == L(0x7F, -0x3E00));
        static_assert(kData_Str_2e6b20_t94 == L(0x2E, 0x6B20));
        static_assert(kData_Str_2e6b38_t94 == L(0x2E, 0x6B38));
        static_assert(kData_Str_2e7938_t94 == L(0x2E, 0x7938));
        static_assert(kData_Str_2e7960_t94 == L(0x2E, 0x7960));
        static_assert(kData_Table_2ce3d0_t94 == L(0x2D, -0x1C30));
        static_assert(kData_Table_2ce3d8_t94 == L(0x2D, -0x1C28));
        static_assert(kData_Word_2d2524_t94 == L(0x2D, 0x2524));
        static_assert(kData_Word_8300a0_t94 == L(0x83, 0xA0));
        static_assert(kData_Word_8300ac_t94 == L(0x83, 0xA8) + 4u);
        static_assert(kData_Buf_8300b0_t94 == L(0x83, 0xA8) + 8u);
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Str_2e75a0_t94 == L(0x30, 0x4D30));
        static_assert(kData_Str_2e72f8_t94 == L(0x30, 0x4A88));
        static_assert(kData_Str_2e7318_t94 == L(0x30, 0x4AA8));
        static_assert(kData_Half_2ce120_t94 == L(0x2F, -0x58E0));
        static_assert(kData_Word_2ce3e0_t94 == L(0x2F, -0x5620));
        static_assert(kData_Buf_7ec200_t94 == L(0x51, -0x62C0));
        static_assert(kData_Str_2e6b20_t94 == L(0x30, 0x42B0));
        static_assert(kData_Str_2e6b38_t94 == L(0x30, 0x42C8));
        static_assert(kData_Str_2e7938_t94 == L(0x30, 0x50C8));
        static_assert(kData_Str_2e7960_t94 == L(0x30, 0x50F0));
        static_assert(kData_Table_2ce3d0_t94 == L(0x2F, -0x5630));
        static_assert(kData_Table_2ce3d8_t94 == L(0x2F, -0x5628));
        static_assert(kData_Word_2d2524_t94 == L(0x2F, -0x14DC));
        static_assert(kData_Word_8300a0_t94 == L(0x55, -0x2420));
        static_assert(kData_Word_8300ac_t94 == L(0x55, -0x2418) + 4u);
        static_assert(kData_Buf_8300b0_t94 == L(0x55, -0x2418) + 8u);
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Str_2e75a0_t94 == L(0x2F, -0x6DC0));
        static_assert(kData_Str_2e72f8_t94 == L(0x2F, -0x7068));
        static_assert(kData_Str_2e7318_t94 == L(0x2F, -0x7048));
        static_assert(kData_Half_2ce120_t94 == L(0x2D, -0x3E0));
        static_assert(kData_Word_2ce3e0_t94 == L(0x2D, -0x120));
        static_assert(kData_Buf_7ec200_t94 == L(0x7F, -0x2180));
        static_assert(kData_Str_2e6b20_t94 == L(0x2F, -0x7840));
        static_assert(kData_Str_2e6b38_t94 == L(0x2F, -0x7828));
        static_assert(kData_Str_2e7938_t94 == L(0x2F, -0x6A28));
        static_assert(kData_Str_2e7960_t94 == L(0x2F, -0x6A00));
        static_assert(kData_Table_2ce3d0_t94 == L(0x2D, -0x130));
        static_assert(kData_Table_2ce3d8_t94 == L(0x2D, -0x128));
        static_assert(kData_Word_2d2524_t94 == L(0x2D, 0x4024));
        static_assert(kData_Word_8300a0_t94 == L(0x83, 0x1D20));
        static_assert(kData_Word_8300ac_t94 == L(0x83, 0x1D28) + 4u);
        static_assert(kData_Buf_8300b0_t94 == L(0x83, 0x1D28) + 8u);
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Str_2e75a0_t94 == L(0x31, 0x3598));
        static_assert(kData_Str_2e72f8_t94 == L(0x31, 0x32F0));
        static_assert(kData_Str_2e7318_t94 == L(0x31, 0x3310));
        static_assert(kData_Half_2ce120_t94 == L(0x30, -0x77E0));
        static_assert(kData_Word_2ce3e0_t94 == L(0x30, -0x7520));
        static_assert(kData_Buf_7ec200_t94 == L(0x52, -0x7A40));
        static_assert(kData_Str_2e6b20_t94 == L(0x31, 0x2B18));
        static_assert(kData_Str_2e6b38_t94 == L(0x31, 0x2B30));
        static_assert(kData_Str_2e7938_t94 == L(0x31, 0x3930));
        static_assert(kData_Str_2e7960_t94 == L(0x31, 0x3958));
        static_assert(kData_Table_2ce3d0_t94 == L(0x30, -0x7530));
        static_assert(kData_Table_2ce3d8_t94 == L(0x30, -0x7528));
        static_assert(kData_Word_2d2524_t94 == L(0x30, -0x33DC));
        static_assert(kData_Word_8300a0_t94 == L(0x56, -0x3BA0));
        static_assert(kData_Word_8300ac_t94 == L(0x56, -0x3B98) + 4u);
        static_assert(kData_Buf_8300b0_t94 == L(0x56, -0x3B98) + 8u);
#elif GA2_DISC_IS(EIGOU_2)
        static_assert(kData_Str_2e75a0_t94 == L(0x30, 0x61C0));
        static_assert(kData_Str_2e72f8_t94 == L(0x30, 0x5F18));
        static_assert(kData_Str_2e7318_t94 == L(0x30, 0x5F38));
        static_assert(kData_Half_2ce120_t94 == L(0x2F, -0x4820));
        static_assert(kData_Word_2ce3e0_t94 == L(0x2F, -0x4560));
        static_assert(kData_Buf_7ec200_t94 == L(0x51, -0x4E40));
        static_assert(kData_Str_2e6b20_t94 == L(0x30, 0x5740));
        static_assert(kData_Str_2e6b38_t94 == L(0x30, 0x5758));
        static_assert(kData_Str_2e7938_t94 == L(0x30, 0x6558));
        static_assert(kData_Str_2e7960_t94 == L(0x30, 0x6580));
        static_assert(kData_Table_2ce3d0_t94 == L(0x2F, -0x4570));
        static_assert(kData_Table_2ce3d8_t94 == L(0x2F, -0x4568));
        static_assert(kData_Word_2d2524_t94 == L(0x2F, -0x41C));
        static_assert(kData_Word_8300a0_t94 == L(0x55, -0xFA0));
        static_assert(kData_Word_8300ac_t94 == L(0x55, -0xF98) + 4u);
        static_assert(kData_Buf_8300b0_t94 == L(0x55, -0xF98) + 8u);
#endif
    } // namespace

    // ---------------------------------------------------------------------------------------------------- C04323
    int runWT94GetMIHFileID()
    {
        const int before = counters().failures;
        constexpr uint32_t kTable = 0x00b40000u;
        struct Case
        {
            uint32_t count;
            uint64_t index;
            bool ok;
        };
        const Case cases[] = {
            {3u, 0u, true}, {3u, 1u, true}, {3u, 2u, true}, {3u, 3u, false}, {3u, 4u, false}, {0u, 0u, false}, {1u, 0u, true},
            {5u, 0xFFFFFFFFull, false},
            {0xFFFFFFFFu, 0xFFFFFFFDull, true},                 // the count is sign extended: -1 is above every 32 bit index
            {0xFFFFFFFFu, 0xFFFFFFFFFFFFFFFEull, true},         // ... and below 0xffff...ffff
            {0xFFFFFFFFu, 0xFFFFFFFFFFFFFFFFull, false},
            {0x80000000u, 2ull, true},
            {4u, 0x100000002ull, false}, {4u, 0x100000000ull, false}, // upper bits set: above the count as a whole register
        };
        for (const Case &c : cases)
        {
            withDiagnostics([&](R5900Context &) {
                putString(kData_Str_2e75a0_t94, "bad id");
                putString(kData_Str_2e72f8_t94, "count %d");
                putString(kData_Str_2e7318_t94, "index %d");
                std::memset(mem(kTable), 0xEE, 0x300);
                W32(kTable + 8, c.count);
                for (uint32_t i = 0; i < 8; ++i)
                    W32(kTable + 0x18 + 4 * i, 0xA0000000u + i);
                const uint32_t index32 = static_cast<uint32_t>(c.index);
                // a 32 bit address: the table plus 0x18 plus the low word times 4 (the entry of an index near 2^32 is made readable)
                const uint32_t entry = kTable + 0x18u + (index32 << 2);
                if (c.ok && index32 >= 8u)
                    W32(entry, 0xB0000000u + index32);
                const int32_t result = Common_SoundGetMIHFileID_C04323(c.index, gptr<void>(kTable));
                if (c.ok)
                {
                    GA2T_CHECK(static_cast<uint32_t>(result) == (index32 < 8 ? 0xA0000000u + index32 : 0xB0000000u + index32));
                    GA2T_CHECK(g_chars94.empty());
                }
                else
                {
                    GA2T_CHECK(result == -1);
                    const std::vector<uint32_t> want =
                        expectChars({"bad id", "count " + std::to_string(static_cast<int32_t>(c.count)),
                                     "index " + std::to_string(static_cast<int32_t>(index32))});
                    GA2T_CHECK(g_chars94 == want);
                }
            });
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT94GetMIHFileID);

    // ---------------------------------------------------------------------------------------------------- C04334
    int runWT94AddData()
    {
        const int before = counters().failures;
        struct Case
        {
            uint16_t flag;
            uint32_t counter;
            int16_t value;
        };
        const Case cases[] = {{0u, 0u, 0x1234}, {0u, 5u, -2}, {2u, 7u, 0x7FFF}, {0xFFFFu, 3u, static_cast<int16_t>(0x8000)},
                              {0x0100u, 0x1FFFu, 77}, {1u, 4u, 99}, {1u, 0u, 5}};
        for (const Case &c : cases)
        {
            withDiagnostics([&](R5900Context &) {
                putString(kData_Str_2e6b20_t94, "first err");
                putString(kData_Str_2e6b38_t94, "second err");
                W16(kData_Half_2ce120_t94, c.flag);
                W32(kData_Word_2ce3e0_t94, c.counter);
                std::memset(mem(kData_Buf_7ec200_t94), 0x5A, 0x4000);
                const auto bufferBefore = std::vector<uint8_t>(mem(kData_Buf_7ec200_t94), mem(kData_Buf_7ec200_t94) + 0x4000);
                Common_SoundAddData_C04334(c.value);
                if (c.flag == 1u)
                {
                    GA2T_CHECK(R32(kData_Word_2ce3e0_t94) == c.counter);
                    GA2T_CHECK(std::vector<uint8_t>(mem(kData_Buf_7ec200_t94), mem(kData_Buf_7ec200_t94) + 0x4000) == bufferBefore);
                    GA2T_CHECK(g_chars94 == expectChars({"first err", "second err"}));
                }
                else
                {
                    GA2T_CHECK(R32(kData_Word_2ce3e0_t94) == c.counter + 1u);
                    auto expected = bufferBefore;
                    expected[2 * c.counter] = static_cast<uint8_t>(c.value & 0xFF);
                    expected[2 * c.counter + 1] = static_cast<uint8_t>((c.value >> 8) & 0xFF);
                    GA2T_CHECK(std::vector<uint8_t>(mem(kData_Buf_7ec200_t94), mem(kData_Buf_7ec200_t94) + 0x4000) == expected);
                    GA2T_CHECK(R16(kData_Buf_7ec200_t94 + 2 * c.counter) == static_cast<uint16_t>(c.value));
                    GA2T_CHECK(g_chars94.empty());
                }
            });
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT94AddData);

    // ---------------------------------------------------------------------------------------------------- C04352
    int runWT94GetGroupMasterVolume()
    {
        const int before = counters().failures;
        const uint64_t groups[] = {0x10000ull, 0x20001ull, 0x30000ull, 0x4FFFFull, 0x50000ull, 0x60000ull, 0ull, 1ull, 0xFFFFull,
                                   0x100010000ull, 0x100000000ull, 0x2000000000040000ull, 0xFFFFFFFFFFFFFFFFull, 0x1ull << 32 | 0x30000ull,
                                   0x80000000ull, 0x40000ull, 0x1234ull};
        const int16_t first[4] = {0x1000, 0x7FFF, -0x1234, -1};
        const int16_t second[4] = {0x0800, -0x8000, 0x4321, -2};
        for (const uint64_t group : groups)
        {
            withDiagnostics([&](R5900Context &) {
                putString(kData_Str_2e7938_t94, "no group");
                putString(kData_Str_2e7960_t94, "group %x");
                // the two tables plus a guard halfword before each (index -1 of the invalid value 0 .. 0xffff with a non zero group)
                W16(kData_Table_2ce3d0_t94 - 2, 0x1111u);
                W16(kData_Table_2ce3d8_t94 - 2, 0x2222u);
                for (uint32_t i = 0; i < 4; ++i)
                {
                    W16(kData_Table_2ce3d0_t94 + 2 * i, static_cast<uint16_t>(first[i]));
                    W16(kData_Table_2ce3d8_t94 + 2 * i, static_cast<uint16_t>(second[i]));
                }
                const int64_t result = Common_SoundGetGroupMasterVolume_C04352(group);
                const uint32_t value = static_cast<uint32_t>(group) >> 16;
                if (value < 5u && group != 0u)
                {
                    const uint32_t idx = value - 1u; // 0xffffffff for the value 0
                    const int32_t hi = idx < 4u ? first[idx] : static_cast<int16_t>(R16(kData_Table_2ce3d0_t94 + 2 * idx));
                    const int32_t lo = idx < 4u ? second[idx] : static_cast<int16_t>(R16(kData_Table_2ce3d8_t94 + 2 * idx));
                    const int64_t expected = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(hi) << 16)) | static_cast<int64_t>(lo);
                    GA2T_CHECK(result == expected);
                    GA2T_CHECK(g_chars94.empty());
                }
                else
                {
                    GA2T_CHECK(result == -1);
                    char hex[16];
                    std::snprintf(hex, sizeof hex, "%x", static_cast<uint32_t>(group));
                    GA2T_CHECK(g_chars94 == expectChars({"no group", std::string("group ") + hex}));
                }
            });
        }
        // spot values: group 0x10000 -> table entry 0 (0x1000 << 16 | 0x0800), group 0x20001 -> entry 1, negative second halfword
        withDiagnostics([&](R5900Context &) {
            for (uint32_t i = 0; i < 4; ++i)
            {
                W16(kData_Table_2ce3d0_t94 + 2 * i, static_cast<uint16_t>(first[i]));
                W16(kData_Table_2ce3d8_t94 + 2 * i, static_cast<uint16_t>(second[i]));
            }
            GA2T_CHECK(Common_SoundGetGroupMasterVolume_C04352(0x10000ull) == 0x10000800ll);
            GA2T_CHECK(Common_SoundGetGroupMasterVolume_C04352(0x20000ull) == (static_cast<int64_t>(0x7FFF0000ll) | static_cast<int64_t>(-0x8000)));
            GA2T_CHECK(Common_SoundGetGroupMasterVolume_C04352(0x40000ull) == -2);
        });
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT94GetGroupMasterVolume);

    // ---------------------------------------------------------------------------------------------------- C05824
    namespace
    {
        struct Scope94
        {
            PS2Runtime runtime;
            R5900Context initial{};
            R5900Context *ctx = nullptr;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            uint8_t *oldArena = ::ga2::g_arena;
            bool ready = false;

            Scope94()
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
            ~Scope94()
            {
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
        };
        constexpr uint32_t kEie94 = 0x00010000u;
    } // namespace

    int runWT94QueueByteEvent()
    {
        const int before = counters().failures;
        Scope94 scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return counters().failures - before;
        auto &scheduler = scope.runtime.eeScheduler();
        struct Case
        {
            uint64_t value;
            uint32_t enable;
            uint32_t counter;
        };
        const Case cases[] = {
            {0u, 1u, 0u},          {0x7Fu, 1u, 5u},        {0x80u, 1u, 5u},       {0xFFu, 1u, 0u},
            {0x7Fu, 0u, 3u},       {0x100000001ull, 1u, 3u}, {0x8000000000000001ull, 1u, 3u}, {0x42u, 7u, 0x1FFu},
            {0x42u, 1u, 0x200u},   {0x43u, 1u, 0xFFFFFFFFu}, {0x10u, 0x80000000u, 0x3FEu}, {0xFFFFFFFFFFFFFFFFull, 1u, 0u},
        };
        for (const Case &c : cases)
        {
            const int sema = scheduler.createSemaphore(0, 4, 0u, 0u);
            GA2T_CHECK(sema > 0);
            if (sema <= 0)
                return counters().failures - before;
            std::memset(mem(kData_Buf_8300b0_t94), 0x5A, 0x400);
            const auto ringBefore = std::vector<uint8_t>(mem(kData_Buf_8300b0_t94), mem(kData_Buf_8300b0_t94) + 0x400);
            W32(kData_Word_2d2524_t94, c.enable);
            W32(kData_Word_8300a0_t94, static_cast<uint32_t>(sema));
            W32(kData_Word_8300ac_t94, c.counter);
            scope.ctx->cop0_status |= kEie94;
            const int64_t result = Common_QueueByteEventAndSignal_C05824(c.value);
            const bool accepted = c.value < 0x80u && c.enable != 0u;
            GA2T_CHECK(scheduler.semaphore(sema) != nullptr);
            if (scheduler.semaphore(sema) == nullptr)
                return counters().failures - before;
            if (accepted)
            {
                const uint32_t slot = c.counter & 0x1FFu;
                GA2T_CHECK(result == static_cast<int64_t>(c.value));
                GA2T_CHECK(R32(kData_Word_8300ac_t94) == slot + 1u);
                auto expected = ringBefore;
                expected[2 * slot] = 1;
                expected[2 * slot + 1] = static_cast<uint8_t>(c.value);
                GA2T_CHECK(std::vector<uint8_t>(mem(kData_Buf_8300b0_t94), mem(kData_Buf_8300b0_t94) + 0x400) == expected);
                GA2T_CHECK(scheduler.semaphore(sema)->count == 1);
            }
            else
            {
                GA2T_CHECK(result == -1);
                GA2T_CHECK(R32(kData_Word_8300ac_t94) == c.counter);
                GA2T_CHECK(std::vector<uint8_t>(mem(kData_Buf_8300b0_t94), mem(kData_Buf_8300b0_t94) + 0x400) == ringBefore);
                GA2T_CHECK(scheduler.semaphore(sema)->count == 0);
            }
            GA2T_CHECK(R32(kData_Word_8300a0_t94) == static_cast<uint32_t>(sema));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT94QueueByteEvent);
} // namespace tests
GA2_END_DISC_NS
