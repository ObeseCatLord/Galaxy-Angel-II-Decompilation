// t212 tests of _sequenceExtension and _sequenceDisplayExtension (C05322, C05332). The IPU is scripted: each read of
// bits is a load of IPU_CTRL, the command store and the 64-bit read of the next word. The cases that report an error run
// with the live IPU model instead (zeros in its input FIFO), because the report goes through indirect calls. Expected
// values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t212.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kDec = 0x00641000u, kCtrl = 0x10002010u, kCmd = 0x10002000u;

        // The diagnostic formatter replaced by a spy: the report is its first argument slot, a doubleword at t0.
        std::vector<uint32_t> &reports212()
        {
            static std::vector<uint32_t> messages;
            return messages;
        }
        void formatter212(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            reports212().push_back(get32(static_cast<uint32_t>(get(*ctx, 8u))));
            set(*ctx, 2u, 0u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void readOnly212()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        // one read of `bits` bits that leaves `next` in the bit buffer
        void read212(std::vector<Effect> &script, uint32_t bits, uint32_t next)
        {
            Effect wide = L(kCmd, next);
            wide.bytes = 8u;
            append(script, {L(kCtrl, 0u), S(kCmd, 0x40000000u | bits), wide});
        }

        void seedDecoder212(uint32_t first)
        {
            std::memset(mem(kDec), 0, 0x1000u);
            put32(kDec + 0x848u, first);
            put32(kDec + 0x84cu, 0x20u);
        }

        void sequenceExtension212()
        {
            struct Case
            {
                uint32_t profile, progressive, chroma, horizontal, vertical, rate, buffer;
            };
            const Case cases[] = {
                {0x48u, 1u, 1u, 0u, 0u, 0u, 0u},         {0x58u, 0u, 1u, 3u, 1u, 0xfffu, 0xffu},
                {0x44u, 1u, 1u, 1u, 2u, 0x800u, 0x80u},  {0x49u, 0u, 1u, 2u, 3u, 1u, 1u},
                {0xc8u, 1u, 1u, 0u, 0u, 2u, 3u},        {0x48u, 1u, 0u, 1u, 1u, 5u, 7u},
                {0x47u, 0u, 3u, 2u, 2u, 9u, 11u},        {0xffu, 1u, 2u, 3u, 3u, 0xfffu, 0xffu},
            };
            for (const Case &c : cases)
            {
                // 28 bits: profile 27..16, progressive 15, chroma 14..13, horizontal 12..11 ... as the listing shifts them
                // in the 32-bit result of the read: profile = w >> 20, progressive = bit 19, chroma = 18..17, horizontal =
                // 16..15, vertical = 14..13, rate = 12..1.
                const uint32_t head = (c.profile << 20) | (c.progressive << 19) | (c.chroma << 17) |
                                      (c.horizontal << 15) | (c.vertical << 13) | (c.rate << 1);
                const uint32_t tail = c.buffer << 8; // the 16 bit read: the buffer size is its upper byte
                const bool badChroma = c.chroma != 1u;
                const bool badProfile = c.profile != 0x48u && c.profile != 0x58u && c.profile != 0x44u;
                const bool live = badChroma || badProfile;
                std::vector<Effect> script;
                append(script, {L(kCtrl, 0x12ffffffu), S(kCtrl, 0x127fffffu)});
                read212(script, 0x1cu, (tail << 16) | 0x1234u);
                read212(script, 0x10u, 0x55aa55aau);
                World world;
                GA2T_CHECK(world.runtime.registerFunction(kAddr_Libc_DiagnosticFormatter_C05841, &formatter212));
                reports212().clear();
                seedDecoder212(head << 4);
                put32(kDec + 0x134u, 0x12345678u);
                put32(kDec + 0x138u, 0x9abcdef0u);
                put32(kDec + 0x144u, 0xfffffff0u);
                put32(kDec + 0x148u, 0xffffff00u);
                int32_t result = 0;
                if (live)
                    for (int i = 0; i < 4; ++i)
                        world.fifoWrite(0u, 0u);
                onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                    readOnly212();
                    const auto call = [&] {
                        result = static_cast<int32_t>(
                            enter<&_sequenceExtension>(kAddr__sequenceExtension, ctx, rt, {kDec}));
                    };
                    if (live)
                        call();
                    else
                        GA2T_CHECK(world.replay(script, call));
                });
                // with the live IPU the 16 bits read after the header are the FIFO's zeros
                const uint32_t added = live ? 0u : c.buffer;
                const uint32_t bufferSize = 0xffffff00u + (added << 10);
                GA2T_CHECK(static_cast<uint32_t>(result) == bufferSize);
                GA2T_CHECK(get32(kDec + 0x858u) == 1u);
                GA2T_CHECK(get32(kDec + 0x150u) == c.chroma);
                GA2T_CHECK(get32(kDec + 0x14cu) == c.progressive);
                GA2T_CHECK(get32(kDec + 0x134u) == ((c.horizontal << 12) | 0x678u));
                GA2T_CHECK(get32(kDec + 0x138u) == ((c.vertical << 12) | 0xef0u));
                GA2T_CHECK(get32(kDec + 0x144u) == 0xfffffff0u + (c.rate << 18));
                GA2T_CHECK(get32(kDec + 0x148u) == bufferSize);
                std::vector<uint32_t> want;
                if (badChroma)
                    want.push_back(kData_Str_ChromaFormat_t212);
                if (badProfile)
                    want.push_back(kData_Str_ProfileLevel_t212);
                GA2T_CHECK(reports212() == want);
            }
        }

        void displayExtension212()
        {
            for (const bool colour : {false, true})
            {
                // the word in the buffer before each read; a read of n bits returns its upper n bits
                std::vector<uint32_t> words{0xa0000000u, colour ? 0x80000000u : 0x7fffffffu};
                std::vector<uint32_t> bits{3u, 1u};
                if (colour)
                {
                    words.insert(words.end(), {0x11000000u, 0x22000000u, 0x9b000000u});
                    bits.insert(bits.end(), {8u, 8u, 8u});
                }
                words.insert(words.end(), {(0x2d0u << 18) | 0x3ffffu, 0x80000000u, (0x3fffu << 18)});
                bits.insert(bits.end(), {0xeu, 1u, 0xeu});
                std::vector<Effect> script;
                for (std::size_t i = 0; i < bits.size(); ++i)
                    read212(script, bits[i], i + 1u < words.size() ? words[i + 1u] : 0x13579bdfu);
                World world;
                seedDecoder212(words[0]);
                put32(kDec + 0x154u, 0x77u);
                int32_t result = 0;
                onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                    readOnly212();
                    GA2T_CHECK(world.replay(script, [&] {
                        result = static_cast<int32_t>(
                            enter<&_sequenceDisplayExtension>(kAddr__sequenceDisplayExtension, ctx, rt, {kDec}));
                    }));
                });
                GA2T_CHECK(result == 0x3fff);
                GA2T_CHECK(get32(kDec + 0x154u) == (colour ? 0x9bu : 0x77u));
                GA2T_CHECK(get32(kDec + 0x158u) == 0x2d0u);
                GA2T_CHECK(get32(kDec + 0x15cu) == 0x3fffu);
            }
        }
    }

    int runW212Mpeg()
    {
        const int before = counters().failures;
        sequenceExtension212();
        displayExtension212();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW212Mpeg);
}
GA2_END_DISC_NS
