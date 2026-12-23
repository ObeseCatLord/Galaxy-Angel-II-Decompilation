// t213: the deleting destructors and the static-init wrapper, each against the written-out call sequence.
#include "ga2gen.h"

#include "w_t213_support.h"
#include "ga2/data_addr_wave_t191.h"

#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t213test;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kEntries[9] = {0x00157448u, 0x001d58e8u, 0x001e5098u, 0x00202a00u, 0x002949e0u,
                                          0x001d8100u, 0x001e7c98u, 0x00286868u, 0x00294840u};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kEntries[9] = {0x0015d508u, 0x001edb28u, 0x001fd778u, 0x0021c0f0u, 0x002b0e90u,
                                          0x001f0688u, 0x00200378u, 0x002a26c8u, 0x002b0cf0u};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kEntries[9] = {0x00158ee0u, 0x001d7390u, 0x001e6b40u, 0x002044a8u, 0x002964f0u,
                                          0x001d9ba8u, 0x001e9740u, 0x00288328u, 0x00296350u};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEntries[9] = {0x0015f568u, 0x001f7bd8u, 0x00207fb0u, 0x00228da8u, 0x002beed8u,
                                          0x001fa880u, 0x0020ad20u, 0x002af618u, 0x002bed38u};
#else
        constexpr uint32_t kEntries[9] = {0x0015df38u, 0x001ee708u, 0x001fe358u, 0x0021d160u, 0x002b1f10u,
                                          0x001f1268u, 0x00200f78u, 0x002a3748u, 0x002b1d70u};
#endif
        constexpr uint32_t kTables = 0x00640000u, kTaskWord = 0x00630000u;

        void seedHandles()
        {
            std::memset(mem(kTables), 0, 0x4000u);
            put32(kTables + 4u, kTables + 0x2000u);
            put32(kTables + 8u, kTables + 0x2010u);
            put32(kTables + 0x14u, kTables + 0x2100u);
            put32(kTables + 0x18u, kTables + 0x2110u);
            put32(kTables + 0x20u, kTables + 0x2200u);
            put32(kTables + 0x24u, kTables + 0x2200u);
            put32(kTables + 0x28u, kTables + 0x2210u);
            put32(kTables + 0x2cu, kTables + 0x2220u);
            put32(kData_Ptr_HandleTables_t105, kTables);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
        }

        // the object is a heap block so that bit 0 of the flags can free it
        uint32_t taskObject()
        {
            const uint32_t self = t181test::heapTake(0x200u);
            std::memset(mem(self), 0, 0x200u);
            put32(self + 0x30u, 0x0badc0deu);
            put32(kTaskWord, self);
            return self;
        }

        // the event-mode scene: no handles, an empty script VM (its node list at +0x34 is circular) and no owned block
        void seedEventMode()
        {
            seedHandles();
            const uint32_t self = taskObject();
            const uint32_t none = get32(kData_Word_HandleNone_C03707_t191);
            for (const uint32_t field : {0xcu, 0x14u, 0x18u, 0x1cu, 0x20u, 0x24u, 0x28u, 0x2cu})
                put32(self + field, none);
            const uint32_t vm = t181test::heapTake(0x100u);
            std::memset(mem(vm), 0, 0x100u);
            put32(vm + 0x34u, vm + 0x34u);
            put32(vm + 0x38u, vm + 0x34u);
            put32(self + 8u, vm);
            put32(self + 0x10u, 0u);
            put32(self + 0x34u, kTables + 0x3000u);
        }

        struct Tables
        {
            uint32_t first, second, third;
        };

        // `release` is the class's own release (may be empty); a null table set means none are stored.
        template <auto Fn>
        void dtor(uint32_t entry, const Tables *tables, const std::function<void(uint32_t)> &release)
        {
            for (const uint32_t flags : {0u, 1u, 2u, 3u})
            {
                uint64_t got = 0u, want = 0u;
                same(
                    [] {
                        seedHandles();
                        taskObject();
                    },
                    [&](Env &env) { got = invoke<Fn>(env, true, entry, gptr<void>(get32(kTaskWord)), flags); },
                    [&] {
                        const uint32_t self = get32(kTaskWord);
                        if (tables != nullptr)
                        {
                            put32(self + 8u, tables->first);
                            put32(self + 0x24u, tables->second);
                            put32(self + 0x2cu, tables->third);
                        }
                        if (release)
                            release(self);
                        want = CTaskBase_vfn_1(gptr<void>(self), 0u);
                        if ((flags & 1u) != 0u)
                            want = C00060(gptr<void>(self));
                    });
                GA2T_CHECK(got == want);
            }
        }
    }

    int runW213Dtors()
    {
        const int before = counters().failures;
        const Tables snap{kData_Vtbl_SnapMenuA_t213, kData_Vtbl_SnapMenuB_t213, kData_Vtbl_SnapMenuC_t213};
        const Tables bg{kData_Vtbl_BgMgrA_t213, kData_Vtbl_BgMgrB_t213, kData_Vtbl_BgMgrC_t213};
        const Tables eye{kData_Vtbl_EyeCatchA_t213, kData_Vtbl_EyeCatchB_t213, kData_Vtbl_EyeCatchC_t213};
        const Tables mat{kData_Vtbl_MatPlayMgrA_t213, kData_Vtbl_MatPlayMgrB_t213, kData_Vtbl_MatPlayMgrC_t213};
        const Tables rambling{kData_Vtbl_RamblingA_t213, kData_Vtbl_RamblingB_t213, kData_Vtbl_RamblingC_t213};
        const Tables chara{kData_Vtbl_EventCharaA_t213, kData_Vtbl_EventCharaB_t213, kData_Vtbl_EventCharaC_t213};

        dtor<&CSnapMenu_vfn_1>(kEntries[0], &snap,
                               [](uint32_t s) { Game_ReleaseSceneTextures_C01473(gptr<void>(s)); });
        dtor<&AdvMode_CBgMgr_vfn_1>(kEntries[1], &bg, [](uint32_t s) { Game_ReleaseBgModels_C03370(gptr<void>(s)); });
        dtor<&AdvMode_CEyeCatch_vfn_1>(kEntries[2], &eye, {});
        dtor<&AdvMode_CMatPlayMgr_vfn_1>(kEntries[3], &mat, [](uint32_t s) {
            Game_ReleaseThumbnailsAndPool_C04136(gptr<void>(s));
        });
        dtor<&AdvMode_CRamblingPointer_vfn_1>(kEntries[4], &rambling, {});
        dtor<&AdvMode_CEventCharaMgr_vfn_1>(kEntries[5], &chara, [](uint32_t s) {
            Game_ReleaseSlotPanels_C03416(gptr<void>(s));
            Axl_FixedMemPoolDestroy(gptr<void>(kData_Pool_EventChara_t213));
        });
        dtor<&Game_DeleteDelegateTask_C06288>(kEntries[7], nullptr, {});
        dtor<&Game_DeleteDelegateTask_C06591>(kEntries[8], nullptr, {});

        // CEventMode: its one vtable is at +0, and without the free the release's result comes back
        for (const uint32_t flags : {0u, 1u})
        {
            uint64_t got = 0u, want = 0u;
            same(seedEventMode,
                 [&](Env &env) {
                     got = invoke<&AdvMode_CEventMode_vfn_1>(env, true, kEntries[6], gptr<void>(get32(kTaskWord)), flags);
                 },
                 [&] {
                     const uint32_t self = get32(kTaskWord);
                     put32(self, kData_Vtbl_EventMode_t213);
                     want = Game_ReleaseEventModeScene_C03707(gptr<void>(self));
                     if ((flags & 1u) != 0u)
                         want = C00060(gptr<void>(self));
                 });
            GA2T_CHECK(got == want);
        }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kCtor = 0x0018bfe8u;
#else
            constexpr uint32_t kCtor = 0x0018da88u;
#endif
            same([] {}, [](Env &env) { (void)invoke<&Game_GlobalCtor_C06943>(env, true, kCtor); },
                 [] { Game_StaticInit_C02314(1u, 0xffffu); });
        }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW213Dtors);
}
GA2_END_DISC_NS
