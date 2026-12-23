// t216 tests: _sceMpegNextHeader (C05329) against a scripted IPU (replay): every IPU access of the loop and of the
// header readers it calls must be the next entry of the script (the header scripts as in w_t205_mpeg_tests.cpp and
// w_t207_io_tests.cpp). Not reachable here: the abort flag being set while the loop skips to a start code (only an
// interrupt writes it there).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t207.h"
#include "w_t191_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace mpeg216
    {
        using namespace t194test;

        constexpr uint32_t kDec = 0x00600000u, kOwner = 0x00602000u, kTable = 0x00603000u, kEvent = 0x002bfd00u;
        constexpr uint32_t kCmd = 0x10002000u, kCtrl = 0x10002010u, kBp = 0x10002020u;
        constexpr uint64_t kFirst = 0x1122334455667788ull, kSecond = 0x99aabbccddeeff00ull;

        Effect wide(uint32_t address, uint64_t value)
        {
            Effect e = L(address, static_cast<uint32_t>(value));
            e.bytes = 8u;
            e.lo = value;
            return e;
        }
        // one IPU command and the word it leaves in the bit buffer
        void command(std::vector<Effect> &script, uint32_t word, uint64_t answer)
        {
            append(script, {L(kCtrl, 0u), S(kCmd, word), wide(kCmd, answer)});
        }
        void next(std::vector<Effect> &script, uint32_t bits, uint32_t left) { command(script, 0x40000000u | bits, left); }
        // the alignment step with the bit position `position`
        void aligned(std::vector<Effect> &script, uint32_t position = 0u)
        {
            append(script, {L(kCtrl, 0u), L(kBp, position)});
        }

        void seed(World &world, uint32_t cached)
        {
            seedPrinter(world.runtime);
            std::memset(mem(kDec), 0x6b, 0x900u);
            put32(kDec + 0xcu, 1u);
            put32(kDec + 0x828u, 0u);
            put32(kDec + 0x848u, cached);
            put32(kDec + 0x84cu, 0x20u);
            put32(kDec + 0x878u, 0u);
            put32(kDec + 0x868u, kOwner);
            std::memset(mem(kTable), 0, 0x1000u);
            put32(kOwner + 0x40u, kTable);
            put32(kTable + 0x858u, 1u);
            put32(kTable + 0x14cu, 1u);
        }

        int32_t run(World &world, const std::vector<Effect> &script)
        {
            int32_t result = 1234;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                GA2T_CHECK(world.replay(script, [&] {
                    result = static_cast<int32_t>(
                        enter<&_sceMpegNextHeader>(kAddr__sceMpegNextHeader, c, rt, {kDec}));
                }));
            });
            return result;
        }

        void skipCases()
        {
            { // the sequence end code right away
                World world;
                seed(world, 0x000001b7u);
                std::vector<Effect> script;
                aligned(script);
                next(script, 0x20u, 0u);
                GA2T_CHECK(run(world, script) == 0);
            }
            { // no start code: the position is aligned (5 bits), then bytes are skipped until one is there
                World world;
                seed(world, 0x12345678u);
                std::vector<Effect> script;
                aligned(script, 3u);
                next(script, 5u, 0x23456789u);
                next(script, 8u, 0x000002b7u);
                next(script, 8u, 0x000001b7u);
                next(script, 0x20u, 0u);
                GA2T_CHECK(run(world, script) == 0);
            }
            // other start codes (an extension, user data, a slice) are passed over
            for (const uint32_t code : {0x000001b5u, 0x000001b2u, 0x00000101u})
            {
                World world;
                seed(world, code);
                std::vector<Effect> script;
                aligned(script);
                next(script, 0x20u, 0x000001b7u);
                aligned(script);
                next(script, 0x20u, 0u);
                GA2T_CHECK(run(world, script) == 0);
            }
        }

        void pictureCases()
        {
            for (const bool callback : {false, true})
            {
                World world;
                seed(world, 0x00000100u);
                put32(kDec + 0x160u, 0x55u);
                put32(kDec + 0x85cu, 100u);
                put32(kDec + 0x860u, 50u);
                put32(kDec + 0x864u, 7u);
                std::vector<Effect> script;
                aligned(script);
                next(script, 0x20u, 5u << 22);          // temporal reference 5
                command(script, 0x4000000au, 1u << 29); // picture type 1
                command(script, 0x40000003u, 0x1234u << 16);
                command(script, 0x40000010u, 0u); // no extra information
                command(script, 0x40000001u, 0x00000100u);
                append(script, {L(kCtrl, 0u), L(kBp, 0x40u)});
                if (callback)
                {
                    put32(kTable + 5u * 12u + 0xcu, kEvent);
                    put32(kTable + 5u * 12u + 0x10u, 0x105u);
                    // the replay serves the indirect call; what the callback would write into the request comes with it
                    const auto answer = [](uint32_t at, uint64_t value) {
                        ::ga2::diff::MemWrite w;
                        w.addr = at;
                        for (uint32_t i = 0; i < 8u; ++i)
                            w.bytes.push_back(static_cast<uint8_t>(value >> (8u * i)));
                        return w;
                    };
                    Effect e;
                    e.kind = Effect::Call;
                    e.addr = kEvent;
                    e.name = "indirect call";
                    e.args.resize(24u);
                    e.args[0] = kOwner;
                    e.args[1] = kSp - 0xb0u; // the request in the frame
                    e.args[2] = 0x105u;
                    e.writes = {answer(kSp - 0xb0u + 0x10u, kFirst), answer(kSp - 0xb0u + 8u, kSecond)};
                    script.push_back(e);
                }
                GA2T_CHECK(run(world, script) == 1);
                GA2T_CHECK(get32(kDec + 0x160u) == 1u && get32(kDec + 0x1bcu) == 105u);
                GA2T_CHECK(get32(kSp - 0xb0u) == 5u); // the request's type, still in the returned frame
                GA2T_CHECK(get64(kDec + 0x840u) == (callback ? kFirst : ~0ull));
                GA2T_CHECK(get64(kDec + 0x838u) == (callback ? kSecond : ~0ull));
            }
        }

        void groupCases()
        {
            World world;
            seed(world, 0x000001b8u);
            put32(kDec + 0x860u, 9u);
            std::vector<Effect> script;
            aligned(script);
            next(script, 0x20u, 0xaaaaaaaau);
            const uint32_t counts[8]{1u, 5u, 6u, 1u, 6u, 6u, 1u, 1u};
            for (uint32_t i = 0; i < 8u; ++i)
                next(script, counts[i], i == 5u ? 0x80000000u : i == 6u ? 0u : i == 7u ? 0x000001b7u : 0xaaaaaaaau);
            aligned(script); // the group reader's own alignment
            aligned(script);
            next(script, 0x20u, 0u);
            GA2T_CHECK(run(world, script) == 0);
            GA2T_CHECK(get32(kDec + 0x85cu) == 10u && get32(kDec + 0x1b4u) == 1u && get32(kDec + 0x1b8u) == 0u);
        }

        void sequenceCases()
        {
            World world;
            seed(world, 0x000001b3u);
            constexpr uint32_t width = 640u, height = 448u, got30 = 0x12345678u;
            std::vector<Effect> script;
            aligned(script);
            next(script, 0x20u, (width << 20) | (height << 8) | 0x23u);
            next(script, 0x20u, got30 << 2);
            next(script, 0x1eu, 0x80000000u); // an intra matrix from the stream
            next(script, 1u, 0x55555555u);
            append(script, {L(kCtrl, 0u), S(kCmd, 0x50000000u), L(kCtrl, 0u)});
            append(script, {L(kCtrl, 0u), S(kCmd, 0x40000000u), wide(kCmd, 0x80000000u), S(kCmd, 0x40000001u),
                            wide(kCmd, 0x55555555u)});
            append(script, {L(kCtrl, 0u), S(kCmd, 0x58000000u), L(kCtrl, 0u)});
            append(script, {L(kCtrl, 0u), L(kBp, 0u), L(kCtrl, 0u), S(kCmd, 0x40000000u), wide(kCmd, 0x000001b7u)});
            aligned(script);
            next(script, 0x20u, 0u);
            GA2T_CHECK(run(world, script) == 0);
            GA2T_CHECK(get32(kDec + 0x134u) == width && get32(kDec + 0x138u) == height);
        }
    }

    int runW216Mpeg()
    {
        const int before = ::ga2test::counters().failures;
        mpeg216::skipCases();
        mpeg216::pictureCases();
        mpeg216::groupCases();
        mpeg216::sequenceCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW216Mpeg);
} // namespace tests
GA2_END_DISC_NS
