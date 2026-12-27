// t226: node pose interpolation (C04897), the screen block copy (C04773), the object draw with a material (C04947) and the
// hash table copy (C07232). Callees are run by hand from the same seed; the computed values are written out.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t226.h"
#include "w_t157_support.h"
#include "w_t197_support.h"

#include <cstdint>
#include <cstring>
#include <limits>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w226a
    {
        using ::ga2::gptr;
        using namespace t197test;
        using ::t115test::put16;
        using Calls = std::vector<std::pair<unsigned, uint64_t>>;

        Calls calls()
        {
            Calls out;
            for (const Seen &s : stubs().seen)
                out.emplace_back(s.stub, s.a0);
            return out;
        }

        // C04897
        void poseCases()
        {
            constexpr uint32_t kOut = 0x00700000u, kFrom = 0x00700100u, kTo = 0x00700200u, kOutNodes = 0x00701000u,
                               kFromNodes = 0x00702000u, kToNodes = 0x00703000u;
            struct Case
            {
                float t, clamped;
                uint32_t count;
            };
            const Case cases[] = {{0.25f, 0.25f, 2u},  {0.0f, 0.0f, 1u},   {1.0f, 1.0f, 1u},
                                  {-2.0f, 0.0f, 1u},   {3.0f, 1.0f, 1u},   {0.75f, 0.75f, 0u},
                                  {std::numeric_limits<float>::quiet_NaN(), 1.0f, 1u}};
            const float from[4] = {1.0f, 2.0f, 8.0f, 9.0f}, to[4] = {5.0f, 10.0f, -4.0f, 100.0f};
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    const auto seed = [&] {
                        put32(kOut + 0x14u, kOutNodes);
                        put32(kFrom + 0x14u, kFromNodes);
                        put32(kTo + 0x14u, kToNodes);
                        put16(kFrom + 8u, static_cast<uint16_t>(c.count));
                        for (uint32_t i = 0; i < 2u; ++i)
                        {
                            const uint32_t n = 0x50u * i;
                            for (uint32_t k = 0; k < 4u; ++k)
                            {
                                putF(kFromNodes + n + 0x10u + 4u * k, from[k] + static_cast<float>(i));
                                putF(kToNodes + n + 0x10u + 4u * k, to[k] + static_cast<float>(i));
                                putF(kFromNodes + n + 0x30u + 4u * k, to[k] * 2.0f);
                                putF(kToNodes + n + 0x30u + 4u * k, from[k] * 4.0f);
                                putF(kFromNodes + n + 0x40u + 4u * k, k == 3u ? 1.0f : 0.0f);
                                putF(kToNodes + n + 0x40u + 4u * k, k == 1u ? 1.0f : 0.0f);
                            }
                        }
                    };
                    // from + (to - from) * t per lane, w stored 1.0
                    const auto expected = [&] {
                        for (uint32_t i = 0; i < c.count; ++i)
                        {
                            const uint32_t n = 0x50u * i;
                            for (uint32_t k = 0; k < 3u; ++k)
                            {
                                const float a = from[k] + static_cast<float>(i), b = to[k] + static_cast<float>(i);
                                putF(kOutNodes + n + 0x10u + 4u * k, a + (b - a) * c.clamped);
                                const float d = to[k] * 2.0f, e = from[k] * 4.0f;
                                putF(kOutNodes + n + 0x30u + 4u * k, d + (e - d) * c.clamped);
                            }
                            putF(kOutNodes + n + 0x1cu, 1.0f);
                            putF(kOutNodes + n + 0x3cu, 1.0f);
                            Axl_QuatSlerp_C04807(gptr<float>(kOutNodes + n + 0x40u), gptr<float>(kFromNodes + n + 0x40u),
                                                 gptr<float>(kToNodes + n + 0x40u), c.clamped);
                        }
                    };
                    bool preserved = false;
                    same(
                        env, seed,
                        [&] {
                            (void)invoke<&Axl_InterpolateNodePoses_C04897>(env, guest, kAddr_Axl_InterpolateNodePoses_C04897,
                                                                           gptr<void>(kOut), gptr<void>(kFrom),
                                                                           gptr<void>(kTo), c.t);
                            preserved = env.preserved();
                        },
                        expected, __LINE__);
                    GA2T_CHECK(preserved);
                }
        }

        // C04773
        void screenBlockCases()
        {
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                const auto seed = [&] {
                    openPacket();
                    for (uint32_t i = 0; i < 0x30u; i += 4u)
                        put32(kData_Obj_ScreenBlock_t226 + i, 0xab000000u + i);
                };
                uint64_t got = 0, want = 0;
                bool preserved = false;
                same(
                    env, seed,
                    [&] {
                        got = invoke<&Axl_CopyScreenBlockToPacket_C04773>(env, guest, kAddr_Axl_CopyScreenBlockToPacket_C04773);
                        preserved = env.preserved();
                    },
                    [&] {
                        want = static_cast<uint32_t>(Axl_CopyToPacket(gptr<void>(kData_Obj_ScreenBlock_t226), 3).addr);
                    },
                    __LINE__);
                GA2T_CHECK(static_cast<uint32_t>(got) == static_cast<uint32_t>(want) && preserved);
            }
        }

        // C04947
        void materialCases()
        {
            constexpr uint32_t kSelf = 0x00710000u, kObject = 0x00711000u, kPipeline = 0x00712000u, kTransform = 0x00713000u,
                               kMaterial = 0x00714000u, kNode = 0x00715000u, kRender = 0x00716000u, kTexture = 0x00717000u,
                               kTable = 0x00718000u;
            struct Case
            {
                bool object, transform, material;
                uint32_t flags;
                bool table;
                uint32_t element;
            };
            const Case cases[] = {{false, true, true, 0x101u, true, 1u},  {true, true, false, 0x101u, true, 1u},
                                  {true, false, false, 0u, false, 0u},    {true, true, true, 0u, true, 0u},
                                  {true, false, true, 0u, true, 1u},      {true, true, true, 1u, true, 1u},
                                  {true, false, true, 1u, false, 0u},     {true, true, true, 0x100u, true, 1u},
                                  {true, false, true, 0x100u, false, 1u}, {true, true, true, 0x80000000u, false, 0u}};
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    const auto seed = [&] {
                        t157test::seedStdio();
                        openPacket();
                        put32(kSelf + 8u, c.flags);
                        put32(kSelf + 0x10u, c.transform ? kTransform : 0u);
                        put32(kSelf + 0x14u, c.material ? kMaterial : 0u);
                        put32(kSelf + 0x1cu, c.object ? kObject : 0u);
                        for (uint32_t i = 0; i < 16u; ++i)
                        {
                            putF(kTransform + 0x70u + 4u * i, static_cast<float>(i + 1u));
                            putF(kTable + 4u * i, static_cast<float>(100u + i));
                        }
                        putF(kTransform + 0xb0u, 0.5f);
                        for (uint32_t i = 0; i < 0x40u; i += 4u)
                            put32(kMaterial + 0x10u + i, 0x52000000u + i);
                        seedTexture(kTexture, 64u, 32u);
                        put32(kMaterial + 0x50u, kNode);
                        put32(kNode, kMaterial + 0x50u);
                        put32(kNode - 0x10u, c.element);
                        put32(kMaterial + 0x5cu, kTexture);
                        put32(kMaterial + 0x60u, 0x123456f5u);
                        put32(kMaterial + 0x68u, c.table ? kTable : 0u);
                        put32(kObject + 4u, kPipeline);
                        put32(kPipeline, kRender);
                        put32(kPipeline + 0x34u, stubAddress(0));
                        put32(kPipeline + 0x1cu, stubAddress(1));
                        put32(kPipeline + 0x30u, stubAddress(2));
                        // C04840 first makes the pipeline current; with +0x4c of that state set, its +0x18 is called
                        put32(kPipeline + 0x18u, stubAddress(3));
                        put32(kData_Obj_C04725 + 0x4cu, 1u);
                        std::memset(mem(kStack - 0x200u), 0, 0x200u);
                    };
                    uint64_t result = 0;
                    bool preserved = false;
                    Calls got, want;
                    same(
                        env, seed,
                        [&] {
                            result = invoke<&Axl_DrawObjectWithMaterial_C04947>(
                                env, guest, kAddr_Axl_DrawObjectWithMaterial_C04947, gptr<void>(kSelf));
                            preserved = env.preserved();
                            if (c.object) {
                                constexpr uint32_t callback = kStack - 0xb0u - 0x40u;
                                GA2T_CHECK(get32(callback + 0x18u) == kSelf);
                                GA2T_CHECK(get32(callback + 0x38u) == kAddr_Axl_DrawObjectWithMaterial_C04947 + 0x11cu);
                                if (c.material)
                                    GA2T_CHECK(get32(callback + 0x20u) == kMaterial + 0x5cu);
                                if (c.material && (c.flags & 0x100u))
                                    GA2T_CHECK(get32(callback + 0x10u) == kStack - 0x70u);
                            }
                            got = calls();
                        },
                        [&] {
                            if (!c.object)
                                return;
                            // the frame of the original: matrices at +0 and +0x40, the flags at +0x80
                            const uint32_t sp = kStack - 0xb0u;
                            put32(sp + 0x80u, c.flags);
                            set(env.ctx, 29u, sp);
                            if (c.transform)
                                AxlAddMatrix(1u, gptr<float>(kTransform + 0x70u));
                            else
                            {
                                sceVu0UnitMatrix(gptr<float>(sp));
                                AxlAddMatrix(1u, gptr<float>(sp));
                            }
                            if (c.material)
                            {
                                if (c.flags != 0u)
                                {
                                    if (c.transform)
                                        (void)Axl_SetScaledParam7_C04747(gptr<void>(kMaterial + 0x10u), 0.5f);
                                    else
                                        (void)Axl_SetRenderParam7_C04746(uint64_t{kMaterial + 0x10u});
                                }
                                if ((c.flags & 0x100u) != 0u)
                                {
                                    if (c.table)
                                        Axl_SetTableMatrix(gptr<const void>(kTable), 0);
                                    else
                                    {
                                        sceVu0UnitMatrix(gptr<float>(sp + 0x40u));
                                        Axl_SetTableMatrix(gptr<const void>(sp + 0x40u), 0);
                                    }
                                }
                                if (c.element != 0u)
                                    (void)Axl_SetRasterTextureStateModified_C04712(uint64_t{kTexture}, 0, 8u, 0u, 0u, 0u, 5u);
                            }
                            Axl_RunObjectCallbacks_C04840(uint64_t{kObject}, uint64_t{sp + 0x80u});
                            set(env.ctx, 29u, kStack);
                            want = calls();
                        },
                        __LINE__);
                    GA2T_CHECK(result == 1u && preserved);
                    if (c.object)
                    {
                        GA2T_CHECK(got == want && got.size() == 4u);
                        // the flags word of the frame is what the first callback gets
                        GA2T_CHECK(got.size() > 1u && got[0].first == 3u && got[1].first == 0u &&
                                   got[1].second == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(c.flags))));
                    }
                    else
                        GA2T_CHECK(got.empty());
                }
        }

        // C07232
#if GA2_FAMILY_IS(A)
        void cloneCases()
        {
            constexpr uint32_t kSource = 0x00720000u, kChains = 0x00720100u, kNodes = 0x00720200u, kBlock = 0x00a00000u;
            const uint32_t heaps[] = {0x40u, 0x50u, 0x60u, 0x70u, 0x80u, 0x90u, 0xa0u, 0xc0u, 0x100u, 0x140u, 0x200u, 0x800u};
            bool sawNull = false, sawCopy = false;
            for (const uint32_t buckets : {3u, 0u})
                for (const uint32_t heap : heaps)
                    for (const bool guest : {false, true})
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        const auto seed = [&] {
                            t157test::seedStdio();
                            std::memset(mem(kBlock), 0, 0x1000u);
                            ::t36test::seedHeap(kData_Heap_Default, kBlock, heap);
                            put32(kData_Word_AsnFreeCount_t157, 0u);
                            put32(kSource, 0x11111111u);
                            put32(kSource + 4u, buckets);
                            put32(kSource + 8u, 0x33333333u);
                            put32(kSource + 0xcu, kChains);
                            // bucket 0: two nodes, bucket 1: empty, bucket 2: one node
                            put32(kChains, kNodes);
                            put32(kChains + 4u, 0u);
                            put32(kChains + 8u, kNodes + 0x40u);
                            for (uint32_t i = 0; i < 3u; ++i)
                            {
                                for (uint32_t k = 0; k < 3u; ++k)
                                    put32(kNodes + 0x20u * i + 4u * k, 0x100u * (i + 1u) + k);
                                put32(kNodes + 0x20u * i + 0xcu, i == 0u ? kNodes + 0x20u : 0u);
                            }
                        };
                        uint32_t got = 0, want = 0;
                        bool preserved = false;
                        same(
                            env, seed,
                            [&] {
                                got = static_cast<uint32_t>(invoke<&Common_CloneHashTable_C07232>(
                                    env, guest, kAddr_Common_CloneHashTable_C07232, gptr<const void>(kSource)));
                                preserved = env.preserved();
                                if (got != 0u && buckets == 3u)
                                {
                                    const uint32_t array = get32(got + 0xcu);
                                    GA2T_CHECK(get32(got) == 0x11111111u && get32(got + 4u) == 3u && get32(got + 8u) == 0x33333333u);
                                    const uint32_t first = get32(array), third = get32(array + 8u);
                                    GA2T_CHECK(first != 0u && get32(first) == 0x200u); // reversed: the second node leads
                                    GA2T_CHECK(get32(get32(first + 0xcu)) == 0x100u && get32(get32(first + 0xcu) + 0xcu) == 0u);
                                    GA2T_CHECK(get32(array + 4u) == 0u && get32(third + 8u) == 0x302u && get32(third + 0xcu) == 0u);
                                }
                            },
                            [&] {
                                const uint32_t table = C04484(0x10u).addr;
                                if (table == 0u)
                                    return;
                                std::memcpy(mem(table), mem(kSource), 16u);
                                const uint32_t array = Common_AllocZeroed_C04485(static_cast<int32_t>(buckets), 4).addr;
                                put32(table + 0xcu, array);
                                if (array == 0u)
                                {
                                    (void)Asn_FreeBlock_C04487(gptr<void>(table));
                                    return;
                                }
                                for (uint32_t i = 0; i < buckets; ++i)
                                {
                                    put32(array + 4u * i, 0u);
                                    for (uint32_t node = get32(kChains + 4u * i); node != 0u; node = get32(node + 0xcu))
                                    {
                                        const uint32_t copy = C04484(0x10u).addr;
                                        if (copy == 0u)
                                        {
                                            (void)Asn_FreeBlock_C04487(gptr<void>(array));
                                            (void)Asn_FreeBlock_C04487(gptr<void>(table));
                                            return;
                                        }
                                        std::memcpy(mem(copy), mem(node), 16u);
                                        put32(copy + 0xcu, get32(array + 4u * i));
                                        put32(array + 4u * i, copy);
                                    }
                                }
                                want = table;
                            },
                            __LINE__);
                        GA2T_CHECK(got == want && preserved);
                        sawNull = sawNull || got == 0u;
                        sawCopy = sawCopy || got != 0u;
                    }
            GA2T_CHECK(sawNull && sawCopy);
        }
#endif
    }

    int runW226Axl()
    {
        const int before = ga2test::counters().failures;
        t197test::EnvGuard guard;
        w226a::poseCases();
        w226a::screenBlockCases();
        w226a::materialCases();
#if GA2_FAMILY_IS(A)
        w226a::cloneCases();
#endif
        return ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW226Axl);
}
GA2_END_DISC_NS
