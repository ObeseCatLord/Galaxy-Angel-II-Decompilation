// t230: the two angle functions (against cosines worked out by hand) and the render state quadword C04974.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t230.h"
#include "ga2/fpu.h"
#include "w_t213_support.h"

#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t213test;

    namespace
    {
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        template <auto Fn>
        void angleCases(uint32_t entry)
        {
            constexpr uint32_t kAxis = 0x00700000u, kFrom = 0x00700010u, kTo = 0x00700020u;
            struct Case
            {
                float ax, ay, az, dx, dy, dz;
                bool zero;
                float dot, lengths; // the cosine is their quotient as the EE divides it
            };
            // lengths are exact square roots, so dot and product of the lengths are exact
            const Case cases[] = {
                {1, 0, 0, 0, 2, 0, false, 0.0f, 2.0f},     {2, 0, 0, 5, 0, 0, false, 10.0f, 10.0f},
                {-3, 0, 0, 4, 0, 0, false, -12.0f, 12.0f}, {0, 0, 2, 0, 4, 3, false, 6.0f, 10.0f},
                {3, 4, 0, -4, 3, 0, false, 0.0f, 25.0f},   {0, 3, 4, 0, -5, 0, false, -15.0f, 25.0f},
                {0, 0, 0, 1, 2, 3, true, 0.0f, 1.0f},      {1, 2, 3, 0, 0, 0, true, 0.0f, 1.0f},
            };
            for (const Case &c : cases)
                for (const bool guest : {true, false})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return;
                    // w words that must not take part in the lengths or the dot product
                    put3(kAxis, c.ax, c.ay, c.az);
                    putF(kAxis + 0xcu, 100.0f);
                    put3(kFrom, 5.0f, 7.0f, 9.0f);
                    putF(kFrom + 0xcu, 300.0f);
                    put3(kTo, 5.0f + c.dx, 7.0f + c.dy, 9.0f + c.dz);
                    putF(kTo + 0xcu, 200.0f);
                    env.prepare();
                    env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    uint32_t got;
                    if (guest)
                    {
                        (void)invoke<Fn>(env, true, entry, gptr<float>(kAxis), gptr<float>(kFrom), gptr<float>(kTo));
                        got = floatBitsOf(env.ctx.f[0]);
                    }
                    else
                        got = floatBitsOf(Fn(gptr<float>(kAxis), gptr<float>(kFrom), gptr<float>(kTo)));
                    if (guest)
                        GA2T_CHECK(env.preserved());
                    const float want = c.zero ? 0.0f : Libc_acosf_C05483(::ga2::fdivS(c.dot, c.lengths));
                    GA2T_CHECK(got == floatBitsOf(want));
                }
        }
#endif

        void quadCases()
        {
            struct Case
            {
                uint32_t mode, kind;
                int result;
                uint32_t value, flags;
                bool current; // the pair already holds the quadword
            };
            const Case cases[] = {
                {0u, 1u, -1, 0u, 0u, false},          {1u, 5u, -1, 0u, 0u, false},
                {1u, 0xffffffffu, -1, 0u, 0u, false}, {0x40000000u, 1u, -1, 0u, 0u, false},
                {1u, 0u, 1, 0xau, 1u, false},         {1u, 1u, 1, 0x1f4u, 0x21u, false},
                {1u, 2u, 1, 0x3e8u, 5u, false},       {1u, 3u, 1, 0x3e8u, 0x25u, false},
                {1u, 4u, 1, 0x77u, 1u, false},        {1u, 1u, 1, 0x1f4u, 0x21u, true},
            };
            for (const Case &c : cases)
            {
                uint64_t result = 99u;
                same(
                    [&] {
                        put32(kData_State_Plugin_t230 + 8u, c.mode);
                        put32(kData_State_Plugin_t230 + 0x10u, c.kind);
                        put32(kData_AxlBss - 0x20u, c.current ? c.value : c.value + 1u);
                        put32(kData_AxlBss - 0x1cu, c.flags);
                        put32(kStack - 0x20u, 0x77u); // the frame word past the table, which kind 4 of mode 1 reads
                    },
                    [&](Env &env) {
                        result = invoke<&Axl_QueueStateQuad_C04974>(env, true, kAddr_Axl_QueueStateQuad_C04974);
                    },
                    [&] {
                        if (c.result < 0 || c.current)
                            return;
                        put32(kScratch, c.value);
                        put32(kScratch + 4u, c.flags);
                        put32(kScratch + 8u, 0u);
                        put32(kScratch + 0xcu, 0u);
                        Axl_QueueQuadword(gptr<void>(kScratch));
                    });
                GA2T_CHECK(result == static_cast<uint64_t>(static_cast<int64_t>(c.result)));
            }
        }
    }

    int runW230Math()
    {
        const int before = counters().failures;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        angleCases<&Game_AngleToPoint_C03075>(kAddr_Game_AngleToPoint_C03075);
        angleCases<&Game_AngleToPoint_C03136>(kAddr_Game_AngleToPoint_C03136);
#endif
        quadCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW230Math);
}
GA2_END_DISC_NS
