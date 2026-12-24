// t234: the deleting destructors, each against the written-out sequence: class vtables, release, base destructor, free.
#include "ga2gen.h"

#include "w_t234_support.h"

#include <functional>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace t234test
{
    // ------------------------------------------------------------------------------------------------ destructors
    // A zeroed task object in a heap block (so that bit 0 of the flags can free it) whose address is at kTaskWord.
    inline uint32_t taskObject()
    {
        const uint32_t self = t181test::heapTake(0x2000u);
        std::memset(mem(self), 0, 0x2000u);
        put32(self + 0x30u, 0x0badc0deu);
        put32(kTaskWord, self);
        return self;
    }

    struct Tables
    {
        uint32_t first, second, third;
    };

    // The base destructor stores its own vtables over the class's, so the class words are read by the first stub the
    // release calls (a callback, a destructor slot or the CG allocator's free).
    struct Watch
    {
        uint32_t object = 0u, words[3] = {};
        bool taken = false;
    };
    inline Watch &watched()
    {
        static Watch w;
        return w;
    }
    inline void watchVtables(unsigned, R5900Context *)
    {
        Watch &w = watched();
        if (w.taken)
            return;
        w.taken = true;
        w.words[0] = get32(w.object + 8u);
        w.words[1] = get32(w.object + 0x24u);
        w.words[2] = get32(w.object + 0x2cu);
    }

    // `prepare` gives the class's release something to do; `release` is that release; `objBase` picks CObjBase.
    template <auto Fn>
    void dtor(uint32_t entry, const Tables &tables, const std::function<void(uint32_t)> &prepare,
              const std::function<void(uint32_t)> &release, bool objBase, const std::function<void()> &checks,
              bool calls = true)
    {
        for (const uint32_t flags : {0u, 1u, 2u, 3u})
        {
            uint64_t got = 0u, want = 0u;
            uint32_t self = 0u;
            same(
                [&] {
                    begin();
                    seedHandles();
                    self = taskObject();
                    prepare(self);
                    watched() = Watch{};
                    watched().object = self;
                    stubs().effect = &watchVtables;
                },
                [&](Env &env) {
                    got = invoke<Fn>(env, true, entry, gptr<void>(self), flags);
                    checks();
                    const Watch &w = watched();
                    GA2T_CHECK(w.taken == calls);
                    if (calls && w.taken)
                        GA2T_CHECK(w.words[0] == tables.first && w.words[1] == tables.second &&
                                   w.words[2] == tables.third);
                },
                [&] {
                    put32(self + 8u, tables.first);
                    put32(self + 0x24u, tables.second);
                    put32(self + 0x2cu, tables.third);
                    release(self);
                    want = objBase ? CObjBase_vfn_1(gptr<void>(self), 0u) : CTaskBase_vfn_1(gptr<void>(self), 0u);
                    if ((flags & 1u) != 0u)
                        want = C00060(gptr<void>(self));
                });
            GA2T_CHECK(got == want);
        }
    }

    // A CG node of the pool at self + `at`, its owner word at self + `owner`.
    inline void cgAt(uint32_t self, uint32_t at, uint32_t owner = 0x48u)
    {
        put32(self + at, t181test::cgNode(0u));
        put32(self + owner, kNodeOwner);
    }
    inline void checkCgFreed()
    {
        const auto freed = t181test::freedCg();
        GA2T_CHECK(freed.size() == 1u && freed[0] == t181test::kCgNodes);
    }

    constexpr uint32_t kHeld = 0x00a12340u;
    // The same with a node of type 1: its release calls the CG allocator's free function (stub 3) with the held word.
    inline void cgHeldAt(uint32_t self, uint32_t at, uint32_t owner = 0x48u)
    {
        cgAt(self, at, owner);
        put32(t181test::kCgNodes + 8u, 1u);
        put32(t181test::kCgNodes + 0x28u, kHeld);
        put32(kData_Word_CgAllocator_t173, kOther + 0x400u);
        put32(kOther + 0x400u, 0x00a13000u);
        put32(kOther + 0x408u, stubAddress(3));
    }
    inline void checkHeldFreed()
    {
        GA2T_CHECK(stubs().seen.size() == 1u);
        if (stubs().seen.size() == 1u)
            GA2T_CHECK(stubs().seen[0].stub == 3u && static_cast<uint32_t>(stubs().seen[0].a1) == kHeld);
        checkCgFreed();
    }

    inline void dtorCases()
    {
#define T234_TABLES(name) \
    Tables { kData_Vtbl_##name##A_t234, kData_Vtbl_##name##B_t234, kData_Vtbl_##name##C_t234 }

        // CAngelSelector: a CG node at +0x4c, the scene globals C01277 reads
        dtor<&CAngelSelector_vfn_1>(
            kAddr_CAngelSelector_vfn_1, T234_TABLES(AngelSelector),
            [](uint32_t self) {
                cgHeldAt(self, 0x4cu);
                put32(kData_Ptr_SceneGlobal_t183, kOther);
                put32(kOther + 0xcu, kOther + 0x100u);
                put32(kData_Ptr_SceneRecord_t183, kOther + 0x200u);
                put32(kOther + 0x200u + 8u + 0x9cu, 0x99u);
            },
            [](uint32_t self) { Game_ReleaseSceneHoldings_C01277(gptr<void>(self)); }, false,
            [] {
                checkHeldFreed();
                GA2T_CHECK(get32(kOther + 0x100u + 0x18u) == 0xffffffffu);
                GA2T_CHECK(get32(kOther + 0x200u + 8u + 0x9cu) == 0u);
            });

        // CObj3dBase: the word +0x160 leaves the model system's list and is deleted; CObjBase calls its +0x50 function
        dtor<&CObj3dBase_vfn_1>(
            kAddr_CObj3dBase_vfn_1, T234_TABLES(Obj3dBase),
            [](uint32_t self) {
                put32(kData_Ptr_ModelSystem_t234, kSystem);
                put32(kSystem + 4u, kList);
                put32(kList + 0x2cu, kSentinel);
                put32(kSentinel, kSentinel);
                put32(kSentinel + 4u, kSentinel);
                put32(self + 0x160u, kObject);
                put32(kObject + 0x1cu, kVt);
                put16(kVt + 8u, 0x10u);
                put32(kVt + 0xcu, stubAddress(1));
                put32(self + 0x50u, stubAddress(2));
            },
            [](uint32_t self) { Game_ReleaseWord160_C01470(gptr<void>(self)); }, true,
            [] {
                GA2T_CHECK(stubs().seen.size() == 2u);
                if (stubs().seen.size() == 2u)
                {
                    GA2T_CHECK(stubs().seen[0].stub == 1u && static_cast<uint32_t>(stubs().seen[0].a0) == kObject + 0x10u &&
                               stubs().seen[0].a1 == 3u);
                    // CObjBase is entered with flags 0
                    GA2T_CHECK(stubs().seen[1].stub == 2u && static_cast<uint32_t>(stubs().seen[1].a0) == get32(kTaskWord) &&
                               stubs().seen[1].a1 == 0u);
                }
            });

        // CSysMenu: the callback of +0x78 with 6 and the word +0x7c
        dtor<&CSysMenu_vfn_1>(
            kAddr_CSysMenu_vfn_1, T234_TABLES(SysMenu),
            [](uint32_t self) {
                put32(self + 0x78u, stubAddress(1));
                put32(self + 0x7cu, 0x1234u);
                cgAt(self, 0x50u);
            },
            [](uint32_t self) { Game_ReleaseSceneResources_C01509(sx(self)); }, false,
            [] {
                checkCgFreed();
                GA2T_CHECK(stubs().seen.size() == 1u);
                if (!stubs().seen.empty())
                    GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == get32(kTaskWord) && stubs().seen[0].a1 == 6u &&
                               stubs().seen[0].a2 == 0x1234u);
            });

        // CSysDialog: the font reference count goes down
        dtor<&CSysDialog_vfn_1>(
            kAddr_CSysDialog_vfn_1, T234_TABLES(SysDialog),
            [](uint32_t self) {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kCallback = 0x260u; // C01536's callback word per disc
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t kCallback = 0x200u;
#else
                constexpr uint32_t kCallback = 0x1fcu;
#endif
                put32(self + kCallback, stubAddress(1));
                put32(self + kCallback + 4u, 0x4321u);
                put32(kData_Word_FontRefs_t173, 5u);
            },
            [](uint32_t self) { Game_ReleaseSceneNodes_C01526(gptr<void>(self)); }, false,
            [] {
                GA2T_CHECK(get32(kData_Word_FontRefs_t173) == 4u);
                GA2T_CHECK(stubs().seen.size() == 1u);
                if (!stubs().seen.empty())
                    GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == get32(kTaskWord) && stubs().seen[0].a1 == 5u &&
                               stubs().seen[0].a2 == 0x4321u);
            });

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        dtor<&CSlgAdvanced_vfn_1>(
            kAddr_CSlgAdvanced_vfn_1, T234_TABLES(SlgAdvanced),
            [](uint32_t self) {
                put32(kData_Ptr_C03188Global_t183, 0u);
                cgHeldAt(self, 0x50u);
            },
            [](uint32_t self) { Game_ReleaseAllCgNodes_C03188(gptr<void>(self)); }, false, [] { checkHeldFreed(); });
#endif

        dtor<&AdvMode_CPlaceBoard_vfn_1>(
            kAddr_AdvMode_CPlaceBoard_vfn_1, T234_TABLES(PlaceBoard), [](uint32_t self) { cgHeldAt(self, 0x4cu); },
            [](uint32_t self) { Game_ReleaseResourceSlots_C03337(gptr<void>(self)); }, false, [] {
                checkHeldFreed();
            });

        dtor<&AdvMode_CFaceWin_vfn_1>(
            kAddr_AdvMode_CFaceWin_vfn_1, T234_TABLES(FaceWin), [](uint32_t self) { cgHeldAt(self, 0x4cu); },
            [](uint32_t self) {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                Game_ReleaseTextureAndNode_C07212(gptr<void>(self));
#else
                Game_ReleaseNodePair_C03582(gptr<void>(self));
#endif
            },
            false, [] { checkHeldFreed(); });

        dtor<&AdvMode_CMsgWin_vfn_1>(
            kAddr_AdvMode_CMsgWin_vfn_1, T234_TABLES(MsgWin), [](uint32_t self) { cgHeldAt(self, 0x58u, 0x54u); },
            [](uint32_t self) { Game_ReleaseSceneObjects_C03605(gptr<void>(self)); }, false, [] { checkHeldFreed(); });

        dtor<&AdvMode_CLogWin_vfn_1>(
            kAddr_AdvMode_CLogWin_vfn_1, T234_TABLES(LogWin), [](uint32_t self) { put32(self + 0x64u, 0x00a12340u); },
            [](uint32_t self) { Game_ReleaseEventSlots_C03640(gptr<void>(self)); }, false, [] {
                const auto values = t181test::released();
                GA2T_CHECK(values.size() == 1u && values[0] == 0x00a12340u);
            }, false);

        dtor<&AdvMode_CRmbInfoWin_vfn_1>(
            kAddr_AdvMode_CRmbInfoWin_vfn_1, T234_TABLES(RmbInfoWin), [](uint32_t self) { cgHeldAt(self, 0x4cu); },
            [](uint32_t self) { Game_ReleaseInfoWinNode_C03669(gptr<void>(self)); }, false, [] { checkHeldFreed(); });

        dtor<&AdvMode_CSimViewer_vfn_1>(
            kAddr_AdvMode_CSimViewer_vfn_1, T234_TABLES(SimViewer), [](uint32_t self) { cgHeldAt(self, 0x4cu); },
            [](uint32_t self) { Game_ReleaseNode4C_C04073(gptr<void>(self)); }, false, [] { checkHeldFreed(); });

        dtor<&AdvMode_CRmbPhase_vfn_1>(
            kAddr_AdvMode_CRmbPhase_vfn_1, T234_TABLES(RmbPhase),
            [](uint32_t self) { put32(self + 0x8cu, 0x00a12340u); },
            [](uint32_t self) { Game_ReleaseRmbPhase_C04157(gptr<void>(self)); }, false, [] {
                const auto values = t181test::released();
                GA2T_CHECK(values.size() == 1u && values[0] == 0x00a12340u);
            }, false);
#undef T234_TABLES

        // CSLGEffectFlip: the two slot-header words are cleared only when +0x160 is set, and v0 is 0 without the free
        for (const uint32_t flags : {0u, 1u, 2u, 3u})
            for (const uint32_t held : {0u, 7u})
            {
                uint64_t got = 0u, want = 0u;
                uint32_t self = 0u;
                const uint32_t header = kData_AxlBss - 0x2410u;
                same(
                    [&] {
                        begin();
                        seedHandles();
                        self = taskObject();
                        put32(self + 0x160u, held);
                        put32(self + 0x50u, stubAddress(2));
                        put32(header, 0x11111111u);
                        put32(header + 4u, 0x22222222u);
                        stubs().peekAddress = header;
                    },
                    [&](Env &env) {
                        got = invoke<&CSLGEffectFlip_vfn_1>(env, true, kAddr_CSLGEffectFlip_vfn_1, gptr<void>(self), flags);
                        GA2T_CHECK(get32(header) == (held != 0u ? 0u : 0x11111111u));
                        GA2T_CHECK(get32(header + 4u) == (held != 0u ? 0u : 0x22222222u));
                        GA2T_CHECK(stubs().seen.size() == 1u);
                        if (!stubs().seen.empty())
                            GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == self && stubs().seen[0].a1 == 0u &&
                                       stubs().seen[0].peek == (held != 0u ? 0u : 0x11111111u));
                    },
                    [&] {
                        put32(self + 8u, kData_Vtbl_SlgEffectFlipA_t234);
                        put32(self + 0x24u, kData_Vtbl_SlgEffectFlipB_t234);
                        put32(self + 0x2cu, kData_Vtbl_SlgEffectFlipC_t234);
                        if (held != 0u)
                            Axl_SetSlotHeader(0u, 0u);
                        (void)CObjBase_vfn_1(gptr<void>(self), 0u);
                        if ((flags & 1u) != 0u)
                            want = C00060(gptr<void>(self));
                    });
                GA2T_CHECK(got == want);
            }
    }
}

namespace tests
{
    using namespace ::ga2test;

    int runW234Dtors()
    {
        const int before = counters().failures;
        t234test::dtorCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW234Dtors);
}
GA2_END_DISC_NS
