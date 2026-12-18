// Art-free test of C02336 (src/game/w_t90_game2.cpp), compiled once per disc. The expected memory is produced by a model written from the
// listing (plain C++ over the same guest memory, run on the restored start state); the callees C01689 / C07294, C02350 and the inert
// path of C02347 (a node with a non-zero +0x88 and an empty vector) run for real.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t87.h"
#include "test_support.h"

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
        std::vector<uint8_t> snapRange(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
    }

    int runW90ConsumeNodeAmount()
    {
        const int before = counters().failures;
        // the listing's numbers per disc: the global's lui / addiu pair, the table offset, the object offsets
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_GamePtr_2cca6c == 0x2D0000u - 0x3594u);
        constexpr uint32_t kTable = 0x174u, kFlag = 0x364u, kUsed = 0x618u, kDone = 0x61Cu, kFA = 0x820u, kFB = 0x81Cu;
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_GamePtr_2cca6c == 0x2F0000u - 0x7044u);
        constexpr uint32_t kTable = 0x178u, kFlag = 0x3BCu, kUsed = 0x678u, kDone = 0x67Cu, kFA = 0xCD8u, kFB = 0xCD4u;
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_GamePtr_2cca6c == 0x2D0000u - 0x1A74u);
        constexpr uint32_t kTable = 0x174u, kFlag = 0x364u, kUsed = 0x618u, kDone = 0x61Cu, kFA = 0x820u, kFB = 0x81Cu;
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_GamePtr_2cca6c == 0x2F0000u + 0x7070u);
        constexpr uint32_t kTable = 0x178u, kFlag = 0x3ECu, kUsed = 0x758u, kDone = 0x75Cu, kFA = 0xEC4u, kFB = 0xEC0u;
#else
        GA2T_CHECK(kData_GamePtr_2cca6c == 0x2F0000u - 0x5F94u);
        constexpr uint32_t kTable = 0x178u, kFlag = 0x3BCu, kUsed = 0x678u, kDone = 0x67Cu, kFA = 0xCD8u, kFB = 0xCD4u;
#endif
        constexpr uint32_t kG = 0x00880000u, kCtx = 0x00890000u, kLink = 0x00891000u, kLimitObj = 0x00892000u, kOwner = 0x008A0000u;
        constexpr uint32_t kNode = 0x008B0000u, kHolder = 0x008B1000u, kOther = 0x008C0000u, kChild = 0x008D0000u, kEnd = 0x008E0000u;
        constexpr uint32_t kLow = 0x2000u;
        Rng rng(0x2336u);
        const int64_t amounts[] = {0, 1, 2, 5, 100, -3, -1, 0x100000003ll, -0x100000003ll, 0x7FFFFFFF, 0x80000000ll, 0x100000000ll};
        for (unsigned round = 0; round < 600; ++round)
        {
            installArena();
            for (uint32_t a = kG; a < kEnd; a += 4)
                W32(a, rng.next());
            for (uint32_t a = 0; a < kLow; a += 4)
                W32(a, rng.next());
            const uint32_t extra = rng.below(6);
            const bool hasOwner = rng.below(4) != 0;
            W32(kData_GamePtr_2cca6c, kG);
            W32(kG + kTable + 4 * extra, hasOwner ? kOwner : 0u);
            W32(kOwner + kFlag, rng.below(3) ? rng.next() | 1u : 0u);
            W32(kOwner + kUsed, rng.next());
            W32(kOwner + kDone, rng.next());
            // the node
            static const int32_t counters[] = {-2, 0, 1, 3, 4, 10, 100};
            W32(kNode + 0x8C, static_cast<uint32_t>(counters[rng.below(7)]));
            W32(kNode + 8, kHolder);
            W32(kNode + 0x88, 1u);
            const bool linked = rng.below(3) != 0;
            W32(kNode + 0x24, linked ? kOther : 0u);
            W32(kOther + 0x88, 1u);
            W32(kOther + 0x8C, static_cast<uint32_t>(counters[rng.below(7)]));
            W32(kNode + 0xE8, rng.next());
            // children chain of 0 .. 3 nodes with kinds 1 .. 4
            const unsigned children = rng.below(4);
            W32(kNode + 0x28, children ? kChild : 0u);
            for (unsigned i = 0; i < children; ++i)
            {
                const uint32_t child = kChild + i * 0x1000u;
                W32(child + 0x94, 1u + rng.below(4));
                W32(child + 8, rng.below(3) ? child + 0x800u : 0u);
                W32(child + 0x2C, i + 1 < children ? child + 0x1000u : 0u);
            }
            // the context: an empty vector at +8 / +0xc (the inert C02347), eigou-1's two objects
            W32(kCtx + 8, 0u);
            W32(kCtx + 0xC, 0u);
            W32(kCtx + 0x14, kLink);
            W32(kLink + 0x8C, rng.below(40));
            const bool limit = rng.below(3) != 0;
            W32(kCtx + 0x58, limit ? kLimitObj : 0u);
            W32(kLimitObj + 0x204, rng.below(20));
            const int64_t amount = rng.below(4) == 0 ? static_cast<int64_t>(static_cast<int32_t>(rng.next()) % 50) : amounts[rng.below(12)];
            const uint64_t context = rng.below(5) == 0 ? (0x1234500000000000ull | kCtx) : kCtx;
            const uint64_t nodeRegister = rng.below(5) == 0 ? (0x0000000700000000ull | kNode) : kNode;
            const uint64_t extraRegister = rng.below(4) == 0 ? (0x5500000000000000ull | extra) : extra;

            const auto startLow = snapRange(0, kLow);
            const auto start = snapRange(kG, kEnd - kG);
            Game_ConsumeNodeAmount_C02336(context, amount, nodeRegister, extraRegister);
            const auto nativeLow = snapRange(0, kLow);
            const auto native = snapRange(kG, kEnd - kG);

            std::memcpy(mem(0), startLow.data(), kLow);
            std::memcpy(mem(kG), start.data(), start.size());
            // the model
            int64_t take = amount;
#if GA2_DISC_IS(EIGOU_1)
            if (R32(kCtx + 0x58) != 0u)
            {
                const int32_t bound = static_cast<int32_t>(R32(R32(kCtx + 0x14) + 0x8C) - R32(R32(kCtx + 0x58) + 0x204));
                if (bound < take)
                    take = bound;
                if (take < 0)
                    take = 0;
            }
#endif
            const int32_t counter = static_cast<int32_t>(R32(kNode + 0x8C));
            const int32_t takeWord = static_cast<int32_t>(static_cast<uint32_t>(take));
            const uint32_t owner = R32(kG + kTable + 4 * extra);
            if (owner != 0u && R32(owner + kFlag) != 0u)
                W32(owner + kUsed, R32(owner + kUsed) + static_cast<uint32_t>(static_cast<int64_t>(counter) < take ? counter : takeWord));
            const int32_t left = static_cast<int32_t>(static_cast<uint32_t>(counter) - static_cast<uint32_t>(takeWord));
            W32(kNode + 0x8C, static_cast<uint32_t>(left));
            if (left <= 0)
            {
                W32(kNode + 0x8C, 0u);
                if (R32(kNode + 0x24) != 0u)
                    W32(owner + kDone, R32(owner + kDone) + R32(kNode + 0xE8));
            }
            const auto stamp = [&](uint32_t target) {
                const uint32_t holder = R32(target + 8);
                W32(target + 0xE4, R32(kG + kFA));
                W32(holder + 0xF4, R32(kG + kFB));
            };
            stamp(kNode);
            for (unsigned i = 0; i < children; ++i)
            {
                const uint32_t child = kChild + i * 0x1000u;
                const uint32_t kind = R32(child + 0x94);
                if (kind == 2u || kind == 3u)
                    stamp(child);
            }
            if (linked)
            {
                int32_t value = static_cast<int32_t>(R32(kOther + 0x8C)) - takeWord / 2;
                if (value < 0)
                    value = 0;
                W32(kOther + 0x8C, static_cast<uint32_t>(value));
            }
            W32(kCtx + 0x64, static_cast<uint32_t>(extra));
            GA2T_CHECK(snapRange(kG, kEnd - kG) == native);
            GA2T_CHECK(snapRange(0, kLow) == nativeLow);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW90ConsumeNodeAmount);
}
GA2_END_DISC_NS
