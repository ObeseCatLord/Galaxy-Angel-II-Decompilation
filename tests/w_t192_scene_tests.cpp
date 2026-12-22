// t192 tests: the light set selection, the node list, background model, handle and screen releases, the rambling object
// constructor, _kill_r.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t192.h"
#include "w_t181_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace
    {
        using namespace t181test;

        constexpr uint32_t kSelf192 = 0x00900000u, kBigHeap192 = 0x00c00000u, kTables192 = 0x00920000u,
                           kFirst192 = 0x00930000u, kGen192 = 0x00931000u, kObject192 = 0x00940000u, kVt192 = 0x00942000u,
                           kRaHeapBytes192 = 0x00040000u;

        void lightSetCases()
        {
            const uint32_t matrices = kData_Obj_MatrixState_t180 + 0x150u;
            for (bool guest : {false, true})
                for (const int64_t current : {int64_t{0}, int64_t{1}, int64_t{-1}})
                    for (const int64_t index : {int64_t{0}, int64_t{1}, int64_t{2}, int64_t{-1}, int64_t{0x100000001}})
                    {
                        if (index == -1 && current != -1)
                            continue;
                        Env env;
                        const auto seed = [&] {
                            std::memset(mem(kSelf192), 0, 0x400u);
                            for (uint32_t i = 0; i < 0x200u / 4u; ++i)
                                put32(kSelf192 + 4u * i, floatBitsOf(0.25f + 0.125f * static_cast<float>(i % 13u)));
                            put32(kSelf192 + 0x90u, static_cast<uint32_t>(current));
                            std::memset(mem(matrices), 0x11, 0x80u);
                        };
                        seed();
                        env.prepare();
                        env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                        invoke<&Common_SelectLightSet_C00457>(env, guest, kAddr_Common_SelectLightSet_C00457,
                                                              gptr<void>(kSelf192), index);
                        GA2T_CHECK(env.preserved());
                        const std::vector<uint8_t> got(mem(matrices), mem(matrices) + 0x80u);
                        const uint32_t stored = get32(kSelf192 + 0x90u);
                        const bool sent = index != current;
                        GA2T_CHECK(stored == static_cast<uint32_t>(sent ? index : current));
                        seed();
                        if (sent)
                        {
                            env.prepare();
                            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                            Common_SendLightMatrices_C00440(
                                gptr<void>(kSelf192 + static_cast<uint32_t>(index) * 0x90u));
                        }
                        GA2T_CHECK(got == std::vector<uint8_t>(mem(matrices), mem(matrices) + 0x80u));
                    }
        }

        // a list of one unflagged CG node in a heap block of its own
        uint32_t makeList192(uint32_t node)
        {
            const uint32_t list = heapTake(0x20u);
            put32(list, node);
            put32(list + 4u, node);
            put32(node, list);
            put32(node + 4u, list);
            put32(node + 0x10u, 0u);
            return list;
        }

#if !GA2_DISC_IS(ZETTAI)
        void deleteListCases()
        {
            for (bool guest : {false, true})
                for (bool present : {false, true})
                {
                    Fixture f;
                    GA2T_CHECK(f.env.ok);
                    const uint32_t used = heapUsed();
                    const uint32_t node = cgNode(1u);
                    const uint32_t list = present ? makeList192(node) : 0u;
                    put32(kData_Ptr_SceneNodeList_t192, list);
                    put32(kData_Ptr_SceneNodeList_t192 + 4u, 0x5555u);
                    f.env.prepare();
                    invoke<&Game_DeleteSceneNodeList_C01445>(f.env, guest, kAddr_Game_DeleteSceneNodeList_C01445);
                    GA2T_CHECK(get32(kData_Ptr_SceneNodeList_t192) == 0u && get32(kData_Ptr_SceneNodeList_t192 + 4u) == 0x5555u);
                    GA2T_CHECK(freedCg() == (present ? std::vector<uint32_t>{node} : std::vector<uint32_t>{}));
                    GA2T_CHECK(heapUsed() == used && f.env.preserved());
                }
        }
#endif

        void bgModelCases()
        {
            for (bool guest : {false, true})
                for (const uint64_t index : {0ull, 1ull, 2ull, 0x100000000ull, ~0ull})
                    for (bool present : {false, true})
                    {
                        Fixture f;
                        GA2T_CHECK(f.env.ok);
                        const uint32_t used = heapUsed();
                        const uint32_t first = heapTake(0x70u);
                        const uint32_t second = heapTake(0x70u);
                        const uint32_t both = heapUsed();
                        std::memset(mem(first), 0, 0x70u);
                        std::memset(mem(second), 0, 0x70u);
                        std::memset(mem(kSelf192), 0, 0x100u);
                        put32(kSelf192 + 0x94u, present ? first : 0u);
                        put32(kSelf192 + 0x98u, present ? second : 0u);
                        put32(kSelf192 + 0x9cu, 0x777u);
                        f.env.prepare();
                        invoke<&Game_DeleteBgModelAt_C03399>(f.env, guest, kAddr_Game_DeleteBgModelAt_C03399,
                                                             gptr<void>(kSelf192), index);
                        const bool deleted = present && index < 2u;
                        GA2T_CHECK(get32(kSelf192 + 0x94u) == (deleted && index == 0u ? 0u : present ? first : 0u));
                        GA2T_CHECK(get32(kSelf192 + 0x98u) == (deleted && index == 1u ? 0u : present ? second : 0u));
                        GA2T_CHECK(get32(kSelf192 + 0x9cu) == 0x777u);
                        GA2T_CHECK((heapUsed() == both) == !deleted && heapUsed() >= used);
                        GA2T_CHECK(f.env.preserved());
                    }
        }

        void constructorCases()
        {
            for (bool guest : {false, true})
                for (const uint32_t group : {0u, 3u})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    seedHeap(kData_Heap_C00077, kBigHeap192, kRaHeapBytes192);
                    seedHeap(kData_Heap_t181, kBigHeap192, kRaHeapBytes192);
                    put32(kData_Ptr_HandleTables_t105, 0u);
                    std::memset(mem(kObject192), 0xc3, 0x100u);
                    env.prepare();
                    invoke<&Game_ConstructRamblingObj_C03857>(env, guest, kAddr_Game_ConstructRamblingObj_C03857,
                                                              gptr<void>(kObject192), group);
                    const uint32_t tables = get32(kData_Ptr_HandleTables_t105);
                    GA2T_CHECK(tables >= kBigHeap192 && tables < kBigHeap192 + kRaHeapBytes192);
                    GA2T_CHECK(get32(tables + 0x30u + 12u * group) == kObject192 + 0x1cu);
                    GA2T_CHECK(get32(kObject192 + 0x34u) == group && get32(kObject192 + 0x30u) != 0xc3c3c3c3u);
                    GA2T_CHECK(get32(kObject192 + 8u) == kData_Vtbl_Rambling_t192);
                    GA2T_CHECK(get32(kObject192 + 0x24u) == kData_Vtbl_RamblingSecond_t192);
                    GA2T_CHECK(get32(kObject192 + 0x2cu) == kData_Vtbl_RamblingThird_t192);
                    GA2T_CHECK(get32(kObject192 + 0x50u) == 0u && get32(kObject192 + 0x54u) == 0u &&
                               get32(kObject192 + 0x58u) == 0u && get32(kObject192 + 0x5cu) == 0x3f800000u);
                    GA2T_CHECK(get32(kObject192 + 0x60u) == 0u && get32(kObject192 + 0x64u) == 0xc3c3c3c3u &&
                               get32(kObject192 + 0x4cu) == 0xc3c3c3c3u);
                    GA2T_CHECK(env.preserved());
                }
        }

        // handle 0x35.2 names kObject192; the queued node's vtable entries are the stubs 0 (notify) and 1 (destroy)
        void seedHandles192()
        {
            std::memset(mem(kTables192), 0, 0x1500u);
            put32(kTables192 + 4u, kFirst192);
            put32(kTables192 + 8u, kFirst192 + 16u);
            put32(kTables192 + 0x14u, kGen192);
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kFirst192 + 4u * i, i == 2u ? kObject192 : 0u);
                put32(kGen192 + 4u * i, i == 2u ? 0x35u : 0x30u + i);
            }
            std::memset(mem(kObject192), 0, 0x100u);
            std::memset(mem(kVt192), 0, 0x100u);
            put32(kObject192 + 8u, kVt192);
            put16(kVt192 + 0x18u, 0x20u);
            put32(kVt192 + 0x1cu, stubAddress(0));
            put32(kObject192 + 0x2cu, kVt192 + 0x40u);
            put16(kVt192 + 0x48u, 0u);
            put32(kVt192 + 0x4cu, stubAddress(1));
        }

        void releaseHandleCases()
        {
            constexpr uint32_t kHandle = (0x35u << 16) | 2u, kNone = 0x12345678u;
            for (bool guest : {false, true})
                for (uint32_t mask = 0; mask < 4u; ++mask) // which of the two words holds a handle
                    for (bool listed : {false, true})
                        for (bool haveTables : {false, true})
                        {
                            if (!haveTables && mask != 0u && !listed)
                                continue;
                            Fixture f;
                            GA2T_CHECK(f.env.ok);
                            seedHeap(kData_Heap_C00077, kBigHeap192, kRaHeapBytes192);
                            seedHandles192();
                            put32(kData_Ptr_RaHandleTables_t186, haveTables ? kTables192 : 0u);
                            put32(kData_Word_HandleSentinel_t192, kNone);
                            put32(kData_Word_FontRefs_t173, 5u);
                            std::memset(mem(kSelf192), 0, 0x100u);
                            const uint32_t used = heapUsed();
                            const uint32_t node = cgNode(2u);
                            put32(kSelf192 + 8u, listed ? makeList192(node) : 0u);
                            // without tables the handle resolves to nothing in the new one
                            put32(kSelf192 + 0xcu, (mask & 1u) != 0u ? kHandle : kNone);
                            put32(kSelf192 + 0x10u, (mask & 2u) != 0u ? kHandle : kNone);
                            put32(kSelf192 + 0x14u, 0x4444u);
                            f.env.prepare();
                            const uint64_t got = invoke<&Game_ReleaseHandleObjects_C01286>(
                                f.env, guest, kAddr_Game_ReleaseHandleObjects_C01286, gptr<void>(kSelf192));
                            GA2T_CHECK(got == 4u && get32(kData_Word_FontRefs_t173) == 4u);
                            GA2T_CHECK(get32(kSelf192 + 8u) == 0u && get32(kSelf192 + 0xcu) == kNone &&
                                       get32(kSelf192 + 0x10u) == kNone && get32(kSelf192 + 0x14u) == 0x4444u);
                            GA2T_CHECK(freedCg() == (listed ? std::vector<uint32_t>{node} : std::vector<uint32_t>{}));
                            // without tables the lookup makes them, and they stay allocated
                            GA2T_CHECK(haveTables ? heapUsed() == used : heapUsed() > used);
                            const uint32_t tables = get32(kData_Ptr_RaHandleTables_t186);
                            if (haveTables)
                                GA2T_CHECK(tables == kTables192);
                            else
                                GA2T_CHECK(tables >= kBigHeap192 && tables < kBigHeap192 + kRaHeapBytes192);
                            // queued once (the second time the object is already marked): notify, then the drain destroys it
                            const auto &seen = stubs().seen;
                            if (haveTables && mask != 0u)
                            {
                                GA2T_CHECK(seen.size() == 2u && seen[0].stub == 0u && seen[1].stub == 1u);
                                GA2T_CHECK(seen.size() == 2u && seen[1].a1 == 3u);
                                GA2T_CHECK(get32(kTables192 + 0x1430u) == 0u && get32(kTables192 + 0x1438u) == 0u);
                            }
                            else
                                GA2T_CHECK(seen.empty());
                            GA2T_CHECK(f.env.preserved());
                        }
        }

        void releaseScreenCases()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kTextures = 0x5cu, kNode = 0x1e4u, kWords = 3u, kTable = 0x124u, kMark = 0x1ecu,
                               kCallback = 0x1fcu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTextures = 0x60u, kNode = 0x248u, kWords = 4u, kTable = 0x158u, kMark = 0x250u,
                               kCallback = 0x260u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kTextures = 0x60u, kNode = 0x1e8u, kWords = 4u, kTable = 0x128u, kMark = 0x1f0u,
                               kCallback = 0x200u;
#else
            constexpr uint32_t kTextures = 0x60u, kNode = 0x1e8u, kWords = 4u, kTable = 0x128u, kMark = 0x1f0u,
                               kCallback = 0x200u;
#endif
            constexpr uint32_t kTexture = 0x00950000u;
            for (bool guest : {false, true})
                for (uint32_t mask = 0; mask < 4u; ++mask)
                {
                    Fixture f;
                    GA2T_CHECK(f.env.ok);
                    put32(kData_Word_FontRefs_t173, 2u);
                    std::memset(mem(kSelf192), 0, 0x400u);
                    const uint32_t node = cgNode(3u), tabled = cgNode(4u);
                    put32(kSelf192 + kNode, node);
                    put32(kSelf192 + 0x48u, 0x1234u);
                    put32(kSelf192 + 0x4cu, 0x4c4cu);
                    for (uint32_t i = 0; i < kWords; ++i)
                        put32(kSelf192 + 0x50u + 4u * i, 0x1000u + i);
                    for (uint32_t i = 0; i < 2u; ++i)
                    {
                        const uint32_t texture = kTexture + 0x80u * i;
                        std::memset(mem(texture), 0, 0x80u);
                        put32(texture + 0x18u, 3u + i);
                        put32(kSelf192 + kTextures + 4u * i, (mask & (1u << i)) != 0u ? texture : 0u);
                    }
                    put32(kSelf192 + kTextures + 8u, 0x9999u);
                    put32(kSelf192 + kTable, tabled);
                    put32(kSelf192 + kCallback, stubAddress(2));
                    put32(kSelf192 + kCallback + 4u, 0x80000001u);
                    f.env.prepare();
                    invoke<&Game_ReleaseSceneNodes_C01526>(f.env, guest, kAddr_Game_ReleaseSceneNodes_C01526,
                                                           gptr<void>(kSelf192));
                    GA2T_CHECK(get32(kData_Word_FontRefs_t173) == 1u);
                    const auto &seen = stubs().seen;
                    GA2T_CHECK(seen.size() == 1u && seen[0].stub == 2u);
                    GA2T_CHECK(seen.size() == 1u && seen[0].a0 == sx(kSelf192) && seen[0].a1 == 5u &&
                               seen[0].a2 == 0xffffffff80000001ull);
                    GA2T_CHECK(get32(kSelf192 + kNode) == 0u);
                    for (uint32_t i = 0; i < kWords; ++i)
                        GA2T_CHECK(get32(kSelf192 + 0x50u + 4u * i) == 0u);
                    GA2T_CHECK(get32(kSelf192 + 0x48u) == 0x1234u && get32(kSelf192 + 0x4cu) == 0x4c4cu &&
                               get32(kSelf192 + kTextures + 8u) == 0x9999u);
                    for (uint32_t i = 0; i < 2u; ++i)
                    {
                        const bool held = (mask & (1u << i)) != 0u;
                        GA2T_CHECK(get32(kSelf192 + kTextures + 4u * i) == 0u);
                        GA2T_CHECK(get32(kTexture + 0x80u * i + 0x18u) == 3u + i - (held ? 1u : 0u));
                    }
                    GA2T_CHECK(get32(kSelf192 + kMark) == 0xffffffffu && get32(kSelf192 + kTable) == 0u);
                    GA2T_CHECK((freedCg() == std::vector<uint32_t>{node, tabled}));
                    GA2T_CHECK(f.env.preserved());
                }
        }

        // kill of a process other than 1 returns 0 (process 1 does not return, so the failing branch cannot be reached
        // through the real kill): errno is cleared and the reentrancy word is left alone.
        void killCases()
        {
            for (bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                put32(kData_Word_KillErrno_t192, 0x77u);
                put32(kObject192, 0x5a5a5a5au);
                env.prepare();
                const uint64_t got = invoke<&Libc_kill_r_C05659>(env, guest, kAddr_Libc_kill_r_C05659, gptr<int32_t>(kObject192),
                                                                 int64_t{7}, uint64_t{9});
                GA2T_CHECK(got == 0u && get32(kData_Word_KillErrno_t192) == 0u && get32(kObject192) == 0x5a5a5a5au);
                GA2T_CHECK(env.preserved());
            }
        }
    }

    int runW192Scene()
    {
        const int before = ::ga2test::counters().failures;
        lightSetCases();
#if !GA2_DISC_IS(ZETTAI)
        deleteListCases();
#endif
        bgModelCases();
        constructorCases();
        releaseHandleCases();
        releaseScreenCases();
        killCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW192Scene);
}
GA2_END_DISC_NS
