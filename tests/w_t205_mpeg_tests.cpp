// t205 tests: _slice0 (C05296) and _pictureHeader (C05321) against a scripted IPU (replay): every IPU and DMA access
// must be the next entry of the script. Expected values from the instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t191_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace mpeg205
    {
        using namespace t194test;

        constexpr uint32_t kDec = 0x00600000u, kPicture = 0x00602000u, kDest = 0x00700000u, kBase = 0x00710000u;
        constexpr uint32_t kCmd = 0x10002000u, kCtrl = 0x10002010u, kBp = 0x10002020u, kTop = 0x10002030u;
        constexpr uint32_t kWidth = 10u;

        Effect wide(uint32_t address, uint64_t value)
        {
            Effect e = L(address, static_cast<uint32_t>(value));
            e.bytes = 8u;
            e.lo = value;
            return e;
        }
        void command(std::vector<Effect> &script, uint32_t word, uint64_t answer)
        {
            append(script, {L(kCtrl, 0u), S(kCmd, word), wide(kCmd, answer)});
        }
        void seed(World &world, uint32_t cached)
        {
            seedPrinter(world.runtime);
            std::memset(mem(kDec), 0, 0x1000u);
            put32(kDec + 0xcu, 1u);
            put32(kDec + 0x13cu, kWidth);
            put32(kDec + 0x848u, cached);
            put32(kDec + 0x84cu, 0x20u);
            putText(kData_StrSliceRange_t202, "r %d");
            putText(kData_StrSliceError_t202, "slice");
            putText(kData_Str_MbIncrement_t198, "increment");
            putText(kData_Str_MpegSliceError_t205, "slice0");
        }
        // the slice header: aligned already, the header bits, no extra bytes, then the first address increment (1)
        std::vector<Effect> sliceHeader()
        {
            std::vector<Effect> script{L(kCtrl, 0u), L(kBp, 0x40u)};
            command(script, 0x40000020u, 0x98000000u); // quantiser code 19
            command(script, 0x40000005u, 0u);
            command(script, 0x40000001u, 0u);
            append(script, {L(kCtrl, 0u), S(kCmd, 0x30000000u), wide(kCmd, 1u), L(kBp, 0u), wide(kTop, 0u)});
            return script;
        }

        struct Out
        {
            int32_t result = 1234;
        };
        Out slice(World &world, const std::vector<Effect> &script, int32_t limit)
        {
            Out out;
            t191test::PrintSpy spy(world.runtime);
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                GA2T_CHECK(world.replay(script, [&] {
                    out.result = static_cast<int32_t>(enter<&_slice0>(
                        kAddr__slice0, c, rt, {kDec, static_cast<uint64_t>(static_cast<int64_t>(limit))}));
                }));
            });
            return out;
        }

        void sliceCases()
        {
            { // not a slice start code: the header's result is passed through
                World world;
                seed(world, 0x000001b0u);
                put32(kDec + 0x12cu, 0x55u);
                const std::vector<Effect> script{L(kCtrl, 0u), L(kBp, 0x40u)};
                GA2T_CHECK(slice(world, script, 100).result == 2);
                GA2T_CHECK(get32(kDec + 0x12cu) == 0u);
            }
            // slice code 1 puts the first macroblock at address 0
            for (const int32_t limit : {0, -5})
            {
                World world;
                seed(world, 0x00000101u);
                put32(kDec + 0x12cu, 0x55u);
                put32(kDec + 0x6dcu, 0x55u);
                GA2T_CHECK(slice(world, sliceHeader(), limit).result == 0);
                GA2T_CHECK(get32(kDec + 0x12cu) == 0u && get32(kDec + 0x6dcu) == 0x55u);
            }
            // the IPU reports an error after the header: 2
            for (const bool negative : {false, true})
            {
                World world;
                seed(world, 0x00000101u);
                put32(kDec + 0x820u, 1u);
                put32(kDec + 0x6dcu + 0x140u, 0x55u);
                std::vector<Effect> script = sliceHeader();
                append(script, {L(kCtrl, 0u), L(0x1000b020u, 0u), L(kBp, 0x25u),
                                wide(kTop, negative ? 0x8000000000001234ull : 0x1234ull), L(kCtrl, 0x4000u)});
                // _sceMpegErrorBdec: resets the IPU and stops the DMA channel from it (no owner: no callbacks)
                append(script, {S(kCtrl, 0x40000000u), L(0x1000f520u, 0u), S(0x1000f590u, 0x10000u), S(0x1000b000u, 0u),
                                L(0x1000f520u, 0x10000u), S(0x1000f590u, 0u), S(0x1000b020u, 0u)});
                GA2T_CHECK(slice(world, script, 1).result == 2);
                GA2T_CHECK(get32(kDec + 0x6dcu + 0x140u) == 0u);
                GA2T_CHECK(get32(kDec + 0x848u) == 0x1234u);
                GA2T_CHECK(get32(kDec + 0x84cu) == (negative ? 27u : 32u));
            }
            { // the macroblock type cannot be decoded: 1
                World world;
                seed(world, 0x00000101u);
                put32(kDec + 0x160u, 1u);
                put32(kDec + 0x184u, 1u);
                std::vector<Effect> script = sliceHeader();
                append(script, {L(kCtrl, 0u), L(0x1000b020u, 0u), L(kBp, 0u), wide(kTop, 0x1234u), L(kCtrl, 0u)});
                append(script, {L(kCtrl, 0xffffffffu), S(kCtrl, 0xf9ffffffu), L(kCtrl, 0u), S(kCmd, 0x34000000u),
                                wide(kCmd, 0u), L(kBp, 0x20u), wide(kTop, 0x13579u)});
                GA2T_CHECK(slice(world, script, 1).result == 1);
                GA2T_CHECK(get32(kDec + 0x12cu) == 0u);
                GA2T_CHECK(get32(kDec + 0x820u) == 0u);
            }
            { // one intra macroblock of a field picture, at address 0, up to the limit 1
                World world;
                seed(world, 0x00000101u);
                put32(kDec + 0x160u, 1u);
                put32(kDec + 0x184u, 1u);
                put32(kDec + 0x1e0u, kPicture);
                put32(kPicture, kBase);
                put32(kPicture + 0x10u, 3u);
                put32(kDec + 0x5a4u, kDest);
                put32(kDec + 0x6d0u, 0x55u);
                put32(kDec + 0x6d4u, 0x55u);
                put32(kDec + 0x6d8u, 0x55u);
                std::vector<Effect> script = sliceHeader();
                append(script, {L(kCtrl, 0u), L(0x1000b020u, 0u), L(kBp, 0u), wide(kTop, 0x1234u), L(kCtrl, 0u)});
                // _decMB0: the type answer 1 (intra), then the block decode into the current buffer
                append(script, {L(kCtrl, 0u), S(kCtrl, 0x01000000u), L(kCtrl, 0u), S(kCmd, 0x34000000u),
                                wide(kCmd, 0x00050001u), L(kBp, 0x20u), wide(kTop, 0x13579u)});
                append(script, {S(0x1000b010u, kDest), S(0x1000b020u, 0x30u), S(0x1000b000u, 0x100u), L(kCtrl, 0u),
                                S(kCmd, 0x28000000u | 0x04000000u | (19u << 16u))});
                append(script, {L(0x1000d400u, 0u)}); // _motionComp0 waits for the scratchpad channel
                GA2T_CHECK(slice(world, script, 1).result == 0);
                GA2T_CHECK(get32(kDec + 0x820u) == 1u);
                GA2T_CHECK(get32(kDec + 0x6d0u) == 1u && get32(kDec + 0x6d4u) == 0u && get32(kDec + 0x6d8u) == 0u);
                GA2T_CHECK(get32(kDec + 0x6c8u) == kBase);
                GA2T_CHECK(get32(kDec + 0x12cu) == 0u);
            }
        }

        // ---------------------------------------------------------------- C05321
        struct Field
        {
            uint32_t bits, value;
        };
        void headerCases()
        {
            struct Case
            {
                uint32_t reference, type, extra; // extra information bytes
                uint32_t base, highest, seen;    // +0x85c, +0x860, +0x864
                uint32_t order, newHighest, newSeen;
            };
            const Case cases[] = {
                {0u, 1u, 0u, 100u, 50u, 7u, 100u, 100u, 7u},
                {5u, 1u, 0u, 100u, 200u, 7u, 105u, 200u, 0u},
                {5u, 2u, 2u, 100u, 0u, 7u, 105u, 105u, 0u},
                {5u, 3u, 1u, 100u, 0u, 7u, 105u, 105u, 7u},
                {0x3ffu, 4u, 0u, 0x7ffffff0u, 0u, 7u, 0x800003efu, 0u, 0u},
                {1u, 3u, 0u, 0xfffffff0u, 0xffffffffu, 1u, 0xfffffff1u, 0xffffffffu, 1u},
            };
            for (const Case &k : cases)
            {
                std::vector<Field> fields{{10u, k.reference}, {3u, k.type}, {16u, 0x1234u}};
                if (k.type == 2u || k.type == 3u)
                {
                    fields.push_back({1u, 1u});
                    fields.push_back({3u, 5u});
                }
                if (k.type == 3u)
                {
                    fields.push_back({1u, 0u});
                    fields.push_back({3u, 6u});
                }
                // the cached word before each access carries the value it takes, at the top
                const auto top = [](const Field &f) { return static_cast<uint32_t>(f.value) << (32u - f.bits); };
                std::vector<uint32_t> words;
                for (const Field &f : fields)
                    words.push_back(top(f));
                std::vector<Effect> script;
                std::vector<uint32_t> commands;
                for (const Field &f : fields)
                    commands.push_back(0x40000000u | f.bits);
                for (uint32_t i = 0; i < k.extra; ++i)
                {
                    words.push_back(0x80000000u); // another byte follows
                    commands.push_back(0x40000001u);
                    words.push_back(0u); // what the flush leaves
                    commands.push_back(0x40000008u);
                }
                words.push_back(0u); // no more bytes
                commands.push_back(0x40000001u);
                words.push_back(0x00000100u); // after it: a start code that ends the extension data
                for (size_t i = 0; i < commands.size(); ++i)
                    command(script, commands[i], words[i + 1u]);
                append(script, {L(kCtrl, 0u), L(kBp, 0x40u)});

                World world;
                seed(world, words[0]);
                put32(kDec + 0x85cu, k.base);
                put32(kDec + 0x860u, k.highest);
                put32(kDec + 0x864u, k.seen);
                for (uint32_t at = 0x160u; at <= 0x170u; at += 4u)
                    put32(kDec + at, 0x55u);
                int32_t result = 1234;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    GA2T_CHECK(world.replay(script, [&] {
                        result = static_cast<int32_t>(
                            enter<&_pictureHeader>(kAddr__pictureHeader, c, rt, {kDec}));
                    }));
                });
                GA2T_CHECK(get32(kDec + 0x160u) == k.type);
                const bool forward = k.type == 2u || k.type == 3u, backward = k.type == 3u;
                GA2T_CHECK(get32(kDec + 0x164u) == (forward ? 1u : 0x55u));
                GA2T_CHECK(get32(kDec + 0x168u) == (forward ? 5u : 0x55u));
                GA2T_CHECK(get32(kDec + 0x16cu) == (backward ? 0u : 0x55u));
                GA2T_CHECK(get32(kDec + 0x170u) == (backward ? 6u : 0x55u));
                GA2T_CHECK(get32(kDec + 0x1bcu) == k.order);
                GA2T_CHECK(get32(kDec + 0x860u) == k.newHighest);
                GA2T_CHECK(get32(kDec + 0x864u) == k.newSeen);
                GA2T_CHECK(static_cast<uint32_t>(result) == k.newHighest);
            }
        }
    }

    int runW205Mpeg()
    {
        using namespace mpeg205;
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        sliceCases();
        headerCases();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW205Mpeg);
}
GA2_END_DISC_NS
