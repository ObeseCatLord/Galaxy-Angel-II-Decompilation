// t142: art-free tests of src/game/w_t142_modelcol_b.cpp (C02983, C02981, C02980, C03043). Same method as w_t142_tests.cpp: guest
// entry and C++ call, vtable constructor calls served by the stub handlers, expected values from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t131.h"
#include "w_t128_support.h"

#include <cmath>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        constexpr uint32_t kMgr = 0x00900000u, kM = kMgr + 0x60u;
        constexpr uint32_t kNodes = 0x00910000u, kVt = 0x00920000u, kScratch = 0x00970000u, kSource = 0x00980000u;
        constexpr uint32_t nodeOf(uint32_t i) { return kNodes + 0x200u * i; }
        constexpr uint32_t kSentinel = 0xa5a5a5a5u;
        uint32_t bitsOf(float f) { return floatBitsOf(f); }
        float fl(uint32_t bits) { return floatOf(bits); }

        void freeWorld(uint32_t free, int16_t adjust)
        {
            for (uint32_t i = 0; i < 40u; ++i)
                for (uint32_t o = 0; o < 0x80u; o += 4u)
                    put32(nodeOf(i) + o, kSentinel);
            put16(kVt + 0x10u, static_cast<uint16_t>(adjust));
            put32(kVt + 0x14u, stubAddress(0));
            for (uint32_t i = 0; i < free; ++i)
            {
                put32(nodeOf(i) + 0x78u, kVt);
                put32(nodeOf(i) + 0x74u, i + 1u < free ? nodeOf(i + 1u) : 0u);
            }
            put32(kM + 8u, free ? nodeOf(0) : 0u);
            put32(kM + 0xCu, 0u);
        }
        void checkLists(uint32_t free, uint32_t popped)
        {
            uint32_t prev = 0u;
            for (uint32_t i = 0; i < popped; ++i)
            {
                GA2T_CHECK(get32(nodeOf(i) + 0x74u) == prev);
                GA2T_CHECK(get32(nodeOf(i) + 0x70u) == (i + 1u < popped ? nodeOf(i + 1u) : 0u));
                prev = nodeOf(i);
            }
            GA2T_CHECK(get32(kM + 0xCu) == prev);
            GA2T_CHECK(get32(kM + 8u) == (popped < free ? nodeOf(popped) : 0u));
        }
        void seedAxl(uint32_t seed)
        {
            const uint32_t st = kData_AxlBss + 0x1da0u;
            put32(st, 0u);
            uint32_t x = seed;
            for (uint32_t i = 1; i <= 0x20Au; ++i)
            {
                x = x * 1664525u + 1013904223u;
                put32(st + 4u * i, x);
            }
            put32(st + 8u, 0xFFFFFFFFu); // the first draw has bit 31 set
        }
        void seedCommon(uint32_t seed)
        {
            put32(kData_RandomIndex, 0xffffffffu);
            uint32_t x = seed;
            for (uint32_t i = 0; i < 0x209u; ++i)
            {
                x = x * 22695477u + 1u;
                put32(kData_RandomState + 4u * i, x ^ (x >> 15));
            }
        }
        uint32_t commonDraw(uint32_t n) { return get32(kData_RandomState + 4u * n) >> 1; }
        void queueWorld() { put32(kData_Word_C00090_HandleTable_t131, 0x00940000u); }
        float toFloatU(uint32_t r)
        {
            if (static_cast<int32_t>(r) < 0)
            {
                const float h = static_cast<float>(static_cast<int32_t>((r & 1u) | (r >> 1)));
                return h + h;
            }
            return static_cast<float>(static_cast<int32_t>(r));
        }
        void identity(uint32_t at)
        {
            for (uint32_t k = 0; k < 16u; ++k)
                put32(at + 4u * k, (k % 5u == 0u) ? 0x3f800000u : 0u);
        }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------- C02983
        int runRows983(uint32_t entry)
        {
            EnvGuard guard;
            const int before = counters().failures;
            const std::vector<std::pair<uint32_t, int16_t>> cases = {{0u, 0x20}, {1u, -0x20}, {7u, 0x30}, {17u, 0x10}, {20u, 0x40}};
            for (bool guest : {true, false})
            {
                for (const auto &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seedAxl(23u);
                    freeWorld(c.first, c.second);
                    put32(kM + 0x18u, 1u);
                    put32(kM + 0x2cu, 0u);
                    put32(kM + 0x1cu, bitsOf(0.5f));
                    put32(kM + 0x20u, bitsOf(-4.0f));
                    put32(kM + 0x24u, bitsOf(9.0f));
                    invoke<&Game_SpawnModelColRows_C02983>(env, guest, entry, gptr<void>(kMgr));
                    const uint32_t popped = c.first < 16u ? c.first : 16u;
                    GA2T_CHECK(stubs().seen.size() == popped);
                    for (uint32_t i = 0; i < popped && i < stubs().seen.size(); ++i)
                    {
                        GA2T_CHECK(stubs().seen[i].a0 == sx(nodeOf(i) + static_cast<uint32_t>(static_cast<int32_t>(c.second))));
                        GA2T_CHECK(stubs().seen[i].sp == kStack - 0x80u - kCalloutGap);
                    }
                    checkLists(c.first, popped);
                    GA2T_CHECK(get32(kM + 0x2cu) == 1u);
                    const uint32_t base = kStack - 0x80u;
                    GA2T_CHECK(get64(base + 0x40u) == pattern(16) && get64(base + 0x48u) == pattern(17) &&
                               get64(base + 0x50u) == pattern(18) && get64(base + 0x58u) == pattern(19) &&
                               get64(base + 0x60u) == pattern(20) && get64(base + 0x68u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                    seedAxl(23u);
                    const float f21 = fl(0x4F7FFFFFu);
                    for (uint32_t i = 0; i < popped; ++i)
                    {
                        const uint32_t N = nodeOf(i);
                        GA2T_CHECK(get32(N) == bitsOf(0.5f) && get32(N + 4u) == bitsOf(-4.0f) && get32(N + 8u) == bitsOf(9.0f) &&
                                   get32(N + 0xCu) == 0x3f800000u);
                        const float u1 = toFloatU(Rng_NextGlobal());
                        identity(kScratch);
                        Game_RandomRotationRow2_C02242(gptr<void>(kScratch + 0x80u), gptr<void>(kScratch), fl(0x40490fdau), 0.0f);
                        const float u2 = toFloatU(Rng_NextGlobal());
                        const float first = (u1 / f21) * 20.0f + 80.0f;
                        const float second = -((u2 / f21) * fl(0x3E4CCCCCu) + fl(0x3F4CCCCCu));
                        for (uint32_t k = 0; k < 3u; ++k)
                        {
                            const float d = fl(get32(kScratch + 0x80u + 4u * k));
                            const float r0 = d * first;
                            GA2T_CHECK(get32(N + 0x10u + 4u * k) == bitsOf(r0));
                            GA2T_CHECK(get32(N + 0x20u + 4u * k) == bitsOf(r0 * second));
                        }
                        GA2T_CHECK(get32(N + 0x1cu) == get32(kScratch + 0x8cu) && get32(N + 0x2cu) == get32(kScratch + 0x8cu));
                    }
                }
                struct Gate
                {
                    int32_t state;
                    uint32_t spawned, tail, x;
                    int32_t expect;
                };
                const std::vector<Gate> gates = {{1, 1u, 0u, bitsOf(8.5f), 2}, {1, 1u, 0u, bitsOf(8.0f), 1}, {1, 1u, 9u, bitsOf(1.0f), 1},
                                                 {1, 1u, 0u, 0x7fc00000u, 1},    {0, 1u, 0u, bitsOf(9.0f), 0},   {3, 1u, 0u, bitsOf(9.0f), 3}};
                for (const Gate &g : gates)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    freeWorld(2u, 0x20);
                    put32(kM + 0x18u, static_cast<uint32_t>(g.state));
                    put32(kM + 0x2cu, g.spawned);
                    put32(kM + 0x10u, g.x);
                    invoke<&Game_SpawnModelColRows_C02983>(env, guest, entry, gptr<void>(kMgr));
                    GA2T_CHECK(get32(kM + 0x18u) == static_cast<uint32_t>(g.expect) && stubs().seen.empty() && get32(kM + 8u) == nodeOf(0));
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                queueWorld();
                freeWorld(2u, 0x20);
                put32(kM + 0x18u, 2u);
                put32(kMgr + 0x30u, 3u);
                invoke<&Game_SpawnModelColRows_C02983>(env, guest, entry, gptr<void>(kMgr));
                GA2T_CHECK(get32(kStack - 0x80u - 0x30u) == 3u && get32(kStack - 0x80u - 0x2cu) == 3u);
                GA2T_CHECK(stubs().seen.empty() && env.preserved() && entered(env, guest));
            }
            return counters().failures - before;
        }

        // ------------------------------------------------------------------------------------------- C02981
        int runSource981(uint32_t entry)
        {
            EnvGuard guard;
            const int before = counters().failures;
            struct Case
            {
                uint32_t free, index, limit, y; // y: bits of [m + 0x14]
                bool spawn;
            };
            const std::vector<Case> cases = {
                {2u, 0u, 5u, bitsOf(10.0f), true}, {2u, 4u, 5u, bitsOf(10.0f), true}, {2u, 6u, 5u, bitsOf(10.0f), true},
                {0u, 1u, 5u, bitsOf(10.0f), false}, {2u, 1u, 5u, bitsOf(0.0f), false}, {2u, 1u, 100u, bitsOf(1.0e-9f), false},
                {2u, 2u, 3u, 0x7fc00000u, false},   {2u, 0xfffffffeu, 7u, bitsOf(10.0f), true},
            };
            for (bool guest : {true, false})
            {
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seedCommon(9u);
                    for (uint32_t o = 0; o < 0x1000u; o += 4u)
                        put32(kSource + o, 0x40000000u + o);
                    freeWorld(c.free, 0x20);
                    put32(kM + 0x18u, 1u);
                    put32(kM + 0x28u, kSource);
                    put32(kM + 0x14u, c.y);
                    put32(kSource + 4u, 0u);
                    put32(kSource + 8u, 0u);
                    put32(kSource + 0xCu, 0x77u);
                    put32(kSource + 0x10u, c.index);
                    put32(kSource + 0x14u, c.limit);
                    put32(kSource + 0xca0u, bitsOf(0.75f));
                    invoke<&Game_SpawnModelColSource_C02981>(env, guest, entry, gptr<void>(kMgr));
                    const float step = (static_cast<float>(static_cast<int32_t>(c.limit)) / 100.0f) * fl(0x3C888888u);
                    const bool gate = fl(c.y) >= step;
                    const bool pop = gate && c.free != 0u;
                    GA2T_CHECK(get32(kSource + 4u) == 1u);
                    GA2T_CHECK(stubs().seen.size() == (gate && c.free ? 1u : 0u));
                    (void)c.spawn;
                    GA2T_CHECK(get32(kM + 0x14u) == (gate ? bitsOf(fl(c.y) - step) : c.y));
                    if (pop)
                    {
                        const uint32_t N = nodeOf(0);
                        const uint32_t row = kSource + 0x20u + (c.index << 4);
                        for (uint32_t k = 0; k < 4u; ++k)
                            GA2T_CHECK(get32(N + 4u * k) == get32(row + 4u * k));
                        const uint32_t base = kSource + 0x660u + (c.index << 4);
                        float g = static_cast<float>(static_cast<int32_t>(commonDraw(0)));
                        g = (g / fl(0x4EFFFFFFu)) * 90.0f + 90.0f;
                        for (uint32_t k = 0; k < 3u; ++k)
                        {
                            const float r0 = fl(get32(base + 4u * k)) * g;
                            GA2T_CHECK(get32(N + 0x10u + 4u * k) == bitsOf(r0));
                            GA2T_CHECK(get32(N + 0x20u + 4u * k) == bitsOf(r0 * -1.0f));
                        }
                        GA2T_CHECK(get32(N + 0x1cu) == get32(base + 0xcu) && get32(N + 0x2cu) == get32(base + 0xcu));
                        GA2T_CHECK(get32(N + 0x48u) == bitsOf(0.75f) && get32(N + 0x4cu) == bitsOf(0.75f));
                        const int32_t next = static_cast<int32_t>(c.index) + 1;
                        GA2T_CHECK(get32(kSource + 0x10u) == static_cast<uint32_t>(next % static_cast<int32_t>(c.limit)));
                        checkLists(c.free, 1u);
                        GA2T_CHECK(stubs().seen[0].a0 == sx(N + 0x20u) && stubs().seen[0].sp == kStack - 0x40u - kCalloutGap);
                    }
                    else
                    {
                        GA2T_CHECK(get32(kSource + 0x10u) == c.index);
                        GA2T_CHECK(get32(kM + 8u) == (c.free ? nodeOf(0) : 0u));
                    }
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
                // [source + 8] != 0: the state ends when the active list is empty
                for (uint32_t tail : {0u, 5u})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    freeWorld(1u, 0x20);
                    put32(kM + 0x18u, 1u);
                    put32(kM + 0x28u, kSource);
                    put32(kM + 0xCu, tail);
                    put32(kSource + 8u, 3u);
                    put32(kSource + 4u, 0u);
                    invoke<&Game_SpawnModelColSource_C02981>(env, guest, entry, gptr<void>(kMgr));
                    GA2T_CHECK(get32(kSource + 4u) == 1u && get32(kM + 0x18u) == (tail ? 1u : 2u) && stubs().seen.empty());
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
                // other states: state 2 sets [source + 0xc] and queues, others do nothing
                for (uint32_t state : {2u, 0u, 3u})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    queueWorld();
                    freeWorld(1u, 0x20);
                    put32(kM + 0x18u, state);
                    put32(kM + 0x28u, kSource);
                    put32(kSource + 0xCu, 0x55u);
                    put32(kSource + 4u, 0x66u);
                    put32(kMgr + 0x30u, 3u);
                    invoke<&Game_SpawnModelColSource_C02981>(env, guest, entry, gptr<void>(kMgr));
                    GA2T_CHECK(get32(kSource + 0xCu) == (state == 2u ? 1u : 0x55u) && get32(kSource + 4u) == 0x66u);
                    GA2T_CHECK(get32(kM + 0x18u) == state && stubs().seen.empty());
                    if (state == 2u)
                        GA2T_CHECK(get32(kStack - 0x40u - 0x30u) == 3u);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
            }
            return counters().failures - before;
        }
#endif
    }
    namespace
    {
        // ------------------------------------------------------------------------------------------- C02980
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kBase980 = 0x180u;
#else
        constexpr uint32_t kBase980 = 0x190u;
#endif
        int runBurst980()
        {
            EnvGuard guard;
            const int before = counters().failures;
            const uint32_t entry = kAddr_Game_SpawnModelColBurst_C02980;
            for (bool guest : {true, false})
            {
                for (uint32_t free : {0u, 1u, 3u, 30u})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seedCommon(31u);
                    freeWorld(free, -0x10);
                    put32(kM + 0x18u, 1u);
                    put32(kM + 0x2cu, 0u);
                    put32(kM + 0x10u, bitsOf(1.0f));
                    put32(kM + 0x28u, kSource);
                    put32(kSource + kBase980 + 0u, bitsOf(1.0f));
                    put32(kSource + kBase980 + 4u, bitsOf(-2.0f));
                    put32(kSource + kBase980 + 8u, bitsOf(3.5f));
                    invoke<&Game_SpawnModelColBurst_C02980>(env, guest, entry, gptr<void>(kMgr));
                    GA2T_CHECK(stubs().seen.size() == free);
                    for (uint32_t i = 0; i < free && i < stubs().seen.size(); ++i)
                    {
                        GA2T_CHECK(stubs().seen[i].a0 == sx(nodeOf(i) - 0x10u));
                        GA2T_CHECK(stubs().seen[i].sp == kStack - 0x60u - kCalloutGap);
                    }
                    checkLists(free, free);
                    GA2T_CHECK(get32(kM + 0x2cu) == 1u && get32(kM + 0x18u) == 1u);
                    const uint32_t base = kStack - 0x60u;
                    GA2T_CHECK(get64(base + 0x10u) == pattern(16) && get64(base + 0x18u) == pattern(17) &&
                               get64(base + 0x20u) == pattern(18) && get64(base + 0x28u) == pattern(19) &&
                               get64(base + 0x30u) == pattern(20) && get64(base + 0x38u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                    const float f22 = fl(0x4EFFFFFFu);
                    for (uint32_t i = 0; i < free; ++i)
                    {
                        const uint32_t d = 4u * i;
                        const auto unit = [&](uint32_t n) { return static_cast<float>(static_cast<int32_t>(commonDraw(n))) / f22 - 0.5f; };
                        const float f20 = 100.0f - unit(d) * 50.0f;
                        const float x = unit(d + 1u), y = unit(d + 2u), z = unit(d + 3u);
                        float sq = x * x;
                        sq = sq + y * y;
                        sq = sq + z * z;
                        const float len = std::sqrt(std::fabs(sq));
                        const float inv = 1.0f / len;
                        const float v[3] = {x * inv * f20, y * inv * f20, z * inv * f20};
                        const float b[3] = {1.0f, -2.0f, 3.5f};
                        for (uint32_t k = 0; k < 3u; ++k)
                            GA2T_CHECK(get32(nodeOf(i) + 4u * k) == bitsOf(b[k] + v[k]));
                    }
                }
                struct Gate
                {
                    int32_t state;
                    uint32_t spawned, x;
                    int32_t expect;
                };
                const std::vector<Gate> gates = {{1, 1u, bitsOf(1.0f), 1}, {1, 1u, bitsOf(1.5f), 1}, {1, 1u, bitsOf(2.5f), 1},
                                                 {1, 1u, bitsOf(2.6f), 2}, {1, 1u, 0x7fc00000u, 2},  {1, 1u, bitsOf(100.0f), 2},
                                                 {0, 0u, bitsOf(0.0f), 0}, {3, 0u, bitsOf(0.0f), 3}};
                for (const Gate &g : gates)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    freeWorld(2u, 0x20);
                    put32(kM + 0x18u, static_cast<uint32_t>(g.state));
                    put32(kM + 0x2cu, g.spawned);
                    put32(kM + 0x10u, g.x);
                    invoke<&Game_SpawnModelColBurst_C02980>(env, guest, entry, gptr<void>(kMgr));
                    GA2T_CHECK(get32(kM + 0x18u) == static_cast<uint32_t>(g.expect) && stubs().seen.empty() && get32(kM + 8u) == nodeOf(0));
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                queueWorld();
                freeWorld(1u, 0x20);
                put32(kM + 0x18u, 2u);
                put32(kMgr + 0x30u, 3u);
                invoke<&Game_SpawnModelColBurst_C02980>(env, guest, entry, gptr<void>(kMgr));
                GA2T_CHECK(get32(kStack - 0x60u - 0x30u) == 3u && stubs().seen.empty() && env.preserved() && entered(env, guest));
            }
            return counters().failures - before;
        }

        // ------------------------------------------------------------------------------------------- C03043
        int runSpin3043()
        {
            EnvGuard guard;
            const int before = counters().failures;
            const uint32_t entry = kAddr_Game_UpdateSpinningModelCol_C03043;
            struct Case
            {
                uint32_t dir;
                float dt, speed, age;
                uint32_t queued, queued58;
            };
            const std::vector<Case> cases = {
                {1u, 0.5f, 2.0f, 1.0f, 0u, 0u},    {0u, 0.25f, -3.0f, 0.5f, 0u, 0u},    {1u, 1.0f, 2.0f, 3.5f, 0u, 0u},
                {0u, 1.0f, 2.0f, 3.5f, 0x00990000u, 0x009a0000u}, {1u, 0.1f, 0.0005f, 0.0f, 0u, 0x009a0000u},
                {1u, 0.1f, -0.0005f, 0.0f, 0x00990000u, 0u},      {1u, 0.1f, 0.001f, 0.0f, 0u, 0u},
                {1u, 0.1f, 0.5f, 4.0f, 0u, 0u},                   {1u, 0.1f, 0.5f, 3.95f, 0u, 0u},
            };
            for (bool guest : {true, false})
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    queueWorld();
                    const uint32_t S = kSource;
                    for (uint32_t o = 0; o < 0x100u; o += 4u)
                        put32(S + o, 0x3f000000u + o * 4u);
                    put32(S + 0xB0u, c.dir);
                    put32(S + 0xA4u, bitsOf(c.speed));
                    put32(S + 0xACu, bitsOf(c.age));
                    put32(S + 0xB8u, c.queued);
                    put32(S + 0x58u, c.queued58);
                    put32(S + 0xA0u, 1u);
                    put32(c.queued + 0x30u, 3u);
                    put32(c.queued58 + 0x30u, 3u);
                    uint32_t oldMat[16], vel[3], pos[3];
                    for (uint32_t k = 0; k < 16u; ++k)
                        oldMat[k] = get32(S + 0x60u + 4u * k);
                    for (uint32_t k = 0; k < 3u; ++k)
                    {
                        vel[k] = get32(S + 0x80u + 4u * k);
                        pos[k] = get32(S + 0x90u + 4u * k);
                    }
                    // the preserved f20 of the caller is dt's copy in the original; f12 carries dt
                    invoke<&Game_UpdateSpinningModelCol_C03043>(env, guest, entry, gptr<void>(S), c.dt);
                    // the rotation: Rz(angle) of the identity by the callee, then rows * R as mula / madda / madda / madd
                    float angle = c.dt * fl(0x41490FDAu);
                    if (c.dir == 0u)
                        angle = -angle;
                    identity(kScratch);
                    sceVu0RotMatrixZ(gptr<float>(kScratch + 0x100u), gptr<float>(kScratch), angle);
                    uint32_t resMat[16];
                    for (uint32_t row = 0; row < 4u; ++row)
                        for (uint32_t lane = 0; lane < 4u; ++lane)
                        {
                            const auto m = [&](uint32_t r) { return fl(get32(kScratch + 0x100u + 16u * r + 4u * lane)); };
                            const auto src = [&](uint32_t k) { return fl(oldMat[4u * row + k]); };
                            float acc = m(0) * src(0);
                            acc = acc + m(1) * src(1);
                            acc = acc + m(2) * src(2);
                            const float res = acc + m(3) * src(3);
                            if (row != 3u || lane == 3u) // row 3 xyz is the position, moved afterwards
                                GA2T_CHECK(get32(S + 0x60u + 16u * row + 4u * lane) == bitsOf(res));
                            resMat[4u * row + lane] = bitsOf(res);
                        }
                    const float dt = c.dt;
                    const float age = c.age + dt;
                    float speed = c.speed;
                    const float f1 = (speed * dt) / 10.0f;
                    speed = speed - f1;
                    GA2T_CHECK(get32(S + 0xACu) == bitsOf(age) || get32(S + 0xACu) == 0u);
                    GA2T_CHECK(get32(S + 0xA4u) == bitsOf(speed));
                    // the matrix rows 2 and 3 overlap the velocity (+0x80) and position (+0x90) vectors: the update reads the products
                    for (uint32_t k = 0; k < 3u; ++k)
                    {
                        vel[k] = resMat[8u + k];
                        pos[k] = resMat[12u + k];
                    }
                    float p[3];
                    p[0] = fl(pos[0]) + (fl(vel[0]) * speed) * dt;
                    p[1] = fl(pos[1]) + ((fl(vel[1]) * speed) * dt);
                    p[2] = fl(pos[2]) + ((fl(vel[2]) * speed) * dt);
                    for (uint32_t k = 0; k < 3u; ++k)
                        GA2T_CHECK(get32(S + 0x90u + 4u * k) == bitsOf(p[k]));
                    const bool release = 4.0f < age || std::fabs(speed) < fl(0x3A83126Eu);
                    if (release)
                    {
                        GA2T_CHECK(get32(S + 0xA0u) == 4u && get32(S + 0xACu) == 0u && get32(S + 0xB8u) == 0u && get32(S + 0x58u) == 0u);
                        for (uint32_t k = 0; k < 4u; ++k)
                            GA2T_CHECK(get32(S + 0xC0u + 4u * k) == get32(S + 0x90u + 4u * k));
                    }
                    else
                    {
                        GA2T_CHECK(get32(S + 0xA0u) == 1u && get32(S + 0xACu) == bitsOf(age));
                        GA2T_CHECK(get32(S + 0xB8u) == c.queued && get32(S + 0x58u) == c.queued58);
                    }
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
            return counters().failures - before;
        }
    }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    int runW142RowsC02983() { return runRows983(kAddr_Game_SpawnModelColRows_C02983); }
    GA2T_REGISTER(runW142RowsC02983);
    int runW142SourceC02981() { return runSource981(kAddr_Game_SpawnModelColSource_C02981); }
    GA2T_REGISTER(runW142SourceC02981);
#endif
    int runW142BurstC02980() { return runBurst980(); }
    GA2T_REGISTER(runW142BurstC02980);
    int runW142SpinC03043() { return runSpin3043(); }
    GA2T_REGISTER(runW142SpinC03043);
}
GA2_END_DISC_NS
