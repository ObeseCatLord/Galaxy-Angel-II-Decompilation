// Art-free synthetic tests for the small wave t78 natives: C04370 (header marker check around C04259) and C06105 (flag applied to
// the link chains of a range of entries). Each runs twice: entered as the guest function (ctx->pc at the entry, sp and ra
// seeded, the guest return state checked) and called from C++ (ctx->pc elsewhere).
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_wave_copy-four-tables.h"
#include "ga2/data_addr_wave_t78.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kStack78 = 0x00980000u;
        constexpr uint32_t kRa78 = 0x00123450u;
        constexpr uint64_t kSaved[3] = {0x1122334455667788ull, 0x8877665544332211ull, 0xabcdef0187654321ull};

        uint64_t reg78(const R5900Context &ctx, unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg])); }
        void w32(uint32_t address, uint32_t value) { std::memcpy(mem(address), &value, 4); }
        uint32_t r32(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), 4);
            return value;
        }
        bool noCheckpoint(PS2Runtime &, R5900Context *) { return true; }

        void seedGuest(R5900Context &ctx, uint32_t entry, bool guest)
        {
            ctx.pc = guest ? entry : 0x00100000u;
            ctx.r[29] = _mm_set_epi64x(0x1234000000000000ll, kStack78);
            ctx.r[31] = _mm_set_epi64x(0x9876000000000000ll, kRa78);
            ctx.r[16] = _mm_set_epi64x(0x1111000000000000ll, static_cast<int64_t>(kSaved[0]));
            ctx.r[17] = _mm_set_epi64x(0x2222000000000000ll, static_cast<int64_t>(kSaved[1]));
            ctx.r[18] = _mm_set_epi64x(0x3333000000000000ll, static_cast<int64_t>(kSaved[2]));
        }
        // The guest return state of a native entered as the guest function.
        void checkReturn(const R5900Context &ctx, uint32_t entry, uint32_t jrOffset)
        {
            GA2T_CHECK(ctx.pc == kRa78 && ctx.branch_pc == entry + jrOffset && !ctx.in_delay_slot);
            GA2T_CHECK(reg78(ctx, 29) == kStack78);
            GA2T_CHECK(reg78(ctx, 31) == kRa78);
            GA2T_CHECK(reg78(ctx, 16) == kSaved[0] && reg78(ctx, 17) == kSaved[1] && reg78(ctx, 18) == kSaved[2]);
        }
    }

    int runWT78HeaderCheck()
    {
        installArena();
        R5900Context &ctx = installContext();
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        runtime.eeScheduler().requestStop();
        PS2Runtime *const oldRuntime = ::ga2::g_env.runtime;
        const auto oldCheckpoint = ::ga2::abi::g_checkpointService;
        ::ga2::g_env.runtime = &runtime;
        ::ga2::abi::g_checkpointService = &noCheckpoint;
        const int before = counters().failures;
        constexpr uint32_t entry = kAddr_Game_CheckCopiedHeaderMarker_C04370;
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Word_C04370_Source == 0x2d0000u - 0x23a4u && kData_Word_C04370_Out == 0x7f0000u - 0x2300u &&
                      kData_Word_C04370_Prev == 0x2d0000u - 0x1ee4u && kData_Word_C04370_Cur == 0x2d0000u - 0x1f7cu);
#elif GA2_DISC_IS(EIGOU_2)
        static_assert(kData_Word_C04370_Source == 0x2f0000u - 0x4ce4u && kData_Word_C04370_Out == 0x510000u - 0x3340u &&
                      kData_Word_C04370_Prev == 0x2f0000u - 0x4824u && kData_Word_C04370_Cur == 0x2f0000u - 0x48bcu);
#endif
        // source word, marker byte, previous word, current word: result, the expected out / previous words (the sentinel when
        // unchanged)
        constexpr uint32_t sentinel = 0x5a5a5a5au;
        struct Case { uint32_t source, marker, prev, cur; int32_t result; uint32_t out, newPrev; bool called; };
        const Case cases[] = {
            {0xffffffffu, 0x7c, 7, 8, -1, 0xffffffffu, 7, false}, // source -1: the out word takes it, nothing else
            {0x00000005u, 0x7c, 7, 8, 0, 0x00000005u, 8, true},   // marker '|'
            {0x80000000u, 0x7c, 8, 8, 0, 0x80000000u, 8, true},   // marker '|' with equal words
            {0x7fffffffu, 0x7b, 9, 9, -1, sentinel, 9, true},      // other marker, equal words: -1, no stores
            {0x00000007u, 0x00, 1, 2, 1, 0x00000007u, 2, true},   // other marker, different words
            {0xfffffffeu, 0xfc, 0x80000000u, 0x7fffffffu, 1, 0xfffffffeu, 0x7fffffffu, true}, // 0xfc is not 0x7c
        };
        for (int guest = 0; guest < 2; ++guest)
        {
            for (const Case &k : cases)
            {
                std::memset(mem(kStack78 - 0x100u), 0x6e, 0x100);
                w32(kData_Word_C04370_Source, k.source);
                w32(kData_Word_C04370_Out, sentinel);
                w32(kData_Word_C04370_Prev, k.prev);
                w32(kData_Word_C04370_Cur, k.cur);
                // C04259's inputs: its first byte global (copied to +4 of the buffer) is the marker
                *mem(kData_Byte_C04259_Header) = static_cast<uint8_t>(k.marker);
                seedGuest(ctx, entry, guest != 0);
                const int32_t result = Game_CheckCopiedHeaderMarker_C04370();
                GA2T_CHECK(result == k.result);
                GA2T_CHECK(r32(kData_Word_C04370_Out) == k.out);
                GA2T_CHECK(r32(kData_Word_C04370_Prev) == k.newPrev);
                GA2T_CHECK(r32(kData_Word_C04370_Cur) == k.cur && r32(kData_Word_C04370_Source) == k.source);
                // the 0xc0 byte buffer (sp - 0xc0 in the guest) received C04259's copy only when C04259 ran
                const uint32_t buffer = kStack78 - 0xc0u;
                if (guest)
                {
                    GA2T_CHECK(k.called == (*mem(buffer + 4u) == static_cast<uint8_t>(k.marker)));
                    GA2T_CHECK(reg78(ctx, 2) == static_cast<uint64_t>(static_cast<int64_t>(k.result)));
                    checkReturn(ctx, entry, 0xa0u);
                }
                else
                {
                    GA2T_CHECK(reg78(ctx, 29) == kStack78); // the scratch frame is released
                }
            }
        }
        ::ga2::abi::g_checkpointService = oldCheckpoint;
        ::ga2::g_env.runtime = oldRuntime;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT78HeaderCheck);

    int runWT78LinkChains()
    {
        installArena();
        R5900Context &ctx = installContext();
        const int before = counters().failures;
        constexpr uint32_t entry = kAddr_Common_ApplyFlagToLinkChains_C06105;
        constexpr uint32_t self = 0x00640000u, flagWord = 0x00640800u, objects = 0x00641000u;
        // entries 0..5 of the object at +0x30 + 0xc * idx hold the link (object + 0x1c) of the first object of a chain
        // (entry 3: none). Chains: entry 0 {A}, 1 {B, C}, 2 {D, E, F}, 3 -, 4 {G}, 5 {H}. Object k lies at objects + 0x100 * k;
        // its +0x1c word links to the next object's +0x1c word (0 ends the chain) and its +0x3c word is the flag word.
        const uint32_t chains[6][3] = {{0, ~0u, ~0u}, {1, 2, ~0u}, {3, 4, 5}, {~0u, ~0u, ~0u}, {6, ~0u, ~0u}, {7, ~0u, ~0u}};
        // the objects' flag words start with bit 0 the opposite of what the flag word will make it
        auto setup = [&](uint32_t flag) {
            const uint32_t sentinel = flag != 0u ? 0xf0f0f0f0u : 0xf0f0f0f1u;
            installArena();
            w32(flagWord, flag);
            for (uint32_t k = 0; k < 8u; ++k)
                w32(objects + 0x100u * k + 0x3cu, sentinel);
            for (uint32_t idx = 0; idx < 6u; ++idx)
            {
                const uint32_t head = chains[idx][0];
                w32(self + 0x30u + 0xcu * idx, head == ~0u ? 0u : objects + 0x100u * head + 0x1cu);
                for (uint32_t pos = 0; pos < 3u && chains[idx][pos] != ~0u; ++pos)
                {
                    const uint32_t k = chains[idx][pos];
                    const uint32_t next = pos + 1u < 3u ? chains[idx][pos + 1u] : ~0u;
                    w32(objects + 0x100u * k + 0x1cu, next == ~0u ? 0u : objects + 0x100u * next + 0x1cu);
                }
            }
        };
        // first, last, flag word, the entries processed
        struct Case { int64_t first, last; uint32_t flag; unsigned mask; };
        const Case cases[] = {
            {1, 4, 1u, 0b001110},                                 // entries 1, 2, 3 (3 has no chain)
            {0, 6, 0x80000000u, 0b110111},                        // every entry; a flag word with only bit 31 is non-zero
            {2, 3, 0u, 0b000100},                                 // flag zero clears bit 0
            {3, 3, 1u, 0},                                        // empty range
            {4, 2, 1u, 0},                                        // reversed range
            {(int64_t{1} << 32) | 1, 3, 1u, 0},                   // upper bits set: not below last (a 32-bit compare would run)
            {-(int64_t{1} << 32) + 1, 3, 1u, 0b000110},           // negative with upper bits: below last, index = low word 1, 2
            {0, static_cast<int64_t>(0xffffffff00000005ull), 1u, 0}, // negative last with upper bits (a 32-bit compare would run)
            {5, 6, 0xffffffffu, 0b100000},
        };
        for (int guest = 0; guest < 2; ++guest)
        {
            for (const Case &k : cases)
            {
                setup(k.flag);
                std::memset(mem(kStack78 - 0x100u), 0x6e, 0x100);
                seedGuest(ctx, entry, guest != 0);
                Common_ApplyFlagToLinkChains_C06105(gptr<void>(self), gptr<void>(flagWord), k.first, k.last);
                // objects of the processed entries have bit 0 set (or cleared for a zero flag)
                bool seen[8] = {};
                for (uint32_t idx = 0; idx < 6u; ++idx)
                    if (k.mask & (1u << idx))
                        for (uint32_t pos = 0; pos < 3u && chains[idx][pos] != ~0u; ++pos)
                            seen[chains[idx][pos]] = true;
                const uint32_t sentinel = k.flag != 0u ? 0xf0f0f0f0u : 0xf0f0f0f1u;
                for (uint32_t o = 0; o < 8u; ++o)
                {
                    const uint32_t expected = !seen[o] ? sentinel : (k.flag != 0u ? (sentinel | 1u) : (sentinel & ~1u));
                    GA2T_CHECK(r32(objects + 0x100u * o + 0x3cu) == expected);
                }
                GA2T_CHECK(r32(flagWord) == k.flag);
                if (guest)
                    checkReturn(ctx, entry, 0x94u);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT78LinkChains);
} // namespace tests
GA2_END_DISC_NS
