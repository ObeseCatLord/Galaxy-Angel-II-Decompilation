// t233 model task tests. The release steps are compared over the whole image with the listing's callee sequence; the
// updates are checked value by value on a model whose animation has no channels.
#include "w_t233_support.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t131.h"

#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using ::ga2test::counters;
    namespace m233
    {
        using namespace t233test;

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kHandlesAt = 0x002b6640u, kGameAt = 0x002cca6cu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kHandlesAt = 0x002d2b40u, kGameAt = 0x002e8fbcu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kHandlesAt = 0x002b8140u, kGameAt = 0x002ce58cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kHandlesAt = 0x002e0bc0u, kGameAt = 0x002f7070u;
#else
        constexpr uint32_t kHandlesAt = 0x002d3bc0u, kGameAt = 0x002ea06cu;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kClumpsAt = 0x5c0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kClumpsAt = 0x734u;
#else
        constexpr uint32_t kClumpsAt = 0x670u;
#endif
        constexpr uint32_t kGameObj = 0x00780000u, kClumpMem = 0x00781000u;

        // the model, its animation info (flags, time), and the queue the task goes to when it has finished
        constexpr uint32_t kModelAt = kBody233, kInfoAt = kBody233 + 0x100u, kChunkAt = kBody233 + 0x200u,
                           kSourceOwner = kBody233 + 0x1000u, kSource = kBody233 + 0x2000u;
        constexpr uint32_t kTab = 0x00790000u, kFirst = 0x00790100u, kGen = 0x00790200u, kObjectVt = 0x00790300u,
                           kQueuedObject = 0x00791000u, kQueuedNode = 0x00792000u, kQueuedStub = 1u;

        void seedQueue()
        {
            std::memset(mem(kTab), 0, 0x3000u);
            put32(kData_Ptr_C03487_Handles, kTab);
            put32(kTab + 4u, kFirst);
            put32(kTab + 8u, kFirst + 32u);
            put32(kTab + 0x14u, kGen);
            for (uint32_t o = 0x1430u; o < 0x143cu; o += 4u)
                put32(kTab + o, 0u);
            put16(kObjectVt + 0x18u, 0x20u);
            put32(kObjectVt + 0x1cu, stubAddress(kQueuedStub));
            put32(kFirst, kQueuedObject);
            put32(kGen, 0x40u);
            put32(kQueuedObject + 8u, kObjectVt);
            put32(kQueuedNode + 0x30u, 0x00400000u);
            put32(kFirst + 4u * 7u, kQueuedNode);
            put32(kGen + 4u * 7u, 0x54u);
            put32(kObj233 + 0x30u, (0x54u << 16) | 7u);
        }
        bool queued()
        {
            unsigned n = 0;
            for (const Seen &s : stubs().seen)
                if (s.stub == kQueuedStub)
                {
                    GA2T_CHECK(static_cast<uint32_t>(s.a0) == kQueuedObject + 0x20u);
                    ++n;
                }
            GA2T_CHECK(n <= 1u);
            return n == 1u;
        }
        void seedModel(uint32_t flags, float time)
        {
            std::memset(mem(kBody233), 0, 0x3000u);
            put32(kModelAt + 4u, kInfoAt);
            put32(kModelAt + 8u, 0x00400000u);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kModelAt + 0x10u + 4u * i, 0xdead0000u + i);
            put32(kInfoAt, flags);
            putF(kInfoAt + 4u, time);
            put32(kInfoAt + 0x1cu, kChunkAt);
            put32(kChunkAt + 0x14u, 4u);
            put16(kChunkAt + 0x20u, 600u); // ten seconds
        }
        struct Life
        {
            uint32_t flags;
            float time, timeAfter;
            bool finished;
        };
        constexpr Life kLives[]{{1u, 1.0f, 1.25f, false}, {3u, 2.0f, 2.25f, false}, {0u, 1.0f, 1.0f, true},
                                {1u, 9.9f, 10.0f, true}};

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // 1ae0d0 lw 0x978(a0) / 1b00d8 lw 0x8(a0) / 1b9338 lw 0x978(a0)
        template <auto Fn>
        void atMatrix(uint32_t entry, uint32_t sourceAt)
        {
            for (const Life &k : kLives)
            {
                const auto seed = [&] {
                    begin();
                    std::memset(mem(kObj233), 0, 0x100u);
                    seedQueue();
                    seedModel(k.flags, k.time);
                    put32(kObj233 + 0x64u, kModelAt);
                    put32(kObj233 + 0x68u, kSourceOwner);
                    put32(kSourceOwner + sourceAt, kSource);
                    for (uint32_t i = 0; i < 16u; ++i)
                        put32(kSource + 4u * i, 0x42000000u + 0x1000u * i);
                };
                t181test::Fixture f;
                GA2T_CHECK(f.env.ok);
                seed();
                f.env.prepare();
                f.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                (void)invoke<Fn>(f.env, true, entry, gptr<void>(kObj233), 0.25f);
                GA2T_CHECK(f.env.preserved());
                for (uint32_t i = 0; i < 16u; ++i)
                    GA2T_CHECK(get32(kModelAt + 0x10u + 4u * i) == 0x42000000u + 0x1000u * i);
                GA2T_CHECK(getF(kInfoAt + 4u) == k.timeAfter);
                GA2T_CHECK(queued() == k.finished);
            }
        }
#endif

        void atPosition()
        {
            const float at[3]{11.0f, -22.0f, 33.5f};
            for (const Life &k : kLives)
            {
                t181test::Fixture f;
                GA2T_CHECK(f.env.ok);
                begin();
                std::memset(mem(kObj233), 0, 0x100u);
                seedQueue();
                seedModel(k.flags, k.time);
                put32(kObj233 + 0x64u, kModelAt);
                for (uint32_t i = 0; i < 3u; ++i)
                    putF(kObj233 + 0x70u + 4u * i, at[i]);
                f.env.prepare();
                f.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                (void)invoke<&Game_UpdateModelAtPosition_C02447>(f.env, true, kAddr_Game_UpdateModelAtPosition_C02447,
                                                                 gptr<void>(kObj233), 0.25f);
                GA2T_CHECK(f.env.preserved());
                for (uint32_t i = 0; i < 16u; ++i)
                {
                    float want = i % 5u == 0u ? 1.0f : 0.0f;
                    if (i >= 12u && i < 15u)
                        want = at[i - 12u];
                    GA2T_CHECK(get32(kModelAt + 0x10u + 4u * i) == floatBitsOf(want));
                }
                GA2T_CHECK(getF(kInfoAt + 4u) == k.timeAfter);
                GA2T_CHECK(queued() == k.finished);
            }
        }

        // the key list, the object with its vtable, three clumps of the holder's pool
        void seedSet(uint32_t object, uint32_t clumpMask)
        {
            begin();
            std::memset(mem(kObj233), 0, 0x100u);
            std::memset(mem(kBody233), 0, 0x1000u);
            std::memset(mem(kGameObj), 0, 0x1000u);
            std::memset(mem(kClumpMem), 0, 0x200u);
            keyList(kHandlesAt, object);
            vtableSlot(kBody233 + 0x1cu, kVtable233, 8u, int16_t{-4}, stubAddress(0));
            put32(kGameAt, kGameObj);
            std::memset(mem(kHeaderAt233), 0, 0x40u); // a clump header without parts
            AxlFixedMemPool_Init(gptr<void>(kGameObj + kClumpsAt), kClumpMem, 0x200, 0x40);
            put32(kObj233 + 0x60u, object);
            for (uint32_t i = 0; i < 3u; ++i)
            {
                const uint32_t clump = kClumpMem + 0x40u * i;
                put32(clump, kHeaderAt233);
                put32(kObj233 + 0x64u + 4u * i, (clumpMask >> i) & 1u ? clump : 0u);
            }
        }
        void releaseClumpModel(uint32_t i)
        {
            Common_ReleaseClumpParts_C00646(gptr<void>(kGameObj + kClumpsAt), gptr<void>(get32(kObj233 + 0x64u + 4u * i)));
        }

        template <auto Fn>
        void modelSet(uint32_t entry, bool always)
        {
            for (const bool present : {false, true})
                for (const uint32_t clumps : {0u, 7u, 5u, 2u})
                {
                    const uint32_t object = present ? kBody233 : 0u;
                    same(
                        [&] { seedSet(object, clumps); },
                        [&](Env &env) {
                            (void)invoke<Fn>(env, true, entry, gptr<void>(kObj233));
                            GA2T_CHECK(stubs().seen.size() == (present ? 1u : 0u));
                            if (present)
                                GA2T_CHECK(argsAre(0u, sx(kBody233 - 4u), 3u) && keyListEmpty());
                        },
                        [&] {
                            Common_RemoveWordFromList28_C00429(gptr<void>(kList233), object);
                            if (present)
                                (void)::ga2::call<uint64_t(uint64_t, uint64_t)>(stubAddress(0), sx(kBody233 - 4u), 3u);
                            for (uint32_t i = 0; i < 3u; ++i)
                                if (always || ((clumps >> i) & 1u))
                                    releaseClumpModel(i);
                        });
                }
        }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        void modelEffect()
        {
            for (const bool present : {false, true})
                for (const uint32_t blocks : {0u, 1u, 2u, 3u})
                {
                    const uint32_t object = present ? kBody233 : 0u;
                    uint32_t high = 0u, low = 0u, used = 0u;
                    same(
                        [&] {
                            seedSet(object, 1u);
                            high = (blocks & 1u) ? t181test::heapTake(0x40u) : 0u;
                            low = (blocks & 2u) ? t181test::heapTake(0x20u) : 0u;
                            put32(kObj233 + 0xe4u, high);
                            put32(kObj233 + 0xe0u, low);
                            used = t181test::heapUsed();
                        },
                        [&](Env &env) {
                            (void)invoke<&Game_ReleaseModelEffect_C03140>(env, true, kAddr_Game_ReleaseModelEffect_C03140,
                                                                          gptr<void>(kObj233));
                            GA2T_CHECK(get32(kObj233 + 0xe4u) == 0u && get32(kObj233 + 0xe0u) == 0u);
                            GA2T_CHECK(t181test::heapUsed() < used); // the list node at least
                            GA2T_CHECK(stubs().seen.size() == (present ? 1u : 0u));
                            if (present)
                                GA2T_CHECK(argsAre(0u, sx(kBody233 - 4u), 3u) && stubs().seen[0].a2 == sx(kBody233));
                        },
                        [&] {
                            Common_RemoveWordFromList28_C00429(gptr<void>(kList233), object);
                            if (present)
                                (void)::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(stubAddress(0), sx(kBody233 - 4u),
                                                                                          3u, sx(kBody233));
                            if (high != 0u)
                            {
                                (void)C00062(gptr<void>(high));
                                put32(kObj233 + 0xe4u, 0u);
                            }
                            if (low != 0u)
                            {
                                (void)C00062(gptr<void>(low));
                                put32(kObj233 + 0xe0u, 0u);
                            }
                            releaseClumpModel(0u);
                        });
                }
        }

        void shotEffect()
        {
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t kinds[]{0u, 1u, 5u, 15u, 16u, 0xffffffffu};
#else
            const uint32_t kinds[]{1u};
#endif
            constexpr uint32_t kKindObject = kBody233 + 0x800u;
            for (const uint32_t kind : kinds)
                for (const bool present : {false, true})
                    for (const uint32_t clumps : {0u, 3u, 1u, 2u})
                    {
                        const uint32_t object = present ? kBody233 : 0u;
                        same(
                            [&] {
                                seedSet(object, clumps);
                                put32(kObj233 + 0x78u, kKindObject);
                                put32(kKindObject + 0x170u, kind);
                                put32(kGameObj + 0xb80u, 0xffffffffu);
                            },
                            [&](Env &env) {
                                (void)invoke<&Game_ReleaseShotEffect_C03146>(env, true, kAddr_Game_ReleaseShotEffect_C03146,
                                                                             gptr<void>(kObj233));
                                GA2T_CHECK(stubs().seen.size() == (present ? 1u : 0u));
                                if (present)
                                    GA2T_CHECK(argsAre(0u, sx(kBody233 - 4u), 3u) && stubs().seen[0].a2 == sx(kBody233));
#if GA2_DISC_IS(EIGOU_1)
                                const bool clears = kind >= 1u && kind <= 15u;
                                GA2T_CHECK(get32(kGameObj + 0xb80u) == (clears ? ~(1u << kind) : 0xffffffffu));
#else
                                GA2T_CHECK(get32(kGameObj + 0xb80u) == 0xffffffffu);
#endif
                            },
                            [&] {
                                Common_RemoveWordFromList28_C00429(gptr<void>(kList233), object);
                                if (present)
                                    (void)::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(stubAddress(0),
                                                                                              sx(kBody233 - 4u), 3u,
                                                                                              sx(kBody233));
                                releaseClumpModel(0u);
                                releaseClumpModel(1u);
#if GA2_DISC_IS(EIGOU_1)
                                if (kind >= 1u && kind <= 15u)
                                    put32(kGameObj + 0xb80u, ~(1u << kind));
#endif
                            });
                    }
        }
#endif
    }

    int runW233Model()
    {
        const int before = counters().failures;
        m233::atPosition();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        m233::atMatrix<&Game_UpdateModelAtMatrix_C07041>(kAddr_Game_UpdateModelAtMatrix_C07041, 0x978u);
        m233::atMatrix<&Game_UpdateModelAtMatrix_C07053>(kAddr_Game_UpdateModelAtMatrix_C07053, 0x8u);
        m233::atMatrix<&Game_UpdateModelAtMatrix_C07113>(kAddr_Game_UpdateModelAtMatrix_C07113, 0x978u);
        m233::modelSet<&Game_ReleaseModelSet_C06995>(kAddr_Game_ReleaseModelSet_C06995, false);
        m233::modelSet<&Game_ReleaseModelSet_C07063>(kAddr_Game_ReleaseModelSet_C07063, true);
#else
        m233::modelSet<&Game_ReleaseModelSet_C02420>(kAddr_Game_ReleaseModelSet_C02420, false);
        m233::modelEffect();
        m233::shotEffect();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW233Model);
}
GA2_END_DISC_NS
