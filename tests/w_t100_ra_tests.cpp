// Art-free test of the wave t100 table constructor C00077 (compiled once per disc): the three vector buffers it takes from the default
// heap, the cleared record table, the task group vector resized to 0x40 and the float table. The expected state is built in the shape
// of the listing's calls (the heap allocator, the vector resize and the clearing callee run for real on an identical, freshly seeded
// heap); the layout of the object (vector words, 12 byte records from +0x30, the 256 floats of 1.0 from +0x1030) is checked word by
// word against the listing. The per-disc data addresses are the listings' lui / addiu pairs.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;

    namespace
    {
        constexpr uint32_t kBlock100 = 0x00a00000u, kBlockSize100 = 0x40000u, kStack100 = 0x01fc0000u;
        constexpr uint32_t kSelf100 = 0x00800000u, kSelfSize100 = 0x1600u;
        constexpr uint32_t L100(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Heap_C00077 == L100(0x2B, 0x6420) && kData_Words_RaNames_C00077 == L100(0x2B, 0x64B4) &&
                      kData_Str_File_C00077 == L100(0x2E, -0x7AE8));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Heap_C00077 == L100(0x2D, 0x2920) && kData_Words_RaNames_C00077 == L100(0x2D, 0x29B4) &&
                      kData_Str_File_C00077 == L100(0x2F, 0x4D28));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Heap_C00077 == L100(0x2B, 0x7F20) && kData_Words_RaNames_C00077 == L100(0x2B, 0x7FB4) &&
                      kData_Str_File_C00077 == L100(0x2E, -0x5F60));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Heap_C00077 == L100(0x2E, 0x9A0) && kData_Words_RaNames_C00077 == L100(0x2E, 0xA34) &&
                      kData_Str_File_C00077 == L100(0x30, 0x2FA8));
#else
        static_assert(kData_Heap_C00077 == L100(0x2D, 0x39A0) && kData_Words_RaNames_C00077 == L100(0x2D, 0x3A34) &&
                      kData_Str_File_C00077 == L100(0x2F, 0x5E28));
#endif

        struct Env100
        {
            R5900Context *old = ::ga2::g_env.ctx;
            R5900Context &ctx;
            RuntimeScope scope;
            static R5900Context &boot()
            {
                installArena();
                return installContext();
            }
            Env100() : ctx(boot()), scope(ctx) { reseed(); }
            ~Env100() { ::ga2::g_env.ctx = old; }
            void reseed()
            {
                installArena();
                seedHeap(kData_Heap_C00077, kBlock100, kBlockSize100);
                ctx = R5900Context{};
                ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                ctx.vu0_q = 1.0f;
                set(ctx, 29u, kStack100);
                set(ctx, 31u, 0x12345678u);
                ctx.pc = 0u;
                ::ga2::g_env.ctx = &ctx;
                // the name pointer words and the junk the constructor must overwrite
                put32(kData_Words_RaNames_C00077, 0x00D74A8u);
                put32(kData_Words_RaNames_C00077 + 4, 0x00D74B8u);
                put32(kData_Words_RaNames_C00077 + 8, 0x00D74C8u);
                for (uint32_t i = 0; i < kSelfSize100; i += 4)
                    put32(kSelf100 + i, 0xA5A5A5A5u);
            }
        };

        std::vector<uint8_t> image100()
        {
            std::vector<uint8_t> image(mem(kSelf100), mem(kSelf100) + kSelfSize100);
            const std::vector<uint8_t> heap(mem(kData_Heap_C00077 - 0x100u), mem(kData_Heap_C00077 - 0x100u) + 0x300u);
            const std::vector<uint8_t> pool(mem(kBlock100), mem(kBlock100) + kBlockSize100 + 0x40u);
            image.insert(image.end(), heap.begin(), heap.end());
            image.insert(image.end(), pool.begin(), pool.end());
            return image;
        }
    } // namespace

    int runWT100InitRaHandleTables()
    {
        const int before = counters().failures;
        Env100 env;
        const gptr<void> heap(kData_Heap_C00077);
        const gptr<const char> file(kData_Str_File_C00077);
        const uint32_t self = kSelf100;

        // the model: the listing's calls in its order on the same seeded heap
        uint32_t pointer[3] = {0, 0, 0};
        for (uint32_t i = 0; i < 3; ++i)
            pointer[i] = C00022(heap, 0x4000u, 0x10u, gptr<const char>(get32(kData_Words_RaNames_C00077 + 4 * i)), file, 0x7Bu).addr;
        const uint32_t vector[3] = {self + 4, self + 0x14, self + 0x24}; // the begin words of the three vectors
        for (uint32_t i = 0; i < 3; ++i)
        {
            put32(vector[i], pointer[i]);
            put32(vector[i] + 4, pointer[i]);
            put32(vector[i] + 8, pointer[i] + 0x4000u);
        }
        for (uint32_t i = 0; i < 256; ++i)
        {
            put32(self + 0x30 + 12 * i, 0);
            put32(self + 0x34 + 12 * i, 0);
            put32(self + 0x38 + 12 * i, 0);
        }
        put32(self + 0x1430, 0);
        put32(self + 0x1434, 0);
        put32(self + 0x1438, 0);
        Common_ClearWordsC4And8(gptr<void>(self + 0x143C));
        Game_ResizeTaskGroupVector_C00131(gptr<void>(self + 0x143C), 0x40u);
        for (uint32_t i = 0; i < 256; ++i)
        {
            put32(self + 0xC30 + 4 * i, 0);
            put32(self + 0x1030 + 4 * i, 0x3F800000u);
        }
        const std::vector<uint8_t> expected = image100();

        env.reseed();
        Common_InitRaHandleTables_C00077(gptr<void>(self));
        const std::vector<uint8_t> got = image100();
        GA2T_CHECK(got == expected);
        GA2T_CHECK(::t36test::get(env.ctx, 29u) == kStack100);

        // The constructor's 0x90 frame, resize temporary, release wrapper,
        // heap release and coalescer are nested on the same guest stack.
        constexpr uint32_t resize = kStack100 - 0x90u - 0x70u;
        constexpr uint32_t release = resize - 0x10u - 0x30u;
        constexpr uint32_t merge = release - 0x30u;
        GA2T_CHECK(get32(resize + 0x30u) == self + 0x143cu);
        GA2T_CHECK(get32(resize + 0x38u) == pointer[2]);
        GA2T_CHECK(get32(resize + 0x68u) == kAddr_Common_InitRaHandleTables_C00077 + 0x25cu);
        GA2T_CHECK(get32(resize - 0x10u) == kAddr_Game_ResizeTaskGroupVector_C00131 + 0x184u);
        GA2T_CHECK(get32(release) == resize + 0x24u && get32(release + 8u) == 0x40u);
        GA2T_CHECK(get32(release + 0x18u) == self + 0x143cu);
        GA2T_CHECK(get32(merge + 8u) == kData_Heap_C00077);
        GA2T_CHECK(get32(merge + 0x18u) == 0x86u);
        GA2T_CHECK(get32(merge + 0x20u) == kAddr_C00014 + 0x150u);

        // the layout the listing writes, from the allocation results
        for (uint32_t i = 0; i < 3; ++i)
        {
            GA2T_CHECK(pointer[i] >= kBlock100 && pointer[i] + 0x4000u <= kBlock100 + kBlockSize100 && (pointer[i] & 15u) == 0u);
            GA2T_CHECK(get32(vector[i]) == pointer[i] && get32(vector[i] + 4) == pointer[i] && get32(vector[i] + 8) == pointer[i] + 0x4000u);
            for (uint32_t j = i + 1; j < 3; ++j)
                GA2T_CHECK(pointer[i] + 0x4000u <= pointer[j] || pointer[j] + 0x4000u <= pointer[i]);
        }
        // the words the constructor never writes keep their junk: +0, +0x10 and +0x20 (the first words of the three vectors)
        GA2T_CHECK(get32(self) == 0xA5A5A5A5u && get32(self + 0x10) == 0xA5A5A5A5u && get32(self + 0x20) == 0xA5A5A5A5u);
        for (uint32_t i = 0; i < 256; ++i)
        {
            GA2T_CHECK(get32(self + 0x30 + 12 * i) == 0u && get32(self + 0x34 + 12 * i) == 0u && get32(self + 0x38 + 12 * i) == 0u);
            GA2T_CHECK(get32(self + 0xC30 + 4 * i) == 0u && get32(self + 0x1030 + 4 * i) == 0x3F800000u);
        }
        GA2T_CHECK(get32(self + 0x1430) == 0u && get32(self + 0x1434) == 0u && get32(self + 0x1438) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT100InitRaHandleTables);
} // namespace tests
GA2_END_DISC_NS
