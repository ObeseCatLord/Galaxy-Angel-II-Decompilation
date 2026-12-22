// t193: _dispRefImage (C05270) and _dispRefImageField (C05271). Device model: the copy path is _cpr8, whose scratchpad DMA
// (D8/D9) the runtime completes at the start write; the colour conversion path runs Sce_MpegColorConvert_C05275 on the live
// IPU model below 0x400 macroblocks (see w_t186_sdk_tests.cpp). The decoder's callbacks (error message: event 0; the
// conversion: events 2, 4, 3) are guest functions of the test, entered from a table at owner+0x40. Expected values follow
// the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t193.h"
#include "w_t193_support.h"

#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
void Libc_EmitDiagnosticMemoryEntry();

namespace tests
{
    using ::ga2::gptr;
    using namespace t193test;

    namespace
    {
        constexpr uint32_t kDec193 = 0x00650000u, kReqA193 = 0x00652000u, kReqB193 = 0x00652100u, kOwn193 = 0x00653000u,
                           kTable193 = 0x00653100u, kCallback193 = 0x002bfbc0u, kSrcA193 = 0x00200000u,
                           kSrcB193 = 0x00210000u, kDst193 = 0x00400000u;

        struct Seen193
        {
            std::vector<uint32_t> events, widths;
            std::string message;
        };
        Seen193 g_seen193;
        void callback193(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t event = static_cast<uint32_t>(get(*ctx, 5u));
            g_seen193.events.push_back(get32(event));
            g_seen193.widths.push_back(get32(kReqA193 + 0x10u));
            if (get32(event) == 0u)
                g_seen193.message = reinterpret_cast<const char *>(mem(get32(event + 4u)));
            set(*ctx, 2u, 0x1230u + get32(event));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void put64m(uint32_t at, uint64_t value)
        {
            put32(at, static_cast<uint32_t>(value));
            put32(at + 4u, static_cast<uint32_t>(value >> 32u));
        }

        // A request: 16x16 picture of one macroblock row and two columns, flag fields that pack to 0x2e9 | field40.
        void seedRequest193(uint32_t request, uint32_t source, uint64_t time, uint32_t tag)
        {
            std::memset(mem(request), 0, 0x100u);
            put32(request, source);
            put32(request + 4u, 16u);
            put32(request + 8u, 16u);
            put32(request + 0xcu, 1u);
            put32(request + 0x10u, 2u);
            put64m(request + 0x18u, time);
            put64m(request + 0x20u, 0x1111111100000000ull + tag);
            put32(request + 0x28u, 1u);
            for (const auto &field : {std::pair<uint32_t, uint32_t>{0x2cu, 1u}, {0x30u, 1u}, {0x34u, 2u}, {0x38u, 1u},
                                      {0x3cu, 1u}, {0x40u, 1u}})
                put32(request + field.first, field.second);
            for (uint32_t o = 0x44u; o <= 0x60u; o += 4u)
                put32(request + o, tag + o);
        }

        void seedDecoder193(World &world)
        {
            seedPrinter(world.runtime);
            for (uint32_t offset : {0u, 0x14u, 0x4cu}) // the formatter's in-memory emitter, which sceSnprintf enters
                world.runtime.registerFunction(kFormatter + 0xd18u + offset,
                                               &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>);
            world.runtime.registerFunction(kCallback193, &callback193);
            g_seen193 = {};
            std::memset(mem(kDec193), 0, 0x1000u);
            std::memset(mem(kOwn193), 0, 0x200u);
            put32(kOwn193 + 0x40u, kTable193);
            for (uint32_t id : {0u, 2u, 3u, 4u})
                put32(kTable193 + 12u * id + 0xcu, kCallback193);
            put32(kDec193 + 8u, 1u);
            put32(kDec193 + 0xcu, 1u);
            put32(kDec193 + 0xecu, kDst193);
            put32(kDec193 + 0xf0u, 32u);
            put32(kDec193 + 0xf4u, 32u);
            put32(kDec193 + 0xf8u, 4u); // _cpr8's second pass starts 4 * 0xc0 bytes further
            put32(kDec193 + 0x128u, 0x12345u);
            put32(kDec193 + 0x868u, kOwn193);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kData_Arr_DispRate_t193 + 4u * i, 0x80000000u + i);
            for (uint32_t i = 0; i < 0x800u; ++i)
            {
                mem(kSrcA193)[i] = static_cast<uint8_t>(i * 7u + 1u);
                mem(kSrcB193)[i] = static_cast<uint8_t>(i * 5u + 3u);
            }
            std::memset(mem(kDst193), 0xee, 0x800u);
            putText(kData_Str_DispImageSize_t193, "s %d x %d");
        }

        // _cpr8 with a width copies in two passes of one row each: a block to the destination, the next block 0x300 on.
        bool twoPasses193(uint32_t source, uint32_t block)
        {
            return std::memcmp(mem(kDst193), mem(source), block) == 0 &&
                   std::memcmp(mem(kDst193 + 0x300u), mem(source + block), block) == 0 &&
                   mem(kDst193)[0x300u + block] == 0xeeu && (block == 0x300u || mem(kDst193)[block] == 0xeeu);
        }
        bool onePass193(uint32_t source) // no width: one pass of one row, both columns
        {
            return std::memcmp(mem(kDst193), mem(source), 0x300u) == 0 && mem(kDst193)[0x300u] == 0xeeu;
        }
        bool untouched193() { return mem(kDst193)[0] == 0xeeu; }
    }

    int runW193DispImage()
    {
        const int before = counters().failures;
        struct Case
        {
            uint32_t timed;       // dec+0x8c
            uint64_t time;        // request+0x18
            uint32_t count;       // dec+0x98
            uint32_t duration;    // dec+0xa0
            uint32_t odd;         // dec+0x9c
            uint32_t given;       // dec+0x108
            uint64_t givenTime;   // dec+0x100
            uint64_t outTime;     // own+0x10
            uint32_t oddAfter;
        };
        constexpr uint64_t kNone = ~uint64_t{0};
        const Case cases[]{
            {0u, kNone, 100u, 3u, 1u, 0u, 0u, kNone, 1u},                      // not timed: the request's time as it is
            {1u, 0x500000005ull, 100u, 3u, 1u, 0u, 0u, 0x500000005ull, 1u},    // timed, a time given
            {1u, kNone, 0x80000000u, 3u, 1u, 0u, 0u, kNone, 1u},               // no time, no count
            {1u, kNone, 100u, 3u, 1u, 0u, 0u, 111u, 2u},                       // 100 + 21 / 2 + 1
            {1u, kNone, 100u, 4u, 1u, 0u, 0u, 114u, 1u},                       // even duration: 100 + 28 / 2
            {1u, kNone, 100u, 0xffffffffu, 1u, 0u, 0u, 97u, 2u},               // duration -1: 100 - 4 + 1
            {0u, 9u, 100u, 3u, 1u, 2u, 0x600000006ull, 0x600000006ull, 1u},    // the decoder's time wins
            {0u, 9u, 100u, 3u, 1u, 2u, kNone, 9u, 1u},                         // ... unless negative
        };
        for (const Case &c : cases)
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            seedDecoder193(world);
            seedRequest193(kReqA193, kSrcA193, c.time, 0x1000u);
            put32(kDec193 + 0x8cu, c.timed);
            put64m(kDec193 + 0x90u, 7u);
            put32(kDec193 + 0x98u, c.count);
            put32(kDec193 + 0x9cu, c.odd);
            put32(kDec193 + 0xa0u, c.duration);
            put32(kDec193 + 0x108u, c.given);
            put64m(kDec193 + 0x100u, c.givenTime);
            uint64_t result = 99u;
            onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                result = enter<&_dispRefImage>(kAddr__dispRefImage, ctx, rt, {kDec193, kReqA193});
                GA2T_CHECK(get(ctx, 29u) == kSp);
            });
            GA2T_CHECK(result == 1u);
            GA2T_CHECK(get64Frame(kOwn193 + 0x10u) == c.outTime);
            GA2T_CHECK(get32(kDec193 + 0x98u) == static_cast<uint32_t>(c.outTime));
            GA2T_CHECK(get32(kDec193 + 0x9cu) == c.oddAfter);
            const bool taken = c.given == 2u && c.givenTime != kNone;
            GA2T_CHECK(get32(kDec193 + 0x108u) == (taken ? 0u : c.given));
            GA2T_CHECK(get64Frame(kDec193 + 0x100u) == (taken ? kNone : c.givenTime));
            GA2T_CHECK(get64Frame(kOwn193 + 0x18u) == 0x1111111100001000ull);
            GA2T_CHECK(get64Frame(kOwn193 + 0x20u) == 0x2e9u);
            GA2T_CHECK(get64Frame(kDec193 + 0xa0u) == 0x80000007ull); // bits 5..8 of 0x2e9, zero-extended
            const uint32_t at[8] = {0xc8u, 0xccu, 0xd0u, 0xd4u, 0xd8u, 0xdcu, 0xe0u, 0xe4u};
            const uint32_t from[8] = {0x44u, 0x48u, 0x4cu, 0x50u, 0x54u, 0x58u, 0x5cu, 0x60u};
            for (unsigned i = 0; i < 8u; ++i)
                GA2T_CHECK(get32(kDec193 + at[i]) == 0x1000u + from[i]);
            GA2T_CHECK(twoPasses193(kSrcA193, 0x180u));
            GA2T_CHECK(get32(kDec193 + 8u) == 2u && get32(kDec193 + 0xc0u) == 0x12345u && get32(kDec193 + 0x834u) == 1u);
            GA2T_CHECK(g_seen193.events.empty());
        }

        // the size check, the request state, the started state and the colour conversion; a negative field sign-extends
        struct Out
        {
            uint32_t width, height, area, state, decState, convert;
            bool fits;
        };
        const Out outs[]{
            {16u, 16u, 0u, 1u, 1u, 0u, true},  {15u, 16u, 0u, 1u, 1u, 0u, false}, {16u, 15u, 0u, 1u, 1u, 0u, false},
            {99u, 0u, 2u, 1u, 1u, 0u, true},   {99u, 0u, 1u, 1u, 1u, 0u, false},  {16u, 16u, 0u, 2u, 1u, 0u, true},
            {16u, 16u, 0u, 1u, 2u, 0u, true},  {16u, 16u, 0u, 1u, 1u, 1u, true},
        };
        for (const Out &o : outs)
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            seedDecoder193(world);
            seedRequest193(kReqA193, o.convert != 0u ? 0xf1700000u : kSrcA193, 5u, 0x1000u);
            put32(kReqA193 + 0x40u, 0xffffffffu);
            put32(kReqA193 + 0x28u, o.state);
            put32(kDec193 + 8u, o.decState);
            put32(kDec193 + 0xc4u, o.convert);
            put32(kDec193 + 0xf0u, o.width);
            put32(kDec193 + 0xf4u, o.height);
            if (o.height == 0u)
                put32(kDec193 + 0xf8u, o.area);
            if (o.convert != 0u)
                put32(kDec193 + 0xecu, 0xf1800040u);
            uint64_t result = 99u;
            onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                result = enter<&_dispRefImage>(kAddr__dispRefImage, ctx, rt, {kDec193, kReqA193});
            });
            GA2T_CHECK(get64Frame(kOwn193 + 0x20u) == 0xffffffffffffffe9ull);
            const bool out = o.fits && o.state == 1u;
            if (o.fits)
            {
                GA2T_CHECK(result == 1u);
                GA2T_CHECK(g_seen193.message.empty());
            }
            else
            {
                GA2T_CHECK(result == 0x1230u);
                GA2T_CHECK(g_seen193.message == "s 16 x 16");
                GA2T_CHECK((g_seen193.events == std::vector<uint32_t>{0u}));
            }
            GA2T_CHECK(get32(kDec193 + 0x834u) == (out ? 1u : 0u));
            GA2T_CHECK(get32(kDec193 + 8u) == (out ? 2u : o.decState));
            GA2T_CHECK(get32(kDec193 + 0xc0u) == (out && o.decState != 2u ? 0x12345u : 0u));
            if (o.convert != 0u)
                GA2T_CHECK((g_seen193.events == std::vector<uint32_t>{2u, 4u, 3u}) && untouched193());
            else
                GA2T_CHECK(!out ? untouched193() : o.height == 0u ? onePass193(kSrcA193) : twoPasses193(kSrcA193, 0x180u));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW193DispImage);

    int runW193DispImageField()
    {
        const int before = counters().failures;
        constexpr uint64_t kNone = ~uint64_t{0};
        struct Case
        {
            uint32_t order, timed;
            uint64_t earlier, later; // request+0x18 of the earlier and later picture
            uint64_t first, second;  // own+0x10 and own+0x28
            uint32_t oddAfter;
        };
        const Case cases[]{
            {2u, 0u, 5u, 6u, 5u, 6u, 1u},
            {1u, 0u, kNone, 0x700000007ull, kNone, 0x700000007ull, 1u},
            {2u, 1u, 0x500000005ull, 6u, 0x500000005ull, 6u, 1u},
            {2u, 1u, kNone, kNone, 111u, 114u, 3u},                 // 100 + 11, then 111 + 3
            {0u, 1u, 0x80000000ull, 9u, 0x80000000ull, 9u, 1u},     // the count is negative: the second time as it is
            {0u, 1u, 40u, kNone, 40u, 44u, 2u},                     // 40 + 1 + 3
        };
        for (const Case &c : cases)
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            seedDecoder193(world);
            const uint32_t earlier = c.order == 2u ? kReqA193 : kReqB193, later = c.order == 2u ? kReqB193 : kReqA193;
            const uint32_t earlierTag = c.order == 2u ? 0x1000u : 0x2000u, laterTag = c.order == 2u ? 0x2000u : 0x1000u;
            seedRequest193(earlier, earlier == kReqA193 ? kSrcA193 : kSrcB193, c.earlier, earlierTag);
            seedRequest193(later, later == kReqA193 ? kSrcA193 : kSrcB193, c.later, laterTag);
            put32(later + 0x40u, 2u); // the later picture's flags differ
            put32(kDec193 + 0x184u, c.order);
            put32(kDec193 + 0x8cu, c.timed);
            put64m(kDec193 + 0x90u, 7u);
            put32(kDec193 + 0x98u, 100u);
            put32(kDec193 + 0x9cu, 1u);
            put32(kDec193 + 0xa0u, 3u);
            uint64_t result = 99u;
            onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                result = enter<&_dispRefImageField>(kAddr__dispRefImageField, ctx, rt, {kDec193, kReqA193, kReqB193});
                GA2T_CHECK(get(ctx, 29u) == kSp);
            });
            const uint64_t bit = c.order == 2u ? 0x40u : 0u;
            GA2T_CHECK(result == 1u);
            GA2T_CHECK(get64Frame(kOwn193 + 0x10u) == c.first && get64Frame(kOwn193 + 0x28u) == c.second);
            GA2T_CHECK(get32(kDec193 + 0x98u) == static_cast<uint32_t>(c.second));
            GA2T_CHECK(get32(kDec193 + 0x9cu) == c.oddAfter);
            GA2T_CHECK(get64Frame(kOwn193 + 0x18u) == 0x1111111100000000ull + earlierTag);
            GA2T_CHECK(get64Frame(kOwn193 + 0x30u) == 0x1111111100000000ull + laterTag);
            GA2T_CHECK(get64Frame(kOwn193 + 0x20u) == (0x2e9u | bit));
            GA2T_CHECK(get64Frame(kOwn193 + 0x38u) == (0x2c9u | bit)); // +0x40 is 2: 0x40 instead of 0x20
            GA2T_CHECK(get64Frame(kDec193 + 0xa0u) == 1u);
            GA2T_CHECK(get32(kDec193 + 0xe0u) == earlierTag + 0x5cu && get32(kDec193 + 0xe4u) == earlierTag + 0x60u);
            GA2T_CHECK(get32(kDec193 + 0xc8u) == earlierTag + 0x44u && get32(kDec193 + 0xccu) == laterTag + 0x48u);
            GA2T_CHECK(get32(kDec193 + 0xd4u) == earlierTag + 0x50u && get32(kDec193 + 0xd8u) == laterTag + 0x54u);
            GA2T_CHECK(get32(kDec193 + 0xd0u) == 0u && get32(kDec193 + 0xdcu) == 0u);
            // the first request's picture, copied with its width doubled, and the width restored
            GA2T_CHECK(twoPasses193(kSrcA193, 0x300u));
            GA2T_CHECK(get32(kReqA193 + 0x10u) == 2u);
            GA2T_CHECK(get32(kDec193 + 8u) == 2u && get32(kDec193 + 0x834u) == 1u);
        }

        struct Out
        {
            uint32_t width, state, other, convert;
            uint64_t result;
        };
        const Out outs[]{
            {15u, 1u, 1u, 0u, 0x1230u},
            {16u, 2u, 1u, 0u, 1u},
            {16u, 1u, 0x80000000u, 0u, 0xffffffff80000000ull},
            {16u, 1u, 1u, 1u, 1u},
        };
        for (const Out &o : outs)
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            seedDecoder193(world);
            seedRequest193(kReqA193, o.convert != 0u ? 0xf1700000u : kSrcA193, 5u, 0x1000u);
            seedRequest193(kReqB193, kSrcB193, 6u, 0x2000u);
            put32(kReqA193 + 0x28u, o.state);
            put32(kReqB193 + 0x28u, o.other);
            put32(kDec193 + 0xf0u, o.width);
            put32(kDec193 + 0xc4u, o.convert);
            if (o.convert != 0u)
                put32(kDec193 + 0xecu, 0xf1800040u);
            uint64_t result = 99u;
            onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                result = enter<&_dispRefImageField>(kAddr__dispRefImageField, ctx, rt, {kDec193, kReqA193, kReqB193});
            });
            GA2T_CHECK(result == o.result);
            GA2T_CHECK(get32(kReqA193 + 0x10u) == 2u);
            GA2T_CHECK(get32(kDec193 + 0x834u) == (o.convert));
            GA2T_CHECK(g_seen193.message == (o.width == 15u ? "s 16 x 16" : ""));
            if (o.convert != 0u)
            {
                GA2T_CHECK((g_seen193.events == std::vector<uint32_t>{2u, 4u, 3u}));
                GA2T_CHECK((g_seen193.widths == std::vector<uint32_t>{4u, 4u, 4u})); // converted with the width doubled
            }
            else
                GA2T_CHECK(untouched193());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW193DispImageField);
}
GA2_END_DISC_NS
