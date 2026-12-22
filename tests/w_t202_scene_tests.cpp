// t202: C03805, the lazy scene interface manager. The release path runs C03931 on the manager with an empty queue (the
// set-up follows w_t191_tests.cpp).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t202.h"
#include "w_t180_support.h"
#include "w_t191_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t180test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00600000u, kTable = 0x00640000u, kSlotWords = 0x00642000u, kGens = 0x00643000u,
                           kThing = 0x00660000u, kManager = 0x00670000u;
        constexpr uint32_t kScene = kThing, kHolder = kThing + 0x1000u, kValue = kThing + 0x1100u,
                           kRecords = kThing + 0x1200u, kNone = 0x00007777u;

        uint32_t handle202(uint32_t i, uint32_t value)
        {
            put32(kTable + 4u, kSlotWords);
            put32(kTable + 8u, kSlotWords + 0x40u);
            put32(kTable + 0x14u, kGens);
            put32(kGens + 4u * i, 0x8000u + i);
            put32(kSlotWords + 4u * i, value);
            return ((0x8000u + i) << 16) | i;
        }
        void virtualReturn202(uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = static_cast<uint32_t>(get(*ctx, 31u)); }
        void queueable202(PS2Runtime &runtime, uint32_t object)
        {
            constexpr uint32_t kVtable = 0x00668000u, kFunction = 0x002bfac0u;
            (void)runtime.registerFunction(kFunction, &virtualReturn202);
            put32(object + 8u, kVtable);
            put32(kVtable + 0x18u, 0u);
            put32(kVtable + 0x1cu, kFunction);
        }

        void sceneCases()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kChild = 0x7cu, kSize = 0x84u;
#else
            constexpr uint32_t kChild = 0x80u, kSize = 0x88u;
#endif
            struct Case
            {
                bool made, bit;
                int32_t state;
            };
            const Case cases[] = {{false, false, 0}, {true, false, 0}, {true, true, -1}, {true, true, 0}, {true, true, 5}};
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    World w;
                    std::memset(mem(kSelf), 0, 0x80000u);
                    initHeap();
                    initNodePool();
                    initCgPool();
                    t191test::PrintSpy spy(w.env.scope.runtime);
                    // what a new manager's allocation leaves behind, measured by the same steps by hand
                    uint32_t next = 0u;
                    if (!k.made)
                    {
                        (void)C00059(kSize);
                        next = block(0x10u);
                        std::memset(mem(kSelf), 0, 0x80000u);
                        initHeap();
                    }
                    put32(kData_Word_HandleNone_C03931_t191, kNone);
                    put32(kData_Word_HandleTable_t191, kTable);
                    put32(kData_Word_InterfaceMgr_t191, kManager);
                    put32(kManager + 0x1cu, handle202(6u, kScene));
                    put32(kSelf + 4u, k.bit ? 0xffffffffu : 0xffffff7fu);
                    put32(kSelf + 0x10u, kRecords);
                    put32(kSelf + 0x18u, kHolder);
                    put32(kSelf + 0x24u, handle202(9u, kValue));
                    put32(kSelf + 0x74u, static_cast<uint32_t>(k.state));
                    for (uint32_t i = 0; i < 3u; ++i)
                        put32(kSelf + 0x28u + 4u * i, kNone);
                    put32(kSelf + kChild, 0u);
                    queueable202(w.env.scope.runtime, kValue);
                    queueable202(w.env.scope.runtime, kScene);
                    put32(kData_HandleMgr_t202, k.made ? kSelf : 0u);
                    w.env.prepare();
                    const int32_t result = static_cast<int32_t>(t115test::invoke<&Game_ReleaseSceneInterface_C03805>(
                        w.env, guest, kAddr_Game_ReleaseSceneInterface_C03805));
                    GA2T_CHECK(result == 0);
                    GA2T_CHECK(!guest || w.env.preserved());
                    const uint32_t manager = get32(kData_HandleMgr_t202);
                    if (!k.made)
                    {
                        GA2T_CHECK(manager > kHeap && manager < kHeap + kHeapSize);
                        GA2T_CHECK(get32(manager + 4u) == 0u && get32(manager + 0x74u) == 0xffffffffu);
                        GA2T_CHECK(block(0x10u) == next);
                        continue;
                    }
                    GA2T_CHECK(manager == kSelf);
                    const bool released = k.bit && k.state >= 0;
                    GA2T_CHECK(get32(kSelf + 0x74u) == (released ? 0xffffffffu : static_cast<uint32_t>(k.state)));
                    GA2T_CHECK(get32(kHolder + 4u) == (released ? 0xffffffffu : 0u));
                    GA2T_CHECK(get32(kValue + 0x88u) == (released ? kNone : 0u));
                }
        }
    }

    int runW202Scene()
    {
        const int before = counters().failures;
        sceneCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW202Scene);
}
GA2_END_DISC_NS
