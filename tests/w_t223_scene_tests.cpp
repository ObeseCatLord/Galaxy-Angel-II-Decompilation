// t223 tests of the configuration scene's destructor C01045: compared with a model that makes the listing's stores and
// callee calls from the same state.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t223.h"
#include "w_t181_support.h"
#include "w_t197_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kOwnerSc = 0x00600000u, kCgSc = 0x00601000u, kShownSc = 0x00602000u, kTargetSc = 0x00603000u,
                           kPoolSc = 0x00605000u, kSceneSc = 0x00606000u;

        void destructorCases223(Env &env)
        {
            struct Case
            {
                uint32_t object, argument; // the word at +8 and the delete flags
                uint32_t first, second;    // the two handles; 0 stands for the invalid handle
                bool tables;               // the handle tables exist already
            };
            const Case cases[] = {{0u, 0u, 0u, 0u, false}, {0u, 0u, 5u, 9u, false}, {1u, 0u, 5u, 0u, true},
                                  {2u, 0u, 0u, 9u, false}, {3u, 1u, 5u, 9u, true},  {0u, 1u, 0u, 0u, true},
                                  {0u, 2u, 0u, 0u, false}};
            for (const Case &c : cases)
            {
                uint32_t scene = kSceneSc;
                const auto seed = [&] {
                    t181test::seedDefaultHeap();
                    scene = (c.argument & 1u) != 0u ? C00059(0x20u).addr : kSceneSc;
                    // C01045's owner and C01044's omake record are one global (D00257): manager +0, shown object +4, two
                    // targets +8 and +0xc, handle +0x10. In the release cases the record is empty and on the heap.
                    uint32_t record = kOwnerSc;
                    if ((c.object & 2u) != 0u)
                        record = C00059(0x20u).addr;
                    put32(kData_Ptr_CgOwner_t223, record);
                    std::memset(mem(record), 0, 0x20u);
                    if ((c.object & 2u) == 0u)
                    {
                        put32(record, kCgSc);
                        put32(record + 4u, kShownSc);
                        put32(record + 8u, kTargetSc);
                        put32(record + 0xcu, kTargetSc + 4u);
                    }
                    std::memset(mem(kShownSc), 0xff, 0x40u);
                    std::memset(mem(kShownSc), 0, 8u);
                    put32(kTargetSc, 0x11u);
                    put32(kTargetSc + 4u, 0x22u);
                    put32(scene + 8u, c.object);
                    put32(kData_Word_NoHandle_t223, 0x0badc0deu);
                    put32(scene + 0xcu, c.first != 0u ? c.first : 0x0badc0deu);
                    put32(scene + 0x10u, c.second != 0u ? c.second : 0x0badc0deu);
                    // the word C01044 puts in the record's handle (D07902) is the invalid handle above
                    put32(kData_Word_HandleTable_t191, 0u);
                    put32(kData_Ptr_ConfigPool_t223, kPoolSc);
                    put32(kPoolSc + 4u, 0u);
                    put32(kPoolSc + 8u + 0x9cu, 0x44u);
                    put32(kData_Ptr_RaHandleTables_t223, 0u);
                    if (c.tables)
                    {
                        const uint32_t tables = C00059(0x144cu).addr;
                        Common_InitRaHandleTables_C00077(gptr<void>(tables));
                        put32(kData_Ptr_RaHandleTables_t223, tables);
                    }
                };
                const auto tables = [] {
                    uint32_t at = get32(kData_Ptr_RaHandleTables_t223);
                    if (at == 0u)
                    {
                        at = C00059(0x144cu).addr;
                        Common_InitRaHandleTables_C00077(gptr<void>(at));
                        put32(kData_Ptr_RaHandleTables_t223, at);
                    }
                    return at;
                };
                uint64_t got = 1u, want = 2u;
                same(env, seed, [&] { got = Game_DestroySceneConfig_C01045(gptr<void>(scene), c.argument); },
                     [&] {
                         put32(scene + 4u, kData_Vtbl_SceneConfig_t223);
                         const uint32_t record = get32(kData_Ptr_CgOwner_t223);
                         (void)Cg_SetVisible(gptr<void>(get32(record)), gptr<void>(get32(record + 4u)), 0);
                         if ((c.object & 2u) != 0u)
                             Game_ReleaseOmakeRecord_C01044();
                         else
                         {
                             put32(kTargetSc, 0u);
                             put32(kTargetSc + 4u, 0u);
                         }
                         for (uint32_t at = scene + 0xcu; at != scene + 0x14u; at += 4u)
                         {
                             if (get32(at) == 0x0badc0deu)
                                 continue;
                             const uint32_t table = tables();
                             (void)Common_QueueHandleObjectNode_C00098(gptr<void>(table), get32(at));
                             put32(at, 0x0badc0deu);
                         }
                         Common_DrainPendingList_C00085(gptr<void>(tables()));
                         if ((c.object & 1u) != 0u)
                             (void)C00662(gptr<void>(kPoolSc));
                         put32(scene + 4u, kData_Vtbl_SceneConfigBase_t223);
                         want = (c.argument & 1u) != 0u ? C00060(gptr<void>(scene))
                                                        : uint64_t{kData_Vtbl_SceneConfigBase_t223};
                     },
                     __LINE__);
                GA2T_CHECK(got == want);
                GA2T_CHECK(get32(scene + 0xcu) == 0x0badc0deu || (c.argument & 1u) != 0u);
                GA2T_CHECK(get32(kTargetSc) == ((c.object & 2u) != 0u ? 0x11u : 0u));
                GA2T_CHECK(get32(kShownSc + 0x10u) == ((c.object & 2u) != 0u ? 0xffffffffu : 0xdfffffffu));
                GA2T_CHECK(env.preserved());
            }
        }
    }

    int runW223SceneTests()
    {
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        destructorCases223(env);
        return 0;
    }
    GA2T_REGISTER(runW223SceneTests);
}
GA2_END_DISC_NS
