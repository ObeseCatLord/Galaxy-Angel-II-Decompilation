// Art-free test of the wave t103 native C03973 (src/game/w_t103_summary.cpp). The model below is a second transcription of the
// listing (per disc callees, the halfword clamps by min / max, the percentage by 64 bit arithmetic); the callees run for real on the
// same memory image, which is judged whole (region, low page, the pointer words, the default heap).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/fpu.h"
#include "test_support.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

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
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        constexpr uint32_t kSelf = 0x00800000u, kTable = 0x00810000u, kSlots = 0x00811000u, kGens = 0x00812000u, kNodes = 0x00813000u,
                           kEvent = 0x00830000u, kGlobal = 0x00840000u, kRegion = 0x00800000u, kRegionSize = 0x00100000u;
        uint32_t node(uint32_t k) { return kNodes + 0x400u * k; }
        uint32_t handleOf(uint32_t index) { return ((0x10u + index) << 16) | index; }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kEventSize = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEventSize = 0x138u;
#else
        constexpr uint32_t kEventSize = 0xF8u;
#endif

        struct World
        {
            std::vector<uint8_t> region, low, words;
            std::vector<uint8_t> heap;
            bool operator==(const World &o) const { return region == o.region && low == o.low && words == o.words && heap == o.heap; }
        };
        World capture()
        {
            return {snap(kRegion, kRegionSize), snap(0, 0x1000), snap(0x2A0000u, 0x80000u), t57env::heapImage57()};
        }
        void buildWorld()
        {
            W32(kTable + 4, kSlots);
            W32(kTable + 8, kSlots + 16u);
            W32(kTable + 0x14, kGens);
            for (uint32_t k = 0; k < 4; ++k)
            {
                W32(kSlots + 4u * k, node(k));
                W32(kGens + 4u * k, 0x10u + k);
            }
            W32(kData_Word_2b64c0_t103, kTable);
            W32(kData_Ptr_2d4814_t103, kEvent);
            W32(kEvent + 0x14, handleOf(0));
            W32(kEvent + 0x18, handleOf(1));
            W32(kData_Ptr_2b68f0_t103, kGlobal);
        }
        uint16_t half(int64_t v) { return static_cast<uint16_t>(std::max<int64_t>(-0x8000, std::min<int64_t>(0x7FFF, v))); }

        // The model: the listing's order of calls on the same memory (the callees are the real natives).
        void model(uint32_t self)
        {
            uint32_t table = R32(kData_Word_2b64c0_t103);
            if (table == 0u)
            {
                const gptr<void> b = C00059(0x144Cu);
                Common_InitRaHandleTables_C00077(b);
                W32(kData_Word_2b64c0_t103, b.addr);
                table = b.addr;
            }
            auto event = [&]() {
                uint32_t e = R32(kData_Ptr_2d4814_t103);
                if (e == 0u)
                {
                    const gptr<void> b = C00059(kEventSize);
                    AdvMode_CEventMode_CEventMode(b);
                    W32(kData_Ptr_2d4814_t103, b.addr);
                    e = b.addr;
                }
                return e;
            };
            uint32_t ev = event();
            const uint32_t n0 = HandleTable_GetValue(gptr<void>(table), Game_GetTableWord14(gptr<void>(ev), 0u));
            ev = event();
            const uint32_t n1 = HandleTable_GetValue(gptr<void>(table), Game_GetTableWord14(gptr<void>(ev), 1u));
            W16(self, static_cast<uint16_t>(Game_GetWordA0(gptr<void>(n0))));
            const uint32_t fl = 0x00B00000u; // the two floats: a scratch pair outside the compared region (0x00B00000)
            Game_GetFloats70And74(gptr<void>(n0), gptr<float>(fl), gptr<float>(fl + 4));
            float f0, f1;
            std::memcpy(&f0, mem(fl), 4);
            std::memcpy(&f1, mem(fl + 4), 4);
            W16(self + 2, half(::ga2::cvtWS(f0)));
            W16(self + 4, half(::ga2::cvtWS(f1)));
            W16(self + 6, static_cast<uint16_t>(Game_GetWordA8(gptr<void>(n0))));
            const gptr<void> g(R32(kData_Ptr_2b68f0_t103));
            uint32_t word;
#if GA2_DISC_IS(ZETTAI)
            word = Common_GetWord7864Or7840(g);
#else
            word = Common_SelectTailWord(g);
#endif
#if GA2_DISC_IS(EIGOU_1)
            {
                const gptr<void> b0 = Game_AddressOfB0(gptr<void>(event()));
                float lim;
                std::memcpy(&lim, mem(b0.addr + 0x20), 4);
                if (0.0f < lim)
                {
                    const gptr<void> b1 = Game_AddressOfB0(gptr<void>(event()));
                    word = *mem(b1.addr + 0x24) == 0x11 ? 0xFFFFFFFFu : Common_SelectTailWord(g);
                }
                else
                    word = Common_SelectTailWord(g);
            }
#endif
            W16(self + 8, static_cast<uint16_t>(word));
            if (static_cast<int16_t>(static_cast<uint16_t>(word)) < 0)
                W8(self + 0xA, 0);
            else
            {
                const uint32_t pair = 0x00B00010u;
#if GA2_DISC_IS(ZETTAI)
                Common_GetEntryWordPair_C06706(g, gptr<uint32_t>(pair), gptr<uint32_t>(pair + 4));
                constexpr int64_t kScale = 100;
#else
                Common_GetTailWordPair(g, gptr<uint32_t>(pair), gptr<uint32_t>(pair + 4));
#if GA2_DISC_IS(MUGEN_2)
                constexpr int64_t kScale = 100;
#else
                constexpr int64_t kScale = 200;
#endif
#endif
                const int32_t v = static_cast<int32_t>(R32(pair));
                const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(static_cast<int64_t>(v) * kScale)); // 32 bit register
                W8(self + 0xA, static_cast<uint8_t>(product / 0x3FFF));
            }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            Game_FillThreeRecordSummaries(gptr<void>(n1), gptr<void>(self + 0x10));
#else
            Game_SummariseSlots(gptr<void>(n1), gptr<void>(self + 0x10));
#endif
            Game_FillFromWords90(gptr<void>(event()), gptr<void>(self));
        }
        void fillRandom(Rng &rng, uint32_t at, uint32_t bytes, uint32_t mode)
        {
            for (uint32_t o = 0; o < bytes; o += 4)
            {
                uint32_t w = rng.next();
                if (mode == 1 && (rng.below(3) == 0))
                    w = 0;
                if (mode == 2) // small signed values and the interesting specials
                {
                    static const uint32_t pick[] = {0u, 1u, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x80000000u, 2u, 0x76Cu, 0x3FFFu, 0x4000u, 0xFFFFC001u, 5u, 0x11u};
                    w = pick[rng.below(12)];
                }
                W32(at + o, w);
            }
        }
        float rndFloat(Rng &rng)
        {
            static const float pick[] = {0.0f, 1.5f, -1.5f, 100.25f, -100.25f, 40000.0f, -40000.0f, 32767.5f, -32768.5f, 3.0e9f, -3.0e9f, 0.99f, -0.99f};
            return pick[rng.below(13)];
        }
    } // namespace

    int runW103EventSummary()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        Rng rng(0xC03973u);
        for (unsigned round = 0; round < 400; ++round)
        {
            auto setup = [&](unsigned seed) {
                Rng r(seed);
                env.reseed();
                buildWorld();
                fillRandom(r, kGlobal, 0x8000, 1 + (seed & 1u) * 1u);
                fillRandom(r, node(0), 0x400, 2 + 0);
                fillRandom(r, node(1), 0x400, 1);
                // node 1 slots: null pointers (no objects to describe), node 0 floats from a list of interesting values
                for (uint32_t o = 0x50; o < 0x90; o += 4)
                    W32(node(1) + o, 0u);
                for (uint32_t o : {0x70u, 0x74u})
                {
                    const float f = rndFloat(r);
                    std::memcpy(mem(node(0) + o), &f, 4);
                }
                fillRandom(r, kEvent + 0x20, 0xE0, 2);
                W32(kEvent + 0x14, handleOf(0));
                W32(kEvent + 0x18, handleOf(1));
                // the eigou-1 object at AddressOfB0: float +0x20 and byte +0x24
                for (uint32_t o : {0xB0u + 0x20u})
                {
                    const float f = (r.below(3) == 0) ? -2.0f : 3.0f;
                    std::memcpy(mem(kEvent + o), &f, 4);
                }
                *mem(kEvent + 0xB0u + 0x24u) = (r.below(2) == 0) ? 0x11 : 0x10;
                std::memset(mem(kSelf), 0xCC, 0x40);
                // the tail words of the object the pointer variable names: make the "positive" and "negative" halfwords both common
                if (r.below(2) == 0)
                    for (uint32_t o = 0; o < 0x8000; o += 4)
                        if (r.below(4) == 0)
                            W32(kGlobal + o, r.below(2) ? 0x00001234u : 0x0000F234u);
            };
            const unsigned seed = 0x1000u + round;
            setup(seed);
            Game_FillEventModeSummary_C03973(gptr<void>(kSelf));
            const World native = capture();
            const auto vf = ::ga2::g_env.ctx->vu0_vf[0];
            (void)vf;
            setup(seed);
            model(kSelf);
            GA2T_CHECK(capture() == native);
        }
        // empty words: table and event mode object are made (C00059 / C00077 / C03716) and nothing resolves
        env.reseed();
        std::memset(mem(kSelf), 0xCC, 0x40);
        Game_FillEventModeSummary_C03973(gptr<void>(kSelf));
        const World native = capture();
        GA2T_CHECK(R32(kData_Word_2b64c0_t103) != 0u && R32(kData_Ptr_2d4814_t103) != 0u);
        env.reseed();
        std::memset(mem(kSelf), 0xCC, 0x40);
        model(kSelf);
        GA2T_CHECK(capture() == native);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW103EventSummary);
} // namespace tests
GA2_END_DISC_NS
