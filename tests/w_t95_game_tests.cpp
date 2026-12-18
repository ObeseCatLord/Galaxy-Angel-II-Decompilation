// Art-free tests of the wave t95 game natives (src/game/w_t95_game.cpp), compiled once per disc: the two node consumers C02344 and
// C02345 (the model walks the pointer vector as each disc's listing does and hands the listing's arguments to the real C02336, run on
// the restored start state, so the memory the native leaves is compared with the model's) and the particle step C06357 (the model
// is plain float arithmetic per lane over the three vectors).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t87.h"
#include "test_support.h"

#include <cstdlib>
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
        uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        [[maybe_unused]] uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        [[maybe_unused]] float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }

        constexpr uint32_t kG = 0x00880000u, kCtx = 0x00890000u, kVec = 0x00891000u, kReq = 0x008C0000u, kNodes = 0x008A0000u;
        constexpr uint32_t kHolders = 0x008B0000u, kLimitObj = 0x008C8000u, kLink = 0x008C9000u, kEnd = 0x008D0000u;
        constexpr uint32_t kLow = 0x2000u;

        // the listing's numbers per disc: the global's lui / addiu pair, the C02336 table offset, the request word the node goes to,
        // the game object's flag word of C02345
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kGlobal = 0x2D0000u - 0x3594u, kTable = 0x174u, kChosen = 0x3Cu, kFlag = 0x5F0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kGlobal = 0x2F0000u - 0x7044u, kTable = 0x178u, kChosen = 0x40u, kFlag = 0x6A0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kGlobal = 0x2D0000u - 0x1A74u, kTable = 0x174u, kChosen = 0x3Cu, kFlag = 0x5F0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGlobal = 0x2F0000u + 0x7070u, kTable = 0x178u, kChosen = 0x44u, kFlag = 0x764u;
#else
        constexpr uint32_t kGlobal = 0x2F0000u - 0x5F94u, kTable = 0x178u, kChosen = 0x40u, kFlag = 0x6A0u;
#endif

        struct Scene
        {
            unsigned count = 0;
            uint32_t node(unsigned i) const { return kNodes + i * 0x1000u; }
        };

        // Fills the scene: the game object, the context with its pointer vector of `count` nodes, the request.
        Scene build(Rng &rng, unsigned count, bool flag)
        {
            installArena();
            for (uint32_t a = kG; a < kEnd; a += 4)
                W32(a, rng.next());
            for (uint32_t a = 0; a < kLow; a += 4)
                W32(a, rng.next());
            Scene s;
            s.count = count;
            W32(kData_GamePtr_2cca6c, kG);
            for (unsigned i = 0; i < 8; ++i)
                W32(kG + kTable + 4 * i, 0u); // no slot owner for any extra
            W32(kG + kFlag, flag ? (rng.next() | 1u) : 0u);
            W32(kCtx + 8, kVec);
            W32(kCtx + 0xC, kVec + 4 * count);
            W32(kCtx + 0x14, kLink); // eigou-1 clamp objects: the context's word +0x58 is 0, so they are not read
            W32(kCtx + 0x58, 0u);
            static const int32_t counters[] = {-2, 0, 1, 3, 4, 10, 100};
            for (unsigned i = 0; i < count; ++i)
            {
                const uint32_t n = s.node(i);
                W32(kVec + 4 * i, n);
                W32(n + 0x8C, static_cast<uint32_t>(counters[rng.below(7)]));
                W32(n + 0x88, 1u); // C02347 shrinks the other nodes instead of tail-calling C02348
                W32(n + 0x24, 0u); // no linked node
                W32(n + 0x28, 0u); // no children
                W32(n + 8, kHolders + i * 0x100u);
            }
            static const int32_t amounts[] = {0, 1, 2, 5, 100, -3, 0x7FFFFFFF, static_cast<int32_t>(0x80000000u), 7, 25};
            W32(kReq + 0x20, static_cast<uint32_t>(amounts[rng.below(10)]));
            W32(kReq + 0x24, rng.below(6)); // the extra: an index into the (empty) slot table
            return s;
        }
    }

    // ------------------------------------------------------------------------------------------------ C02344
    int runW95ConsumeFirstPositive()
    {
        const int before = counters().failures;
        GA2T_CHECK(kData_GamePtr_2cca6c == kGlobal);
        Rng rng(0x2344u);
        unsigned consumed = 0;
        for (unsigned round = 0; round < 500; ++round)
        {
            const unsigned count = rng.below(5);
            const Scene s = build(rng, count, true);
            const uint64_t context = rng.below(3) == 0 ? (0x1234500000000000ull | kCtx) : kCtx;
            const auto startLow = snapRange(0, kLow);
            const auto start = snapRange(kG, kEnd - kG);
            Game_ConsumeFirstPositiveNode_C02344(context, gptr<void>(kReq));
            const auto nativeLow = snapRange(0, kLow);
            const auto native = snapRange(kG, kEnd - kG);

            std::memcpy(mem(0), startLow.data(), kLow);
            std::memcpy(mem(kG), start.data(), start.size());
            // the model: the first node (from the front) with a positive signed count is stored and consumed
            for (unsigned i = 0; i < count; ++i)
            {
                const uint32_t node = R32(kVec + 4 * i);
                if (static_cast<int32_t>(R32(node + 0x8C)) > 0)
                {
                    W32(kReq + kChosen, node);
                    Game_ConsumeNodeAmount_C02336(context, static_cast<int64_t>(sext(R32(kReq + 0x20))), sext(node), sext(R32(kReq + 0x24)));
                    ++consumed;
                    break;
                }
            }
            GA2T_CHECK(snapRange(kG, kEnd - kG) == native);
            GA2T_CHECK(snapRange(0, kLow) == nativeLow);
            (void)s;
        }
        GA2T_CHECK(consumed > 100);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW95ConsumeFirstPositive);

    // ------------------------------------------------------------------------------------------------ C02345
    int runW95ConsumeFromBack()
    {
        const int before = counters().failures;
        Rng rng(0x2345u);
        unsigned stored = 0, ranOut = 0, flagOff = 0;
        for (unsigned round = 0; round < 800; ++round)
        {
            const unsigned count = 1 + rng.below(4); // an empty vector would walk below the array (the original has no test)
            const bool flag = rng.below(5) != 0;
            const Scene s = build(rng, count, flag);
            const uint64_t context = rng.below(3) == 0 ? (0x1234500000000000ull | kCtx) : kCtx;
            const auto startLow = snapRange(0, kLow);
            const auto start = snapRange(kG, kEnd - kG);
            Game_ConsumeNodesFromBack_C02345(context, gptr<void>(kReq));
            const auto nativeLow = snapRange(0, kLow);
            const auto native = snapRange(kG, kEnd - kG);

            std::memcpy(mem(0), startLow.data(), kLow);
            std::memcpy(mem(kG), start.data(), start.size());
            // the model: from the back; the amount left is the request's signed word minus the counts read after each call
            if (!flag)
                ++flagOff;
            else
            {
                int32_t remaining = static_cast<int32_t>(R32(kReq + 0x20));
                for (unsigned i = count; i-- > 0;)
                {
                    const uint32_t node = R32(kVec + 4 * i);
                    const int32_t counter = static_cast<int32_t>(R32(node + 0x8C));
                    if (counter > 0)
                    {
                        const int32_t amount = counter < remaining ? counter : remaining;
                        Game_ConsumeNodeAmount_C02336(context, amount, sext(node), sext(R32(kReq + 0x24)));
                        remaining = static_cast<int32_t>(static_cast<uint32_t>(remaining) - R32(node + 0x8C));
                        if (remaining <= 0)
                        {
                            W32(kReq + kChosen, node);
                            ++stored;
                            break;
                        }
                    }
                    if (i == 0)
                        ++ranOut;
                }
            }
            GA2T_CHECK(snapRange(kG, kEnd - kG) == native);
            GA2T_CHECK(snapRange(0, kLow) == nativeLow);
            (void)s;
        }
        GA2T_CHECK(stored > 50 && ranOut > 50 && flagOff > 50);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW95ConsumeFromBack);

    // ------------------------------------------------------------------------------------------------ C06357
    int runW95ParticleStep()
    {
        const int before = counters().failures;
        installContext();
        constexpr uint32_t kBase = 0x00800000u;
        Rng rng(0x6357u);
        const float values[] = {0.0f, 1.0f, -1.0f, 0.5f, 3.25f, -7.75f, 1000.5f, 1.0e-3f, 123456.789f, -0.1f};
        for (unsigned round = 0; round < 300; ++round)
        {
            R5900Context &c = installContext();
            c.vu0_vf[4] = _mm_set_ps(9.0f, 8.0f, 7.0f, 6.0f);
            c.vu0_vf[5] = _mm_set_ps(5.0f, 4.0f, 3.0f, 2.0f);
            c.r[25] = _mm_set_epi32(0x1234, 0x5678, 0x9ABC, 0xDEF0);
            installArena();
            const uint32_t self = kBase + ((round & 1u) ? 4u : 0u); // an unaligned self (+4): the quadwords ignore it, the float at +0x40 does not
            const uint32_t quad = kBase;
            float pos[4], vel[4], acc[4];
            for (int k = 0; k < 4; ++k)
            {
                pos[k] = values[rng.below(10)];
                vel[k] = values[rng.below(10)];
                acc[k] = values[rng.below(10)];
            }
            const float age = values[rng.below(10)];
            const float dt = values[rng.below(10)] * (rng.below(2) ? 1.0f : 0.25f);
            std::memcpy(mem(quad), pos, 16);
            std::memcpy(mem(quad + 0x10), vel, 16);
            std::memcpy(mem(quad + 0x20), acc, 16);
            std::memcpy(mem(self + 0x40), &age, 4);
            CSlgParticleObj_vfn_3(gptr<void>(self), dt);

            // vel += acc * dt (xyz), pos += vel * dt (xyz), age += dt; w lanes keep their values
            float newVel[4], newPos[4], prod2[4], prod1[4];
            for (int k = 0; k < 4; ++k)
            {
                prod1[k] = k < 3 ? acc[k] * dt : acc[k];
                newVel[k] = k < 3 ? vel[k] + prod1[k] : vel[k];
                prod2[k] = k < 3 ? newVel[k] * dt : newVel[k];
                newPos[k] = k < 3 ? pos[k] + prod2[k] : pos[k];
            }
            float gotPos[4], gotVel[4], gotAcc[4];
            std::memcpy(gotPos, mem(quad), 16);
            std::memcpy(gotVel, mem(quad + 0x10), 16);
            std::memcpy(gotAcc, mem(quad + 0x20), 16);
            for (int k = 0; k < 4; ++k)
            {
                GA2T_CHECK(bitsOf(gotPos[k]) == bitsOf(newPos[k]));
                GA2T_CHECK(bitsOf(gotVel[k]) == bitsOf(newVel[k]));
                GA2T_CHECK(bitsOf(gotAcc[k]) == bitsOf(acc[k]));
            }
            float gotAge;
            std::memcpy(&gotAge, mem(self + 0x40), 4);
            GA2T_CHECK(bitsOf(gotAge) == bitsOf(age + dt));
            // vf4 = the new position quad, vf5 = the second product (its w lane is the new velocity's w)
            float vf4[4], vf5[4];
            std::memcpy(vf4, &c.vu0_vf[4], 16);
            std::memcpy(vf5, &c.vu0_vf[5], 16);
            for (int k = 0; k < 4; ++k)
            {
                GA2T_CHECK(bitsOf(vf4[k]) == bitsOf(newPos[k]));
                GA2T_CHECK(bitsOf(vf5[k]) == bitsOf(prod2[k]));
            }
            GA2T_CHECK(c.vu0_q == 1.0f);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW95ParticleStep);
}
GA2_END_DISC_NS
