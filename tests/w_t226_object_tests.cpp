// t226: the loading scene's deleting destructor (C01416), the salvo release (C03072) and the texture pair state (C04695).
// Each native is compared, over the arena below the stack, with the callees of its listing run by hand from the same seed.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t100.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t112.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t226.h"
#include "w_t157_support.h"
#include "w_t180_support.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w226o
    {
        using ::ga2::gptr;
        using namespace t180test;
        using ::t115test::put16;
        using Calls = std::vector<std::pair<unsigned, uint64_t>>;
        constexpr uint32_t kSnap226 = 0x01f00000u;

        Calls calls()
        {
            Calls out;
            for (const Seen &s : stubs().seen)
                out.emplace_back(s.stub, s.a0);
            return out;
        }

        // Runs `native` and `model` from equal states and compares memory and the stub calls.
        template <class Seed, class Native, class Model>
        void compare(Seed seed, Native native, Model model, int line)
        {
            std::vector<uint8_t> got;
            Calls gotCalls;
            for (const bool isModel : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                clearArena();
#ifdef runNative
                ::origcheck::readOnlyData();
#endif
                env.prepare();
                env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                ::ga2::g_env.ctx = &env.ctx;
                stubs().reset();
                seed(env);
                if (isModel)
                    model(env);
                else
                    native(env);
                if (!isModel)
                {
                    got.assign(mem(0u), mem(0u) + kSnap226);
                    gotCalls = calls();
                }
                else
                {
                    const bool same = std::memcmp(got.data(), mem(0u), kSnap226) == 0;
                    if (!same)
                    {
                        size_t i = 0;
                        while (got[i] == mem(0u)[i])
                            ++i;
                        std::fprintf(stderr, "t226 line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i],
                                     mem(0u)[i]);
                    }
                    GA2T_CHECK(same);
                    GA2T_CHECK(gotCalls == calls());
                }
            }
        }

        static void fresh226(Env &env)
        {
            env.prepare();
            ::ga2::g_env.ctx = &env.ctx;
        }

        // ---------------------------------------------------------------- C01416
        constexpr uint32_t kSelf = 0x00600000u, kOwned = 0x00601000u, kOwnerWords = 0x00602000u, kVtable = 0x00603000u,
                           kTextures = 0x00604000u, kList = 0x00605000u;

        void loadingSceneCases()
        {
            struct Case
            {
                bool list, owned, textures;
                uint32_t flags;
            };
            const Case cases[] = {{false, false, false, 0u}, {true, true, true, 0u}, {false, true, false, 2u},
                                  {true, false, true, 3u},   {true, true, true, 1u}};
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    static uint32_t self, list;
                    const auto seed = [&](Env &env) {
                        t157test::seedStdio();
                        initHeap();
                        initNodePool();
                        initCgPool();
                        fresh226(env);
                        self = block(0x40u);
                        list = 0u;
                        if (c.list)
                        { // an empty Cg node list: its head points to itself
                            list = block(0x20u);
                            put32(list, list);
                            put32(list + 4u, list);
                        }
                        fresh226(env);
                        put32(self + 8u, list);
                        for (uint32_t i = 0; i < 2u; ++i)
                        {
                            const uint32_t object = kOwned + 0x100u * i;
                            put32(self + 0x10u + 4u * i, c.owned ? object : 0u);
                            put32(object, kOwnerWords + 0x10u * i); // flags word +4 is clear: C00235 has nothing to release
                            put32(object + 0x10u, kVtable + 0x40u * i);
                            put16(kVtable + 0x40u * i + 8u, static_cast<uint16_t>(i == 0u ? -8 : 0x10));
                            put32(kVtable + 0x40u * i + 0xcu, stubAddress(i));
                        }
                        for (uint32_t i = 0; i < 3u; ++i)
                        {
                            put32(self + 0x18u + 4u * i, c.textures ? kTextures + 0x100u * i : 0u);
                            put32(kTextures + 0x100u * i + 0x18u, 3u + i);
                        }
                        put32(kData_Word_SharedTexUsers_t187, 5u);
                    };
                    const uint64_t baseTable = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kData_Vtbl_Scene_t226)));
                    compare(
                        seed,
                        [&](Env &env) {
                            const uint64_t result = invoke<&CScene_SlgNowLoading_vfn_7>(
                                env, guest, kAddr_CScene_SlgNowLoading_vfn_7, gptr<void>(self), c.flags);
                            GA2T_CHECK(env.preserved());
                            if ((c.flags & 1u) == 0u)
                            {
                                GA2T_CHECK(result == baseTable);
                                GA2T_CHECK(get32(self + 4u) == kData_Vtbl_Scene_t226);
                            }
                            GA2T_CHECK(get32(kData_Word_SharedTexUsers_t187) == 4u);
                            for (uint32_t i = 0; i < 3u; ++i)
                                GA2T_CHECK(get32(kTextures + 0x100u * i + 0x18u) == (c.textures ? 2u + i : 3u + i));
                            const Calls seen = calls();
                            GA2T_CHECK(seen.size() == (c.owned ? 2u : 0u));
                            if (seen.size() == 2u)
                            {
                                GA2T_CHECK(seen[0].first == 0u && seen[0].second == kOwned - 8u);
                                GA2T_CHECK(seen[1].first == 1u && seen[1].second == kOwned + 0x110u);
                                GA2T_CHECK(stubs().seen[0].a1 == 3u && stubs().seen[1].a1 == 3u);
                            }
                        },
                        [&](Env &env) {
                            set(env.ctx, 29u, kStack - 0x20u);
                            put32(self + 4u, kData_Vtbl_SlgNowLoading_t226);
                            Common_ReleaseUnflaggedCgNodes_C00550(gptr<void>(list));
                            if (list != 0u)
                                Common_DeleteCgNodeList_C00578(gptr<void>(list), 3u);
                            for (uint32_t i = 0; i < 2u && c.owned; ++i)
                            {
                                const uint32_t object = kOwned + 0x100u * i;
                                C00235(gptr<void>(object));
                                ::ga2::call<void(uint32_t, uint32_t)>(stubAddress(i), object + (i == 0u ? 0xfffffff8u : 0x10u), 3u);
                            }
                            for (uint32_t i = 0; i < 3u && c.textures; ++i)
                                (void)Axl_ReleaseTexture_C04692(gptr<void>(kTextures + 0x100u * i));
                            Common_DropSharedTexture_C00286();
                            put32(self + 4u, kData_Vtbl_Scene_t226);
                            set(env.ctx, 29u, kStack);
                            if ((c.flags & 1u) != 0u)
                                (void)C00060(gptr<void>(self));
                        },
                        __LINE__);
                }
        }

#if !GA2_FAMILY_IS(A)
        // ---------------------------------------------------------------- C03072
        void salvoCases()
        {
            constexpr uint32_t kOwner = 0x00610000u, kListObject = 0x00611000u, kSentinel = 0x00612000u, kHeld = 0x00613000u,
                               kHandles = 0x00614000u, kTree = 0x00616000u, kUnit = 0x00617000u, kGame = 0x00618000u,
                               kKeyed = 0x00619000u;
            struct Case
            {
                bool held, handle, table;
                uint32_t slot, tree, bit;
                uint32_t mask; // what remains of the game word 0x0001ffff (eigou-1)
            };
            const Case cases[] = {{false, false, true, 0u, 0u, 0u, 0x1ffffu},   {true, true, true, 0u, 1u, 1u, 0x1fffdu},
                                  {true, true, false, 0x205u, 0u, 15u, 0x17fffu}, {false, false, true, 0x205u, 1u, 16u, 0x1ffffu},
                                  {true, false, false, 0u, 1u, 0xffffffffu, 0x1ffffu}};
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    const auto seed = [&](Env &) {
                        t157test::seedStdio();
                        initHeap();
                        initNodePool();
                        put32(kData_Ptr_SalvoOwner_t226, kOwner);
                        put32(kOwner + 4u, kListObject);
                        put32(kListObject + 0x2cu, kSentinel);
                        put32(kSentinel, kSentinel);
                        put32(kSelf + 0x60u, c.held ? kHeld : 0u);
                        put32(kHeld + 0x1cu, kVtable);
                        put16(kVtable + 8u, static_cast<uint16_t>(-12));
                        put32(kVtable + 0xcu, stubAddress(0));
                        put32(kData_Word_HandleNone_t226, 0x7fffffffu);
                        put32(kSelf + 0x140u, c.handle ? 0x00030001u : 0x7fffffffu);
                        put32(kData_Ptr_RaHandles_t226, c.table ? kHandles : 0u);
                        put32(kData_Word_BankSlot_t226, c.slot);
                        put32(kData_Ptr_KeyedSlotTable_C00855, kKeyed);
                        put32(kSelf + 0x13cu, c.tree != 0u ? kTree : 0u);
                        put32(kTree + 0x30u, 0x00040002u);
                        put32(kSelf + 0x64u, kUnit);
                        put32(kUnit + 0x170u, c.bit);
                        put32(kData_Ptr_GameObject_t226, kGame);
                        put32(kGame + 0xb80u, 0x1ffffu);
                    };
                    compare(
                        seed,
                        [&](Env &env) {
                            (void)invoke<&Game_ReleaseSalvo_C03072>(env, guest, kAddr_Game_ReleaseSalvo_C03072, gptr<void>(kSelf));
                            GA2T_CHECK(env.preserved());
                            GA2T_CHECK(get32(kSelf + 0x140u) == 0x7fffffffu);
                            GA2T_CHECK(get32(kData_Word_BankSlot_t226) == 0u);
#if GA2_FAMILY_IS(C)
                            GA2T_CHECK(get32(kGame + 0xb80u) == c.mask);
#else
                            GA2T_CHECK(get32(kGame + 0xb80u) == 0x1ffffu);
#endif
                            const Calls seen = calls();
                            GA2T_CHECK(seen.size() == (c.held ? 1u : 0u));
                            if (seen.size() == 1u)
                                GA2T_CHECK(seen[0].second == kHeld - 12u && stubs().seen[0].a1 == 3u);
                        },
                        [&](Env &env) {
                            set(env.ctx, 29u, kStack - 0x30u);
                            Common_RemoveWordFromList28_C00429(gptr<void>(kListObject), c.held ? kHeld : 0u);
                            if (c.held)
                                ::ga2::call<void(uint32_t, uint32_t)>(stubAddress(0), kHeld - 12u, 3u);
                            if (c.handle)
                            {
                                if (!c.table)
                                {
                                    const uint32_t made = C00059(0x144cu).addr;
                                    Common_InitRaHandleTables_C00077(gptr<void>(made));
                                    put32(kData_Ptr_RaHandles_t226, made);
                                }
                                Common_QueueTreeOfHandle_C00102(uint64_t{get32(kData_Ptr_RaHandles_t226)}, 0x00030001u);
                                put32(kSelf + 0x140u, 0x7fffffffu);
                            }
                            if (c.slot != 0u)
                            {
                                (void)Common_ReleaseBankSlot_C01875(uint64_t{c.slot});
                                put32(kData_Word_BankSlot_t226, 0u);
                            }
                            if (c.tree != 0u)
                                Common_QueueTreeOfWord30_C00090(gptr<void>(kTree));
#if GA2_FAMILY_IS(C)
                            put32(kGame + 0xb80u, c.mask);
#endif
                            set(env.ctx, 29u, kStack);
                        },
                        __LINE__);
                }
        }
#endif

        // ---------------------------------------------------------------- C04695
        constexpr uint32_t kA = 0x00680000u, kB = 0x00680100u, kRasters = 0x00690000u, kCluts = 0x006a0000u,
                           kSlots = 0x006b0000u;
        uint32_t raster(uint32_t i) { return kRasters + 0x40u * i; }
        uint32_t node(uint32_t i) { return kSlots + 0x10u * i; }
        void image(uint32_t at, uint32_t flags, uint16_t slots)
        {
            std::memset(mem(at), 0, 0x40u);
            put32(at, flags);
            put32(at + 8u, 0x20u);
            put16(at + 0x10u, 0x1111u);
            put16(at + 0x12u, slots);
            put32(at + 0x18u, kOther);
        }
        void makeTexture(uint32_t t, uint8_t flags, uint32_t r, uint32_t second)
        {
            std::memset(mem(t), 0, 0x80u);
            put64(t, 0xffffffffffffffffull);
            put32(t + 0x24u, r);
            put32(t + 0x28u, second);
            mem(t + 0x5au)[0] = flags;
        }
        // the slot and CLUT tables of the t180 tests (C04669 and C04668 run for real)
        void seedTables()
        {
            t157test::seedStdio();
            openPacket();
            const uint32_t table = kData_SlotTable_t171;
            std::memset(mem(table), 0, 0x2010u);
            put16(table + 0x200au, 16u);
            put16(table + 0x200cu, 2u);
            const uint32_t head = kData_Obj_ClutMgr_t180;
            put32(head, node(0));
            put32(head + 4u, node(3));
            put32(head + 8u, kSlots);
            put32(head + 0xcu, 0x40u);
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(node(i), i == 3u ? head : node(i + 1u));
                put32(node(i) + 4u, i == 0u ? head : node(i - 1u));
                put32(node(i) + 8u, 0x100u * (i + 1u));
                put32(node(i) + 0xcu, 0u);
            }
        }

        struct Pair
        {
            bool a, b;
            uint8_t flagsA, flagsB;
            uint16_t slotsA, slotsB; // an image of 40 slots does not fit: C04669 and C04667 fail
            uint32_t bitsA, bitsB;   // the image rasters' own flags
            int second;              // the +0x28 raster of both: 0 none, 1 without 0x1c, 2 with
            int32_t result;
            std::vector<std::pair<uint32_t, int32_t>> states;
        };

        void pairStateCases()
        {
            const std::vector<std::pair<uint32_t, int32_t>> both = {{kA, 0}, {kB, 1}};
            const Pair cases[] = {
                {false, false, 0u, 0u, 1u, 1u, 0u, 0u, 0, 0, {}},
                {false, true, 0u, 0x10u, 1u, 1u, 0u, 0u, 0, 1, {{kB, 1}}},
                {true, false, 0x10u, 0u, 1u, 1u, 0u, 0u, 0, 1, {{kA, 0}}},
                {false, true, 0u, 0u, 1u, 40u, 0u, 0u, 0, 0, {}},
                {true, false, 0u, 0u, 40u, 1u, 0u, 0u, 0, 0, {}},
                {true, true, 0u, 0u, 1u, 1u, 0u, 0u, 0, 1, both},
                // the pair fails on the second image; A's was loaded (bit 4 of 0x1c), B's has no bit
                {true, true, 0u, 0u, 1u, 40u, 0u, 0u, 0, 0, {{kA, 0}}},
                {true, true, 0u, 2u, 1u, 40u, 0u, 0u, 0, 1, both}, // B's format nibble: its image is not loaded
                {true, true, 0u, 0u, 40u, 1u, 0u, 0u, 0, 0, {{kB, 0}}},
                {true, true, 8u, 0u, 1u, 40u, 0u, 0u, 0, 0, {{kA, 0}}},
                {true, true, 0u, 0u, 40u, 40u, 0u, 0u, 0, 0, {}},
            };
            int line = 0;
            for (const Pair &c : cases)
                for (const bool guest : {false, true})
                {
                    ++line;
                    const auto seed = [&](Env &) {
                        seedTables();
                        image(raster(0), c.bitsA, c.slotsA);
                        image(raster(1), c.bitsB, c.slotsB);
                        makeTexture(kA, c.flagsA, raster(0), 0u);
                        makeTexture(kB, c.flagsB, raster(1), 0u);
                    };
                    const uint32_t a = c.a ? kA : 0u, b = c.b ? kB : 0u;
                    compare(
                        seed,
                        [&](Env &env) {
                            const uint64_t result = invoke<&Axl_SetTexturePairStates_C04695>(
                                env, guest, kAddr_Axl_SetTexturePairStates_C04695, gptr<void>(a), gptr<void>(b));
                            if (static_cast<int32_t>(result) != c.result)
                                std::fprintf(stderr, "t226 pair case %d\n", line);
                            GA2T_CHECK(static_cast<int32_t>(result) == c.result && env.preserved());
                        },
                        [&](Env &env) {
                            set(env.ctx, 29u, kStack - 0x20u);
                            if (a != 0u && b != 0u)
                                (void)Axl_UseTexturePair_C04669(uint64_t{a}, uint64_t{b});
                            else if (a != 0u || b != 0u)
                                (void)AxlClutMgrSetRasterUsed(gptr<void>(a != 0u ? a : b));
                            for (const auto &s : c.states)
                                (void)AxlTexSetTextureStateRaw(gptr<void>(s.first), s.second);
                            set(env.ctx, 29u, kStack);
                        },
                        __LINE__);
                }
        }

    }

    int runW226Objects()
    {
        const int before = ga2test::counters().failures;
        w226o::loadingSceneCases();
#if !GA2_FAMILY_IS(A)
        w226o::salvoCases();
#endif
        w226o::pairStateCases();
        return ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW226Objects);
}
GA2_END_DISC_NS
