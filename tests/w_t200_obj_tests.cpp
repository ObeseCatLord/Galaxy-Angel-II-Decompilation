// t200: CUnitCrest's constructor and destructor (C01964, C01965) and the indexed clone sprite (C02404). Each is compared
// with a model that calls the same callees and makes the listing's own stores.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t65.h"
#include "w_t181_support.h"
#include "w_t185_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t185test;

    namespace
    {
        constexpr uint32_t kObj200 = 0x00600000u, kHolder200 = 0x00601000u, kOwner200 = 0x00602000u,
                           kSentinel200 = 0x00603000u, kManager200 = 0x00640000u, kMatrix200 = 0x00660000u,
                           kImage200 = 0x01f00000u;

        void words200(uint32_t at, std::initializer_list<uint32_t> list)
        {
            for (const uint32_t w : list)
            {
                put32(at, w);
                at += 4u;
            }
        }
        // handle tables with free slots, the default heap, and the scene's draw list
        void seedScene200()
        {
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            words200(kPool + 4u, {kSlots, kSlots + 0x10u});
            words200(kPool + 0x14u, {kTags, kTags + 0x10u});
            words200(kPool + 0x20u, {kFree, kFree, kFree + 0x10u, kFree + 0x20u});
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            t181test::seedDefaultHeap();
            put32(kData_Ptr_SceneHolder_t195, kHolder200);
            put32(kData_Word_C01905, kHolder200);
            put32(kHolder200 + 4u, kOwner200);
            put32(kOwner200 + 0x2cu, kSentinel200);
            put32(kSentinel200, kSentinel200);
            put32(kSentinel200 + 4u, kSentinel200);
        }
        void clean200(Env &env)
        {
            clearArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            stubs().reset();
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
        }
        template <class Seed, class Native, class Model>
        std::vector<uint8_t> same200(Env &env, Seed seed, Native native, Model model, int line)
        {
            clean200(env);
            seed();
            native();
            const std::vector<uint8_t> got(mem(0), mem(0) + kImage200);
            clean200(env);
            seed();
            model();
            size_t i = 0;
            while (i < kImage200 && got[i] == mem(0)[i])
                ++i;
            if (i != kImage200)
                std::fprintf(stderr, "t200 line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i],
                             mem(0)[i]);
            GA2T_CHECK(i == kImage200);
            return got;
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kShift200 = 0x100u, kUnitSize200 = 0xb9cu;
#else
        constexpr uint32_t kShift200 = 0u, kUnitSize200 = 0xa9cu;
#endif
        // ------------------------------------------------------------------------------------------------ C01964
        void constructCases200(Env &env)
        {
            for (const uint32_t random : {0x12345678u, 0xfffffffdu})
            {
                const auto seed = [&] {
                    seedScene200();
                    std::memset(mem(kObj200), 0xc3, kUnitSize200 + 0x40u);
                    put32(kData_AxlBss + 0x1da0u, 4u);
                    put32(kData_AxlBss + 0x1da0u + 4u * 6u, random);
                    words200(kData_Table_UnitWords_t195, {0x77770001u, 0x77770002u});
                };
                const std::vector<uint8_t> got = same200(
                    env, seed,
                    [&] {
                        CUnitCrest_CUnitCrest(gptr<void>(kObj200));
                        GA2T_CHECK(env.preserved());
                    },
                    [&] {
                        CUnit_CUnit(gptr<void>(kObj200));
                        put32(kObj200 + 0x24u, kData_Vtbl_UnitCrestB_t200);
                        put32(kObj200 + 8u, kData_Vtbl_UnitCrest_t200);
                        put32(kObj200 + 0xa80u + kShift200, 3u);
                        put32(kObj200 + 0x2cu, kData_Vtbl_UnitCrestC_t200);
                        for (uint32_t o = 0xa50u; o <= 0xa7cu; o += 4u)
                            put32(kObj200 + o + kShift200, 0u);
                        words200(kObj200 + 0xa90u + kShift200, {0u, 0u, 0u});
                    },
                    __LINE__);
                uint32_t word;
                std::memcpy(&word, got.data() + kObj200 + 0xa8cu + kShift200, 4u);
                GA2T_CHECK(word == 0xc3c3c3c3u); // +0xA8C is not touched
            }
        }
#endif

        // ------------------------------------------------------------------------------------------------ C01965
        void destroyCases200(Env &env)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kBlock0 = 0xb24u, kSize = 0xc00u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kBlock0 = 0xa1cu, kSize = 0xb00u;
#else
            constexpr uint32_t kBlock0 = 0x938u, kSize = 0xb00u;
#endif
            for (const uint32_t flags : {0u, 1u, 2u, 3u, 0xfffffffeu})
            {
                uint32_t used[2]{}, object = 0u, self = 0u;
                const auto seed = [&] {
                    seedScene200();
                    self = t181test::heapTake(kSize);
                    std::memset(mem(self), 0, kSize);
                    env.prepare();
                    (void)Common_ConstructTaskBase_C00086(gptr<void>(self), 0x81u, 0u);
                    put32(self + kBlock0, t181test::heapTake(0x400u));
                    put32(self + kBlock0 + 4u, t181test::heapTake(0x400u));
                    env.prepare();
                    env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                };
                const std::vector<uint8_t> got = same200(
                    env, seed,
                    [&] {
                        CUnitCrest_vfn_1(gptr<void>(self), flags);
                        GA2T_CHECK(env.preserved());
                        used[0] = t181test::heapUsed();
                        object = self;
                    },
                    [&] {
                        put32(self + 8u, kData_Vtbl_UnitCrest_t200);
                        put32(self + 0x24u, kData_Vtbl_UnitCrestB_t200);
                        put32(self + 0x2cu, kData_Vtbl_UnitCrestC_t200);
                        CUnit_vfn_1(gptr<void>(self), 0u);
                        if ((flags & 1u) != 0u)
                            (void)C00060(gptr<void>(self));
                        used[1] = t181test::heapUsed();
                    },
                    __LINE__);
                GA2T_CHECK(used[0] == used[1] && object == self);
            }
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // ------------------------------------------------------------------------------------------------ C02404
        void cloneCases200(Env &env)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTableOffset = 0x728u, kPools = 0x734u, kIndex = 0x4f0u;
#else
            constexpr uint32_t kTableOffset = 0x664u, kPools = 0x670u, kIndex = 0x450u;
#endif
            // the game object is the object manager: its table word sits just before its clone pools
            constexpr uint32_t kGame = kManager200, kTable = 0x00652000u, kDesc = 0x00800000u, kClump = 0x00801000u,
                               kMotion = 0x00808000u, kObjects = 0x00810000u, kAtoms = 0x00820000u;
            struct Case
            {
                int32_t index;
                uint64_t matrix;
                uint32_t word, tag;
                float a, b, c;
            };
            const Case cases[] = {{0, 0u, 7u, 0x89abcdefu, 1.5f, 2.5f, -4.0f},
                                  {2, kMatrix200, 8u, 9u, -1.0f, 0.5f, 3.0f},
                                  {-1, 0x100000000ull | kMatrix200, 9u, 10u, 2.0f, 4.0f, 8.0f}};
            for (const Case &k : cases)
            {
                const auto seed = [&] {
                    seedScene200();
                    put32(kData_Word_ObjSerial_t195, 0x100u);
                    put32(kData_Ptr_ObjMgr_t195, kManager200);
                    put32(kManager200 + kIndex, 0x2bu);
                    put32(kData_Word_2cf7a4, 0x21u);
                    put32(kData_Word_2cf78c, 0x31u);
                    AxlFixedMemPool_Init(gptr<void>(kManager200 + kPools), kObjects, 0x800, 0x400);
                    AxlFixedMemPool_Init(gptr<void>(kManager200 + kPools + 0x18u), kAtoms, 0x2000, 0x800);
                    put32(kData_Ptr_Game_t200, kGame);
                    put32(kGame + kTableOffset, kTable);
                    // only the wanted slot holds the descriptor
                    for (int32_t slot = -2; slot < 4; ++slot)
                        put32(kTable + 4u * static_cast<uint32_t>(slot), slot == k.index ? kDesc : 0x00803000u);
                    put32(kDesc + 0xcu, kClump);
                    put32(kDesc + 0x1cu, kMotion);
                    put32(kMotion + 0x10u, 0x5f544d41u);
                    put32(kMotion + 0x14u, 1u);
                    for (uint32_t i = 0; i < 16u; ++i)
                        put32(kMatrix200 + 4u * i, 0x3f000000u + i);
                };
                uint32_t got = 0u, want = 1u;
                (void)same200(
                    env, seed,
                    [&] {
                        got = Game_NewIndexedCloneSprite_C02404(k.index, k.matrix, k.word, k.tag, k.a, k.b, k.c).addr;
                        GA2T_CHECK(env.preserved());
                    },
                    [&] {
                        want = Game_NewCloneSprite_C02401(gptr<void>(kDesc), k.matrix, k.word, k.tag, k.a, k.b, k.c).addr;
                    },
                    __LINE__);
                GA2T_CHECK(got == want && got != 0u);
            }
        }
#endif
    }

    int runW200Obj()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constructCases200(env);
        cloneCases200(env);
#endif
        destroyCases200(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW200Obj);
}
GA2_END_DISC_NS
