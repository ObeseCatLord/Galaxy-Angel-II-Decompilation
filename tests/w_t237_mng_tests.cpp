// t237: the SCREAM sound service manager's methods, the handle list destructors and the store image thread.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t180.h"
#include "w_t237_support.h"

#include <functional>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t237test;

    namespace
    {
        constexpr uint32_t kList = kNodes + 0x800u, kEndWord = kList, kEnd = kList + 0x20u, kFree = kList + 0x40u,
                           kListNode = kList + 0x60u, kReady = kEntry + 0x400u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kVsync = 0x002cf77cu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kVsync = 0x002ebd7cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kVsync = 0x002d127cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kVsync = 0x002f9e7cu;
#else
        constexpr uint32_t kVsync = 0x002ece3cu;
#endif

        // The list of sound entries with the entries 0..count-1 at kReady + 0x40 * i, in order.
        void seedSoundList237(uint32_t count)
        {
            const uint32_t list = kData_Obj_SoundList_t237;
            std::memset(mem(kList), 0, 0x200u);
            put32(kEndWord, kEnd);
            put32(list, count != 0u ? kListNode : kEnd);
            put32(list + 4u, kEndWord);
            put32(list + 0xcu, kFree);
            put32(list + 0x18u, count);
            for (uint32_t i = 0; i < count; ++i)
            {
                const uint32_t node = kListNode + 0x10u * i;
                put32(node, i + 1u < count ? node + 0x10u : kEnd);
                put32(node + 4u, i == 0u ? list : node - 0x10u);
                put32(node + 8u, kReady + 0x40u * i);
            }
        }

        // ------------------------------------------------------------------------------ C00888, C00891
        constexpr uint32_t kMemberA = kObject + 0x100u, kMemberB = kObject + 0x140u;
        void seedHandleList237(World &world, uint32_t object)
        {
            seedScream(world);
            seedHeap(kDefaultHeap, kBlock, 0x800u);
            world.runtime.registerFunction(kStubA, &stub237);
            calls().clear();
            std::memset(mem(kData_Pool_Scream_t180), 0, 0x20u);
            put32(kData_Word_ScreamPoolBlock_t180, 0u);
            put32(object + 4u, 0u);
            put32(object + 0x20u, kMemberA + 4u);
            put32(kMemberA + 4u, kMemberB + 4u);
            put32(kMemberB + 4u, object + 0x20u);
            put32(kMemberA, kVtable);
            put32(kMemberB, kVtable);
            putHalf(kVtable + 0x18u, 0xfff8u);
            put32(kVtable + 0x1cu, kStubA);
        }
        void checkMembers237()
        {
            GA2T_CHECK(calls().size() == 2u);
            if (calls().size() == 2u)
            {
                GA2T_CHECK(calls()[0][0] == sx(kMemberA - 8u) && calls()[0][1] == 3u);
                GA2T_CHECK(calls()[1][0] == sx(kMemberB - 8u) && calls()[1][1] == 3u);
            }
        }

        void handleListCases237()
        {
            for (const uint64_t flags : {0ull, 0x100000000ull})
            { // the object stays; the member at +4 and the scream pool's block are released
                World world;
                seedHandleList237(world, kSelf);
                uint64_t r = 77u;
                uint32_t held = 0u, next = 0u;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    held = C00059(0x40u).addr;
                    put32(kSelf + 4u, held);
                    r = Common_DestroyHandleList_C00888(gptr<void>(kSelf), flags);
                    next = C00059(0x40u).addr;
                });
                GA2T_CHECK(r == 0u && held != 0u && next == held);
                checkMembers237();
            }
            uint64_t results[2]{};
            uint32_t next[2]{};
            for (uint32_t side = 0; side < 2u; ++side)
            { // bit 0: released as C00060 releases it
                World world;
                seedHandleList237(world, kSelf);
                uint32_t object = 0u;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    object = C00059(0x40u).addr;
                    put32(object + 4u, 0u);
                    put32(object + 0x20u, object + 0x20u);
                    if (side == 0u)
                        results[side] = Common_DestroyHandleList_C00888(gptr<void>(object), 1u);
                    else
                        results[side] = C00060(gptr<void>(object));
                    next[side] = C00059(0x40u).addr;
                });
                GA2T_CHECK(next[side] == object && calls().empty());
            }
            GA2T_CHECK(results[0] == results[1]);
            { // no object
                World world;
                seedHandleList237(world, kSelf);
                put32(kData_Ptr_HandleList_t237, 0u);
                put32(kData_Word_ScreamPoolBlock_t180, 0u);
                go(world, [&](R5900Context &, PS2Runtime &) { Common_DeleteHandleList_C00891(); });
                GA2T_CHECK(calls().empty() && get32(kData_Ptr_HandleList_t237) == 0u);
            }
            {
                World world;
                seedHandleList237(world, kSelf);
                uint32_t object = 0u, again = 0u;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    object = C00059(0x40u).addr;
                    put32(object + 4u, 0u);
                    put32(object + 0x20u, kMemberA + 4u);
                    put32(kMemberB + 4u, object + 0x20u);
                    put32(kData_Ptr_HandleList_t237, object);
                    Common_DeleteHandleList_C00891();
                    again = C00059(0x40u).addr;
                });
                GA2T_CHECK(object != 0u && again == object && get32(kData_Ptr_HandleList_t237) == 0u);
                checkMembers237();
            }
        }

        // ------------------------------------------------------------------------------------------- C00820
        void destroyManagerCases237()
        {
            for (const uint64_t flags : {0ull, 0x100000000ull, 1ull})
            {
                World world;
                seedScream(world);
                seedHeap(kDefaultHeap, kBlock, 0x800u);
                put32(kData_Word_VoiceManager_t237, kMgr);
                uint64_t r = 77u;
                uint32_t object = kSelf, next = 0u;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    if ((flags & 1u) != 0u)
                        object = C00059(0x80u).addr;
                    std::memset(mem(object), 0, 0x80u);
                    seedEntry(kReady, 0u, 0x100u, 2u);
                    seedEntry(kReady + 0x40u, 0u, 0x117u, 2u);
                    put32(object + 8u, kReady);
                    put32(object + 8u + 4u * 23u, kReady + 0x40u);
                    r = CScreamSoundServiceMngImp_vfn_1(gptr<void>(object), flags);
                    next = C00059(0x80u).addr;
                });
                const auto sent = scream();
                GA2T_CHECK(sent.size() == 3u);
                if (sent.size() == 3u)
                {
                    GA2T_CHECK(commandIs(sent[0], 0x14u, {}));
                    GA2T_CHECK(commandIs(sent[1], 0x11u, {0x117u})); // from the last slot down
                    GA2T_CHECK(commandIs(sent[2], 0x11u, {0x100u}));
                }
                if ((flags & 1u) != 0u)
                    GA2T_CHECK(next == object);
                else
                {
                    GA2T_CHECK(r == kData_Vtbl_ScreamMng_t237 && get32(object) == kData_Vtbl_ScreamMng_t237);
                    GA2T_CHECK(get32(object + 8u) == 0u && get32(object + 8u + 4u * 23u) == 0u);
                }
            }
        }

        // ------------------------------------------------------------------------------------------- C00809
        void resetManagerCases237()
        {
            for (const uint32_t listed : {0u, 1u})
            {
                World world;
                seedScream(world);
                put32(kData_Word_VoiceManager_t237, kMgr);
                seedSoundList237(listed);
                seedEntryPool(2u);
                std::memset(mem(kSelf), 0, 0x80u);
                put32(kSelf + 4u, 7u);
                seedEntry(kReady, 0u, 0u, 0u); // the listed entry: idle, retired by one pass
                seedEntry(kReady + 0x100u, 0u, 0x200u, 2u);
                seedEntry(kReady + 0x140u, 0u, 0x300u, 5u); // not ready
                put32(kSelf + 8u + 4u * 2u, kReady + 0x100u);
                put32(kSelf + 8u + 4u * 5u, kReady + 0x140u);
                go(world, [&](R5900Context &, PS2Runtime &) { CScreamSoundServiceMngImp_vfn_3(gptr<void>(kSelf)); });
                const auto sent = scream();
                GA2T_CHECK(sent.size() == 2u);
                if (sent.size() == 2u)
                {
                    GA2T_CHECK(commandIs(sent[0], 0x11u, {0x200u}));
                    GA2T_CHECK(commandIs(sent[1], 0x42u, {1u}));
                }
                GA2T_CHECK(get32(kData_Obj_SoundList_t237 + 0x18u) == 0u);
                GA2T_CHECK(get32(kReady + 0x144u) == 0x300u && get32(kSelf + 4u) == 0u);
                for (uint32_t i = 0; i < 24u; ++i)
                    GA2T_CHECK(get32(kSelf + 8u + 4u * i) == (i < 2u ? kEntry + 0x40u * i : 0u));
                GA2T_CHECK(get32(kEntry + 0x10u) == 0xffffffffu && get32(kEntry + 0x14u) == 0x400u);
                GA2T_CHECK(get32(kEntry + 0x50u) == 0xffffffffu && get32(kSelf + 0x68u) == 0u);
            }
        }

        // ------------------------------------------------------------------------------ C00811, C00812
        void resumeAllCases237()
        {
            for (const uint32_t count : {0u, 3u})
            {
                World world;
                seedScream(world);
                seedSoundList237(count);
                seedEntry(kReady, 0x102u, 0x31u, 2u);
                seedEntry(kReady + 0x40u, 0x104u, 0x32u, 2u);
                seedEntry(kReady + 0x80u, 0x101u, 0x33u, 2u);
                int32_t r = 77;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    r = CScreamSoundServiceMngImp_vfn_6(gptr<void>(kSelf));
                });
                const auto sent = scream();
                GA2T_CHECK(r == (count != 0u ? 2 : 0));
                GA2T_CHECK(sent.size() == (count != 0u ? 1u : 0u));
                if (count != 0u)
                {
                    GA2T_CHECK(!sent.empty() && commandIs(sent[0], 0x10u, {0x31u}));
                    GA2T_CHECK(get32(kReady) == 0x100u && get32(kReady + 0x40u) == 0x100u);
                    GA2T_CHECK(get32(kReady + 0x80u) == 0x101u);
                }
            }
        }

        void waitCases237()
        {
            struct Case
            {
                uint32_t count, flags;
                int64_t limit;
                int32_t want;
                uint32_t rounds;
            };
            const Case cases[] = {{0u, 0u, 0, 1, 0u},         // nothing listed
                                  {1u, 0x100u, 5, 1, 0u},     // nothing with bit 0
                                  {1u, 0x109u, 0, 0, 0u},     // no round allowed
                                  {1u, 0x109u, -0x100000000ll, 0, 0u},
                                  {1u, 0x109u, 2, 0, 2u},     // a busy entry only counts
                                  {1u, 0x101u, 4, 1, 1u}};    // one pass ends and retires it
            for (const Case &k : cases)
            {
                World world;
                seedScream(world);
                seedSoundList237(k.count);
                seedEntry(kReady, k.flags, 0x61u, 3u);
                const int sema = world.semaphore(0);
                put32(kVsync, static_cast<uint32_t>(sema));
                int32_t r = 77;
                uint32_t waits = 0u;
                bool done = false;
                world.run(
                    [&](R5900Context &c, PS2Runtime &) {
                        c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                        set(c, 29u, kSp);
                        ::ga2::g_env.ctx = &c;
                        r = CScreamSoundServiceMngImp_vfn_7(gptr<void>(kSelf), k.limit);
                        done = true;
                    },
                    [&](R5900Context &, PS2Runtime &rt) {
                        while (!done && waits < 8u && world.waiters(sema) == 1u)
                        {
                            ++waits;
                            rt.eeScheduler().signalSemaphore(sema, false);
                            rt.eeScheduler().transferIfRequested(false);
                        }
                    },
                    2);
                GA2T_CHECK(done && r == k.want && waits == k.rounds);
                if (k.rounds == 2u)
                    GA2T_CHECK(get32(kReady + 0xcu) == 2u);
            }
        }

        // ------------------------------------------------------------------------------------------- C00941
        void storeThreadCases237()
        {
            constexpr uint32_t kRequest = kObject, kImage = 0x00a40000u, kArgument = 0x80001234u;
            World world;
            seedPrinter(world.runtime);
            world.runtime.registerFunction(kStubA, &stub237);
            calls().clear();
            std::memset(mem(kRequest), 0, 0x100u);
            std::memset(mem(kImage), 0, 0x100u);
            put32(kData_Word_StoreState_t237, 0u);
            put32(kData_Word_StoreStatus_t237, 5u);
            put32(kData_Word_StoreRequest_t237, 0u);
            put32(kData_Obj_PktState_t161 + 0x48u, 1u);
            int tid = 0;
            uint32_t phase = 0u, turns = 0u;
            bool returned = false;
            world.run(
                [&](R5900Context &c, PS2Runtime &) {
                    set(c, 29u, kSp);
                    ::ga2::g_env.ctx = &c;
                    tid = GetThreadId();
                    (void)::t169test::enter<&Common_StoreImageThread_C00941>(kAddr_Common_StoreImageThread_C00941, c,
                                                                              world.runtime, {});
                    returned = true;
                },
                [&](R5900Context &c, PS2Runtime &rt) {
                    while (phase < 4u && turns < 16u)
                    {
                        ++turns;
                        if (phase == 0u)
                        { // another state: nothing happens
                            phase = 1u;
                        }
                        else if (phase == 1u)
                        {
                            GA2T_CHECK(get32(kData_Word_StoreStatus_t237) == 5u && calls().empty());
                            put32(kRequest + 0x70u, kImage);
                            put32(kRequest + 0x74u, kStubA);
                            put32(kRequest + 0x78u, kArgument);
                            put32(kData_Word_StoreRequest_t237, kRequest);
                            put32(kData_Word_StoreState_t237, 1u);
                            phase = 2u;
                        }
                        else if (phase == 2u)
                        { // wake until the request is done (the copy itself sleeps on the way)
                            if (get32(kData_Word_StoreState_t237) == 0u)
                            {
                                put32(kData_Word_StoreState_t237, 2u);
                                phase = 3u;
                            }
                        }
                        else
                        {
                            phase = 4u;
                            rt.eeScheduler().requestStop(); // the thread has ended itself
                            break;
                        }
                        ::ga2::g_env.ctx = &c;
                        (void)WakeupThread(static_cast<uint64_t>(tid));
                    }
                },
                2);
            GA2T_CHECK(phase >= 3u && !returned);
            GA2T_CHECK(calls().size() == 1u);
            if (!calls().empty())
                GA2T_CHECK(calls()[0][0] == sx(kImage) && calls()[0][1] == sx(kArgument));
            GA2T_CHECK(get32(kData_Word_StoreStatus_t237) == 0u && get32(kData_Word_StoreRequest_t237) == 0u);
            GA2T_CHECK(get32(kData_Obj_PktState_t161 + 0x48u) == 0u); // the packet was restarted
        }
    }

    int runW237ManagerTests()
    {
        const int before = counters().failures;
        handleListCases237();
        destroyManagerCases237();
        resetManagerCases237();
        resumeAllCases237();
        waitCases237();
        storeThreadCases237();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW237ManagerTests);
}
GA2_END_DISC_NS
