// Art-free tests of the N4 batch, group A (compiled once per disc). Every function is run on synthetic guest memory and
// compared with an independently written model (field-wise bit insertion, std::sqrt, plain vectors) or with
// hand-computed effects; the check against the original code is the lockstep harness.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/fpu.h"
#include "test_support.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2::gptr;
        using namespace ::ga2test;

        constexpr uint32_t kS0 = 0x00c00000u;   // scratch areas, clear of every disc's data objects
        constexpr uint32_t kS1 = 0x00c10000u;
        constexpr uint32_t kS2 = 0x00c20000u;
        constexpr uint32_t kS3 = 0x00c30000u;
        constexpr uint32_t kS4 = 0x00c40000u;

        uint8_t *hp(uint32_t a) { return ::ga2::hostAddress(a); }
        uint32_t r32(uint32_t a) { uint32_t v; std::memcpy(&v, hp(a), 4); return v; }
        void w32(uint32_t a, uint32_t v) { std::memcpy(hp(a), &v, 4); }
        uint64_t r64(uint32_t a) { uint64_t v; std::memcpy(&v, hp(a), 8); return v; }
        void w64(uint32_t a, uint64_t v) { std::memcpy(hp(a), &v, 8); }
        int16_t r16(uint32_t a) { int16_t v; std::memcpy(&v, hp(a), 2); return v; }
        void w16(uint32_t a, int16_t v) { std::memcpy(hp(a), &v, 2); }
        float rf(uint32_t a) { float v; std::memcpy(&v, hp(a), 4); return v; }
        void wf(uint32_t a, float v) { std::memcpy(hp(a), &v, 4); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        void fillRandom(uint32_t a, uint32_t n, Rng &rng)
        {
            for (uint32_t i = 0; i < n; ++i)
                hp(a)[i] = static_cast<uint8_t>(rng.next());
        }
        float randFloat(Rng &rng, float lo, float hi)
        {
            return lo + (hi - lo) * static_cast<float>(rng.next() & 0xffffffu) / 16777216.0f;
        }
        uint64_t rand64(Rng &rng) { return (static_cast<uint64_t>(rng.next()) << 32) | rng.next(); }

        // ---------------------------------------------------------------------------------- accessors

        void testAccessors()
        {
            Rng rng(11);
            // the state block of the first batch is the one Axl_TestStateBit0 reads
            GA2T_CHECK(kData_AxlBss - 0x2dd0u == kData_StateBlock_7f8d20);

            w32(kData_Word_2cdc5c, 0x80123456u);
            w32(kData_Word_2cdc18, 0x7edcba98u);
            GA2T_CHECK(Axl_GetGlobalWord_2cdc5c() == 0x80123456u);
            GA2T_CHECK(Axl_GetGlobalWord_2cdc18() == 0x7edcba98u);

            fillRandom(kS0, 0x100, rng);
            GA2T_CHECK(Axl_GetWord_38(gptr<void>(kS0)) == r32(kS0 + 0x38));
            GA2T_CHECK(Axl_GetWord_2C(gptr<void>(kS0)) == r32(kS0 + 0x2c));
            GA2T_CHECK(Axl_AddrOf_10(gptr<void>(kS0)).addr == kS0 + 0x10);

            // two pointers deep: the low two bits
            for (uint32_t v = 0; v < 8; ++v)
            {
                w32(kS1, kS2);
                w32(kS2, 0xfffffff8u | v);
                GA2T_CHECK(Axl_GetLow2BitsOfIndirectWord(gptr<void>(kS1)) == (v & 3u));
            }

            // accessor of the state block member
            const uint32_t b = kData_StateBlock_7f8d20;
            w32(b + 0x94, 0x80000000u);
            GA2T_CHECK(Axl_GetStateMember98OrNull().addr == 0u);
            w32(b + 0x94, 0xffffffffu);
            GA2T_CHECK(Axl_GetStateMember98OrNull().addr == 0u);
            w32(b + 0x94, 0u);
            GA2T_CHECK(Axl_GetStateMember98OrNull().addr == b + 0x98);
            w32(b + 0x94, 0x7fffffffu);
            GA2T_CHECK(Axl_GetStateMember98OrNull().addr == b + 0x98);

            // the selected entry word
            w32(b + 0x34, 0xffffffffu);
            GA2T_CHECK(Axl_GetSelectedEntryWord18() == 0u);
            for (uint32_t sel = 0; sel < 6; ++sel)
            {
                w32(b + 0x34, sel);
                w32(b + sel * 16 + 0x18, 0xa0000000u + sel);
                GA2T_CHECK(Axl_GetSelectedEntryWord18() == 0xa0000000u + sel);
            }
        }

        // The span from the state block as the model sees it: the word +0x6c when set (minus +0x60), else +0x64 - +0x60.
        int32_t modelSpan(uint32_t b)
        {
            const int32_t w6c = static_cast<int32_t>(r32(b + 0x6c));
            const int32_t w60 = static_cast<int32_t>(r32(b + 0x60));
            const int32_t w64 = static_cast<int32_t>(r32(b + 0x64));
            return w6c != 0 ? w6c - w60 : w64 - w60;
        }

        void testSelectedSpan()
        {
            Rng rng(12);
            const uint32_t b = kData_StateBlock_7f8d20;
            for (int iter = 0; iter < 400; ++iter)
            {
                fillRandom(b, 0x100, rng);
                const uint32_t pick = rng.below(8);
                if (pick == 0)
                    w32(b + 0x6c, 0);
                // bit 0 of the state word, the signed selection index
                w32(b, (rng.next() & ~1u) | (rng.below(2)));
                const uint32_t sel = rng.below(4);
                w32(b + 0x30, sel == 3 ? 0xffffffffu : sel);
                const bool bit0 = (r32(b) & 1u) != 0;
                int32_t wantSpan;
                int32_t wantWord;
                if (bit0)
                {
                    wantSpan = modelSpan(b);
                    wantWord = 0;
                }
                else if (static_cast<int32_t>(r32(b + 0x30)) < 0)
                {
                    wantSpan = 0;
                    wantWord = static_cast<int32_t>(r32(b + 0x14));
                }
                else
                {
                    wantSpan = modelSpan(b);
                    wantWord = static_cast<int32_t>(r32(b + r32(b + 0x30) * 16 + 0x14));
                }
                w32(kS0, 0x11111111u);
                w32(kS0 + 4, 0x22222222u);
                const int32_t ret = Axl_GetSelectedSpanAndWord(gptr<int32_t>(kS0), gptr<int32_t>(kS0 + 4));
                GA2T_CHECK(ret == wantSpan);
                GA2T_CHECK(static_cast<int32_t>(r32(kS0)) == wantSpan);
                GA2T_CHECK(static_cast<int32_t>(r32(kS0 + 4)) == wantWord);
            }
            // null out pointers are skipped
            w32(b, 1u);
            w32(b + 0x6c, 0u);
            w32(b + 0x60, 100u);
            w32(b + 0x64, 350u);
            w32(kS0, 0x11111111u);
            GA2T_CHECK(Axl_GetSelectedSpanAndWord(gptr<int32_t>(0u), gptr<int32_t>(kS0)) == 250);
            GA2T_CHECK(r32(kS0) == 0u);
            w32(kS0, 0x11111111u);
            GA2T_CHECK(Axl_GetSelectedSpanAndWord(gptr<int32_t>(kS0), gptr<int32_t>(0u)) == 250);
            GA2T_CHECK(r32(kS0) == 250u);
        }

        void testSlotWordsAndFloats()
        {
            Rng rng(13);
            const uint32_t b = kData_SlotWords_7f8df0;
            for (int iter = 0; iter < 200; ++iter)
            {
                fillRandom(b, 0x100, rng);
                std::vector<uint8_t> before(hp(b), hp(b) + 0x100);
                const uint64_t a = r64(b + 0x20);
                const uint64_t c = r64(b + 0x70);
                const uint32_t v = rng.next();
                Axl_SetLow9BitsOfSlotWords(v);
                GA2T_CHECK(r64(b + 0x20) == ((a >> 9 << 9) | (v & 0x1ffu)));
                GA2T_CHECK(r64(b + 0x70) == ((c >> 9 << 9) | (v & 0x1ffu)));
                bool same = true;
                for (uint32_t i = 0; i < 0x100; ++i)
                    if ((i < 0x20 || (i >= 0x28 && i < 0x70) || i >= 0x78) && hp(b)[i] != before[i])
                        same = false;
                GA2T_CHECK(same);
            }

            const uint32_t f = kData_FloatBlock_2cf690;
            std::memset(hp(f), 0xcc, 0x80);
            Axl_SetFloatBlock_2cf690(1.5f, 2.5f, 3.5f, 4.5f, 5.5f, 6.5f, 7.5f, 8.5f, 9.5f);
            GA2T_CHECK(rf(f + 0x18) == 1.5f && rf(f + 0x1c) == 2.5f && rf(f + 0x30) == 3.5f && rf(f + 0x34) == 4.5f);
            GA2T_CHECK(rf(f + 0x40) == 5.5f && rf(f + 0x44) == 6.5f && rf(f + 0x50) == 7.5f && rf(f + 0x54) == 8.5f);
            GA2T_CHECK(rf(f + 0x24) == 9.5f);
            bool untouched = true;
            for (uint32_t i = 0; i < 0x80; ++i)
            {
                const bool written = (i >= 0x18 && i < 0x20) || (i >= 0x30 && i < 0x38) || (i >= 0x40 && i < 0x48) ||
                                     (i >= 0x50 && i < 0x58) || (i >= 0x24 && i < 0x28);
                if (!written && hp(f)[i] != 0xcc)
                    untouched = false;
            }
            GA2T_CHECK(untouched);
        }

        void testAccumulator()
        {
            const uint32_t cnt = kData_AccumCounter_2cf958;
            const uint32_t tab = kData_AccumTable_2cf940;
            // advancing: 0 -> 1 -> 0 ..., the entered slot is cleared, the other slot kept
            w32(cnt, 0u);
            for (uint32_t i = 0; i < 3; ++i)
            {
                w32(tab + 0, 1u); w32(tab + 4, 2u); w32(tab + 8, 3u);
                w32(tab + 12, 0x11u); w32(tab + 16, 0x22u); w32(tab + 20, 0x33u);
                Axl_AdvanceAccumSlot();
                const uint32_t now = r32(cnt);
                GA2T_CHECK(now == ((i + 1) & 1u));
                const uint32_t other = now ? 0u : 12u;
                const uint32_t mine = now ? 12u : 0u;
                GA2T_CHECK(r32(tab + mine) == 0u && r32(tab + mine + 4) == 0u && r32(tab + mine + 8) == 0u);
                GA2T_CHECK(r32(tab + other) == (now ? 1u : 0x11u));
                w32(cnt, now);
            }
            // a counter of 1 wraps to 0; a counter of -1 gives (-1 + 1) % 2 = 0
            w32(cnt, 1u);
            Axl_AdvanceAccumSlot();
            GA2T_CHECK(r32(cnt) == 0u);
            w32(cnt, 0xffffffffu);
            Axl_AdvanceAccumSlot();
            GA2T_CHECK(r32(cnt) == 0u);
            // a counter of -2: (-1) remainder 2 = -1, the slot is at -12 (below the table): written there
            w32(cnt, 0xfffffffeu);
            w32(tab - 12, 0x5555u);
            Axl_AdvanceAccumSlot();
            GA2T_CHECK(r32(cnt) == 0xffffffffu && r32(tab - 12) == 0u);

            // adding to the current slot
            w32(cnt, 1u);
            w32(tab + 12 + 4, 100u);
            w32(tab + 12 + 8, 0xfffffff0u);
            Axl_AddToAccumSlot(5, 0x20);
            GA2T_CHECK(r32(tab + 16) == 105u && r32(tab + 20) == 0x10u && r32(tab + 12) == 0u);
            w32(cnt, 0u);
            w32(tab + 4, 0x7fffffffu);
            w32(tab + 8, 3u);
            Axl_AddToAccumSlot(1, -1);
            GA2T_CHECK(r32(tab + 4) == 0x80000000u && r32(tab + 8) == 2u);
        }

        void testSlotValue()
        {
            Rng rng(14);
            for (int iter = 0; iter < 200; ++iter)
            {
                for (uint32_t i = 0; i < 8; ++i)
                {
                    w32(kData_SlotFlags_7fea00 + i * 4, rng.below(3) == 0 ? 0u : rng.next());
                    w32(kData_SlotValues_2cf9d0 + i * 4, rng.next());
                }
                for (uint32_t a = 0; a < 4; ++a)
                    for (uint32_t b = 0; b < 6; ++b)
                    {
                        uint32_t want = 0;
                        if (a < 2 && b < 4)
                        {
                            const uint32_t i = a * 4 + b;
                            want = (r32(kData_SlotFlags_7fea00 + i * 4) != 0u &&
                                    static_cast<int32_t>(r32(kData_SlotValues_2cf9d0 + i * 4)) > 0) ? 1u : 0u;
                        }
                        GA2T_CHECK(Axl_TestSlotValuePositive(a, b) == want);
                    }
                GA2T_CHECK(Axl_TestSlotValuePositive(0xffffffffu, 0) == 0u);
                GA2T_CHECK(Axl_TestSlotValuePositive(0, 0x80000000u) == 0u);
            }
        }

        // ---------------------------------------------------------------------------------- input codes

        uint32_t modelInputIndex(uint32_t code)
        {
            if (code & 0x200u)
                return 5;
            if (code & 0x1000u)
                return (code & 1u) ? 0xd : 0xc;
            switch (code)
            {
            case 1: return 2;
            case 2: return 1;
            case 4: return 3;
            case 6: return 3;
            case 0x101: return 0xb;
            case 0x102: return 0xa;
            case 0x106: return 0xa;
            case 0x401: case 0x402: return 6;
            case 0x406: return 8;
            case 0x801: case 0x802: return 7;
            case 0x806: return 9;
            case 0x901: return 0xb;
            case 0x902: case 0x906: return 0xa;
            default: return 0;
            }
        }

        void testInput()
        {
            // every code below 0x4000 and the bit combinations above
            for (uint32_t code = 0; code < 0x4000u; ++code)
                GA2T_CHECK(Axl_MapInputCodeToIndex(code) == modelInputIndex(code));
            Rng rng(15);
            for (int i = 0; i < 20000; ++i)
            {
                const uint32_t code = rng.next();
                GA2T_CHECK(Axl_MapInputCodeToIndex(code) == modelInputIndex(code));
            }
            GA2T_CHECK(Axl_MapInputCodeToIndex(0xffffffffu) == 5u);
            const uint32_t b = kData_InputCode_2cf7c0;
            w32(b, 0xabababu);
            GA2T_CHECK(Axl_SetInputCodeAndIndex(0x906u) == 0);
            GA2T_CHECK(r32(b + 4) == 0x906u && r32(b + 8) == 0xau && r32(b) == 0xabababu);
            GA2T_CHECK(Axl_SetInputCodeAndIndex(0x1001u) == 0);
            GA2T_CHECK(r32(b + 4) == 0x1001u && r32(b + 8) == 0xdu);
        }

        // ---------------------------------------------------------------------------------- packers

        // Field-wise models of the tags (inputs in range).
        uint64_t mDma(uint32_t spr, uint32_t addr, uint32_t irq, uint32_t id, uint32_t pce, uint32_t qwc)
        {
            uint64_t v = 0;
            v |= static_cast<uint64_t>(qwc & 0xffffu);
            v |= static_cast<uint64_t>(pce & 3u) << 26;
            v |= static_cast<uint64_t>(id & 7u) << 28;
            v |= static_cast<uint64_t>(irq & 1u) << 31;
            v |= static_cast<uint64_t>(addr & 0x7ffffff0u) << 32;
            v |= static_cast<uint64_t>(spr & 1u) << 63;
            return v;
        }
        void mGif(uint32_t out[4], uint64_t regs, uint32_t nreg, uint32_t flg, uint32_t prim, uint32_t pre, uint32_t eop, uint32_t nloop)
        {
            uint64_t lo = 0;
            lo |= nloop & 0x7fffu;
            lo |= static_cast<uint64_t>(eop & 1u) << 15;
            lo |= static_cast<uint64_t>(pre & 1u) << 46;
            lo |= static_cast<uint64_t>(prim & 0x7ffu) << 47;
            lo |= static_cast<uint64_t>(flg & 3u) << 58;
            lo |= static_cast<uint64_t>(nreg & 15u) << 60;
            out[0] = static_cast<uint32_t>(lo);
            out[1] = static_cast<uint32_t>(lo >> 32);
            out[2] = static_cast<uint32_t>(regs);
            out[3] = static_cast<uint32_t>(regs >> 32);
        }
        void mAd(uint32_t out[4], uint32_t reg, uint64_t data)
        {
            out[0] = static_cast<uint32_t>(data);
            out[1] = static_cast<uint32_t>(data >> 32);
            out[2] = reg;
            out[3] = 0;
        }

        void testPackers()
        {
            Rng rng(16);
            for (int iter = 0; iter < 2000; ++iter)
            {
                const uint32_t spr = rng.below(2), irq = rng.below(2), id = rng.below(8), pce = rng.below(4), qwc = rng.below(0x10000);
                const uint32_t addr = (rng.next() & 0x7ffffff0u) | (iter % 3 == 0 ? rng.below(16) : 0u);
                w64(kS0, 0x1111111111111111ull);
                w64(kS0 + 8, 0x2222222222222222ull);
                Dma_PackTag(gptr<uint64_t>(kS0), spr, addr, irq, id, pce, qwc);
                GA2T_CHECK(r64(kS0) == mDma(spr, addr, irq, id, pce, qwc));
                GA2T_CHECK(r64(kS0 + 8) == 0x2222222222222222ull);

                // the simple form: address word, id at bit 28 of the low word, count below
                const uint32_t id2 = rng.below(8);
                const uint32_t qwc2 = rng.below(0x10000000);
                w64(kS0, 0);
                Dma_PackTagAddrIdQwc(gptr<uint64_t>(kS0), addr, id2, qwc2);
                GA2T_CHECK(r64(kS0) == ((static_cast<uint64_t>(addr) << 32) | (static_cast<uint64_t>(id2) << 28) | qwc2));

                const uint32_t nreg = rng.below(16), flg = rng.below(4), prim = rng.below(0x800), pre = rng.below(2), eop = rng.below(2), nloop = rng.below(0x8000);
                const uint64_t regs = rand64(rng);
                uint32_t want[4];
                mGif(want, regs, nreg, flg, prim, pre, eop, nloop);
                std::memset(hp(kS1), 0x77, 32);
                Gif_PackTag(gptr<uint32_t>(kS1), regs, nreg, flg, prim, pre, eop, nloop);
                GA2T_CHECK(r32(kS1) == want[0] && r32(kS1 + 4) == want[1] && r32(kS1 + 8) == want[2] && r32(kS1 + 12) == want[3]);
                GA2T_CHECK(r32(kS1 + 16) == 0x77777777u);

                const uint32_t reg = rng.below(0x80);
                const uint64_t data = rand64(rng);
                mAd(want, reg, data);
                Gif_PackAdQuad(gptr<uint32_t>(kS2), reg, data);
                GA2T_CHECK(r32(kS2) == want[0] && r32(kS2 + 4) == want[1] && r32(kS2 + 8) == want[2] && r32(kS2 + 12) == want[3]);
            }
        }

        // ---------------------------------------------------------------------------------- GS context

        uint64_t ins(uint64_t old, int lsb, int width, uint64_t val)
        {
            const uint64_t mask = ((1ull << width) - 1) << lsb;
            return (old & ~mask) | ((val << lsb) & mask);
        }

        void testGsContext()
        {
            Rng rng(17);
            const float xs[] = {0.0f, 0.5f, 1000.25f, -50.75f, 3000.0f, 2048.0f, 2047.9f, 4095.0f, 1.0e9f};
            for (int iter = 0; iter < 300; ++iter)
            {
                const uint32_t ctx = iter % 3 == 2 ? 2u + rng.below(5) : rng.below(2);
                const uint32_t fbp = rng.next() & (iter % 2 ? 0x1ffu : 0xffffffu);
                const uint32_t width = 1 + rng.below(1100);
                const uint32_t height = 1 + rng.below(600);
                uint32_t fbPsm = rng.below(0x40);
                if (iter % 5 == 0) fbPsm = 2;
                if (iter % 5 == 1) fbPsm = 0xa;
                const uint32_t zbp = rng.next() & 0xffffu;
                const uint32_t zPsm = rng.below(0x10) + (iter % 4 == 0 ? 0x30u : 0u);
                const float xo = xs[rng.below(9)];
                const float yo = xs[rng.below(9)];
                const uint32_t t = kS0;
                fillRandom(t, 0x100, rng);
                std::vector<uint8_t> before(hp(t), hp(t) + 0x100);
                Axl_SetupGsContextRegisters(gptr<void>(t), ctx, fbp, width, height, fbPsm, zbp, zPsm, xo, yo);
                if (ctx >= 2)
                {
                    GA2T_CHECK(std::memcmp(hp(t), before.data(), 0x100) == 0);
                    continue;
                }
                uint64_t old[0x20];
                std::memcpy(old, before.data(), 0x100);
                const uint32_t e = t + ctx * 0x50;
                // FRAME_n
                uint64_t frame = ins(ins(ins(old[ctx * 10], 0, 9, fbp), 16, 6, (width + 63) / 64), 24, 6, fbPsm);
                frame &= 0xffffffffull;
                GA2T_CHECK(r64(e) == frame && r64(e + 8) == 0x4cu + ctx);
                // ZBUF_n
                uint64_t zbuf = ins(ins(old[ctx * 10 + 2], 0, 9, zbp), 24, 4, zPsm);
                zbuf &= ~(1ull << 32);
                GA2T_CHECK(r64(e + 0x10) == zbuf && r64(e + 0x18) == 0x4eu + ctx);
                // XYOFFSET_n
                const float hi = ::ga2::floatFromBits(0x457fff00u);
                auto clampf = [&](float v) { return v < 0.0f ? 0.0f : (v < hi ? v : hi); };
                const int32_t x = ::ga2::cvtWS(clampf(2048.0f - xo) * 16.0f);
                const int32_t y = ::ga2::cvtWS(clampf(2048.0f - yo) * 16.0f);
                GA2T_CHECK(r64(e + 0x20) == (static_cast<uint64_t>(static_cast<uint32_t>(x)) | (static_cast<uint64_t>(static_cast<uint32_t>(y)) << 32)));
                GA2T_CHECK(r64(e + 0x28) == 0x18u + ctx);
                // SCISSOR_n
                GA2T_CHECK(r64(e + 0x30) == (static_cast<uint64_t>(width - 1) << 16 | static_cast<uint64_t>(height - 1) << 48));
                GA2T_CHECK(r64(e + 0x38) == 0x40u + ctx);
                // TEST_n: bits 0-15 clear, ZTE on, ZTST 2, the rest as before
                GA2T_CHECK(r64(e + 0x40) == ((old[ctx * 10 + 8] & ~0x7ffffull) | 0x50000ull));
                GA2T_CHECK(r64(e + 0x48) == 0x47u + ctx);
                // shared entries
                const uint64_t dthe = (fbPsm == 2 || fbPsm == 0xa) ? (old[0x14] | 1ull) : (old[0x14] & ~1ull);
                GA2T_CHECK(r64(t + 0xa0) == dthe && r64(t + 0xa8) == 0x45u);
                GA2T_CHECK(r64(t + 0xb0) == 0x6071243571603524ull && r64(t + 0xb8) == 0x44u);
                // the bytes of the other context stay
                const uint32_t o = (1 - ctx) * 0x50;
                GA2T_CHECK(std::memcmp(hp(t + o), before.data() + o, 0x50) == 0);
            }
        }

        // ---------------------------------------------------------------------------------- VIF batches

        uint32_t modelU32(float f)
        {
            if (f >= 2147483648.0f)
                return static_cast<uint32_t>(static_cast<uint64_t>(f));
            return static_cast<uint32_t>(static_cast<int32_t>(f));
        }

        void testVifBatches()
        {
            Rng rng(18);
            const uint32_t counts[] = {1, 2, 62, 63, 64, 126, 127, 130};
            for (uint32_t count : counts)
                for (uint32_t flagIn = 0; flagIn < 2; ++flagIn)
                {
                    const uint32_t src = kS0;       // +4 header word, +8 records, +0xc count
                    const uint32_t recs = kS1;
                    const uint32_t cursorVar = kS2;
                    const uint32_t buf = kS3;
                    fillRandom(recs, count * 0x70, rng);
                    for (uint32_t i = 0; i < count; ++i)
                    {
                        const uint32_t r = recs + i * 0x70;
                        wf(r + 0x10, randFloat(rng, -50.0f, 1000000.0f));
                        wf(r + 0x14, randFloat(rng, -50.0f, 1000000.0f));
                        wf(r + 0x18, randFloat(rng, -50.0f, 1000000.0f));
                        wf(r + 0x1c, randFloat(rng, -50.0f, 1000000.0f));
                        wf(r + 0x20, randFloat(rng, -300.0f, 3.0e9f));
                        wf(r + 0x24, randFloat(rng, -300.0f, 3.0e9f));
                        wf(r + 0x28, randFloat(rng, -300.0f, 3.0e9f));
                        wf(r + 0x2c, randFloat(rng, -300.0f, 3.0e9f));
                    }
                    std::memset(hp(buf), 0, 0x8000);
                    w32(src + 4, rng.next());
                    w32(src + 8, recs);
                    w32(src + 0xc, count);
                    w32(cursorVar, buf);

                    // the model
                    std::vector<uint32_t> out;
                    uint32_t flag = flagIn;
                    for (uint32_t start = 0, batch = 0; start < count; start += 63, ++batch)
                    {
                        const uint32_t n = std::min<uint32_t>(63, count - start);
                        out.push_back(0x01000404u);
                        out.push_back(0x6c018000u);
                        out.push_back(r32(src + 4));
                        out.push_back((batch & 1u) << 5);
                        out.push_back(batch);
                        out.push_back(n);
                        out.push_back(0x01000104u);
                        out.push_back(0x6c008001u | (n << 16));
                        for (uint32_t k = 0; k < n; ++k)
                            for (uint32_t w = 0; w < 4; ++w)
                                out.push_back(r32(recs + (start + k) * 0x70 + w * 4));
                        out.push_back(0x6d008002u | (n << 16));
                        for (uint32_t k = 0; k < n; ++k)
                        {
                            const uint32_t r = recs + (start + k) * 0x70;
                            out.push_back((modelU32(rf(r + 0x14) * 4096.0f) << 16) | (modelU32(rf(r + 0x10) * 4096.0f) & 0xffffu));
                            out.push_back((modelU32(rf(r + 0x1c) * 4096.0f) << 16) | (modelU32(rf(r + 0x18) * 4096.0f) & 0xffffu));
                        }
                        out.push_back(0x64008003u | (n << 16));
                        for (uint32_t k = 0; k < n; ++k)
                        {
                            const uint32_t r = recs + (start + k) * 0x70;
                            out.push_back(r32(r + 0x30));
                            out.push_back(r32(r + 0x34));
                        }
                        out.push_back(0x6e00c004u | (n << 16));
                        for (uint32_t k = 0; k < n; ++k)
                        {
                            const uint32_t r = recs + (start + k) * 0x70;
                            out.push_back((modelU32(rf(r + 0x2c)) << 24) | ((modelU32(rf(r + 0x28)) & 0xffu) << 16) |
                                          ((modelU32(rf(r + 0x24)) & 0xffu) << 8) | (modelU32(rf(r + 0x20)) & 0xffu));
                        }
                        out.push_back(0x01000404u);
                        out.push_back(flag ? 0x17000000u : 0x14000000u);
                        flag = 1;
                    }

                    Axl_BuildVifBatchPacket(gptr<uint32_t>(cursorVar), gptr<void>(src), flagIn);
                    GA2T_CHECK(r32(cursorVar) == buf + out.size() * 4);
                    bool same = true;
                    for (size_t i = 0; i < out.size(); ++i)
                        if (r32(buf + static_cast<uint32_t>(i) * 4) != out[i])
                            same = false;
                    GA2T_CHECK(same);
                    GA2T_CHECK(r32(buf + static_cast<uint32_t>(out.size()) * 4) == 0u);
                }
            // an empty source writes nothing
            w32(kS0 + 0xc, 0u);
            w32(kS2, kS3);
            std::memset(hp(kS3), 0, 64);
            Axl_BuildVifBatchPacket(gptr<uint32_t>(kS2), gptr<void>(kS0), 0u);
            GA2T_CHECK(r32(kS2) == kS3 && r32(kS3) == 0u);
        }

        // ---------------------------------------------------------------------------------- image upload

        void testImageUpload()
        {
            // The packets go to the uncached view (0x20000000 | address): the test arena must reach it, so a larger one
            // (virtual, zero filled, committed on use) is installed for this test only.
            uint8_t *old = ::ga2::g_arena;
            uint8_t *big = static_cast<uint8_t *>(std::calloc(0x22000000u, 1));
            if (!big)
                return;
            ::ga2::g_arena = big;
            Rng rng(19);
            struct Case { int32_t left, right, top, bottom; int32_t rows16, cols16; };
            const Case cases[] = {
                {16, 80, 32, 96, 96, 128},      // clip inside the grid
                {0, 0x100, 0, 0x100, 64, 64},   // clip covers everything
                {48, 16, 0, 0x100, 64, 64},     // empty clip (right < left)
                {16, 48, 16, 48, 0, 64},        // no rows
                {16, 48, 16, 48, 64, 0},        // no columns
                {0, 64, 0, 48, 48, 80},         // clip edge at the last tile
            };
            for (const Case &c : cases)
                for (int variant = 0; variant < 3; ++variant)
                {
                    const uint32_t st = kData_BlitState_2cfa28;
                    std::memset(::ga2::hostAddress(0x20c40000u), 0, 0x4000);
                    w32(st + 0x1d0, static_cast<uint32_t>(c.left));
                    w32(st + 0x1cc, static_cast<uint32_t>(c.right));
                    w32(st + 0x1d8, static_cast<uint32_t>(c.top));
                    w32(st + 0x1d4, static_cast<uint32_t>(c.bottom));
                    const uint32_t dbp = rng.below(0x3fff);
                    const uint32_t srcAddr = 0x00100000u + rng.below(0x10000) * 16;
                    const int32_t stride = 0x400 + static_cast<int32_t>(rng.below(8)) * 0x40;
                    const int32_t x0 = static_cast<int32_t>(rng.below(300));
                    const int32_t y0 = static_cast<int32_t>(rng.below(300)) - variant * 64;
                    const uint32_t dst = 0x00c40000u + (variant == 1 ? 0x10000000u : 0u);   // other bits are masked off

                    // the model: the expected quadwords in order
                    std::vector<uint32_t> q;
                    auto pushDma = [&](uint32_t spr, uint32_t addr, uint32_t irq, uint32_t id, uint32_t pce, uint32_t qwc) {
                        const uint64_t v = mDma(spr, addr, irq, id, pce, qwc);
                        q.push_back(static_cast<uint32_t>(v)); q.push_back(static_cast<uint32_t>(v >> 32)); q.push_back(0); q.push_back(0);
                    };
                    auto pushGif = [&](uint64_t regs, uint32_t nreg, uint32_t flg, uint32_t eop, uint32_t nloop) {
                        uint32_t w[4];
                        mGif(w, regs, nreg, flg, 0, 0, eop, nloop);
                        q.insert(q.end(), w, w + 4);
                    };
                    auto pushAd = [&](uint32_t reg, uint64_t data) {
                        uint32_t w[4];
                        mAd(w, reg, data);
                        q.insert(q.end(), w, w + 4);
                    };
                    const int32_t rows = c.rows16 / 16;
                    const int32_t cols = c.cols16 / 16;
                    const uint32_t widthUnits = (static_cast<uint32_t>(c.right - c.left) + 0x3f) >> 6;
                    pushDma(0, 0, 0, 1, 0, 3);
                    pushGif(0xe, 1, 0, 0, 2);
                    pushAd(0x50, (static_cast<uint64_t>(widthUnits) << 48) | (static_cast<uint64_t>(dbp) << 32));
                    pushAd(0x52, 0x0000001000000010ull);
                    const uint32_t L = static_cast<uint32_t>(c.left) >> 4, R = static_cast<uint32_t>(c.right) >> 4;
                    const uint32_t T = static_cast<uint32_t>(c.top) >> 4, B = static_cast<uint32_t>(c.bottom) >> 4;
                    if (rows > 0)
                    {
                        for (int32_t i = 0; i < rows; ++i)
                            for (int32_t j = 0; j < cols; ++j)
                            {
                                const uint32_t ui = static_cast<uint32_t>(i), uj = static_cast<uint32_t>(j);
                                if (ui < L || R < ui || uj < T || B < uj)
                                    continue;
                                uint32_t eop = 1;
                                if (!(j == cols - 1 && i == rows - 1) && j == static_cast<int32_t>(B) - 1 && ui == R)
                                    eop = 0;
                                const uint32_t px = static_cast<uint32_t>(x0 - c.left + 16 * i);
                                const uint32_t py = static_cast<uint32_t>(y0 - c.top + 16 * j);
                                const uint32_t src = srcAddr + static_cast<uint32_t>(stride) * static_cast<uint32_t>(i * cols + j);
                                pushDma(0, 0, 0, 1, 0, 4);
                                pushGif(0xe, 1, 0, 0, 2);
                                pushAd(0x51, (static_cast<uint64_t>(py) << 48) | (static_cast<uint64_t>(px) << 32));
                                pushAd(0x53, 0);
                                pushGif(0, 0, 2, eop, 0x40);
                                pushDma(0, src & 0x0fffffffu, 0, 3, 0, 0x40);
                            }
                    }
                    pushDma(0, 0, 0, 7, 0, 0);

                    Gs_EmitImageUploadPackets(dst, dbp, srcAddr, stride, x0, y0, c.rows16, c.cols16);
                    bool same = true;
                    for (size_t i = 0; i < q.size() && same; ++i)
                        if (r32(0x20c40000u + static_cast<uint32_t>(i) * 4) != q[i])
                        {
                            same = false;
                            std::fprintf(stderr, "image upload: word %zu of %zu is %08x, wanted %08x\n", i, q.size(), r32(0x20c40000u + static_cast<uint32_t>(i) * 4), q[i]);
                        }
                    GA2T_CHECK(same);
                    GA2T_CHECK(r32(0x20c40000u + static_cast<uint32_t>(q.size()) * 4) == 0u);
                    GA2T_CHECK(r32(0x20c40000u + static_cast<uint32_t>(q.size()) * 4 + 4) == 0u);
                }
            ::ga2::g_arena = old;
            std::free(big);
        }

        // ---------------------------------------------------------------------------------- block table

        struct Ent { uint32_t flags; int16_t s8; int16_t sA; uint32_t w; };
        constexpr uint32_t kTab = kData_BlockTable_7f96e8;
        constexpr int kEntries = 64;   // compared
        constexpr int kFill = 48;      // filled with random values (the rest stays zero: blocks may reach past the filled part)

        void loadTable(std::vector<Ent> &e)
        {
            e.resize(kEntries);
            for (int i = 0; i < kEntries; ++i)
            {
                e[i].flags = r32(kTab + i * 16 + 4);
                e[i].s8 = r16(kTab + i * 16 + 8);
                e[i].sA = r16(kTab + i * 16 + 10);
                e[i].w = r32(kTab + i * 16 + 12);
            }
        }
        bool tableMatches(const std::vector<Ent> &e)
        {
            for (int i = 0; i < kEntries; ++i)
                if (r32(kTab + i * 16 + 4) != e[i].flags || r16(kTab + i * 16 + 8) != e[i].s8 ||
                    r16(kTab + i * 16 + 10) != e[i].sA || r32(kTab + i * 16 + 12) != e[i].w)
                    return false;
            return true;
        }

        void testBlockTable()
        {
            Rng rng(20);
            for (int iter = 0; iter < 3000; ++iter)
            {
                // random table: entries 0..47; bounds shorts at +0x2004, +0x2008, +0x200a
                std::memset(hp(kTab), 0, 0x2100);
                for (int i = 0; i < kFill; ++i)
                {
                    w32(kTab + i * 16 + 4, rng.below(4) == 0 ? 0u : (rng.next() & 7u));
                    w16(kTab + i * 16 + 8, static_cast<int16_t>(rng.below(kFill)));
                    w16(kTab + i * 16 + 10, static_cast<int16_t>(rng.below(6)));
                    w32(kTab + i * 16 + 12, kS4 + i * 4);
                }
                const int lo = static_cast<int>(rng.below(8));
                const int hi = lo + 8 + static_cast<int>(rng.below(kFill - lo - 8));
                w16(kTab + 0x2004, static_cast<int16_t>(lo));
                w16(kTab + 0x2008, static_cast<int16_t>(hi));
                w16(kTab + 0x200a, static_cast<int16_t>(40 + rng.below(8)));
                for (int i = 0; i < kFill; ++i)
                    w32(kS4 + i * 4, rng.next());
                // make a block start with flag 4 now and then
                const int n = lo + static_cast<int>(rng.below(hi - lo));
                if (rng.below(3) != 0)
                    w32(kTab + n * 16 + 4, r32(kTab + n * 16 + 4) | 4u);
                if (rng.below(2) == 0)
                    w16(kTab + n * 16 + 10, static_cast<int16_t>(hi - n));   // the block ends at the bound
                int32_t bits = n * 32 + static_cast<int32_t>(rng.below(32));
                if (rng.below(8) == 0)
                    bits = -static_cast<int32_t>(rng.below(100));
                if (rng.below(10) == 0)
                    bits = hi * 32 + 40;

                // model
                std::vector<Ent> e;
                loadTable(e);
                int mlo = lo, mhi = hi;
                const int idx = bits / 32;
                if (!(idx < mlo) && idx < mhi && (e[idx].flags & 4))
                {
                    const int end = idx + e[idx].sA;
                    for (int i = idx; i < end; ++i)
                    {
                        e[i].flags = 0; e[i].s8 = -1; e[i].sA = 0; e[i].w = 0;
                    }
                    if (end == mhi)
                    {
                        int i = idx - 1;
                        if (mlo < i && !(e[i].flags & 1))
                        {
                            int j = i - 1;
                            while (mlo < j && !(e[j].flags & 1))
                                --j;
                            i = j;
                        }
                        mhi = i + 1;
                    }
                }
                Axl_ReleaseBlockEntries(bits);
                GA2T_CHECK(tableMatches(e));
                GA2T_CHECK(r16(kTab + 0x2004) == mlo && r16(kTab + 0x2008) == mhi);
            }
        }

        void testBlockRange()
        {
            Rng rng(21);
            PS2Runtime runtime;
            for (int iter = 0; iter < 3000; ++iter)
            {
                std::memset(hp(kTab), 0, 0x2100);
                for (int i = 0; i < kFill; ++i)
                {
                    w32(kTab + i * 16 + 4, rng.next() & 7u);
                    w16(kTab + i * 16 + 8, static_cast<int16_t>(rng.below(kFill)));
                    w16(kTab + i * 16 + 10, static_cast<int16_t>(rng.below(6)));
                    w32(kTab + i * 16 + 12, kS4 + i * 4);
                    w32(kS4 + i * 4, rng.next());
                }
                // the entry before the table: start 0 with count 0 makes it the last entry of the range
                w32(kTab - 16 + 4, static_cast<uint32_t>(iter) & 1u);
                w16(kTab - 16 + 8, static_cast<int16_t>(iter % kFill));
                w16(kTab - 16 + 10, 3);
                const int loMin = static_cast<int>(rng.below(10)) + 1;
                const int hiMax = loMin + 4 + static_cast<int>(rng.below(kFill - loMin - 4));
                w16(kTab + 0x2008, static_cast<int16_t>(loMin));
                w16(kTab + 0x200a, static_cast<int16_t>(hiMax));
                int32_t start = static_cast<int32_t>(rng.below(kFill));
                int32_t count = static_cast<int32_t>(rng.below(20));
                if (iter < 8)
                    start = count = 0;
                if (rng.below(6) == 0)
                    count = -1 - static_cast<int32_t>(rng.below(5));

                // model
                std::vector<Ent> e;
                loadTable(e);
                std::vector<uint32_t> target(kEntries);
                for (int i = 0; i < kEntries; ++i)
                    target[i] = r32(kS4 + i * 4);
                int lo, hi;
                if (count < 0)
                {
                    lo = loMin;
                    hi = hiMax;
                }
                else
                {
                    lo = std::max<int>(start, loMin);
                    hi = std::min<int>(start + count, hiMax);
                }
                if (e[lo].flags & 1)
                    lo = e[lo].s8;
                const uint32_t last = kTab + (hi - 1) * 16; // read from guest memory: hi can be 0
                if (r32(last + 4) & 1)
                    hi = r16(last + 8) + r16(last + 10);
                for (int i = lo; i < hi; ++i)
                {
                    if (!(e[i].flags & 1))
                        continue;
                    if (e[i].flags & 2)
                        target[(e[i].w - kS4) / 4] &= ~4u;
                    e[i].flags = 0; e[i].s8 = -1; e[i].sA = 0; e[i].w = 0;
                }
                R5900Context ctx{};
                ctx.pc = kAddr_Axl_ReleaseBlockRange;
                ::ga2::abi::setScalarReg(ctx.r[4], static_cast<int64_t>(start));
                ::ga2::abi::setScalarReg(ctx.r[5], static_cast<int64_t>(count));
                ::ga2::abi::setScalarReg(ctx.r[29], 0x01f00000u);
                ::ga2::abi::setScalarReg(ctx.r[31], 0x00108000u);
                ::ga2::abi::callin<&Axl_ReleaseBlockRange, 0u>(::ga2::g_arena, &ctx, &runtime);
                GA2T_CHECK(tableMatches(e));
                bool same = true;
                for (int i = 0; i < kEntries; ++i)
                    if (r32(kS4 + i * 4) != target[i])
                    {
                        same = false;
                        std::fprintf(stderr, "range: start %d count %d lo %d hi %d: target %d is %08x, wanted %08x\n", start, count, lo, hi, i, r32(kS4 + i * 4), target[i]);
                    }
                GA2T_CHECK(same);
            }
        }

        // ---------------------------------------------------------------------------------- lists and buffers

        void testNodeList()
        {
            const uint32_t head = kData_NodeList_7fb700;
            const char *names[] = {"alpha", "beta", "gamma", "beta2"};
            // empty list
            w32(head, head);
            w32(head + 4, head);
            GA2T_CHECK(Axl_FindNodeByName(gptr<const char>(kS1 + 0x800)).addr == 0u);
            // four nodes of 0x80 bytes; the link at +0x1c, the name at +0x34
            std::memset(hp(kS0), 0, 0x400);
            for (int i = 0; i < 4; ++i)
            {
                const uint32_t node = kS0 + i * 0x80;
                std::strcpy(reinterpret_cast<char *>(hp(node + 0x34)), names[i]);
                w32(node + 0x1c, i < 3 ? kS0 + (i + 1) * 0x80 + 0x1c : head);
            }
            w32(head, kS0 + 0x1c);
            for (int i = 0; i < 4; ++i)
            {
                std::strcpy(reinterpret_cast<char *>(hp(kS1 + 0x800)), names[i]);
                GA2T_CHECK(Axl_FindNodeByName(gptr<const char>(kS1 + 0x800)).addr == kS0 + i * 0x80);
            }
            std::strcpy(reinterpret_cast<char *>(hp(kS1 + 0x800)), "delta");
            GA2T_CHECK(Axl_FindNodeByName(gptr<const char>(kS1 + 0x800)).addr == 0u);
            std::strcpy(reinterpret_cast<char *>(hp(kS1 + 0x800)), "bet");
            GA2T_CHECK(Axl_FindNodeByName(gptr<const char>(kS1 + 0x800)).addr == 0u);
        }

        void testListAndRing()
        {
            Rng rng(22);
            // first element of the list at +0x24
            w32(kS0 + 0x24, kS0 + 0x24);
            w32(kS0 + 0x10, 0x30u);
            GA2T_CHECK(Axl_GetFirstListElementAddr(gptr<void>(kS0)) == 0u);
            w32(kS0 + 0x24, 0x00123450u);
            GA2T_CHECK(Axl_GetFirstListElementAddr(gptr<void>(kS0)) == 0x00123480u);

            // ring buffer segments
            for (int iter = 0; iter < 500; ++iter)
            {
                const uint32_t o = kS1;
                fillRandom(o, 0x80, rng);
                w32(o + 0x30, rng.below(0x28));
                w32(o + 0x34, 0x00800000u + rng.below(0x1000) * 4);
                w32(o + 0x38, rng.below(0x40));
                w32(o + 0x3c, rng.below(0x40));
                w32(o + 0x40, 0x40 + rng.below(0x20));
                if (rng.below(2))
                    w32(o, 0);
                int32_t len1, len2;
                uint32_t s1, s2;
                if (r32(o) == 0)
                {
                    len1 = 0x28 - static_cast<int32_t>(r32(o + 0x30));
                    s1 = o + r32(o + 0x30) + 8;
                    len2 = static_cast<int32_t>(r32(o + 0x40));
                    s2 = r32(o + 0x34);
                }
                else
                {
                    const int32_t w40 = static_cast<int32_t>(r32(o + 0x40));
                    const int32_t a = w40 - static_cast<int32_t>(r32(o + 0x38));
                    const int32_t b = w40 - static_cast<int32_t>(r32(o + 0x3c));
                    if (a < b)
                    {
                        len1 = a;
                        s1 = r32(o + 0x34) + r32(o + 0x38);
                        s2 = r32(o + 0x34);
                        len2 = b - (w40 - static_cast<int32_t>(r32(o + 0x38)));
                    }
                    else
                    {
                        len1 = b;
                        s1 = r32(o + 0x34) + r32(o + 0x38);
                        len2 = 0;
                        s2 = 0;
                    }
                }
                w32(kS2, 0xdeadbeefu); w32(kS2 + 4, 0xdeadbeefu); w32(kS2 + 8, 0xdeadbeefu); w32(kS2 + 12, 0xdeadbeefu);
                Axl_GetRingBufferSegments(gptr<void>(o), gptr<uint32_t>(kS2), gptr<int32_t>(kS2 + 4), gptr<uint32_t>(kS2 + 8), gptr<int32_t>(kS2 + 12));
                GA2T_CHECK(r32(kS2) == s1 && static_cast<int32_t>(r32(kS2 + 4)) == len1);
                GA2T_CHECK(r32(kS2 + 8) == s2 && static_cast<int32_t>(r32(kS2 + 12)) == len2);
            }

            // span length and start
            w32(kS0 + 8, 10u); w32(kS0 + 0xc, 10u); w32(kS0, 100u); w32(kS0 + 4, 5u);
            w32(kS2, 0x12345678u);
            GA2T_CHECK(Axl_GetSpanLengthAndStart(gptr<void>(kS0), gptr<uint32_t>(kS2)) == 0 && r32(kS2) == 0x12345678u);
            w32(kS0 + 0xc, 4u);
            GA2T_CHECK(Axl_GetSpanLengthAndStart(gptr<void>(kS0), gptr<uint32_t>(kS2)) == -6 && r32(kS2) == 105u);
            w32(kS0 + 0xc, 25u);
            GA2T_CHECK(Axl_GetSpanLengthAndStart(gptr<void>(kS0), gptr<uint32_t>(kS2)) == 15 && r32(kS2) == 105u);

            // consume from the counter
            const int32_t counters[] = {10, 0, -3};
            for (int32_t w : counters)
                for (int32_t n : {-5, 0, 3, 10, 11, 100})
                {
                    w32(kS0 + 8, static_cast<uint32_t>(w));
                    const int32_t taken = Axl_ConsumeFromSpan(gptr<void>(kS0), n);
                    const int32_t want = n < w ? n : w;
                    GA2T_CHECK(taken == want);
                    GA2T_CHECK(static_cast<int32_t>(r32(kS0 + 8)) == w - want);
                }

            // free list array (the two globals)
            w32(kS3, 0x99u);
            w32(kS3 + 20, 0x77u);
            w32(kS3 + 24, 0x88u);
            Axl_InitFreeListArray(gptr<uint32_t>(kS3), 5);
            GA2T_CHECK(r32(kData_FreeListHead_4e6400) == kS3 && r32(kData_FreeListCount_4e6404) == 5u);
            GA2T_CHECK(r32(kS3) == 0u && r32(kS3 + 24) == 0u && r32(kS3 + 20) == 0x77u);

            // read byte to word
            w32(kS0, 0xffffffffu);
            hp(kS1)[0] = 0x80;
            GA2T_CHECK(Libc_ascii_mbtowc(0, gptr<uint32_t>(kS0), gptr<uint8_t>(kS1), 1) == 1 && r32(kS0) == 0x80u);
            hp(kS1)[0] = 0;
            w32(kS0, 0xffffffffu);
            GA2T_CHECK(Libc_ascii_mbtowc(0, gptr<uint32_t>(kS0), gptr<uint8_t>(kS1), 5) == 0 && r32(kS0) == 0u);
            w32(kS0, 0xffffffffu);
            GA2T_CHECK(Libc_ascii_mbtowc(0, gptr<uint32_t>(kS0), gptr<uint8_t>(kS1), 0) == -1 && r32(kS0) == 0xffffffffu);
            GA2T_CHECK(Libc_ascii_mbtowc(0, gptr<uint32_t>(kS0), gptr<uint8_t>(0u), 1) == 0 && r32(kS0) == 0xffffffffu);
            hp(kS1)[0] = 7;
            GA2T_CHECK(Libc_ascii_mbtowc(0, gptr<uint32_t>(0u), gptr<uint8_t>(kS1), 1) == 1);
            // the byte is read again after the store: out aliasing src
            hp(kS1)[0] = 0;
            w32(kS1, 0x00000100u);
            GA2T_CHECK(Libc_ascii_mbtowc(0, gptr<uint32_t>(kS1), gptr<uint8_t>(kS1), 1) == 0 && r32(kS1) == 0u);

            // free list push: heads at kS2 (pointer at self + 0x4c)
            w32(kS0 + 0x4c, kS2);
            for (int i = 0; i < 4; ++i)
                w32(kS2 + i * 4, 0x1000u + i);
            w32(kS3 + 4, 2u);
            w32(kS3, 0xffffffffu);
            Libc_Bfree(gptr<void>(kS0), gptr<uint32_t>(kS3));
            GA2T_CHECK(r32(kS3) == 0x1002u && r32(kS2 + 8) == kS3 && r32(kS2) == 0x1000u && r32(kS2 + 4) == 0x1001u);
            Libc_Bfree(gptr<void>(kS0), gptr<uint32_t>(0u));
            GA2T_CHECK(r32(kS2 + 8) == kS3);
        }

        int32_t modelCompare(const std::vector<uint32_t> &a, const std::vector<uint32_t> &b)
        {
            if (a.size() != b.size())
                return static_cast<int32_t>(a.size()) - static_cast<int32_t>(b.size());
            for (size_t i = a.size(); i-- > 0;)
                if (a[i] != b[i])
                    return a[i] < b[i] ? -1 : 1;
            return 0;
        }

        void testCompare()
        {
            Rng rng(23);
            for (int iter = 0; iter < 3000; ++iter)
            {
                const uint32_t la = rng.below(5);
                const uint32_t lb = rng.below(3) == 0 ? rng.below(5) : la;
                std::vector<uint32_t> a(la), b(lb);
                for (auto &w : a) w = rng.below(3) == 0 ? 0xfffffff0u + rng.below(16) : rng.below(3);
                for (auto &w : b) w = rng.below(3) == 0 ? 0xfffffff0u + rng.below(16) : rng.below(3);
                if (la == lb && rng.below(2))
                    b = a;
                if (la == lb && rng.below(3) == 0 && la > 0)
                    b[rng.below(la)] ^= 0x80000000u;
                const uint32_t pa = kS0, pb = kS1;
                std::memset(hp(pa), 0, 0x40);
                std::memset(hp(pb), 0, 0x40);
                w32(pa + 0x10, static_cast<uint32_t>(a.size()));
                w32(pb + 0x10, static_cast<uint32_t>(b.size()));
                for (size_t i = 0; i < a.size(); ++i) w32(pa + 0x14 + static_cast<uint32_t>(i) * 4, a[i]);
                for (size_t i = 0; i < b.size(); ++i) w32(pb + 0x14 + static_cast<uint32_t>(i) * 4, b[i]);
                GA2T_CHECK(Libc_mcmp(gptr<void>(pa), gptr<void>(pb)) == modelCompare(a, b));
            }
        }

        void testRingBufferSegmentsFixed()
        {
            // hand-computed: word +0 is 0: (self + 0x30 off + 8, 0x28 - off), (w34, w40)
            const uint32_t o = kS1;
            std::memset(hp(o), 0, 0x80);
            w32(o + 0x30, 0x10); w32(o + 0x34, 0x00801000u); w32(o + 0x40, 0x20);
            Axl_GetRingBufferSegments(gptr<void>(o), gptr<uint32_t>(kS2), gptr<int32_t>(kS2 + 4), gptr<uint32_t>(kS2 + 8), gptr<int32_t>(kS2 + 12));
            GA2T_CHECK(r32(kS2) == o + 0x18 && r32(kS2 + 4) == 0x18u && r32(kS2 + 8) == 0x00801000u && r32(kS2 + 12) == 0x20u);
            // word +0 set: used part from +0x38 (read) to the end; here write (0x3c) is behind the read position
            w32(o, 1); w32(o + 0x38, 0x10); w32(o + 0x3c, 0x30); w32(o + 0x40, 0x40);
            Axl_GetRingBufferSegments(gptr<void>(o), gptr<uint32_t>(kS2), gptr<int32_t>(kS2 + 4), gptr<uint32_t>(kS2 + 8), gptr<int32_t>(kS2 + 12));
            // a = 0x30, b = 0x10: not a < b: first segment length b = 0x10 at w34 + 0x10, no second
            GA2T_CHECK(r32(kS2) == 0x00801010u && r32(kS2 + 4) == 0x10u && r32(kS2 + 8) == 0u && r32(kS2 + 12) == 0u);
            w32(o + 0x3c, 0x08);
            Axl_GetRingBufferSegments(gptr<void>(o), gptr<uint32_t>(kS2), gptr<int32_t>(kS2 + 4), gptr<uint32_t>(kS2 + 8), gptr<int32_t>(kS2 + 12));
            // a = 0x30, b = 0x38: a < b: first (w34 + 0x10, 0x30), second (w34, 0x38 - (0x40 - 0x10) = 8)
            GA2T_CHECK(r32(kS2) == 0x00801010u && r32(kS2 + 4) == 0x30u && r32(kS2 + 8) == 0x00801000u && r32(kS2 + 12) == 0x8u);
        }

        // ---------------------------------------------------------------------------------- state span and square root

        void testSqrt()
        {
            GA2T_CHECK(Libc_sqrtf(4.0f) == 2.0f);
            GA2T_CHECK(Libc_sqrtf(1.0f) == 1.0f);
            GA2T_CHECK(Libc_sqrtf(0.25f) == 0.5f);
            GA2T_CHECK(Libc_sqrtf(9.0f) == 3.0f);
            // zero, negative zero and denormals come back unchanged
            GA2T_CHECK(bitsOf(Libc_sqrtf(0.0f)) == 0u);
            GA2T_CHECK(bitsOf(Libc_sqrtf(::ga2::floatFromBits(0x80000000u))) == 0x80000000u);
            GA2T_CHECK(bitsOf(Libc_sqrtf(::ga2::floatFromBits(0x007fffffu))) == 0x007fffffu);
            GA2T_CHECK(bitsOf(Libc_sqrtf(::ga2::floatFromBits(0x00000001u))) == 1u);
            // negative numbers: 0 / 0 of the EE is the largest float
            GA2T_CHECK(bitsOf(Libc_sqrtf(-4.0f)) == 0x7f7fffffu);
            GA2T_CHECK(bitsOf(Libc_sqrtf(-1.0e-30f)) == 0x7f7fffffu);
            Rng rng(24);
            int worst = 0;
            for (int i = 0; i < 200000; ++i)
            {
                const uint32_t b = (rng.next() & 0x7fffffffu);
                if (b < 0x00800000u || b >= 0x7f800000u)
                    continue;
                const float x = ::ga2::floatFromBits(b);
                const float want = std::sqrt(x);
                const float got = Libc_sqrtf(x);
                const int d = std::abs(static_cast<int>(bitsOf(got)) - static_cast<int>(bitsOf(want)));
                worst = std::max(worst, d);
            }
            // checked against the original's algorithm on two million values: always the correctly rounded root
            GA2T_CHECK(worst == 0);
        }

        // ---------------------------------------------------------------------------------- ring buffer, free list head

        void testRingSimple()
        {
            // the gp relative free list globals are plain words
            w32(kData_FreeListHead_4e6400, 0u);
            w32(kData_FreeListCount_4e6404, 0u);
            w32(kS4, 5u);
            Axl_InitFreeListArray(gptr<uint32_t>(kS4), 0);
            GA2T_CHECK(r32(kData_FreeListHead_4e6400) == kS4 && r32(kData_FreeListCount_4e6404) == 0u && r32(kS4) == 0u && r32(kS4 + 4) == 0u);
        }

        // ---------------------------------------------------------------------------------- state values

        void testStateValues()
        {
            Rng rng(25);
            const uint32_t b = kData_StateBlock_7f8d20;
            (void)rng;
            // Axl_TestStateBit0 is the word at the start of the block
            w32(b, 0u);
            GA2T_CHECK(Axl_TestStateBit0() == 0u);
            w32(b, 3u);
            GA2T_CHECK(Axl_TestStateBit0() == 1u);
        }
    }

    int runN4A()
    {
        ::ga2test::installArena();
        const int before = counters().failures;
        testAccessors();
        testSelectedSpan();
        testSlotWordsAndFloats();
        testAccumulator();
        testSlotValue();
        testInput();
        testPackers();
        testGsContext();
        testVifBatches();
        testImageUpload();
        testBlockTable();
        testBlockRange();
        testNodeList();
        testListAndRing();
        testRingBufferSegmentsFixed();
        testCompare();
        testSqrt();
        testRingSimple();
        testStateValues();
        return counters().failures - before;
    }
}
GA2_END_DISC_NS
