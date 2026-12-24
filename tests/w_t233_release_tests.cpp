// t233 release tests. Each native runs as a guest entry and the whole memory image is compared with the one the
// listing's callee sequence (written out here with the disc's own offsets) leaves; the effects are also checked.
#include "w_t233_support.h"

#include "ga2/data_addr_wave_t5.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using ::ga2test::counters;
    namespace r233
    {
        using namespace t233test;

        void texture233(uint32_t at, uint32_t count)
        {
            std::memset(mem(at), 0, 0x60u);
            put32(at + 0x18u, count);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void modelCache()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kTable = 0x007eb788u; // 1a9ad8: lui 0x7f, addiu -0x4878
#else
            constexpr uint32_t kTable = 0x007ed418u; // 1ab578: lui 0x7f, addiu -0x2be8
#endif
            constexpr uint32_t kVector[6]{0x60u, 0x84u, 0xacu, 0xd0u, 0xf4u, 0x118u};
            constexpr uint32_t kBlocks[4]{0x154u, 0x150u, 0x15cu, 0x158u};
            uint32_t used = 0u;
            const auto seed = [&] {
                begin();
                std::memset(mem(kObj233), 0, 0x200u);
                for (uint32_t i = 0; i < 6u; ++i)
                {
                    put32(kObj233 + kVector[i] + 4u, kVectors233 + 0x100u * i);
                    put32(kObj233 + kVector[i] + 8u, kVectors233 + 0x100u * i + 8u + 4u * i);
                    put32(kObj233 + kVector[i] + 0x1cu, 2u);
                }
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(kObj233 + kBlocks[i], t181test::heapTake(0x20u + 0x10u * i));
                for (uint32_t i = 0; i < 7u; ++i)
                    texture233(kTex233 + 0x100u * i, i + 3u);
                put32(kObj233 + 0x148u, kTex233);
                put32(kObj233 + 0x14cu, kTex233 + 0x100u);
                for (uint32_t i = 0; i < 5u; ++i)
                    put32(kTable + 4u * i, kTex233 + 0x100u * (i + 2u));
                used = t181test::heapUsed();
            };
            same(
                seed,
                [&](Env &env) {
                    (void)invoke<&Game_ReleaseModelCache_C07025>(env, true, kAddr_Game_ReleaseModelCache_C07025,
                                                                 gptr<void>(kObj233));
                    for (uint32_t i = 0; i < 6u; ++i)
                        GA2T_CHECK(get32(kObj233 + kVector[i] + 8u) == kVectors233 + 0x100u * i);
                    for (uint32_t i = 0; i < 7u; ++i)
                        GA2T_CHECK(get32(kTex233 + 0x100u * i + 0x18u) == i + 2u);
                    GA2T_CHECK(t181test::heapUsed() < used);
                },
                [&] {
                    for (const uint32_t offset : kVector)
                        (void)Game_ReleaseRangeStorage_C01627(gptr<void>(kObj233 + offset));
                    for (const uint32_t offset : kBlocks)
                        (void)C00060(gptr<void>(get32(kObj233 + offset)));
                    (void)Axl_ReleaseTexture_C04692(gptr<void>(kTex233));
                    (void)Axl_ReleaseTexture_C04692(gptr<void>(kTex233 + 0x100u));
                    for (uint32_t i = 0; i < 5u; ++i)
                        (void)Axl_ReleaseTexture_C04692(gptr<void>(get32(kTable + 4u * i)));
                });
        }
#endif

        void texturesAndDelete()
        {
            for (const uint32_t flags : {0u, 1u, 2u, 3u})
                for (const uint32_t present : {0u, 0x1fu, 0x15u, 0x0au})
                {
                    uint32_t self = 0u;
                    uint64_t want = 0u, got = 0u;
                    const auto seed = [&] {
                        begin();
                        self = t181test::heapTake(0x40u);
                        std::memset(mem(self), 0, 0x40u);
                        for (uint32_t i = 0; i < 5u; ++i)
                        {
                            texture233(kTex233 + 0x100u * i, i + 3u);
                            put32(self + 4u * i, (present >> i) & 1u ? kTex233 + 0x100u * i : 0u);
                        }
                    };
                    same(
                        seed,
                        [&](Env &env) {
                            got = invoke<&Game_ReleaseTexturesAndDelete_C01481>(
                                env, true, kAddr_Game_ReleaseTexturesAndDelete_C01481, gptr<void>(self), flags);
                            for (uint32_t i = 0; i < 5u; ++i)
                                GA2T_CHECK(get32(kTex233 + 0x100u * i + 0x18u) == i + 3u - ((present >> i) & 1u));
                        },
                        [&] {
                            for (uint32_t i = 0; i < 5u; ++i)
                                if ((present >> i) & 1u)
                                    (void)Axl_ReleaseTexture_C04692(gptr<void>(kTex233 + 0x100u * i));
                            want = (flags & 1u) != 0u ? C00060(gptr<void>(self)) : 0u;
                        });
                    GA2T_CHECK(got == want);
                }
        }

        void particleEffect()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kTable = 0x002d5e08u, kBase = 0x002d5e78u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kTable = 0x002f2620u, kBase = 0x002f2690u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kTable = 0x002d7950u, kBase = 0x002d79c0u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTable = 0x00300860u, kBase = 0x003008d0u;
#else
            constexpr uint32_t kTable = 0x002f36e0u, kBase = 0x002f3750u;
#endif
            (void)kTable;
            for (const uint32_t flags : {0u, 1u, 2u})
                for (const bool emits : {false, true})
                {
                    uint32_t self = 0u, emitter = 0u, used = 0u;
                    uint64_t want = 0u, got = 0u;
                    const auto seed = [&] {
                        begin();
                        self = t181test::heapTake(0x40u);
                        std::memset(mem(self), 0, 0x40u);
                        emitter = emits ? t181test::heapTake(0x30u) : 0u;
                        cgRing(2u);
                        put32(kParent233 + 0x48u, kRecord233);
                        put32(self, kParent233);
                        put32(self + 0x1cu, cgNode(1u));
                        put32(self + 0x20u, emitter);
                        used = t181test::heapUsed();
                    };
                    same(
                        seed,
                        [&](Env &env) {
                            got = invoke<&AdvMode_CParticleEffect_vfn_1_C03510>(
                                env, true, kAddr_AdvMode_CParticleEffect_vfn_1_C03510, gptr<void>(self), flags);
                            GA2T_CHECK(cgFree() == 1u && get32(cgNode(0u)) == kCgHead233);
                            if ((flags & 1u) == 0u)
                            {
                                GA2T_CHECK(get32(self + 0x18u) == kBase && get32(self + 0x20u) == 0u);
                                GA2T_CHECK(got == sx(kBase));
                            }
                            GA2T_CHECK((t181test::heapUsed() < used) == (emits || (flags & 1u) != 0u));
                        },
                        [&] {
                            put32(self + 0x18u, kTable);
                            Common_ReleaseCgNode_C00549(gptr<void>(kRecord233), gptr<void>(cgNode(1u)));
                            if (emits)
                            {
                                Game_C03528(gptr<void>(emitter));
                                put32(self + 0x20u, 0u);
                            }
                            put32(self + 0x18u, kBase);
                            want = (flags & 1u) != 0u ? C00060(gptr<void>(self)) : sx(kBase);
                        });
                    GA2T_CHECK(got == want);
                }
        }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        void tutorial()
        {
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kTable = 0x002f1250u, kBase = 0x002f0268u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTable = 0x002ff3e0u, kBase = 0x002fe368u;
#else
            constexpr uint32_t kTable = 0x002f2310u, kBase = 0x002f1328u;
#endif
            for (const uint32_t flags : {0u, 1u})
                for (const bool present : {false, true})
                {
                    uint32_t self = 0u, list = 0u;
                    uint64_t want = 0u, got = 0u;
                    const auto seed = [&] {
                        begin();
                        self = t181test::heapTake(0x40u);
                        std::memset(mem(self), 0, 0x40u);
                        list = present ? t181test::heapTake(0x40u) : 0u;
                        cgRing(0u);
                        if (present)
                        {
                            std::memset(mem(list), 0, 0x40u);
                            // the ring: list, node 0 (deleted with the list), node 1 (the word at self + 0xc)
                            cgRing(2u);
                            put32(list, cgNode(0u));
                            put32(list + 4u, cgNode(1u));
                            put32(cgNode(0u) + 4u, list);
                            put32(cgNode(1u), list);
                        }
                        put32(self + 8u, list);
                        put32(self + 0xcu, cgNode(1u));
                    };
                    same(
                        seed,
                        [&](Env &env) {
                            got = invoke<&CScene_Tutorial_vfn_7>(env, true, kAddr_CScene_Tutorial_vfn_7, gptr<void>(self),
                                                                 flags);
                            GA2T_CHECK(cgFree() == (present ? 2u : 0u));
                            if ((flags & 1u) == 0u)
                                GA2T_CHECK(get32(self + 4u) == kBase && get32(self + 8u) == 0u);
                        },
                        [&] {
                            put32(self + 4u, kTable);
                            if (present)
                            {
                                Common_ReleaseCgNode_C00549(gptr<void>(list), gptr<void>(cgNode(1u)));
                                Common_DeleteCgNodeList_C00578(gptr<void>(list), 3u);
                                put32(self + 8u, 0u);
                            }
                            put32(self + 4u, kBase);
                            want = (flags & 1u) != 0u ? C00060(gptr<void>(self)) : sx(kBase);
                        });
                    GA2T_CHECK(got == want);
                }
        }
#endif

        void flyer()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kA = 0x002d53c0u, kB = 0x002d5398u, kC = 0x002d53d8u, kHandlesAt = 0x002b6640u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kA = 0x002f1b08u, kB = 0x002f1ae0u, kC = 0x002f1b20u, kHandlesAt = 0x002d2b40u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kA = 0x002d6f08u, kB = 0x002d6ee0u, kC = 0x002d6f20u, kHandlesAt = 0x002b8140u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kA = 0x002ffcd8u, kB = 0x002ffcb0u, kC = 0x002ffcf0u, kHandlesAt = 0x002e0bc0u;
#else
            constexpr uint32_t kA = 0x002f2bc8u, kB = 0x002f2ba0u, kC = 0x002f2be0u, kHandlesAt = 0x002d3bc0u;
#endif
            for (const uint32_t flags : {0u, 1u})
                for (const bool present : {false, true})
                {
                    constexpr uint32_t kTree = kBody233 + 0x100u;
                    uint32_t self = 0u;
                    uint64_t want = 0u, got = 0u;
                    const auto seed = [&] {
                        begin();
                        handles(0u);
                        self = t181test::heapTake(0x80u);
                        std::memset(mem(self), 0, 0x80u);
                        std::memset(mem(kBody233), 0, 0x200u);
                        put32(self + 0x30u, 0x0badc0deu);
                        const uint32_t object = present ? kBody233 : 0u;
                        keyList(kHandlesAt, object);
                        vtableSlot(kBody233 + 0x1cu, kVtable233, 8u, int16_t{-4}, stubAddress(0));
                        put32(self + 0x58u, object);
                        put32(self + 0x5cu, present ? kTree : 0u);
                        put32(kTree + 0x30u, 0x1234u);
                    };
                    same(
                        seed,
                        [&](Env &env) {
                            got = invoke<&COCTrickFlyer_vfn_1>(env, true, kAddr_COCTrickFlyer_vfn_1, gptr<void>(self), flags);
                            GA2T_CHECK(stubs().seen.size() == (present ? 1u : 0u));
                            if (present)
                                GA2T_CHECK(argsAre(0u, sx(kBody233 - 4u), 3u));
                            if (present)
                                GA2T_CHECK(keyListEmpty());
                        },
                        [&] {
                            put32(self + 0x2cu, kA);
                            put32(self + 8u, kB);
                            put32(self + 0x24u, kC);
                            Game_QueueTreeAt5CAndClear_C02041(gptr<void>(self));
                            Common_RemoveWordAndRelease_C00426(gptr<void>(kList233), sx(present ? kBody233 : 0u));
                            want = CTaskBase_vfn_1(gptr<void>(self), 0u);
                            if ((flags & 1u) != 0u)
                                want = C00060(gptr<void>(self));
                        });
                    GA2T_CHECK(got == want);
                }
        }

        void panelPair()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kPool = 0x002cda08u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kPool = 0x002ea038u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kPool = 0x002cf528u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kPool = 0x002f8138u;
#else
            constexpr uint32_t kPool = 0x002eb0e8u;
#endif
            for (const uint32_t flags : {0u, 1u, 2u, 3u})
                for (const uint32_t present : {0u, 1u, 2u, 3u, 4u, 7u})
                {
                    uint32_t self = 0u, first = 0u, second = 0u;
                    const auto seed = [&] {
                        begin();
                        std::memset(mem(kPanels233), 0, 0x200u);
                        AxlFixedMemPool_Init(gptr<void>(kPool), kPanels233, 0x100, 0x40); // four 0x40 byte blocks
                        self = kPanels233 + 0x40u;
                        first = (present & 1u) ? t181test::heapTake(0x200u) : 0u;
                        second = (present & 2u) ? t181test::heapTake(0x200u) : 0u;
                        if (first != 0u)
                            std::memset(mem(first), 0, 0x200u);
                        if (second != 0u)
                            std::memset(mem(second), 0, 0x200u);
                        cgRing(1u);
                        put32(self + 4u, kRecord233);
                        put32(self + 0x10u, first);
                        put32(self + 0x14u, second);
                        put32(self + 0x18u, (present & 4u) ? cgNode(0u) : 0u);
                    };
                    same(
                        seed,
                        [&](Env &env) {
                            (void)invoke<&Game_ReleasePanelPair_C03434>(env, true, kAddr_Game_ReleasePanelPair_C03434,
                                                                        gptr<void>(self), flags);
                            GA2T_CHECK(cgFree() == ((present & 4u) ? 1u : 0u));
                            GA2T_CHECK(get32(self + 0x10u) == 0u || (flags & 1u) != 0u);
                            GA2T_CHECK(get32(self + 0x14u) == 0u && get32(self + 0x18u) == 0u);
                        },
                        [&] {
                            if (present & 4u)
                                Common_ReleaseCgNode_C00549(gptr<void>(kRecord233), gptr<void>(cgNode(0u)));
                            if (first != 0u)
                                Game_DestroyPanel_C03311(gptr<void>(first), 3u);
                            if (second != 0u)
                                Game_DestroyPanel_C03311(gptr<void>(second), 3u);
                            put32(self + 0x18u, 0u);
                            put32(self + 0x10u, 0u);
                            put32(self + 0x14u, 0u);
                            if ((flags & 1u) != 0u)
                                AxlFixedMemPool_Free(gptr<void>(kPool), gptr<void>(self));
                        });
                }
        }

        void effectScene3D()
        {
            constexpr uint32_t kAllocator = kRecord233 + 0x100u, kContext = 0x00123000u;
            for (const uint32_t present : {0u, 1u, 2u, 4u, 7u})
            {
                const uint32_t a = kBody233, b = kBody233 + 0x200u, c = kBody233 + 0x400u, anim = kBody233 + 0x600u;
                const auto seed = [&] {
                    begin();
                    std::memset(mem(kObj233), 0, 0x100u);
                    std::memset(mem(kBody233), 0, 0x800u);
                    std::memset(mem(kRecord233), 0, 0x200u);
                    put32(anim + 0x10u, kRecord233);
                    put32(kRecord233, 0x4321u);
                    put32(kRecord233 + 8u, stubAddress(3));
                    put32(kObj233 + 0x44u, anim);
                    vtableSlot(a + 8u, kVtable233, 8u, int16_t{-4}, stubAddress(0));
                    vtableSlot(b + 4u, kVtable233 + 0x40u, 8u, int16_t{8}, stubAddress(1));
                    vtableSlot(c + 0xc8u, kVtable233 + 0x80u, 8u, int16_t{0x10}, stubAddress(2));
                    put32(kObj233 + 0x3cu, (present & 1u) ? a : 0u);
                    put32(kObj233 + 0x40u, (present & 2u) ? b : 0u);
                    put32(kObj233 + 0x48u, (present & 4u) ? c : 0u);
                    // the two pools of the pair hold a block of an allocator
                    for (const uint32_t pool : {kObj233 + 8u, kObj233 + 0x20u})
                    {
                        put32(pool, 0x00771000u);
                        put32(pool + 0x14u, kAllocator);
                    }
                    put32(kAllocator, kContext);
                    put32(kAllocator + 8u, stubAddress(3));
                };
                same(
                    seed,
                    [&](Env &env) {
                        (void)invoke<&CScene_3DEffectTest_vfn_4>(env, true, kAddr_CScene_3DEffectTest_vfn_4, gptr<void>(kObj233));
                        size_t i = 0;
                        GA2T_CHECK(stubs().seen.size() > i && stubs().seen[i].a0 == 0x4321u && stubs().seen[i].a1 == sx(anim));
                        ++i;
                        const uint32_t self[3]{a - 4u, b + 8u, c + 0x10u}, object[3]{a, b, c};
                        for (uint32_t k = 0; k < 2u; ++k)
                            if ((present >> k) & 1u)
                            {
                                GA2T_CHECK(argsAre(i, sx(self[k]), 3u) && stubs().seen[i].a2 == sx(object[k]) &&
                                           stubs().seen[i].stub == k);
                                ++i;
                            }
                        i += 2u; // the two pool blocks
                        if (present & 4u)
                        {
                            GA2T_CHECK(argsAre(i, sx(self[2]), 3u) && stubs().seen[i].a2 == sx(object[2]));
                            ++i;
                        }
                        GA2T_CHECK(stubs().seen.size() == i);
                    },
                    [&] {
                        (void)AxlAnimDestroy(sx(anim));
                        if (present & 1u)
                            (void)::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(stubAddress(0), sx(a - 4u), 3u, sx(a));
                        if (present & 2u)
                            (void)::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(stubAddress(1), sx(b + 8u), 3u, sx(b));
                        Common_DestroyPoolPair_C00645(gptr<void>(kObj233 + 8u));
                        if (present & 4u)
                            (void)::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(stubAddress(2), sx(c + 0x10u), 3u, sx(c));
                    });
            }
        }

        void effectTestScene()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kFont = 0xcecu, kSlots = 0x130u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kFont = 0xe28u, kSlots = 0x1b8u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kFont = 0x1094u, kSlots = 0x180u;
#else
            constexpr uint32_t kFont = 0xe2cu, kSlots = 0x1b8u;
#endif
            constexpr uint32_t kSlotObject = kBody233, kShown = kBody233 + 0x1800u;
            for (const uint32_t font : {0u, 5u})
                for (const bool shown : {false, true})
                    for (const uint32_t mask : {0u, 0x3fu, 0x25u})
                    {
                        uint32_t nodes[6]{};
                        const auto seed = [&] {
                            begin();
                            std::memset(mem(kObj233), 0, 0x1200u);
                            std::memset(mem(kBody233), 0, 0x2000u);
                            put32(kObj233 + 0x4u, shown ? kShown : 0u);
                            put32(kObj233 + 0x0u, kRecord233);
                            // flags words all set, so the hidden bit is seen to clear
                            std::memset(mem(kShown), 0xff, 0x40u);
                            put32(kShown + 0x28u, kSlotObject);
                            for (const uint32_t at : {0x148u, 0x1e4u, 0x1b0u, 0x1e8u})
                                put32(kObj233 + at, kSlotObject);
                            put32(kData_Word_FontRefs_t173, 3u);
                            put32(kData_Word_2bca84, 0x11u);
                            put32(kData_Word_2bca88, 0x22u);
                            put32(kObj233 + kFont, font);
                            for (uint32_t i = 0; i < 6u; ++i)
                            {
                                nodes[i] = (mask >> i) & 1u ? 0x00780000u + 0x100u * i : 0u;
                                put32(kObj233 + kSlots + 4u * i, nodes[i]);
                            }
                        };
                        same(
                            seed,
                            [&](Env &env) {
                                (void)invoke<&Game_ReleaseEffectTestScene_C01366>(
                                    env, true, kAddr_Game_ReleaseEffectTestScene_C01366, gptr<void>(kObj233));
                                GA2T_CHECK(get32(kData_Word_FontRefs_t173) == (font != 0u ? 2u : 3u));
                                GA2T_CHECK(get32(kData_Word_2bca84) == 0u && get32(kData_Word_2bca88) == 0u);
                                for (uint32_t i = 0; i < 6u; ++i)
                                    GA2T_CHECK(get32(kObj233 + kSlots + 4u * i) == 0u);
                                GA2T_CHECK(get32(kObj233 + kFont) == 0u);
                            },
                            [&] {
                                if (font != 0u)
                                    (void)Common_ReleaseFontTexture_C00287();
                                (void)Game_ResetCgSlotStateBig_C01380(gptr<void>(kObj233));
                                (void)Common_ClearTwoWords();
                                if (shown)
                                    (void)Cg_SetVisible(gptr<void>(kRecord233), gptr<void>(kShown), 0);
                                for (uint32_t i = 0; i < 6u; ++i)
                                    if (nodes[i] != 0u)
                                    {
                                        Common_ReleasePoolNode_C00195(sx(nodes[i]));
                                        put32(kObj233 + kSlots + 4u * i, 0u);
                                    }
                                put32(kObj233 + kFont, 0u);
                            });
                    }
        }
    }

    int runW233Release()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        r233::modelCache();
#else
        r233::tutorial();
#endif
        r233::texturesAndDelete();
        r233::particleEffect();
        r233::flyer();
        r233::panelPair();
        r233::effectScene3D();
        r233::effectTestScene();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW233Release);
}
GA2_END_DISC_NS
