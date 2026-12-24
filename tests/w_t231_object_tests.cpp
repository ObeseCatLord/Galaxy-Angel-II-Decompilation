// t231: the three destructors (C01441, C01901, C02059), the model task update (C02434) and the VM allocation (C07245).
// Each native runs from a seeded heap; then the callee sequence of its listing, with its stores written out here, runs
// from the same state: all memory below the stack must come out the same. Virtual calls land in stubs.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t181_support.h"

#include <array>
#include <cstdio>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace objects231
    {
        using namespace t181test;

        constexpr uint32_t kObj = 0x00900000u, kHolder = 0x00901000u, kOwner = 0x00902000u, kSentinel = 0x00903000u,
                           kTable = 0x00904000u, kScene = 0x00905000u, kModel = 0x00906000u, kInfo = 0x00907000u,
                           kChunks = 0x00908000u, kSource = 0x00909000u, kPart = 0x0090a000u, kImage = 0x01f00000u;

        void seedHandles()
        {
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            const auto words = [](uint32_t at, std::initializer_list<uint32_t> list) {
                for (const uint32_t w : list)
                {
                    put32(at, w);
                    at += 4u;
                }
            };
            words(kPool + 4u, {kSlots, kSlots + 0x10u});
            words(kPool + 0x14u, {kTags, kTags + 0x10u});
            words(kPool + 0x20u, {kFree, kFree, kFree + 0x10u, kFree + 0x20u});
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kData_Ptr_Holder_t205, kHolder);
            put32(kHolder + 4u, kOwner);
            put32(kOwner + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
        }

        // the table at `at` whose entry at +offset is { adjust, function }
        void table(uint32_t at, uint32_t offset, int16_t adjust, uint32_t function)
        {
            put16(at + offset, static_cast<uint16_t>(adjust));
            put16(at + offset + 2u, 0x7777u);
            put32(at + offset + 4u, function);
        }

        // Runs seed + native, then seed + model, and compares the memory. Returns what the stubs saw under the native.
        std::vector<Seen> same(const std::function<void(Env &)> &seed, const std::function<void(Env &)> &native,
                               const std::function<void(Env &)> &model, int line)
        {
            std::vector<uint8_t> got;
            std::vector<Seen> seen;
            for (int side = 0; side < 2; ++side)
            {
                clearArena();
#ifdef runNative
                ::origcheck::readOnlyData();
#endif
                Fixture f;
                GA2T_CHECK(f.env.ok);
                if (!f.env.ok)
                    return seen;
                seedHandles();
                seed(f.env);
                stubs().seen.clear();
                f.env.prepare();
                f.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                ::ga2::g_env.ctx = &f.env.ctx;
                if (side == 0)
                {
                    native(f.env);
                    GA2T_CHECK(f.env.preserved());
                    got.assign(mem(0), mem(0) + kImage);
                    seen = stubs().seen;
                    continue;
                }
                model(f.env);
                size_t i = 0;
                while (i < kImage && got[i] == mem(0)[i])
                    ++i;
                if (i != kImage)
                    std::fprintf(stderr, "t231 line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i],
                                 mem(0)[i]);
                GA2T_CHECK(i == kImage);
            }
            return seen;
        }

        bool virtualDelete(const Seen &s, uint32_t self) { return static_cast<uint32_t>(s.a0) == self && s.a1 == 3u; }

        // ------------------------------------------------------------------------------------------ C01441
#if !GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kSceneTable =
            std::array<uint32_t, 5>{0u, 0x2f1208u, 0x2d66b8u, 0x2ff398u, 0x2f22c8u}[GA2_DISC];
        constexpr uint32_t kSceneBase =
            std::array<uint32_t, 5>{0u, 0x2f0268u, 0x2d5768u, 0x2fe368u, 0x2f1328u}[GA2_DISC];

        void sceneCases()
        {
#if GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kFlag = 0x48u, kNodes = 6u;
#else
            constexpr uint32_t kFlag = 0x60u, kNodes = 12u;
#endif
            for (const bool child : {false, true})
                for (const uint32_t list : {0u, 1u})
                    for (const uint32_t flags : {0u, 1u, 2u, 3u})
                    {
                        uint32_t self = 0u, used = 0u, cgList = 0u;
                        uint64_t got = 99u, want = 99u;
                        const auto seed = [&](Env &) {
                            seedCgPool();
                            self = heapTake(0x100u);
                            std::memset(mem(self), 0xc3, 0x100u);
                            put32(self + 8u, child ? kPart : 0u);
                            table(kTable, 8u, -0x10, stubAddress(1));
                            put32(kPart + 0x24u, kTable);
                            put32(self + kFlag, list);
                            for (uint32_t i = 0; i < kNodes; ++i) // every third one empty
                                put32(self + 0x2cu + 4u * i, i % 3u == 1u ? 0u : 0x00123400u + i);
                            const uint32_t node = cgNode(1u);
                            cgList = heapTake(0x20u);
                            put32(cgList, node);
                            put32(cgList + 4u, node);
                            put32(node, cgList);
                            put32(node + 4u, cgList);
                            put32(node + 0x10u, 0u);
                            put32(kData_Ptr_SceneNodeList_t192, cgList);
                            stubs().peekAddress = self + 4u;
                            used = heapUsed();
                        };
                        std::vector<uint32_t> pool, cg;
                        const std::vector<Seen> seen = same(
                            seed,
                            [&](Env &env) {
                                got = invoke<&CScene_DiscChange_vfn_7>(env, true, kAddr_CScene_DiscChange_vfn_7,
                                                                       gptr<void>(self), flags);
                                pool = released();
                                cg = freedCg();
                                GA2T_CHECK(get32(kData_Ptr_SceneNodeList_t192) == (list != 0u ? 0u : cgList));
                                GA2T_CHECK((heapUsed() < used) == (list != 0u || (flags & 1u) != 0u));
                            },
                            [&](Env &) {
                                put32(self + 4u, kSceneTable);
                                if (child)
                                    put32(self + 8u, 0u);
                                if (list != 0u)
                                    Game_DeleteSceneNodeList_C01445();
                                for (uint32_t i = 0; i < kNodes; ++i)
                                    Common_ReleasePoolNode_C00195(get32(self + 0x2cu + 4u * i));
                                put32(self + 4u, kSceneBase);
                                want = kSceneBase;
                                if ((flags & 1u) != 0u)
                                    want = C00060(gptr<void>(self));
                            },
                            __LINE__);
                        GA2T_CHECK(got == want);
                        GA2T_CHECK(pool.size() == (kNodes == 6u ? 4u : 8u));
                        GA2T_CHECK(pool.size() > 1u && pool[0] == 0x00123400u && pool[1] == 0x00123402u);
                        GA2T_CHECK(seen.size() == (child ? 1u : 0u));
                        if (child && seen.size() == 1u)
                            GA2T_CHECK(virtualDelete(seen[0], kPart + 0x1cu - 0x10u) && seen[0].peek == kSceneTable);
                    }
        }
#endif

        // ------------------------------------------------------------------------------------------ C01901
        constexpr uint32_t kThrusterTables[5][3]{{0x2d5120u, 0x2d5160u, 0x2d5148u},
                                                 {0x2f1818u, 0x2f1858u, 0x2f1840u},
                                                 {0x2d6c68u, 0x2d6ca8u, 0x2d6c90u},
                                                 {0x2ff9a8u, 0x2ff9e8u, 0x2ff9d0u},
                                                 {0x2f28d8u, 0x2f2918u, 0x2f2900u}};
        constexpr uint32_t kThrusterScene =
            std::array<uint32_t, 5>{0x2b6640u, 0x2d2b40u, 0x2b8140u, 0x2e0bc0u, 0x2d3bc0u}[GA2_DISC];

        void thrusterCases()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kBuffer = 0x1f0u;
#else
            constexpr uint32_t kBuffer = 0x200u;
#endif
            constexpr uint32_t kSlots[3]{8u, 0x24u, 0x2cu};
            for (uint32_t k = 0; k < 16u; ++k)
            {
                const bool buffer = (k & 1u) != 0u, child = (k & 2u) != 0u, second = (k & 4u) != 0u;
                const uint32_t flags = (k & 8u) != 0u ? 3u : 2u, slot = k % 3u;
                uint32_t self = 0u, first = 0u, other = 0u, match = 0u, kept = 0u, victim = 0u;
                uint64_t got = 99u, want = 99u;
                const auto seed = [&](Env &env) {
                    self = heapTake(0x220u);
                    std::memset(mem(self), 0, 0x220u);
                    env.prepare();
                    (void)Common_ConstructTaskBase_C00086(gptr<void>(self), 2u, 0u);
                    first = heapTake(0x40u);
                    other = heapTake(0x40u);
                    victim = heapTake(0x40u);
                    match = heapTake(0x10u);
                    kept = heapTake(0x10u);
                    put32(self + kBuffer, buffer ? first : 0u);
                    put32(self + kBuffer + 4u, second ? other : 0u);
                    put32(self + 0x160u, child ? victim : 0u);
                    table(kTable, 8u, 0x20, stubAddress(1));
                    put32(victim + 0x1cu, kTable);
                    put32(kThrusterScene, kScene);
                    put32(kScene + 4u, kOwner);
                    // the list at owner +0x28: one node with the key, one without
                    put32(kOwner + 0x2cu, kSentinel);
                    put32(kSentinel, match);
                    put32(kSentinel + 4u, kept);
                    put32(match, kept);
                    put32(match + 4u, kSentinel);
                    put32(match + 8u, child ? victim : 0u);
                    put32(kept, kSentinel);
                    put32(kept + 4u, match);
                    put32(kept + 8u, 0x00005555u);
                    stubs().peekAddress = self + kSlots[slot];
                };
                const std::vector<Seen> seen = same(
                    seed,
                    [&](Env &env) {
                        got = invoke<&CThruster_vfn_1>(env, true, kAddr_CThruster_vfn_1, gptr<void>(self), flags);
                        GA2T_CHECK(get32(kSentinel) == (buffer ? kept : match));
                    },
                    [&](Env &) {
                        put32(self + 8u, kThrusterTables[GA2_DISC][0]);
                        put32(self + 0x24u, kThrusterTables[GA2_DISC][1]);
                        put32(self + 0x2cu, kThrusterTables[GA2_DISC][2]);
                        if (buffer)
                        {
                            (void)C00062(gptr<void>(first));
                            Common_RemoveWordFromList28_C00429(gptr<void>(kOwner), child ? victim : 0u);
                        }
                        if (second)
                            (void)C00060(gptr<void>(other));
                        (void)CObjBase_vfn_1(gptr<void>(self), 0u);
                        want = 0u;
                        if ((flags & 1u) != 0u)
                            want = C00060(gptr<void>(self));
                    },
                    __LINE__);
                GA2T_CHECK(got == want);
                GA2T_CHECK(seen.size() == (buffer && child ? 1u : 0u));
                if (buffer && child && seen.size() == 1u)
                    GA2T_CHECK(virtualDelete(seen[0], victim + 0x20u) && seen[0].peek == kThrusterTables[GA2_DISC][slot]);
            }
        }

        // ------------------------------------------------------------------------------------------ C02059
        constexpr uint32_t kFuTables[5][3]{{0x2d5480u, 0x2d54f8u, 0x2d54e0u},
                                           {0x2f1bd8u, 0x2f1c60u, 0x2f1c48u},
                                           {0x2d6fc8u, 0x2d7040u, 0x2d7028u},
                                           {0x2ffdb8u, 0x2ffe50u, 0x2ffe38u},
                                           {0x2f2c98u, 0x2f2d20u, 0x2f2d08u}};

        void kungFuCases()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kParts = 0x9b0u, kBlock = 0x938u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kParts = 0xba0u, kBlock = 0xb24u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kParts = 0xaa0u, kBlock = 0xa1cu;
#else
            constexpr uint32_t kParts = 0xaa0u, kBlock = 0xa1cu;
#endif
            constexpr uint32_t kSlots[3]{8u, 0x24u, 0x2cu};
            for (uint32_t k = 0; k < 8u; ++k)
            {
                const bool a = (k & 1u) != 0u, b = (k & 2u) != 0u;
                const uint32_t flags = (k & 4u) != 0u ? 1u : 0xfffffffeu, slot = k % 3u;
                uint32_t self = 0u;
                uint64_t got = 99u, want = 99u;
                const auto seed = [&](Env &env) {
                    self = heapTake(0xc00u);
                    std::memset(mem(self), 0, 0xc00u);
                    env.prepare();
                    (void)Common_ConstructTaskBase_C00086(gptr<void>(self), 0x81u, 0u);
                    put32(self + kBlock, heapTake(0x400u));
                    put32(self + kBlock + 4u, heapTake(0x400u));
                    put32(self + kParts, a ? kPart : 0u);
                    put32(self + kParts + 4u, b ? kPart + 0x100u : 0u);
                    table(kTable, 8u, -4, stubAddress(1));
                    table(kTable + 0x100u, 8u, 8, stubAddress(2));
                    put32(kPart + 0x24u, kTable);
                    put32(kPart + 0x124u, kTable + 0x100u);
                    stubs().peekAddress = self + kSlots[slot];
                };
                const std::vector<Seen> seen = same(
                    seed,
                    [&](Env &env) {
                        got = invoke<&CUnitOCKungFu_vfn_1>(env, true, kAddr_CUnitOCKungFu_vfn_1, gptr<void>(self), flags);
                    },
                    [&](Env &) {
                        put32(self + 8u, kFuTables[GA2_DISC][0]);
                        put32(self + 0x24u, kFuTables[GA2_DISC][1]);
                        put32(self + 0x2cu, kFuTables[GA2_DISC][2]);
                        CUnitOldCrest_vfn_1(gptr<void>(self), 0u);
                        want = 0u;
                        if ((flags & 1u) != 0u)
                            want = C00060(gptr<void>(self));
                    },
                    __LINE__);
                GA2T_CHECK(got == want);
                GA2T_CHECK(seen.size() == (a ? 1u : 0u) + (b ? 1u : 0u));
                size_t i = 0;
                if (a && i < seen.size())
                {
                    GA2T_CHECK(seen[i].stub == 1u && virtualDelete(seen[i], kPart + 0x1cu - 4u));
                    GA2T_CHECK(seen[i].peek == kFuTables[GA2_DISC][slot]);
                    ++i;
                }
                if (b && i < seen.size())
                    GA2T_CHECK(seen[i].stub == 2u && virtualDelete(seen[i], kPart + 0x11cu + 8u));
            }
        }

        // ------------------------------------------------------------------------------------------ C02434
        void updateCases()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kAt = 0x624u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kAt = 0x764u;
#else
            constexpr uint32_t kAt = 0x684u;
#endif
            const uint32_t dtBits = 0x3e800000u; // 0.25
            for (const uint32_t state : {1u, 3u, 2u, 0u})
                for (const uint32_t skew : {0u, 4u})
                {
                    const uint32_t model = kModel + skew, source = kSource + 0x20u;
                    const auto seed = [&](Env &) {
                        std::memset(mem(kObj), 0xc3, 0x100u);
                        std::memset(mem(kModel), 0, 0x100u);
                        put32(kObj + 0x30u, 0u);
                        put32(kObj + 0x64u, model);
                        put32(kObj + 0x68u, kOwner + 0x100u);
                        put32(kOwner + 0x100u + kAt, kPart);
                        put32(kPart, kTable);
                        table(kTable, 0x78u, -0x18, stubAddress(1));
                        stubs().results[0].clear();
                        stubs().results[1] = {source | 0xcu};
                        for (uint32_t i = 0; i < 16u; ++i)
                            put32(source + 4u * i, 0x3f800000u + 0x10000u * i);
                        put32(model + 4u, kInfo);
                        put32(model + 8u, kChunks + 0x800u);
                        put32(kInfo, state);
                        put32(kInfo + 4u, 0x3f000000u); // 0.5
                        put32(kInfo + 0x1cu, kChunks);
                        put16(kChunks + 0x20u, 0x7fffu); // the frame count: no wrap
                        put32(kData_Word_C00090_HandleTable_t131, 0u);
                        stubs().served.fill(0u);
                    };
                    const std::vector<Seen> seen = same(
                        seed,
                        [&](Env &env) {
                            invoke<&Game_UpdateModelTask_C02434>(env, true, kAddr_Game_UpdateModelTask_C02434,
                                                                 gptr<void>(kObj), floatOf(dtBits));
                            // 0.5 + 0.25 when the animation runs
                            GA2T_CHECK(get32(kInfo + 4u) == (state != 0u ? 0x3f400000u : 0x3f000000u));
                            for (uint32_t i = 0; i < 16u; ++i)
                                GA2T_CHECK(get32(((model + 0x10u) & ~0xfu) + 4u * i) == 0x3f800000u + 0x10000u * i);
                            GA2T_CHECK((get32(kData_Word_C00090_HandleTable_t131) != 0u) == ((state & 1u) == 0u));
                        },
                        [&](Env &) {
                            std::memcpy(mem((model + 0x10u) & ~0xfu), mem(source), 0x40u);
                            EffectModelAnimUpdate(gptr<void>(model), floatOf(dtBits));
                            Common_UpdateObjectFrames(gptr<void>(model));
                            if ((state & 1u) == 0u)
                                Common_QueueTreeOfWord30_C00090(gptr<void>(kObj));
                        },
                        __LINE__);
                    GA2T_CHECK(seen.size() == 1u);
                    if (seen.size() == 1u)
                        GA2T_CHECK(static_cast<uint32_t>(seen[0].a0) == kPart - 0x18u &&
                                   static_cast<uint32_t>(seen[0].a1) == kPart);
                }
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------ C07245
        void vmCases()
        {
            struct Case
            {
                uint32_t code, slots, bits, bitmap; // bitmap: bytes of the bit map
            };
            const Case cases[]{{0x100u, 4u, 0u, 0u},          {0x100u, 4u, 1u, 4u},
                               {0x40u, 3u, 32u, 4u},          {0x40u, 3u, 33u, 8u},
                               {0x100u, 4u, 0xffffff9cu, 0xfffffff8u}}; // -100: rounds toward zero, -2 words
            for (const Case &k : cases)
            {
                const uint32_t self = kObj;
                uint32_t block = 0u, got = 99u;
                const auto seed = [&](Env &) { std::memset(mem(self), 0xc3, 0x100u); };
                (void)same(
                    seed,
                    [&](Env &env) {
                        got = invoke<&Asn_CreateVm_C07245>(env, true, kAddr_Asn_CreateVm_C07245, gptr<void>(self), k.code,
                                                           k.slots, k.bits, 0x0badf00du);
                        block = get32(self + 0x18u);
                        GA2T_CHECK(get32(self) == 1u && get32(self + 8u) == k.code && get32(self + 0x6cu) == k.slots);
                        GA2T_CHECK(get32(self + 0x70u) == k.bits && get32(self + 0x28u) == 0x0badf00du);
                        GA2T_CHECK(get32(self + 0x74u) == block + k.code);
                        GA2T_CHECK(get32(self + 0x78u) == block + k.code + 4u * k.slots);
                    },
                    [&](Env &) {
                        put32(self + 4u, 0u);
                        put32(self + 0x68u, 0u);
                        const uint32_t at = C04484(static_cast<uint64_t>(k.code + 4u * k.slots + k.bitmap)).addr;
                        GA2T_CHECK(Asn_InitVm_C04500(gptr<void>(self), k.code, k.slots, k.bits, at, at + k.code,
                                                     at + k.code + 4u * k.slots, 0x0badf00du) == 1u);
                        put32(self, 1u);
                    },
                    __LINE__);
                GA2T_CHECK(got == 1u && block != 0u);
            }
        }
#endif
    }

    int runW231Objects()
    {
#if !GA2_DISC_IS(ZETTAI)
        objects231::sceneCases();
#endif
        objects231::thrusterCases();
        objects231::kungFuCases();
        objects231::updateCases();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        objects231::vmCases();
#endif
        return 0;
    }
    GA2T_REGISTER(runW231Objects);
}
GA2_END_DISC_NS
