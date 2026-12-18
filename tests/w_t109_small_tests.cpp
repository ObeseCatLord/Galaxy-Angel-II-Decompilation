// Art-free tests of the wave t109 small natives (compiled once per disc): C00210 (fcache lookup), C00141 (vector walk),
// C01639 / C07189 (type nibble over the Cg list vector) and C04103 (zeroing constructor). Expected values come from the dossier
// listings; the callees (native, tested elsewhere) run for real on the same memory.
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t3.h"
#include "ga2/data_addr_wave_t9.h"
#include "w_t57_env.h"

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
        uint32_t rd(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void wr(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        // a served context for natives that look at it (restored afterwards: a leftover one would make later suites spin)
        struct CtxScope
        {
            R5900Context *old = ::ga2::g_env.ctx;
            CtxScope() { installArena(); installContext(); }
            ~CtxScope() { ::ga2::g_env.ctx = old; }
        };

        // the per-disc data addresses, from the lui / addiu (lw) pairs of each listing
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kFcacheBase = 0x4F0000u - 0x6F18u, kGameGlobal = 0x2D0000u - 0x3594u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kFcacheBase = 0x500000u + 0x6C68u, kGameGlobal = 0x2F0000u - 0x7044u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFcacheBase = 0x4F0000u - 0x5298u, kGameGlobal = 0x2D0000u - 0x1A74u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFcacheBase = 0x510000u + 0x54E8u, kGameGlobal = 0x2F0000u + 0x7070u;
#else
        constexpr uint32_t kFcacheBase = 0x510000u - 0x7F18u, kGameGlobal = 0x2F0000u - 0x5F94u;
#endif
    } // namespace

    // ------------------------------------------------------------------------------------------------ C00210
    int runW109FcacheHasEntry()
    {
        CtxScope scope;
        const int before = counters().failures;
        GA2T_CHECK(kData_FcacheEnabled_4e90e8 == kFcacheBase && kData_FcacheHead_4e90ec == kFcacheBase + 4u);
        constexpr uint32_t kName = 0x00800000u, kEntries = 0x00801000u;
        const char *names[] = {"alpha.arz", "beta", "gamma.dat", "", "alpha.arzx"};
        for (uint32_t flag : {0u, 1u, 0x80000000u, 0xFFFFFFFFu})
        {
            for (uint32_t chain = 0; chain <= 5; ++chain)
            {
                for (uint32_t probe = 0; probe < 6; ++probe)
                {
                    installArena();
                    for (uint32_t i = 0; i < 5; ++i)
                    {
                        std::memcpy(mem(kEntries + 0x100u * i), names[i], std::strlen(names[i]) + 1);
                        wr(kEntries + 0x100u * i + 0x88u, i + 1 < chain ? kEntries + 0x100u * (i + 1) : 0u);
                    }
                    const char *query = probe < 5 ? names[probe] : "delta";
                    std::memcpy(mem(kName), query, std::strlen(query) + 1);
                    wr(kFcacheBase, flag);
                    wr(kFcacheBase + 4u, chain == 0 ? 0u : kEntries);
                    wr(kFcacheBase + 8u, 0x1234u); // not read
                    const auto image = snap(0, 0x10000);
                    bool found = false;
                    for (uint32_t i = 0; i < chain && i < 5; ++i)
                        if (std::strcmp(names[i], query) == 0)
                            found = true;
                    const uint32_t expected = flag != 0 && found ? 1u : 0u;
                    GA2T_CHECK(Common_FcacheHasEntry_C00210(gptr<const char>(kName)) == expected);
                    GA2T_CHECK(snap(0, 0x10000) == image);
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW109FcacheHasEntry);

    // ------------------------------------------------------------------------------------------------ C00141
    // The walk of each element (C00129) is read only except for the lazily created RA handle table, so the visible effect is that
    // table: it exists afterwards exactly when a non-empty tree sits in one of the elements the count (end - begin) >> 4 covers.
    int runW109WalkVector()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        constexpr uint32_t kSelf = 0x00800000u, kVec = 0x00810000u, kTrees = 0x00820000u;
        auto header = [&](uint32_t i) { return kTrees + 0x100u * i; };
        auto leaf = [&](uint32_t i) { return kTrees + 0x100u * i + 0x80u; };
        struct Shape
        {
            int32_t endMinusBegin; // bytes
            uint32_t slot;         // element carrying the non-empty tree
        };
        const Shape shapes[] = {{0, 0}, {-16, 0}, {-1, 0}, {15, 0}, {16, 0}, {16, 1}, {31, 0}, {32, 1}, {32, 2}, {48, 2}, {80, 4}, {80, 5}, {-0x7FFFFFF0, 0}, {0x40, 3}, {0x40, 4}};
        for (const Shape &s : shapes)
        {
            {
                env.reseed();
                for (uint32_t i = 0; i < 8; ++i)
                {
                    wr(kVec + 0x10u * i + 4u, header(i));
                    // empty tree: the header's left link is itself
                    wr(header(i) + 8u, header(i));
                    wr(header(i) + 0xCu, header(i));
                }
                const uint32_t h = header(s.slot);
                wr(h + 4u, leaf(s.slot));
                wr(h + 8u, leaf(s.slot));
                wr(h + 0xCu, leaf(s.slot));
                wr(leaf(s.slot) + 4u, h);
                wr(leaf(s.slot) + 0x10u, 0x77u);
                const uint32_t begin = kVec;
                wr(kSelf + 4u, begin);
                wr(kSelf + 8u, begin + static_cast<uint32_t>(s.endMinusBegin));
                const int32_t count = s.endMinusBegin >> 4;
                const bool expectTable = count > 0 && s.slot < static_cast<uint32_t>(count);
                Common_WalkTreesOfVector16_C00141(gptr<void>(kSelf));
                GA2T_CHECK((rd(kData_Word_2b64c0_t103) != 0u) == expectTable);
                GA2T_CHECK(rd(kSelf + 4u) == begin);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW109WalkVector);

    // ------------------------------------------------------------------------------------------------ C01639 / C07189
    namespace
    {
        constexpr uint32_t kSelfL = 0x00800000u, kGame = 0x00808000u, kList = 0x00810000u, kObjs = 0x00820000u;

        // The Cg manager words of the game object: the callee ignores them, but the load must not fault.
        void setupGame()
        {
            wr(kGameGlobal, kGame);
            wr(kGame + 0x458u, 0x00ABCDEFu);
            wr(kGame + 0x460u, 0x00ABCDF0u);
            wr(kGame + 0x500u, 0x00ABCDF1u);
        }

        template <class Fn>
        void runListCases(Fn call, uint32_t seed)
        {
            Rng rng(seed);
            const uint32_t kinds[] = {0u, 1u, 2u, 3u, 0xFFFFFFFFu, 0x80000000u, 0x100u};
            const uint32_t types[] = {0u, 1u, 7u, 0xFu, 0x10u, 0x1Fu, 0xFFFFFFFFu, 0x80000003u};
            for (uint32_t n = 0; n <= 6; ++n)
            {
                for (uint32_t t = 0; t < 8; ++t)
                {
                    installArena();
                    setupGame();
                    wr(kSelfL + 4u, kList);
                    wr(kSelfL + 8u, kList + 4u * n);
                    for (uint32_t i = 0; i < 6; ++i)
                    {
                        const uint32_t obj = kObjs + 0x100u * i;
                        wr(kList + 4u * i, i == 3 && n == 6 ? 0u : obj); // a null entry: the callee does nothing for it
                        wr(obj + 8u, kinds[rng.below(7)]);
                        wr(obj + 0x10u, rng.next());
                        wr(obj + 0x14u, 0x11223344u + i);
                    }
                    const auto image = snap(kSelfL, 0x30000);
                    auto expected = image;
                    for (uint32_t i = 0; i < n; ++i)
                    {
                        const uint32_t obj = rd(kList + 4u * i);
                        if (obj == 0u)
                            continue;
                        const int32_t kind = static_cast<int32_t>(rd(obj + 8u));
                        if (kind != 0 && kind != 1 && kind != 2)
                            continue;
                        const uint32_t word = rd(obj + 0x10u);
                        const uint32_t updated = (word & 0xFFFFFF0Fu) | ((types[t] << 4) & 0xF0u);
                        std::memcpy(&expected[obj + 0x10u - kSelfL], &updated, 4);
                    }
                    call(types[t]);
                    GA2T_CHECK(snap(kSelfL, 0x30000) == expected);
                }
            }
        }
    } // namespace

#if !GA2_FAMILY_IS(A)
    int runW109TypeNibbleList()
    {
        CtxScope scope;
        const int before = counters().failures;
        GA2T_CHECK(kData_GamePtr_2cca6c == kGameGlobal);
        runListCases([](uint32_t type) { Game_SetTypeNibbleOfListObjects_C01639(gptr<void>(kSelfL), type); }, 0x1639u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW109TypeNibbleList);
#endif

#if GA2_FAMILY_IS(A)
    int runW109TypeNibbleListW458()
    {
        CtxScope scope;
        const int before = counters().failures;
        GA2T_CHECK(kData_GamePtr_2cca6c == kGameGlobal);
        runListCases([](uint32_t type) { Game_SetTypeNibbleOfListObjectsW458_C07189(gptr<void>(kSelfL), type); }, 0x7189u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW109TypeNibbleListW458);
#endif

    // ------------------------------------------------------------------------------------------------ C04103
#if !GA2_FAMILY_IS(A)
    int runW109InitBlock()
    {
        CtxScope scope;
        const int before = counters().failures;
        constexpr uint32_t kBlock = 0x00800000u;
        installArena();
        std::memset(mem(kBlock - 0x40u), 0xAA, 0x200);
        Game_InitBlockWithFixString30_C04103(gptr<void>(kBlock));
        std::vector<uint8_t> expected(0x200, 0xAA);
        auto zeroWord = [&](uint32_t off) { std::memset(&expected[0x40u + off], 0, 4); };
        for (const uint32_t off : {0x0u, 0x4u, 0x8u, 0xCu, 0x10u, 0x14u, 0x18u, 0x1Cu, 0x20u, 0x24u, 0x28u, 0x2Cu, 0x30u, 0x60u, 0x64u, 0x68u})
            zeroWord(off);
        // CFixString<30> default constructor at +0x34: byte 0 and the 16-bit length at +0x20 cleared, the vtable word at +0x24
        expected[0x40u + 0x34u] = 0;
        std::memset(&expected[0x40u + 0x34u + 0x20u], 0, 2);
        std::memcpy(&expected[0x40u + 0x34u + 0x24u], &kData_VtblFixString30, 4);
        GA2T_CHECK(snap(kBlock - 0x40u, 0x200) == expected);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW109InitBlock);
#endif
} // namespace tests
GA2_END_DISC_NS
