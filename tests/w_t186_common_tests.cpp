// t186 tests: the matrix refresh, the task constructor, the assembler teardown, the timer set-up and the point entry.
#include "w_t180_support.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t186.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t180test;

    namespace
    {
        constexpr uint32_t kSelf186 = 0x00da0000u, kTables186 = 0x00e00000u;

        std::vector<uint8_t> bytes(uint32_t from, uint32_t size) { return std::vector<uint8_t>(mem(from), mem(from) + size); }

        void constructCases()
        {
            constexpr uint32_t kSize = 0x48u;
            for (bool guest : {false, true})
                for (bool existing : {false, true})
                {
                    World w;
                    initHeap();
                    std::memset(mem(kSelf186), 0x5a, 0x100u);
                    std::memset(mem(kTables186), 0, 0x1500u);
                    if (!existing)
                        seedHeap(kData_Heap_Default, 0x00a00000u, 0x40000u);
                    put32(kData_Ptr_RaHandleTables_t186, existing ? kTables186 : 0u);
                    put32(kData_Serial16, 0u);
                    const uint64_t result = invoke<&Common_ConstructTreeTask_C00087>(
                        w.env, guest, kAddr_Common_ConstructTreeTask_C00087, gptr<void>(kSelf186));
                    const uint32_t tables = get32(kData_Ptr_RaHandleTables_t186);
                    GA2T_CHECK(existing ? tables == kTables186 : tables != 0u);
                    GA2T_CHECK(static_cast<uint32_t>(result) == get32(kSelf186 + 0x30u));
                    GA2T_CHECK(get32(kSelf186 + 8u) == kData_Vtbl_TaskBase_t186 &&
                               get32(kSelf186 + 0x24u) == kData_Vtbl_TaskListItem_t186 &&
                               get32(kSelf186 + 0x2cu) == kData_Vtbl_TaskDelayItem_t186);
                    GA2T_CHECK(get32(kSelf186 + 0x38u) == 0x5a5a5a5au && get32(kSelf186 + 0x48u) == 0x5a5a5a5au);
                    GA2T_CHECK(w.env.preserved());
                    if (existing)
                    { // the same table and object, the link alone on top of the cleared words: the same images
                        const std::vector<uint8_t> object = bytes(kSelf186, kSize), table = bytes(kTables186, 0x1500u);
                        std::memset(mem(kSelf186), 0, kSize);
                        put32(kSelf186 + 8u, kData_Vtbl_TaskBase_t186);
                        put32(kSelf186 + 0x24u, kData_Vtbl_TaskListItem_t186);
                        put32(kSelf186 + 0x2cu, kData_Vtbl_TaskDelayItem_t186);
                        put32(kSelf186 + 0x38u, 0x5a5a5a5au);
                        std::memset(mem(kTables186), 0, 0x1500u);
                        put32(kData_Serial16, 0u); // the serial the link stamps into the object
                        initHeap();                // and the heap the empty table grows from
                        const uint32_t link =
                            Common_LinkObjectIntoGroup_C00079(gptr<void>(kTables186), gptr<void>(kSelf186), 0u, 0u);
                        put32(kSelf186 + 0x30u, link);
                        GA2T_CHECK(link == static_cast<uint32_t>(result));
                        GA2T_CHECK(bytes(kSelf186, kSize) == object && bytes(kTables186, 0x1500u) == table);
                    }
                }
        }

        void lightCases()
        {
            constexpr uint32_t kState = 0x400u, kModel = 0x00db0000u;
            for (bool guest : {false, true})
            {
                World w;
                const auto seed = [] {
                    std::memset(mem(kSelf186), 0, 0x100u);
                    for (uint32_t i = 0; i < 28u; ++i)
                        putFloat(kSelf186 + 4u * i, 0.3f + 0.17f * static_cast<float>(i % 11u));
                    putFloat(kSelf186 + 0x60u, 0.3f);
                    putFloat(kSelf186 + 0x64u, 0.7f);
                    putFloat(kSelf186 + 0x68u, 1.9f);
                    std::memset(mem(kData_Obj_MatrixState_t180), 0, kState);
                    std::memset(mem(kModel), 0x33, 0x40u);
                };
                seed();
                invoke<&Common_SendLightMatrices_C00440>(w.env, guest, kAddr_Common_SendLightMatrices_C00440,
                                                         gptr<void>(kSelf186));
                const std::vector<uint8_t> first = bytes(kData_Obj_MatrixState_t180 + 0x150u, 0x40u),
                                           second = bytes(kData_Obj_MatrixState_t180 + 0x190u, 0x40u);
                GA2T_CHECK(w.env.preserved());

                seed();
                const gptr<float> m(kModel);
                const auto f = [](uint32_t a) { return floatOf(get32(a)); };
                sceVu0NormalLightMatrix(m, gptr<float>(kSelf186), gptr<float>(kSelf186 + 0x10u), gptr<float>(kSelf186 + 0x20u));
                const float s[3] = {f(kSelf186 + 0x60u), f(kSelf186 + 0x64u), f(kSelf186 + 0x68u)};
                for (uint32_t row = 0; row < 3u; ++row)
                    for (uint32_t column = 0; column < 3u; ++column)
                        putFloat(kModel + 0x10u * row + 4u * column, f(kModel + 0x10u * row + 4u * column) * s[column]);
                putFloat(kModel + 0x30u, 1.0f - s[0]);
                putFloat(kModel + 0x34u, 1.0f - s[1]);
                putFloat(kModel + 0x38u, 1.0f - s[2]);
                GA2T_CHECK(bytes(kModel, 0x40u) == first); // matrix 2 is what was sent
                sceVu0LightColorMatrix(m, gptr<float>(kSelf186 + 0x30u), gptr<float>(kSelf186 + 0x40u),
                                       gptr<float>(kSelf186 + 0x50u), gptr<float>(kSelf186 + 0x70u));
                GA2T_CHECK(bytes(kModel, 0x40u) == second && first != second);
            }
        }

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        void teardownCases()
        {
            for (bool guest : {false, true})
                for (uint32_t flag : {0u, 1u, 2u, 3u})
                    for (bool hash : {false, true})
                {
                    World w;
                    initHeap();
                    const uint32_t owned = block(), self = kSelf186;
                    std::memset(mem(self), 0x5a, 0x100u);
                    put32(self, flag);
                    put32(self + 4u, owned);
                    put32(self + 0x68u, 0u);
                    if (hash)
                    { // one bucket with one entry {key, value}; the walk's callback is a label of the program
                        const uint32_t table = block(), buckets = block(), entry = block();
                        std::memset(mem(table), 0, 0x40u);
                        std::memset(mem(entry), 0, 0x40u);
                        put32(table + 4u, 1u);
                        put32(table + 0xcu, buckets);
                        put32(buckets, entry);
                        put32(entry + 4u, 0x111u);
                        put32(entry + 8u, 0x222u);
                        put32(self + 0x68u, table);
#if GA2_DISC_IS(MUGEN_1)
                        constexpr uint32_t kCallback = 0x0023a7c0u;
#elif GA2_DISC_IS(EIGOU_1)
                        constexpr uint32_t kCallback = 0x002474c0u;
#else
                        constexpr uint32_t kCallback = 0x0023b830u;
#endif
                        w.env.scope.runtime.registerFunction(kCallback, &stubHandler<0>);
                    }
                    put32(self + 0x74u, 0u);
                    put32(self + 0x78u, 0u);
                    put32(self + 0x20u, 0u);
                    // the node list of C04520: empty
                    put32(self + 0x34u, self + 0x34u);
                    const uint32_t count = get32(kData_Word_AsnFreeCount_t157);
                    invoke<&Asn_TeardownVm_C04501>(w.env, guest, kAddr_Asn_TeardownVm_C04501, gptr<void>(self));
                    const uint32_t frees = get32(kData_Word_AsnFreeCount_t157) - count;
                    if (hash)
                        GA2T_CHECK(frees > (flag & 1u) && stubs().seen.size() == 1u && stubs().seen[0].a0 == 0x111u &&
                                   stubs().seen[0].a1 == 0x222u && stubs().seen[0].a2 == 0u);
                    else
                        GA2T_CHECK(frees == (flag & 1u) && stubs().seen.empty());
                    GA2T_CHECK(get32(self + 0x20u) == 0xffffffffu);
                    for (uint32_t o : {0x00u, 0x04u, 0x08u, 0x1cu, 0x28u, 0x68u, 0x6cu, 0x70u, 0x74u, 0x78u, 0x84u, 0x88u})
                        GA2T_CHECK(get32(self + o) == 0u);
                    GA2T_CHECK(get32(self + 0x0cu) == 0x5a5a5a5au && get32(self + 0x80u) == 0x5a5a5a5au &&
                               get32(self + 0x8cu) == 0x5a5a5a5au && w.env.preserved());
                }
        }
#endif

        void timerCases()
        {
            for (const uint64_t kind : {uint64_t{2}, uint64_t{3}, uint64_t{0x100000000ull}, ~uint64_t{0}})
            { // any other kind, seen as the whole register: nothing is written, nothing started
                World w;
                std::memset(mem(kSelf186), 0x5a, 0x40u);
                for (bool guest : {false, true})
                    GA2T_CHECK(invoke<&Common_SetUpTimer_C04563>(w.env, guest, kAddr_Common_SetUpTimer_C04563,
                                                                 gptr<void>(kSelf186), kind, 0x55u, int64_t{1}) == 0u);
                for (uint32_t o = 0; o < 0x40u; o += 4u)
                    GA2T_CHECK(get32(kSelf186 + o) == 0x5a5a5a5au);
            }
        }

        void pointCases()
        {
            // C04762 appends the vertex; the same state must result as from a direct call with w = 1
            constexpr uint32_t kChunk = 0x00dc0000u;
            for (bool guest : {false, true})
            {
                World w;
                const auto seed = [] {
                    std::memset(mem(kChunk), 0, 0x8000u);
                    const uint32_t state = kData_Obj_Chunks_C04762;
                    std::memset(mem(state), 0, 0x100u);
                    put32(state + 4u, kChunk);
                    put32(state + 8u, 100u);
                    put32(kChunk + 8u, kChunk + 0x1000u);
                };
                seed();
                const uint64_t direct = sx(static_cast<uint32_t>(Axl_AddChunkVertex_C04762(1.5f, -2.0f, 3.25f, 1.0f)));
                const std::vector<uint8_t> want = bytes(kChunk, 0x8000u), wantState = bytes(kData_Obj_Chunks_C04762, 0x100u);
                seed();
                const uint64_t got = invoke<&Axl_AddChunkPoint_C04765>(w.env, guest, kAddr_Axl_AddChunkPoint_C04765, 1.5f,
                                                                       -2.0f, 3.25f);
                GA2T_CHECK(got == direct && bytes(kChunk, 0x8000u) == want &&
                           bytes(kData_Obj_Chunks_C04762, 0x100u) == wantState);
                GA2T_CHECK(want != std::vector<uint8_t>(0x8000u, 0u) && w.env.preserved());
            }
        }
    }

    int runW186Common()
    {
        const int before = counters().failures;
        constructCases();
        lightCases();
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        teardownCases();
#endif
        timerCases();
        pointCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW186Common);
}
GA2_END_DISC_NS
