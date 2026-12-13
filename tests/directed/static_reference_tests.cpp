#include "ga2gen.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t32.h"
#include "test_support.h"
#include "ga2/data_addr_n4_a.h"

#include "ga2/data_addr_wave_t29.h"
#include "ga2/data_addr_wave_t30.h"
#include <bit>
#include <array>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    struct StaticEntry
    {
        unsigned id;
        uint32_t pc;
        PS2Runtime::RecompiledFunction stock;
        PS2Runtime::RecompiledFunction native;
    };
}
GA2_END_DISC_NS
#include "ga2_static_references.inc"

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kBase = 0x18000u, kReturn = 0x100200u;
        struct StaticPoint
        {
            R5900Context ctx;
            uint64_t cycles;
            std::array<uint8_t, 0x2000> region;
            std::array<uint8_t, 0x800> low;
            std::array<uint8_t, 64> frame;
            std::vector<uint8_t> saveState;
            std::array<uint8_t, 0x90> table, slots;
            std::array<uint8_t, 0x200> range;
            uint32_t scratch, state;
            std::array<uint32_t, 522> rng;
        };
        std::vector<StaticPoint> *points;
        constexpr uint32_t kTableState = kData_BlockTable_7f96e8 - 0xa8u;
        unsigned changeDispatch, seekCase, rangeCase;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t bytePC = kAddr_Common_GetIndexedByte2B;
#else
        constexpr uint32_t bytePC = kAddr_Common_GetIndexedByte2;
#endif
        constexpr bool earlyBlend = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t recordPC = kAddr_Game_GetTableWord178;
#else
        constexpr uint32_t recordPC = kAddr_Game_GetTableWord174;
#endif
        unsigned drawCase, visibilityCase, resetCase, blockCase;
        // Cross each boundary length with all sixteen address residues.
        constexpr unsigned fillSizes[] = {0,1,2,7,8,9,15,16,23,24,31,32,33,63,64,97};
        constexpr unsigned fillGrid = 16u * std::size(fillSizes);
        constexpr unsigned fillLength(unsigned i)
        {
            return i < fillGrid ? fillSizes[i / 16] : i < fillGrid + 4 ? 96 : i < fillGrid + 8 ? 24 : 7;
        }
        constexpr unsigned fillCheckpoints(unsigned i)
        {
            if (i >= fillGrid)
            {
                // Two quad backedges, three branch-likely stores or six byte backedges.
                // The last two mutations of each type shorten the count on the first visit.
                if (i % 4 >= 2) return 1;
                return i < fillGrid + 4 ? 2 : i < fillGrid + 8 ? 3 : 6;
            }
            const unsigned n = fillLength(i);
            if (i % 16) return n ? n - 1 : 0;
            return (n / 32 ? n / 32 - 1 : 0) + n % 32 / 8 + (n % 8 ? n % 8 - 1 : 0);
        }
        unsigned fillCase, clearCase;
        bool saveReset, shortenReset;
        unsigned blendCase, mergeCase, effectCase;
        uint32_t staticEntryPC;
        bool redirectFlag, changeColor;
        bool recordStatic(PS2Runtime &runtime, R5900Context *ctx)
        {
            auto &p = points->emplace_back();
            std::memcpy(&p.ctx, ctx, sizeof(*ctx));
            p.cycles = runtime.eeScheduler().eeCycleCount();
            std::memcpy(p.region.data(), ::ga2::g_arena + kBase, p.region.size());
            std::memcpy(p.low.data(), ::ga2::g_arena, p.low.size());
            std::memcpy(p.frame.data(), ::ga2::g_arena + 0x1ff0000u - p.frame.size(), p.frame.size());
            std::memcpy(p.table.data(), ::ga2::g_arena + kTableState, p.table.size());
            std::memcpy(p.slots.data(), ::ga2::g_arena + kData_SlotWords_7f8df0, p.slots.size());
            std::memcpy(&p.scratch, ::ga2::g_arena + kData_Word_4e6600, 4);
            std::memcpy(&p.state, ::ga2::g_arena + kData_StateBlock_7f8d20 + 0x44u, 4);
            std::memcpy(p.range.data(), ::ga2::g_arena + kData_BlockTable_7f96e8, p.range.size());
            std::memcpy(p.rng.data(), ::ga2::g_arena + kData_RngState_7fd890, sizeof(p.rng));
            if (fillCase >= fillGrid && points->size() == 1)
            {
                const auto kind = (fillCase - fillGrid) / 4;
                const auto edit = fillCase % 4;
                auto set = [&](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
                if (edit == 0 || edit == 3)
                    set(kind == 2 ? 3 : 7, kBase + 0x1800);
                if (edit == 1 || edit == 3)
                {
                    if (kind == 0)
                        ctx->r[8] = _mm_set_epi64x(0x123456789abcdef0ll, 0x1122334455667788ll);
                    else if (kind == 1)
                        set(3, 0x9182736455463728ull);
                    else
                        set(5, 0x1a5);
                }
                if (edit >= 2)
                    set(6, kind == 0 ? 32 : kind == 1 ? 8 : 0);
            }
            if (saveReset)
            {
                auto start = ::ga2::g_arena + kBase + 0x5b00;
                p.saveState.assign(start, start + 0x4000);
                if (shortenReset && ctx->pc == staticEntryPC + 0x48)
                {
                    ::ga2::abi::setScalarReg(ctx->r[19], 0);
                    ::ga2::abi::setScalarReg(ctx->r[20], 0x4a5b);
                }
                if (shortenReset && ctx->pc == staticEntryPC + 0x80)
                    ::ga2::abi::setScalarReg(ctx->r[6], 0);
            }
            if (clearCase >= 16 && ctx->pc == kAddr_Libc_memset)
            {
                const bool first = ctx->branch_pc == staticEntryPC + 0x14u;
                auto set = [&](unsigned reg, uint32_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
                set(5, first ? 0x135 : 0x2e7);
                set(6, first ? 64 : 15);
                // Change the saved object at the first call, then redirect a subset
                // of the second calls after the address calculation.
                if (first) set(16, kBase + 0x1000 + clearCase);
                else if (clearCase & 1) set(4, kBase + 0x1500 + clearCase);
            }
            if (effectCase >= 8)
            {
                auto set = [&](unsigned reg, uint32_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
                if (points->size() == 1)
                    set(5, 0xa5);
                if (ctx->pc == staticEntryPC + 0x80 && _mm_cvtsi128_si32(ctx->r[5]) == 1)
                {
                    set(9, 0x12345678);
                    set(7, 0x2345);
                    if (effectCase >= 10) set(4, kBase + 0x1900);
                    if (effectCase >= 12) set(3, kBase + 0x1d00);
                    if (effectCase == 14) set(5, 31);
                }
                if (ctx->pc == staticEntryPC + 0x70 && effectCase == 15)
                {
                    set(8, 2);
                    set(6, kBase + 0x100);
                    set(16, kBase + 0x140);
                }
            }
            if (blockCase >= 8 && points->size() == 1)
            {
                if (blockCase & 1) ::ga2::abi::setScalarReg(ctx->r[3], 0x1122334480000001ull);
                if (blockCase >= 10) ::ga2::abi::setScalarReg(ctx->r[4], kBase + 0x1e00);
                if (blockCase >= 14) ::ga2::abi::setScalarReg(ctx->r[2], blockCase - 14);
                if (blockCase == 8 || blockCase == 12) ::ga2::abi::setScalarReg(ctx->r[3], 0);
            }
            if (resetCase >= 5 && points->size() == 2)
            {
                ::ga2::abi::setScalarReg(ctx->r[5], 0x80000001u);
                if (resetCase >= 6) ::ga2::abi::setScalarReg(ctx->r[2], kBase + 0x1400);
                if (resetCase >= 7) ::ga2::abi::setScalarReg(ctx->r[4], kBase + 0x1800);
                if (resetCase >= 8) ::ga2::abi::setScalarReg(ctx->r[5], 0x123456789abcdef0ull);
                if (resetCase == 9) ::ga2::abi::setScalarReg(ctx->r[3], 2);
            }
            if (visibilityCase >= 8 && ctx->pc == kAddr_Cg_SetVisible)
                ::ga2::abi::setScalarReg(ctx->r[6], 1);
            if (visibilityCase >= 14 && ctx->pc == kAddr_Cg_SetVisible + 0x80 && points->size() == 2)
                ::ga2::abi::setScalarReg(ctx->r[3], kBase + 0xb00);
            if (drawCase >= 12 && ctx->pc == kAddr_Axl_NextRandomFromGlobalState)
            {
                ::ga2::abi::setScalarReg(ctx->r[18], kBase + 0x600);
                if (drawCase == 21)
                    ::ga2::abi::setScalarReg(ctx->r[17], 2);
            }
            if (drawCase == 22 && points->size() == 4)
                ::ga2::abi::setScalarReg(ctx->r[6], 1);
            // Redirect live sources only after the previous iteration has stored its word.
            if (mergeCase >= 8)
            {
                const auto pc = ctx->pc - staticEntryPC;
                auto redirect = [&](unsigned reg, uint32_t address) { ::ga2::abi::setScalarReg(ctx->r[reg], address); };
                if (points->size() == 1)
                    redirect(7, kBase + 0x4100u);
                if (mergeCase >= 10 && pc == 0x68)
                    redirect(earlyBlend ? 9 : 8, kBase + 0x4200u);
                if (mergeCase >= 12 && earlyBlend && pc == 0xa8)
                    redirect(2, kBase + 0x4300u + 4u * points->size());
                if (mergeCase >= 12 && !earlyBlend && pc == (GA2_DISC_IS(EIGOU_1) ? 0x98u : 0xa0u))
                    redirect(GA2_DISC_IS(EIGOU_1) ? 11 : 8, kBase + 0x4000u);
                if (mergeCase >= 14 && !earlyBlend && pc == (GA2_DISC_IS(EIGOU_1) ? 0x128u : 0x130u))
                    redirect(8, kBase + 0x5100u + 2u * (points->size() & 31u));
            }
            if (blendCase >= 8 && ctx->pc == bytePC)
                ::ga2::abi::setScalarReg(ctx->r[5], 1u);
            if (blendCase == 8 && ctx->pc == recordPC)
                ::ga2::abi::setScalarReg(ctx->r[5], 3u);
            if (blendCase >= 8 && ctx->pc == kAddr_Common_GetTableFloat)
            {
                ::ga2::abi::setScalarReg(ctx->r[5], 1u);
                ctx->f[20] = -0.25f;
                if (blendCase >= 12)
                    ::ga2::abi::setScalarReg(ctx->r[16], kBase + 0x1f00u);
            }
            if (rangeCase >= 10 && ctx->pc == kAddr_Axl_SetBlockRangeFields + 0x60u)
            {
                const unsigned n = static_cast<unsigned>(points->size());
                ::ga2::abi::setScalarReg(ctx->r[16], kBase + 0x1300u + 32u * n);
                ::ga2::abi::setScalarReg(ctx->r[17], 0x8000u + n);
                ::ga2::abi::setScalarReg(ctx->r[9], 0xba000000u + n);
                if (rangeCase >= 14 && n == 2)
                    ::ga2::abi::setScalarReg(ctx->r[4], kData_BlockTable_7f96e8 + 0x100u);
            }
            if (seekCase >= 8 && ctx->pc == bytePC)
                ::ga2::abi::setScalarReg(ctx->r[5], 1);
            if (seekCase >= 8 && ctx->pc == kAddr_Common_GetTableWord)
                ::ga2::abi::setScalarReg(ctx->r[5], 1);
            if (seekCase >= 12 && ctx->pc == kAddr_Common_SeekStream)
            {
                ::ga2::abi::setScalarReg(ctx->r[4], kBase + 0x1100u);
                ::ga2::abi::setScalarReg(ctx->r[5], 0x8000000081010023ull);
            }
            if (changeDispatch && ctx->pc == kAddr_Sce_StoreWord4_2000_Clear48)
                ::ga2::abi::setScalarReg(ctx->r[5], kBase + 0x1400u + 16u * changeDispatch);
            if ((changeDispatch & 1u) && ctx->pc == kAddr_Axl_SetLow9BitsOfSlotWords)
                ::ga2::abi::setScalarReg(ctx->r[4], 0x11110000000001d5ull);
            if ((changeDispatch & 2u) && ctx->pc == kAddr_Axl_SetStateWord44)
                ::ga2::abi::setScalarReg(ctx->r[4], 0x80000000beeff00dull);
            if ((changeDispatch & 4u) && ctx->pc == kAddr_Axl_SetLow9BitsOfSlotWords)
                ::ga2::abi::setScalarReg(ctx->r[16], kBase + 0x1200u);
            if (changeColor)
                ::ga2::abi::setScalarReg(ctx->r[8], 0x73u);
            if (redirectFlag)
                ::ga2::abi::setScalarReg(ctx->r[4], kBase + 0x400u);
            return true;
        }

        void seedStatic(unsigned id, unsigned i, R5900Context &ctx, uint8_t *ram)
        {
            constexpr std::array<uint64_t, 10> values{
                0, 1, 0x7fffffffu, 0x80000000u, ~0ull, 0x100000000ull,
                0xffffffff00000000ull, 0x8000000000000000ull, 0x7fffffffffffffffull, 0x12345678abcdef01ull};
            for (unsigned r = 1; r < 32; ++r)
                ctx.r[r] = _mm_set_epi64x(0x7123456789000000ll + r, 0x6444888800000000ll + r);
            ctx.hi = 0x123456789abcdef0ull;
            ctx.lo = 0x3141592653589793ull;
            ctx.hi1 = ~ctx.lo;
            ctx.lo1 = ~ctx.hi;
            auto set = [&](unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(ctx.r[r], v); };
            auto word = [&](uint32_t addr, uint32_t v) { std::memcpy(ram + addr, &v, sizeof(v)); };
            set(4, values[i % values.size()]);
            set(5, values[(i + 3) % values.size()]);
            set(6, values[(i + 7) % values.size()]);
            set(7, values[(i + 1) % values.size()]);
            if (id == 1573 || id == 1743 || id == 1747 || id == 1751 || id == 2280 || id == 2905 || id == 2906)
            {
                const uint32_t object = kBase + 0x40 + i * 0x84;
                set(4, (i & 1 ? 0x1234567800000000ull : 0ull) | object);
                if (id == 2905 || id == 2906)
                    word(kData_GameObjPtr_2cca6c_t30, object);
                if (id == 1573)
                {
                    constexpr uint64_t limit = GA2_DISC_IS(EIGOU_1) ? 128 : 96;
                    constexpr uint64_t indexes[] = {0,1,30,31,32,63,64,limit-1,limit,limit+1,~0ull,
                                                    0x100000001ull,31,32,limit-1,0};
                    set(5, indexes[i]);
                    set(6, i == 12 ? 0 : i == 13 ? 0x100000000ull : i == 14 ? 0 : i == 15 ? 1 : i & 1);
                }
                if (id == 2280)
                {
                    constexpr uint32_t inputs[] = {0,1,~0u,0x80000000u,0x7fffffffu,0xffffffu,0x1000000u,
                        0x1000001u,0x1000003u,0xfeffffffu,0xfefffffdu,0x40000040u,0x40000041u,0x80000001u,42,0xdeadbeefu};
                    set(5, 0xabcd00000000ull | inputs[i]);
                    set(6, 0xfffe00000000ull | inputs[15-i]);
                }
            }
            else if (id == 1501 || id == 1697 || id == 6491 || id == 2717 || id == 3657 || id == 1825)
            {
                constexpr unsigned offsets[] = {0,4,8,12,0x7c,0x80,0x3fc,0x7fc,0xffc,0x13f8};
                const auto base = kBase + offsets[i];
                set(4, (i % 2 ? 0xdeadbeef00000000ull : 0ull) | base);
                set(5, values[i]);
                set(6, values[9 - i]);
                word(base + 0x48, i % 2 ? 0x80000000u : 0xffffffffu);
            }
            else if (id == 1890)
            {
                const auto shape = i % 8;
                constexpr uint32_t self = kBase, game = kBase + 0x200, object = kBase + 0x800;
                constexpr unsigned sizes[] = {0,0,0,0,1,2,4,5};
                set(4, self);
                set(5, shape == 0 ? 0xffffffffu : shape == 7 ? 1u : ~0ull);
                set(6, shape == 7 ? 0x100000000ull : 0);
                word(self + 0x16c, 0xffffffffu);
                word(self + 0x160, shape == 1 ? 0 : object);
                word(kData_GameObjPtr_2cca6c_t30, game);
                word(game + (GA2_DISC_IS(EIGOU_1) ? 0x500 : 0x460), kBase + 0x1e00);
                word(object + 8, shape == 2 ? 0x80000001u : 4);
                word(object + 0x10, i < 8 ? 0xf000ffffu : 0x80000001u);
                word(object + 0x28, kBase + 0x900);
                word(object + 0x2c, kBase + 0xa00);
                word(kBase + 0x914, sizes[shape]);
                for (unsigned j = 0; j < 5; ++j)
                {
                    uint32_t part = kBase + 0xc00 + j * 0x40;
                    word(kBase + 0xa00 + j * 4, j % 3 == 1 ? 0 : part);
                    word(kBase + 0xb00 + j * 4, part + 0x20);
                    word(part + 0x10, i < 8 ? 0xa1234567 : 0x80000001);
                    word(part + 0x30, 1);
                }
            }
            else if (id == 3809)
            {
                constexpr int32_t top = 0x7fffffff;
                constexpr int32_t limits[12][2] = {{2,3},{7,7},{5,5},{-6,-1},{-1,12},{12,-1},
                                                    {0,top},{top,0},{top,1},{4,7},{7,4},{-2,0}};
                unsigned shape = i % 12;
                set(7, shape == 0 ? 0 : shape == 1 ? 0x100000002ull : 2);
                set(8, shape < 2 ? 0u : kBase + 0x100);
                set(9, shape == 10 ? kData_RngState_7fd890 : shape == 4 ? kBase + 0x100 : kBase + 0x200);
                word(kBase + 0x100, limits[shape][0]);
                word(kBase + 0x104, limits[shape][1]);
                word(kData_RngState_7fd890, i >= 12 ? 520 : i == 8 ? 519 : i);
                for (uint32_t j = 1; j <= 521; ++j)
                    word(kData_RngState_7fd890 + j * 4, 0x86421357u + j * 0x9e3779b9u + i);
            }
            else if (id == 1561 || id == 6784)
            {
                const unsigned shape = i % 8;
                const uint32_t dst = kBase + 0x200u;
                const uint32_t src = shape == 3 ? dst : shape == 4 ? dst - 4 : shape == 5 ? dst + 4 :
                                     shape == 6 ? dst - 0x180 : shape == 7 ? dst + 0xc0 : kBase + 0x2100u;
                uint32_t seed = 0x9415d12bu ^ i;
                for (unsigned off = 0; off < 0x6000; off += 4)
                {
                    seed = seed * 1664525u + 1013904223u;
                    word(kBase + off, seed);
                }
                if (shape < 2)
                    for (unsigned off = 4; off < 0x1c00u; off += 4)
                    {
                        word(dst + off, shape ? 0x80000000u : 0x7fffffffu);
                        word(src + off, shape ? 0x7fffffffu : 0x80000000u);
                    }
                if (shape == 6 && id == 1561)
                {
                    // The incoming halfword and outgoing sort key share the same address.
                    constexpr uint32_t key = GA2_DISC_IS(EIGOU_1) ? 0x1534 : 0x11fc;
                    word(dst + key, 0x1234);
                    word(src + key, 0x87654321);
                    word(dst + key + 0x300, 0x80001234);
                    word(src + key + 0x300, 0x76543210);
                }
                set(4, 0x123400000000ull | dst);
                set(5, 0xabcd00000000ull | src);
            }
            else if (id == 4665)
            {
                const uint32_t start = i % 3 + 2u;
                const uint32_t length = i % 8;
                const uint32_t end = start + length;
                const uint32_t object = kBase + 0x300u;
                word(object + 0x10u, length << 16);
                for (unsigned n = 0; n < 8; ++n)
                    word(kBase + 0x1310u + 32u * n, (n + 21u) << 16);
                word(kData_StateBlock_7f8d20 + 0x40u, 0xaabbcc00u + i);
                word(kData_BlockTable_7f96e8 + 0x2008u, ((i & 1 ? end : end + 1u) << 16) | 0xfffdu);
                for (unsigned n = 0; n < 32; ++n)
                    word(kData_BlockTable_7f96e8 + n * 16u + 4u, 0xc0000000u + 4u * n);
                set(4, (i == 9 ? 0x100000000ull : i == 10 ? 0xffffffff00000000ull : 0ull) | start);
                set(5, 0x111100000000ull | object);
            }
            else if (id == 4651)
            {
                word(kTableState + 0x88u, i % 2 ? 0u : 0x80000001u + i);
                word(kTableState + 0x50u, i & 2 ? 0x90u : 0x80u);
                word(kTableState + 0x70u, 0x80001811u + i);
                word(kTableState + 0x74u, 0x123451d0u + i);
                word(kBase + 0x1288u, 0xf00d0020u + i);
                word(kData_SlotWords_7f8df0 + 0x20u, 0x24681003u);
                word(kData_SlotWords_7f8df0 + 0x70u, 0x985421f0u);
            }
            else if (id == 5630)
            {
                const uint32_t record = i == 1 ? kData_Word_4e6600 :
                                        i == 2 ? 0x1ff0000u - 32u : kBase + 0x400u + i * 0x80u;
                word(kData_Word_4e6600, 0xbad00000u + i);
                set(4, 0xabcd00000000ull | (i == 3 ? record : kBase));
                set(5, 0xffee00000000ull | (i == 4 ? record : kBase + 0x180u));
                set(6, (i & 1 ? 0xffffffff00000000ull : 0ull) | record);
            }
            else if (id == 1562)
                set(4, kBase + 0x40u + i * 0x14u);
            else if (id == 1603 || id == 1604)
                set(4, kBase + (i < 16 ? 0x200 : 0x600) + (i % 16) * 0x21);
            else if (id == 5643)
            {
                set(4, kBase + 0x200 + (i < fillGrid ? i : 0x200 + 0x80 * (i - fillGrid)));
                set(5, 0xabcd000000000100ull | ((i * 73 + 27) & 255));
                set(6, fillLength(i));
            }
            else if (id == 1560)
                set(4, kBase + 0x40u + 0x14u * i);
            else if (id < 4000 || id == 4062 || id == 6793)
            {
                const uint32_t self = kBase + i * 0x40u;
                const uint32_t child = kBase + 0x600u + i * 16u;
                const uint32_t nested = kBase + 0x1600u + i * 32u;
                set(4, (i % 2 ? (0x12345ull << 32) : 0ull) | self);
                switch (id)
                {
                case 2794:
                case 2795:
                {
                    constexpr uint32_t game = kBase + 0x800u, record = kBase + 0xe00u;
                    constexpr uint32_t root = kBase + 0x1200u, outer = root + 0x40u;
                    constexpr uint32_t table = game + (earlyBlend ? 0x174u : 0x178u);
                    constexpr uint32_t index = earlyBlend ? 0x544u : GA2_DISC_IS(EIGOU_1) ? 0x5fcu : 0x554u;
                    constexpr uint32_t ready = earlyBlend ? 0x364u : GA2_DISC_IS(EIGOU_1) ? 0x3ecu : 0x3bcu;
                    constexpr uint32_t data = earlyBlend ? 0x180u : 0x190u;
                    const unsigned j = i % 8;
                    const bool scene = id == 2794;
                    constexpr int32_t selection[8] = {2, 2, 2, 0, 0, -1, -1, 1};
                    constexpr int32_t current[8] = {2, 2, 2, 2, 2, 0, -1, 2};
                    word(kData_GameObjectPtr_C02874_2cca6c, game);
                    word(game + index, scene ? current[j] : selection[j]);
                    word(table - 4, record);
                    word(table, !scene && (j == 2 || j == 4 || j == 6) ? 0 : record);
                    word(table + 4, scene && j == 1 ? 0 : record);
                    word(table + 8, !scene && (j == 1 || j == 2) ? 0 : record);
                    word(table + 12, record + 0x40u);
                    for (uint32_t addr : {record, record + 0x40u})
                    {
                        word(addr + ready, j == 2 || j == 7 ? 0 : 1);
                        word(addr + data, (addr == record ? 0xc2ab0020u : 0x3f100012u) + i);
                        word(addr + data + 8, i == 3 ? 0x80000000u : 0x44332211u + i);
                    }
                    word(self, child);
                    word(child + 8, nested);
                    ram[nested + 2 + (i >= 8)] = j < 4 ? 1 : 0xffu;
                    word(nested + 4, 0x40998877u + i);
                    word(nested + 8, 0xbedddd01u + i);
                    word(kData_BlendResultBufferGlobal_C02795, root);
                    word(root + 12, outer);
                    word(outer, i == 11 ? nested + 8 : kBase + 0x1e00u);
                    ctx.f[20] = std::bit_cast<float>(0x41200000u + i);
                    ctx.f[0] = -19.0f;
                    break;
                }
                case 2901:
                case 2918:
                {
                    const uint32_t global = kBase + 0x800u;
                    word(kData_GameObjPtr_2cca6c_t30, global);
                    word(self, child);
                    word(child + 4, 0xf1000000u + i);
                    word(child + 8, nested);
                    word(kBase + 0x1100u, kBase + 0x1140u);
                    word(kBase + 0x1144u, 0x81230000u + i);
                    word(nested + 4, static_cast<uint32_t>(values[i % values.size()]));
                    word(nested + 8, 0xfffff000u + i);
                    const uint8_t scene = i % 4 == 1 ? 0xffu : static_cast<uint8_t>(0x30u + i);
                    const uint8_t decoded = i % 4 == 3 ? 0x7fu : scene;
                    ram[global + (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x164 : 0x168)] = scene;
                    ram[nested + 2] = i < 8 ? decoded : 0x99;
                    ram[nested + 3] = i < 8 ? 0x99 : decoded;
                    word(global + (GA2_DISC_IS(EIGOU_1) ? 0x600 : 0x558), i % 2 ? 0x80000000u : 0u);
                    break;
                }
                case 2899:
                case 2909:
                case 2911:
                    word(kData_GameObjPtr_2cca6c_t30, child);
                    word(child + 0x660, nested);
                    word(child + 0xb00, nested + 0x80);
                    word(child + 0xc6c, nested + 0x100);
                    word(child + 0xce0, nested + 0x180);
                    word(child + 0xecc, nested + 0x200);
                    break;
                case 3565:
                {
                    word(kData_ParticleManagerPtr_t30, child);
                    for (unsigned j = 0; j < 4; ++j)
                    {
                        const uint32_t slot = child + (GA2_DISC_IS(EIGOU_1) ? 0xd0 : 0xa0) + j * 0x48;
                        const uint32_t handle = 0x80001000u + j;
                        const uint32_t flags = i == 3 ? 0 : i == 4 ? 3 : 0x80000001u;
                        word(slot + (GA2_DISC_IS(EIGOU_1) ? 8 : 16), i == 5 ? 77 : handle);
                        word(slot + (GA2_DISC_IS(EIGOU_1) ? 0 : 8), flags);
                        const bool present = i >= 8 || (i > 0 && j == i % 4);
                        word(self + 0x5c + j * 0xa0, !present ? 0 : i == 6 ? 255 : handle);
                    }
                    break;
                }
                case 3736:
                    word(self, nested);
                    word(self + 4, i == 0 ? 0 : child);
                    word(child + 8, i == 9 ? ~0u : i % 4);
                    set(5, values[i] ^ 0x41fe2299u);
                    set(6, values[(i + 5) % values.size()]);
                    ctx.f[12] = std::bit_cast<float>(0x81325678u + i);
                    break;
                case 4062:
                    word(self + 0x48, (i & 1u) ? 0xaabbccffu : 0x101u);
                    set(5, i < 2 ? 0 : values[i]);
                    break;
                case 6793:
                {
                    constexpr std::array<int64_t, 16> slots{
                        0, 1, 5, 6, 7, 8, 50, 51, 56, 57, -1, -2, 0x100000033ll, 0x100000038ll, -4294967295ll, 52};
                    set(5, static_cast<uint64_t>(slots[i]));
                    set(6, i % 2 ? 0 : 0x100000000ull);
                    break;
                }
                case 1387:
                    word(kData_PostEffectGlobalFirst_t30, static_cast<uint32_t>(values[i]));
                    word(kData_PostEffectGlobalSecond_t30, 0x55221166u + i);
                    word(kData_PostEffectGlobalReturn_t30, 0xbafa0090u - i);
                    if (i == 2 || i == 5)
                        set(4, kData_PostEffectGlobalSecond_t30);
                    if (i == 3)
                        set(4, kData_PostEffectGlobalReturn_t30);
                    set(5, i == 1 ? self : i == 4 || i == 5 ? kData_PostEffectGlobalReturn_t30 : child);
                    break;
                case 1970:
                    word(kData_SceneSaveLoadGlobalWord_t30, static_cast<uint32_t>(values[i]));
                    break;
                case 2463:
                    word(kData_GlobalWord_C02463_2cd3a8, 0x85671180u + i);
                    break;
                case 2576:
                {
                    constexpr std::array<uint32_t, 10> bits{0, 0x80000000u, 1, 0x80800000u, 0x3f800000u,
                                                            0xc18a0000u, 0x7f800000u, 0xff800000u, 0x7fc12345u, 0x7f7fffffu};
                    word(self + 0x60u, i == 2 ? self : child);
                    ctx.f[12] = std::bit_cast<float>(bits[i]);
                    break;
                }
                case 2834:
                    word(self, child);
                    word(child + 4, i % 2 ? 1 : 0);
                    word(kBase + 0x400u, nested);
                    word(nested + 4, i % 2 ? 0 : ~0u);
                    break;
                case 2874:
                case 2910:
                case 2914:
                    word(kData_GameObjPtr_2cca6c_t30, child);
                    word(child + 0x660, nested);
                    word(child + 0xb00, nested + 0x80);
                    word(child + 0xc6c, nested + 0x100);
                    break;
                case 3955:
                    word(self + 0x74, static_cast<uint32_t>(values[i]));
                    break;
                }
            }
            else if (id == 4458)
            {
                constexpr std::array<uint64_t, 10> indexes{0, 1, 3, 4, 5, ~0ull, 0x100000000ull, 0x80000000u, 2, 0};
                set(4, 0x125600000000ull | kBase);
                set(5, indexes[i]);
                word(kBase + 0x40, i == 9 ? 0 : i == 6 || i == 7 ? ~0u : 4);
                word(kBase + 0x3c, i == 8 ? 0xffffffffu : 0x7fffffffu);
            }
            else if (id == 5012)
            {
                constexpr std::array<int32_t, 10> inputs{64, -64, 1, 0, 63, 65, -1, -63, 128, 4096};
                const uint32_t base = kData_Obj_2cfa28;
                set(4, 0x55ee00000000ull | static_cast<uint32_t>(inputs[i]));
                word(base + 0x1c4, i == 8 ? 0x80000000u : 256 + 16 * i);
                word(base + 0x1c8, i == 8 ? 2 : 4 + i);
                word(base + (GA2_DISC_IS(EIGOU_1) ? 0x64 : 0x60), i == 8 ? 0 : i + 2);
                word(base + 0x1c0, 1 + i);
                word(base + 0x1b4, 1 + i * 7);
            }
            else if (id == 5091 || id == 6725)
                set(4, (i & 1 ? 0x123400000000ull : 0ull) | (kBase + i * 64u));
            else if (id == 5034 && i == 9)
            {
                set(4, values[i]);
                set(5, values[i]);
                set(6, values[i]);
                set(7, values[i]);
            }
            set(29, 0x1ff0000u);
            set(31, kReturn);
            ctx.branch_pc = 0x1001f8u;
        }

        int runStaticReferences()
        {
            const int before = ::ga2test::counters().failures;
            auto *saved = ::ga2::g_arena;
            std::vector<uint8_t> left(PS2_RAM_SIZE), right(PS2_RAM_SIZE);
            size_t comparisons = 0, edges = 0;
            for (const auto &entry : kStaticEntries)
            {
                const bool compare = entry.id == 2901, ready = entry.id == 2918;
                const bool range = entry.id == 4665;
                const bool scene = entry.id == 2794, current = entry.id == 2795;
                const bool merge = entry.id == 1561 || entry.id == 6784;
                const bool draw = entry.id == 3809;
                const bool visibility = entry.id == 1890;
                const bool block = entry.id == 1743 || entry.id == 1747 || entry.id == 1751;
                const bool fill = entry.id == 5643;
                saveReset = entry.id == 1562;
                const bool clear = entry.id == 1603 || entry.id == 1604;
                const bool effect = entry.id == 1560;
                const bool extended = effect || block || entry.id == 1573 || entry.id == 2280 || entry.id == 2905 || entry.id == 2906 || visibility || merge || scene || current || range || compare || ready || entry.id == 6793 || entry.id == 4651 || entry.id == 5630;
                for (unsigned i = 0; i < (saveReset ? 8u : clear ? 32u : fill ? fillGrid + 12u : draw ? 24u : extended ? 16u : 10u); ++i)
                {
                    const bool flag = entry.id == 2834;
                    const bool particles = entry.id == 3565;
                    const bool color = entry.id == 3736;
                    const bool axl = entry.id == 4651, sdk = entry.id == 5630;
                    changeDispatch = (axl || sdk) && i >= 8 ? (i - 7) : 0;
                    rangeCase = range ? i : 0;
                    seekCase = compare || ready ? i : 0;
                    shortenReset = saveReset && i >= 4;
                    clearCase = clear ? i : 0;
                    fillCase = fill ? i : 0;
                    effectCase = effect ? i : 0;
                    blockCase = block ? i : 0;
                    resetCase = entry.id == 1825 ? i : 0;
                    visibilityCase = visibility ? i : 0;
                    drawCase = draw ? i : 0;
                    mergeCase = merge ? i : 0;
                    staticEntryPC = entry.pc;
                    blendCase = scene || current ? i : 0;
                    // Each column describes an independently expected dispatch sequence.
                    constexpr unsigned sceneCalls[2][8] = {{3,2,2,3,3,1,1,2}, {3,2,2,3,3,3,3,2}};
                    constexpr unsigned currentCalls[2][8] = {{2,3,2,2,1,2,1,2}, {2,1,1,2,1,2,2,2}};
                    const unsigned shape = i % 12;
                    constexpr unsigned partEdges[] = {0,0,0,0,0,1,3,4};
                    // One initial clear plus one per record. Each dispatches two fills.
                    const unsigned records = shortenReset ? 2 : GA2_DISC_IS(EIGOU_1) ? 48 : earlyBlend ? 40 : 36;
                    const unsigned flags = shortenReset ? 2 : GA2_DISC_IS(EIGOU_1) ? 8 : earlyBlend ? 12 : 15;
                    unsigned saveEdges = records - 1 + flags - 1;
                    if (saveReset)
                        for (unsigned r = 0; r <= records; ++r)
                            saveEdges += (i + r) % 4 ? 255 + 31 : 7;
                    const unsigned calls = saveReset ? 3 * (records + 1) : clear ? 2u : effect ? 4u : visibility ? (i % 8 != 0) : draw ? (shape == 2 || shape == 3 || shape == 11 ? 0u : 1u) :
                                           scene ? sceneCalls[earlyBlend][i % 8] : current ? currentCalls[earlyBlend][i % 8] :
                                           range ? 1u : compare ? (i % 2 ? 1u : 3u) : ready ? (i % 2 ? 2u : 0u) :
                                           axl ? 2u : sdk ? 1u : particles ? (i == 0 ? 0u : i >= 8 ? 4u : 1u) : flag || color ? 1u : 0u;
                    // Each taken back edge charges 32 cycles. Three rows contribute 3 * 31 column edges and two row edges.
                    constexpr unsigned recordEdges = GA2_DISC_IS(EIGOU_1) ? 31+3+1312+5+95 : 15+2+1124+4+95;
                    // Taken memset edges by self mod 16, then 3 * 31 inner and 2 outer edges.
                    constexpr unsigned fillEdges[2][4] = {{4592,4592,168,4578}, {331,5416,5259,5416}};
                    // Aligned clears use SQ pairs, then SD and byte tails. Others use SB throughout.
                    const unsigned clearEdges = i < 16 ? (i ? 255 + 31 : 7) : (i % 16 ? 63 + 14 : 1 + 1 + 6);
                    const unsigned loops = saveReset ? saveEdges : clear ? clearEdges : fill ? fillCheckpoints(i) : effect ? fillEdges[GA2_DISC_IS(EIGOU_1)][i % 4] + 95u -
                                                (i == 14 ? 90u : i == 15 ? 32u : 0u) :
                                           block ? (i >= 14 ? i - 13 : entry.id == 1743 ? (earlyBlend ? 33u : 38u) : 3u) :
                                           entry.id == 1825 ? (i == 9 ? 4u : 15u) : visibility ? partEdges[i % 8] : draw ? (i >= 12 && calls ? (i == 22 ? 4u : 31u) + 488u : 0u) :
                                           entry.id == 1561 ? recordEdges : entry.id == 6784 ? 7+2+31 : range ? (i % 8 ? i % 8 - 1u : 0u) : particles ? 3u : entry.id == 6725 ? 2u : 0u;
                    changeColor = color && i >= 6;
                    redirectFlag = flag && i >= 5;
                    PS2Runtime original, replacement;
                    R5900Context stock{}, native{};
                    std::memset(left.data(), 0x7d ^ i, left.size());
                    seedStatic(entry.id, i, stock, left.data());
                    stock.pc = entry.pc;
                    std::memcpy(&native, &stock, sizeof(stock));
                    right = left;
                    original.eeScheduler().reset(left.data(), stock);
                    replacement.eeScheduler().reset(right.data(), native);
                    original.eeScheduler().requestStop();
                    replacement.eeScheduler().requestStop();
                    std::vector<StaticPoint> a, b;
                    if (saveReset || clear || effect || merge || draw)
                    {
                        a.reserve(loops + calls);
                        b.reserve(loops + calls);
                    }
                    ::ga2::g_arena = left.data();
                    points = &a;
                    unsigned fills = 0, cleared = 0;
                    auto runFill = [&](uint32_t resume) {
                        if (stock.pc != kAddr_Libc_memset || static_cast<uint32_t>(_mm_cvtsi128_si64(stock.r[31])) != resume)
                            return false;
                        ++fills;
                        kSceneMemset(left.data(), &stock, &original);
                        while (stock.pc != resume && a.size() < loops + calls)
                        {
                            auto offset = stock.pc - kAddr_Libc_memset;
                            if (offset != 0x3c && offset != 0x60 && offset != 0x9c) return false;
                            recordStatic(original, &stock);
                            kSceneMemset(left.data(), &stock, &original);
                        }
                        return stock.pc == resume;
                    };
                    for (unsigned pass = 0; pass < (fill ? loops + 1u : (saveReset || effect || clear) ? loops + calls + 1u : merge ? loops + 1u : 40u) && stock.pc != kReturn; ++pass)
                    {
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
                        if (draw && pass)
                        {
                            const uint32_t resume = entry.pc + (shape < 2 ? 0xb8 : shape == 6 || shape == 7 ? 0x7c : 0x90);
                            if (pass != 1 || stock.pc != kAddr_Axl_NextRandomFromGlobalState ||
                                static_cast<uint32_t>(_mm_cvtsi128_si64(stock.r[31])) != resume)
                                break;
                            kSceneRandom(left.data(), &stock, &original);
                            for (unsigned n = 0; n < loops && stock.pc != resume; ++n)
                            {
                                if (stock.pc != kAddr_Rng_Next + 0x20 && stock.pc != kAddr_Rng_Next + 0x48)
                                    break;
                                recordStatic(original, &stock);
                                kSceneNext(left.data(), &stock, &original);
                            }
                            if (stock.pc != resume)
                                break;
                        }
                        else
#endif
                        if (saveReset && stock.pc == kAddr_Game_ClearBlock100And20)
                        {
                            const auto resume = entry.pc + (cleared ? 0x58u : 0x3cu);
                            if (++cleared > records + 1 || static_cast<uint32_t>(_mm_cvtsi128_si64(stock.r[31])) != resume)
                                break;
                            for (auto offset : {0x1cu, 0x2cu})
                            {
                                kSceneClear(left.data(), &stock, &original);
                                if (stock.pc != kAddr_Libc_memset) break;
                                recordStatic(original, &stock);
                                if (!runFill(kAddr_Game_ClearBlock100And20 + offset)) break;
                            }
                            if (stock.pc != kAddr_Game_ClearBlock100And20 + 0x2cu) break;
                            kSceneClear(left.data(), &stock, &original);
                            if (stock.pc != resume) break;
                        }
                        else if ((effect || clear) && stock.pc == kAddr_Libc_memset)
                        {
                            constexpr uint32_t returns[] = {0x28,0x38,0x48,0x5c};
                            if (fills >= calls) break;
                            if (!runFill(entry.pc + (clear ? 0x1cu + 0x10u * fills : returns[fills]))) break;
                        }
                        else if (visibility && pass)
                        {
                            const uint32_t resume = entry.pc + 0x34;
                            if (pass != 1 || stock.pc != kAddr_Cg_SetVisible ||
                                static_cast<uint32_t>(_mm_cvtsi128_si64(stock.r[31])) != resume)
                                break;
                            kSceneCall1890(left.data(), &stock, &original);
                            for (unsigned n = 0; n < loops && stock.pc != resume; ++n)
                            {
                                if (stock.pc != kAddr_Cg_SetVisible + (i < 8 ? 0xd0u : 0x80u))
                                    break;
                                recordStatic(original, &stock);
                                kSceneCall1890(left.data(), &stock, &original);
                            }
                            if (stock.pc != resume)
                                break;
                        }
                        else if (!saveReset && !clear && !fill && !effect && !block && !merge && entry.id != 1825 && pass && stock.pc != entry.pc + (range ? 0x60u : 0x20u))
                        {
                            uint32_t floatReturn = 0;
                            if (scene && pass == 1 && stock.pc == bytePC)
                                floatReturn = 0x20;
                            else if (scene && pass == 2 && stock.pc == recordPC)
                                floatReturn = i % 8 < 4 ? 0x34 : earlyBlend ? 0x50 : 0x60;
                            else if (current && stock.pc == recordPC)
                                floatReturn = earlyBlend ? 0x28 : (pass == 1 && (i % 8 < 3 || i % 8 == 7)) ? 0x38 : 0x58;
                            else if ((scene || current) && pass == calls && stock.pc == kAddr_Common_GetTableFloat)
                                floatReturn = scene ? (earlyBlend ? 0x9c : 0xb8) : (earlyBlend ? 0x64 : 0x94);
                            const uint32_t offset = (scene || current) ? floatReturn : range ? 0x1cu : compare ? (pass == 1 ? 0x28u : pass == 2 ? 0x3cu : 0x48u) :
                                                    ready ? (pass == 1 ? 0x28u : 0x34u) :
                                                    axl ? (pass == 1 ? (i & 2 ? 0x40u : 0x50u) : 0x58u) :
                                                    sdk ? 0x2cu : flag ? 16u : particles ? 0x34u : 0x3cu;
                            const uint32_t resume = entry.pc + offset;
                            if (static_cast<uint32_t>(_mm_cvtsi128_si64(stock.r[31])) != resume)
                                break;
                            if (floatReturn && stock.pc == bytePC)
                                kSceneCallByte(left.data(), &stock, &original);
                            else if (floatReturn && stock.pc == recordPC)
                                kSceneCallRecord(left.data(), &stock, &original);
                            else if (floatReturn && stock.pc == kAddr_Common_GetTableFloat)
                                kSceneCallFloat(left.data(), &stock, &original);
                            else if (range && pass == 1 && stock.pc == kAddr_Axl_GetStateWord40)
                                kSceneCall4665(left.data(), &stock, &original);
                            else if (compare && pass == 1 && stock.pc == bytePC)
                                kSceneCallByte(left.data(), &stock, &original);
                            else if (((compare && pass == 2) || (ready && pass == 1)) && stock.pc == kAddr_Common_GetTableWord)
                                kSceneCallTable(left.data(), &stock, &original);
                            else if (((compare && pass == 3) || (ready && pass == 2)) && stock.pc == kAddr_Common_SeekStream)
                                kSceneCallSeek(left.data(), &stock, &original);
                            else if (axl && stock.pc == kAddr_Axl_SetLow9BitsOfSlotWords)
                                kSceneCall4641(left.data(), &stock, &original);
                            else if (axl && stock.pc == kAddr_Axl_SetStateWord44)
                                kSceneCall4592(left.data(), &stock, &original);
                            else if (sdk && stock.pc == kAddr_Sce_StoreWord4_2000_Clear48)
                                kSceneCall5630(left.data(), &stock, &original);
                            else if (flag && stock.pc == kAddr_Common_SetFlagWordCIfWord4)
                                kSceneCall2834(left.data(), &stock, &original);
                            else if (particles && stock.pc == kAddr_Common_ActivateSlot)
                                kSceneCall3565(left.data(), &stock, &original);
                            else if (color && stock.pc == kAddr_Cg_SetColor)
                                kSceneCall3736(left.data(), &stock, &original);
                            else
                                break;
                            if (stock.pc != resume)
                                break;
                        }
                        entry.stock(left.data(), &stock, &original);
                        if (stock.pc != kReturn)
                            recordStatic(original, &stock);
                    }
                    ::ga2::g_arena = right.data();
                    if (merge && i < 8)
                    {
                        const ::ga2::gptr<uint32_t> dst(static_cast<uint32_t>(_mm_cvtsi128_si64(native.r[4])));
                        const ::ga2::gptr<const uint32_t> src(static_cast<uint32_t>(_mm_cvtsi128_si64(native.r[5])));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                        Game_MergeSceneRecordFlags(dst, src);
#else
                        Game_MergeSceneSaveLoadRecords(dst, src);
#endif
                        GA2T_CHECK(left == right);
                        std::memset(right.data(), 0x7d ^ i, right.size());
                        R5900Context initial{};
                        seedStatic(entry.id, i, initial, right.data());
                    }
                    points = &b;
                    auto previous = ::ga2::abi::g_checkpointService;
                    ::ga2::abi::g_checkpointService = &recordStatic;
                    entry.native(right.data(), &native, &replacement);
                    ::ga2::abi::g_checkpointService = previous;
                    points = nullptr;
                    bool same = (!saveReset || (cleared == records + 1 && fills == 2 * cleared)) &&
                                (!(effect || clear) || fills == calls) && a.size() == calls + loops && stock.pc == kReturn && !stock.in_delay_slot && left == right &&
                                !std::memcmp(&stock, &native, sizeof(stock)) && a.size() == b.size() &&
                                original.eeScheduler().eeCycleCount() == loops * 32u + calls * 8u &&
                                original.eeScheduler().eeCycleCount() == replacement.eeScheduler().eeCycleCount();
                    size_t edge = 0;
                    for (; edge < a.size() && edge < b.size(); ++edge)
                    {
                        const auto &x = a[edge], &y = b[edge];
                        if (std::memcmp(&x.ctx, &y.ctx, sizeof(stock)) || x.cycles != y.cycles ||
                            x.saveState != y.saveState || x.rng != y.rng || x.region != y.region || x.low != y.low || x.frame != y.frame ||
                            x.range != y.range || x.table != y.table || x.slots != y.slots || x.scratch != y.scratch || x.state != y.state)
                        {
                            same = false;
                            break;
                        }
                    }
                    if (!same)
                    {
                        std::fprintf(stderr, "%s C%05u case %u edge %zu of %zu/%zu RAM %d branch %x/%x\n",
                                     GA2_DISC_NAME, entry.id, i, edge, a.size(), b.size(), left == right,
                                     stock.branch_pc, native.branch_pc);
                        const auto &x = edge < a.size() ? a[edge].ctx : stock;
                        const auto &y = edge < b.size() ? b[edge].ctx : native;
                        for (unsigned r = 1; r < 32; ++r)
                            if (std::memcmp(&x.r[r], &y.r[r], sizeof(x.r[r])))
                                std::fprintf(stderr, "r%u %llx/%llx\n", r, _mm_cvtsi128_si64(x.r[r]),
                                             _mm_cvtsi128_si64(y.r[r]));
                    }
                    GA2T_CHECK(same);
                    ++comparisons;
                    edges += a.size();
                }
            }
            ::ga2::g_arena = saved;
            const int failures = ::ga2test::counters().failures - before;
            std::fprintf(stderr, "%s static entries: %zu stock comparisons, %zu checkpoints, %d failed\n",
                         GA2_DISC_NAME, comparisons, edges, failures);
            return failures;
        }
        GA2T_REGISTER(runStaticReferences);
    }
}
GA2_END_DISC_NS
