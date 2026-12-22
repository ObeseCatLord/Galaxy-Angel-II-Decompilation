// t154: the particle emitter step (C03521). The random numbers are drawn ahead from the generator (state saved and put
// back); the trigonometry uses the already verified Axl_Sin / Axl_Cos; every other value is computed here from the listing.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "w_t115_support.h"

#include <algorithm>
#include <cmath>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kEmitter = 0x00901000u, kParticles = 0x00902000u;

        float F(uint32_t a) { return floatOf(get32(a)); }
        void putF(uint32_t a, float v) { put32(a, floatBitsOf(v)); }

        struct Draws
        {
            std::vector<uint32_t> words;
            size_t next = 0;
            float scaled() { return static_cast<float>(static_cast<int32_t>(words[next++]) >> 8) * floatOf(0x34000001u); }
        };

        struct Particle
        {
            float w[16];
            bool set[16];
        };

        void emitCase(uint32_t shape, uint32_t wanted, uint32_t spread, uint32_t freeCount, float spreadSign, bool guest)
        {
            R5900Context *const oldCtx = ::ga2::g_env.ctx;
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (env.ok)
                {
                    env.prepare();
                    put32(kSelf + 0x10u, kEmitter);
                    for (uint32_t i = 0; i < 4u; ++i)
                        putF(kSelf + 4u * i, 10.0f + static_cast<float>(i));
                    put32(kSelf + 0x1Cu, 5u);
                    put32(kSelf + 0x18u, freeCount ? kParticles : 0u);
                    for (uint32_t i = 0; i < freeCount; ++i)
                    {
                        for (uint32_t w = 0; w < 16u; ++w)
                            put32(kParticles + 0x40u * i + 4u * w, 0xcafe0000u + w);
                        put32(kParticles + 0x40u * i, i + 1u < freeCount ? kParticles + 0x40u * (i + 1u) : 0u);
                    }
                    for (uint32_t o = 0x10u; o < 0x20u; o += 4u)
                        put32(kEmitter + o, 0x11110000u + o);
                    put32(kEmitter + 0x50u, 0x3f111111u);
                    put32(kEmitter + 0x54u, 0x3f222222u);
                    putF(kEmitter + 0x9Cu, 30.0f);
                    putF(kEmitter + 0xA0u, 4.0f);
                    putF(kEmitter + 0xA4u, 2.0f);
                    putF(kEmitter + 0xA8u, 0.5f);
                    put32(kEmitter + 0xCCu, wanted);
                    put32(kEmitter + 0xD0u, spread);
                    put32(kEmitter + 0xD8u, shape);
                    const float fields[9] = {3.0f, 5.0f, 7.0f, 0.5f, 0.75f, spreadSign * 2.0f, 0.25f, 0.125f, 0.0625f};
                    for (uint32_t i = 0; i < 9u; ++i)
                        putF(kEmitter + 0xDCu + 4u * i, fields[i]);

                    Draws draws;
                    for (unsigned i = 0; i < 200u; ++i)
                        draws.words.push_back(0u);
                    // a filled generator state (position 0)
                    uint32_t seed = 0x12345u + shape;
                    put32(kData_RngState_7fd890, 0u);
                    for (uint32_t i = 1u; i < 0x240u; ++i)
                    {
                        seed = seed * 1664525u + 1013904223u;
                        put32(kData_RngState_7fd890 + 4u * i, seed);
                    }
                    std::vector<uint8_t> saved(mem(kData_RngState_7fd890), mem(kData_RngState_7fd890) + 0x1000u);
                    for (auto &w : draws.words)
                        w = Axl_NextRandomFromGlobalState();
                    std::memcpy(mem(kData_RngState_7fd890), saved.data(), saved.size());

                    const int32_t first = static_cast<int32_t>(draws.words[draws.next++]);
                    const int32_t divisor = static_cast<int32_t>(spread + 1u);
                    const int32_t rest = divisor == 0 ? first : first % divisor;
                    if (divisor == 0)
                    {
                        wanted = 2u - static_cast<uint32_t>(first); // two particles
                        put32(kEmitter + 0xCCu, wanted);
                        env.ctx.cop0_epc = 0u;
                    }
                    int32_t total = static_cast<int32_t>(wanted + static_cast<uint32_t>(rest));
                    const uint32_t emitted = total <= 0 ? 0u : std::min(static_cast<uint32_t>(total), freeCount);

                    std::vector<Particle> expect(emitted);
                    for (uint32_t n = 0; n < emitted; ++n)
                    {
                        Particle &p = expect[n];
                        for (auto &s : p.set)
                            s = false;
                        const auto put = [&](unsigned word, float v) {
                            p.w[word] = v;
                            p.set[word] = true;
                        };
                        const float pi = floatOf(0x40490FDAu);
                        const float life = 30.0f + 4.0f * draws.scaled();
                        const float speed = 2.0f + 0.5f * draws.scaled();
                        const float self[4] = {10.0f, 11.0f, 12.0f, 13.0f};
                        float dir[3] = {floatOf(0xcafe0004u), floatOf(0xcafe0005u), floatOf(0xcafe0006u)};
                        if (shape == 0u)
                        {
                            for (unsigned i = 0; i < 3u; ++i)
                                put(i, self[i] + fields[i] * (draws.scaled() - 0.5f));
                            put(3, 1.0f);
                            dir[0] = fields[3] + fields[6] * (draws.scaled() - 0.5f);
                            dir[1] = fields[4] + fields[7] * (draws.scaled() - 0.5f);
                            dir[2] = fields[5] + fields[8] * (draws.scaled() - 0.5f);
                            if (dir[0] > 0.001f && dir[1] > 0.001f && dir[2] > 0.001f)
                            {
                                const float len = std::sqrt((dir[0] * dir[0] + dir[1] * dir[1]) + dir[2] * dir[2]);
                                const float inv = 1.0f / (0.0f + len);
                                for (float &d : dir)
                                    d = (d * inv) * speed;
                                put(7, 0.0f); // vsub vf6 then three lanes: w = 0
                            }
                            else
                                put(7, 0.0f);
                        }
                        else if (shape == 1u)
                        {
                            float phi = draws.scaled();
                            const float u = draws.scaled();
                            const float theta = fields[3] * u + fields[4] * (1.0f - u);
                            phi = (phi + phi) * pi;
                            dir[0] = Axl_Sin(theta) * Axl_Cos(phi);
                            dir[1] = -Axl_Cos(theta);
                            dir[2] = Axl_Sin(theta) * Axl_Sin(phi);
                            for (float &d : dir)
                                d = d * speed;
                            for (unsigned i = 0; i < 4u; ++i)
                                put(i, self[i]);
                            put(7, 0.0f);
                        }
                        else if (shape == 2u)
                        {
                            const float u = draws.scaled();
                            const float radius = fields[0] * u + fields[1] * (1.0f - u);
                            float phi = draws.scaled();
                            phi = (phi + phi) * pi;
                            dir[0] = Axl_Sin(phi);
                            dir[1] = -Axl_Cos(phi);
                            dir[2] = 0.0f;
                            for (unsigned i = 0; i < 3u; ++i)
                                put(i, self[i] + dir[i] * radius);
                            put(3, self[3]); // vadd.xyz keeps self's w
                            for (float &d : dir)
                                d = d * speed;
                            put(7, 0.0f);
                        }
                        else if (shape == 3u)
                        {
                            const float r1 = draws.scaled(), r2 = draws.scaled(), r3 = draws.scaled();
                            const float theta = (r1 + r1) * pi, phi = r2 * pi;
                            const float mix = fields[6] * r3 + fields[7] * (1.0f - r3);
                            dir[0] = Axl_Sin(phi) * Axl_Cos(theta);
                            dir[1] = -Axl_Cos(phi);
                            dir[2] = Axl_Sin(phi) * Axl_Sin(theta);
                            const float t = draws.scaled();
                            for (unsigned i = 0; i < 3u; ++i)
                            {
                                const float a = fields[i], b = fields[3 + i];
                                const float blended = a * t + b * ((0.0f + 1.0f) - t);
                                put(i, (self[i] + blended) + dir[i] * mix);
                            }
                            put(3, self[3]);
                            for (float &d : dir)
                                d = d * speed;
                            put(7, 0.0f);
                        }
                        for (unsigned i = 0; i < 3u; ++i)
                            if (shape <= 3u)
                                put(4 + i, dir[i]);
                        for (unsigned i = 0; i < 4u; ++i)
                            put(8 + i, floatOf(0x11110010u + 4u * i));
                        put(12, floatOf(0x3f111111u));
                        put(13, floatOf(0x3f222222u));
                        put(14, 0.0f);
                        put(15, life);
                    }

                    if (guest)
                    {
                        (void)invoke<&Game_EmitParticles_C03521>(env, true, kAddr_Game_EmitParticles_C03521, gptr<void>(kSelf));
                        GA2T_CHECK(env.ctx.pc == kReturn);
                    }
                    else
                    {
                        env.ctx.pc = 0x00400100u;
                        Game_EmitParticles_C03521(gptr<void>(kSelf));
                    }
                    if (divisor == 0)
                        GA2T_CHECK(env.ctx.cop0_epc == kAddr_Game_EmitParticles_C03521 + 0x78u);
                    else
                        GA2T_CHECK(env.preserved());
                    GA2T_CHECK(get32(kSelf + 0x1Cu) == 5u + emitted);
                    GA2T_CHECK(get32(kSelf + 0x18u) ==
                               (emitted < freeCount ? kParticles + 0x40u * emitted : 0u));
                    for (uint32_t n = 0; n < emitted; ++n)
                        for (uint32_t w = 0; w < 16u; ++w)
                        {
                            const uint32_t got = get32(kParticles + 0x40u * n + 4u * w);
                            if (expect[n].set[w])
                                GA2T_CHECK(got == floatBitsOf(expect[n].w[w]));
                            else if (w != 0u)
                                GA2T_CHECK(got == 0xcafe0000u + w);
                        }
                }
            }
            ::ga2::g_env.ctx = oldCtx;
        }
    }

    int runW154Emitter()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            for (uint32_t shape : {0u, 1u, 2u, 3u, 4u, 0xFFFFFFFFu})
                emitCase(shape, 3u, 0u, 8u, 1.0f, guest);
            emitCase(0u, 3u, 0u, 8u, -1.0f, guest); // a direction component below 0.001: not normalised
            emitCase(1u, 40u, 6u, 3u, 1.0f, guest); // the free list runs out; the random part of the count
            emitCase(2u, 2u, 0u, 0u, 1.0f, guest);  // empty free list
            emitCase(2u, 0u, 0u, 4u, 1.0f, guest);  // nothing to emit
            emitCase(2u, 0x80000000u, 0u, 4u, 1.0f, guest);
        }
        emitCase(0u, 0u, 0xFFFFFFFFu, 8u, 1.0f, true); // divisor 0: the break, then HI = the random number
        return counters().failures - before;
    }
    GA2T_REGISTER(runW154Emitter);
}
GA2_END_DISC_NS
