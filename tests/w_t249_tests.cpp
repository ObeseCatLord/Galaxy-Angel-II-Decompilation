// t249: collection releases, scene transitions, sprite interpolation and RTTI.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t186.h"
#include "w_t181_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        constexpr uint32_t self249 = 0x00dc0000u, holder249 = self249 + 0x1000u,
                           list249 = self249 + 0x2000u, sentinel249 = self249 + 0x2100u,
                           object249 = self249 + 0x3000u, table249 = self249 + 0x3100u,
                           extra249 = self249 + 0x4000u;
        constexpr uint32_t collection249[]{0x2b6640u, 0x2d2b40u, 0x2b8140u, 0x2e0bc0u, 0x2d3bc0u};

        template <auto Fn>
        void releaseCase249(uint32_t entry, bool setsWords = false)
        {
            for (bool guest : {false, true})
                for (bool present : {false, true})
                    for (int16_t adjust : {int16_t{-8}, int16_t{16}})
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok) return;
                        std::memset(mem(self249), 0, 0x5000u);
                        put32(collection249[GA2_DISC], holder249);
                        put32(holder249 + 4u, list249);
                        put32(list249 + 0x2cu, sentinel249);
                        put32(sentinel249, sentinel249);
                        put32(self249 + 0x60u, present ? object249 : 0u);
                        put32(self249 + 0xe4u, extra249);
                        vtableSlot(object249 + 0x1cu, table249, 8u, adjust, stubAddress(1));
                        // The vtable pointer lives at object + 0x1c.
                        env.prepare();
                        (void)invoke<Fn>(env, guest, entry, gptr<void>(self249));
                        GA2T_CHECK(env.preserved());
                        GA2T_CHECK(stubs().seen.size() == (present ? 1u : 0u));
                        if (present && stubs().seen.size() == 1u)
                        {
                            const Seen &s = stubs().seen[0];
                            GA2T_CHECK(static_cast<uint32_t>(s.a0) == object249 + static_cast<uint32_t>(adjust));
                            GA2T_CHECK(s.a1 == 3u);
                            if (setsWords) GA2T_CHECK(static_cast<uint32_t>(s.a2) == object249);
                        }
                        if (setsWords)
                        {
                            GA2T_CHECK(get32(extra249 + 0x238u) == 1u);
                            GA2T_CHECK(get32(extra249 + 0x234u) == 1u);
                        }
                    }
        }

#define RELEASE249(F) releaseCase249<&F>(kAddr_##F)
        void releases249()
        {
            RELEASE249(Game_ReleaseListedObject_C02234);
            RELEASE249(Game_ReleaseListedObject_C02277);
            RELEASE249(Game_ReleaseListedObject_C02996);
            RELEASE249(Game_ReleaseListedObject_C03003);
            RELEASE249(Game_ReleaseListedObject_C03036);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            RELEASE249(Game_ReleaseListedObject_C02241);
            RELEASE249(Game_ReleaseListedObject_C02363);
            RELEASE249(Game_ReleaseListedObject_C02370);
            RELEASE249(Game_ReleaseListedObject_C02410);
            RELEASE249(Game_ReleaseListedObject_C03172);
#endif
#if GA2_DISC_IS(EIGOU_1)
            RELEASE249(Game_ReleaseListedObject_C02523);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            releaseCase249<&Game_ReleaseListedObject_C07095>(kAddr_Game_ReleaseListedObject_C07095, true);
#endif
        }
#undef RELEASE249

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void sprite249()
        {
            constexpr uint32_t limits[]{0u, 0x2fb958u, 0u, 0x309d08u, 0x2fcd70u};
            for (bool guest : {false, true})
                for (float fraction : {0.0f, 0.5f, 0.75f, 1.0f})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok) return;
                    std::memset(mem(self249), 0, 0x5000u);
                    put32(limits[GA2_DISC], floatBitsOf(0.75f));
                    put32(object249, 3u); // an unhandled sprite kind has no renderer side effects
                    put32(object249 + 0x14u, floatBitsOf(2.0f));
                    put32(object249 + 0x1cu, floatBitsOf(10.0f));
                    put32(extra249, floatBitsOf(fraction));
                    env.prepare();
                    (void)invoke<&Game_DrawInterpolatedSprite_C01477>(env, guest, kAddr_Game_DrawInterpolatedSprite_C01477,
                        uint64_t{0}, uint64_t{0}, uint64_t{0}, gptr<void>(object249), gptr<float>(extra249));
                    const float expected = fraction == 0.0f || fraction == 0.75f ? 10.0f : 10.0f - 8.0f * (1.0f - fraction);
                    GA2T_CHECK(get32(object249 + 0x1cu) == floatBitsOf(expected));
                    GA2T_CHECK(env.preserved());
                }
        }
#endif
        void suffix249()
        {
            constexpr uint32_t suffix[]{0x2e6410u, 0x303ba0u, 0x2e80b0u, 0x312400u, 0x305030u};
            for (bool guest : {false, true})
                for (const char *name : {"abc.slg", "abc.bad", ".slg", "a.slg", ""})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok) return;
                    std::memcpy(mem(suffix[GA2_DISC]), ".slg", 5u);
                    std::strcpy(reinterpret_cast<char *>(mem(self249)), name);
                    const bool expected = std::strcmp(name, "abc.slg") == 0 || std::strcmp(name, "a.slg") == 0;
                    env.prepare();
                    const auto result = invoke<&Game_HasSceneSuffix_C04133>(env, guest, kAddr_Game_HasSceneSuffix_C04133,
                                                                           gptr<const char>(self249));
                    GA2T_CHECK(result == (expected ? 1u : 0u));
                    GA2T_CHECK(env.preserved());
                }
        }
        void rtti249()
        {
            constexpr uint32_t objects[]{0x838c88u,0x5567d8u,0x83a908u,0x565078u,0x557c58u};
            constexpr uint32_t names[]{0x2deb68u,0x2fb6b8u,0x2e0718u,0x309aa8u,0x2fcad8u};
            constexpr uint32_t parents[]{0x4e6488u,0x504008u,0x4e8108u,0x512888u,0x505488u};
            for (bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok) return;
                const uint32_t p = objects[GA2_DISC];
                put32(p, 0u);
                env.prepare();
                const uint64_t first = invoke<&__tf20CScene_SlgNowLoading>(env, guest, kAddr___tf20CScene_SlgNowLoading);
                GA2T_CHECK(static_cast<uint32_t>(first) == p);
                GA2T_CHECK(get32(p) == names[GA2_DISC] && get32(p + 8u) == parents[GA2_DISC]);
                const uint32_t vt = get32(p + 4u);
                env.prepare();
                const uint64_t second = invoke<&__tf20CScene_SlgNowLoading>(env, guest, kAddr___tf20CScene_SlgNowLoading);
                GA2T_CHECK(static_cast<uint32_t>(second) == p && get32(p + 4u) == vt);
                GA2T_CHECK(env.preserved());
            }
        }
        void transition249()
        {
            constexpr uint32_t bgm[]{0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
            for (bool guest : {false, true})
                for (bool already : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok) return;
                    constexpr uint32_t sound = 0x00a50000u, blend = 0x00a70000u;
                    std::memset(mem(self249), 0, 0x100u);
                    std::memset(mem(sound), 0, 0x10000u);
                    std::memset(mem(blend), 0, 0x100u);
                    put32(self249 + 0x48u, already ? 1u : 0u);
                    // The notifier is needed when bit 0 changes; use the already-set path here.
                    if (!already) continue;
                    put32(bgm[GA2_DISC], sound);
                    put32(bgm[GA2_DISC] + 4u, blend);
                    put32(blend + 0xcu, floatBitsOf(1.0f));
                    env.prepare();
                    (void)invoke<&Game_SetSceneBlendAndFadeBgm_C04059>(env, guest, kAddr_Game_SetSceneBlendAndFadeBgm_C04059,
                                                                        gptr<void>(self249));
                    GA2T_CHECK(get32(self249 + 0x48u) == 3u);
#if GA2_DISC_IS(ZETTAI)
                    GA2T_CHECK(get32(sound + 0x7878u) == 1u && get32(sound + 0x7880u) == floatBitsOf(0.5f));
#else
                    // C04059 calls C00705 on these discs, whose object offsets differ from C06709.
#if GA2_DISC_IS(MUGEN_2)
                    constexpr uint32_t stopBase = 0xffffd800u;
#elif GA2_DISC_IS(EIGOU_1)
                    constexpr uint32_t stopBase = 0x2d00u;
#else
                    constexpr uint32_t stopBase = 0u;
#endif
                    const uint32_t stopObject = sound + stopBase;
                    GA2T_CHECK(get32(stopObject + 0xabb8u) == 1u && get32(stopObject + 0xabc0u) == floatBitsOf(0.5f));
#endif
                    GA2T_CHECK(get32(blend) == 2u && get32(blend + 4u) == 1u);
                    GA2T_CHECK(env.preserved());
#if GA2_DISC_IS(EIGOU_2)
                    std::memset(mem(sound), 0, 0x10000u);
                    put32(self249 + 0x48u, 1u);
                    env.prepare();
                    (void)invoke<&Game_SetSceneBlendAndStopBgm_C07372>(env, guest, kAddr_Game_SetSceneBlendAndStopBgm_C07372,
                                                                        gptr<void>(self249));
                    GA2T_CHECK(get32(self249 + 0x48u) == 5u);
                    GA2T_CHECK(get32(sound + 0xabb8u) == 1u && get32(sound + 0xabc0u) == floatBitsOf(0.5f));
                    GA2T_CHECK(env.preserved());
#endif
                }
        }
        void rambling249()
        {
            constexpr uint32_t vt[]{0x2d6308u, 0x2f2b20u, 0x2d7e50u, 0x300d60u, 0x2f3be0u};
            for (bool guest : {false, true})
                for (uint64_t flags : {0ull, 1ull, 2ull, 3ull})
                {
                    t181test::Fixture f;
                    GA2T_CHECK(f.env.ok);
                    if (!f.env.ok) return;
                    constexpr uint32_t tables = 0x00e00000u, owner = self249 + 0x1000u, slots = self249 + 0x2000u;
                    std::memset(mem(self249), 0, 0x5000u);
                    std::memset(mem(tables), 0, 0x1500u);
                    put32(kData_Ptr_RaHandleTables_t186, tables);
                    put32(kData_Word_NullHandle_t186, 0u);
                    put32(kData_Ptr_AdvSlotOwner_t186, owner);
                    put32(owner + 0xcu, slots);
                    const uint32_t heapBefore = t181test::heapUsed();
                    const uint32_t self = flags & 1u ? t181test::heapTake(0x100u) : self249;
                    const uint32_t heapWithObject = t181test::heapUsed();
                    std::memset(mem(self), 0, 0x100u);
                    put32(self + 8u, self249 + 0x3000u);
                    put32(self + 0x6cu, t181test::cgNode(0));
                    put32(self + 0x70u, t181test::cgNode(1));
                    f.env.prepare();
                    (void)invoke<&AdvMode_CRamblingMode_vfn_1>(f.env, guest, kAddr_AdvMode_CRamblingMode_vfn_1,
                                                              gptr<void>(self), flags);
                    // The heap may reuse or overwrite the payload after C00060. Inspect the object
                    // only on the nondeleting path; check the heap and returned nodes on both paths.
                    if ((flags & 1u) != 0u)
                    {
                        GA2T_CHECK(heapWithObject > heapBefore);
                        GA2T_CHECK(t181test::heapUsed() == heapBefore);
                    }
                    else
                    {
                        GA2T_CHECK(get32(self) == vt[GA2_DISC]);
                        GA2T_CHECK(get32(self + 8u) == 0u && get32(self + 0x6cu) == 0u && get32(self + 0x70u) == 0u);
                    }
                    const auto freed = t181test::freedCg();
                    GA2T_CHECK(freed.size() == 2u);
                    if (freed.size() == 2u)
                        GA2T_CHECK(freed[0] == t181test::kCgNodes && freed[1] == t181test::kCgNodes + 0x40u);
                    GA2T_CHECK(f.env.preserved());
                }
        }
    }
    int runW249()
    {
        const int before = ::ga2test::counters().failures;
        releases249();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        sprite249();
#endif
        suffix249();
        rtti249();
        transition249();
        rambling249();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW249);
}
GA2_END_DISC_NS
