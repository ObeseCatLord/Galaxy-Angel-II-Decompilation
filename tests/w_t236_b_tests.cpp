// t236: the IOP heap, load-file and memory card calls and sceDopen. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t21.h"
#include "ga2/data_addr_wave_t236.h"
#include "w_t236_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w236b
    {
        using ::ga2::gptr;
        using namespace t236test;

        void seedRpc(World &world, uint32_t client, uint32_t slots)
        {
            seedPrinter(world.runtime);
            seedPackets(slots);
            seedClient(client);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
        }
        bool sent(uint32_t client, uint32_t function, uint32_t sendSize, uint32_t receive, uint32_t receiveSize)
        {
            const uint32_t packet = get32(client);
            return get32(packet + 0x20u) == function && get32(packet + 0x24u) == sendSize &&
                   get32(packet + 0x28u) == receive && get32(packet + 0x2cu) == receiveSize;
        }

        // ----------------------------------------------------------------------- C05929 C05933 .. C05937
        void heapCases()
        {
            struct Function
            {
                int which;
                uint32_t number, sendSize;
                int32_t failed; // what a failed call returns
            };
            const Function functions[] = {{0, 4u, 0xcu, 0}, {1, 5u, 0u, -1}, {2, 6u, 0u, -1},
                                          {3, 7u, 0u, -1},  {4, 8u, 4u, -1}, {5, 9u, 4u, -1}};
            struct State
            {
                uint32_t ready, slots;
            };
            const State states[] = {{0u, 4u}, {1u, 4u}, {0xffffffffu, 4u}, {0x80000000u, 4u}, {0u, 0u}};
            for (const Function &f : functions)
                for (const State &s : states)
                {
                    World world;
                    const uint32_t client = kData_Obj_IopHeapClient_t187, send = kData_Obj_IopHeapSend_t187,
                                   receive = kData_Obj_IopHeapReceive_t187;
                    seedRpc(world, client, s.slots);
                    put32(kData_Word_IopHeapReady_t187, s.ready);
                    std::memset(mem(send), 0x5a, 0x10u);
                    put32(receive, 0x80001234u);
                    const bool bound = static_cast<int32_t>(s.ready) >= 0;
                    int32_t result = 1234;
                    clearStack();
                    const int turns = served(
                        world, client,
                        [&](R5900Context &c, PS2Runtime &rt) {
                            marks(c);
                            uint64_t v = 0u;
                            switch (f.which)
                            {
                            case 0:
                                v = ::t169test::enter<&sceSifAllocSysMemory>(kAddr_sceSifAllocSysMemory, c, rt,
                                                                             {0x11u, 0x2222u, 0x333333u});
                                break;
                            case 1:
                                v = ::t169test::enter<&sceSifQueryMemSize>(kAddr_sceSifQueryMemSize, c, rt, {});
                                break;
                            case 2:
                                v = ::t169test::enter<&sceSifQueryMaxFreeMemSize>(kAddr_sceSifQueryMaxFreeMemSize, c, rt,
                                                                                  {});
                                break;
                            case 3:
                                v = ::t169test::enter<&sceSifQueryTotalFreeMemSize>(kAddr_sceSifQueryTotalFreeMemSize, c,
                                                                                    rt, {});
                                break;
                            case 4:
                                v = ::t169test::enter<&sceSifQueryBlockTopAddress>(kAddr_sceSifQueryBlockTopAddress, c,
                                                                                   rt, {0x00abcde0u});
                                break;
                            default:
                                v = ::t169test::enter<&sceSifQueryBlockSize>(kAddr_sceSifQueryBlockSize, c, rt,
                                                                             {0x00abcde0u});
                                break;
                            }
                            result = static_cast<int32_t>(v);
                        },
                        [&](int) {
                            GA2T_CHECK(sent(client, f.number, f.sendSize, receive, 4u));
                            if (f.which == 0)
                                GA2T_CHECK(get32(send) == 0x2222u && get32(send + 4u) == 0x11u &&
                                           get32(send + 8u) == 0x333333u && get32(send + 0xcu) == 0x5a5a5a5au);
                            if (f.which >= 4)
                                GA2T_CHECK(get32(send) == 0x00abcde0u && get32(send + 4u) == 0x5a5a5a5au);
                            put32(receive, 0x9000000au);
                            freePackets();
                        });
                    GA2T_CHECK(turns == (bound && s.slots != 0u ? 1 : 0));
                    const int32_t want = !bound ? 0 : s.slots == 0u ? f.failed : static_cast<int32_t>(0x9000000au);
                    GA2T_CHECK(result == want);
                    if (!bound || f.sendSize == 0u)
                        GA2T_CHECK(get32(send) == 0x5a5a5a5au);
                    GA2T_CHECK(saved(0x30u, 0x10u, 16u) && saved(0x30u, 0x20u, 31u));
                }
        }

        // ----------------------------------------------------------------------- C05943 C05944 C05945
        void seedCheck(bool differ)
        {
            put32(kData_Word_834068, differ ? 1u : 0u);
            put32(kData_Word_2d2518, differ ? 2u : 0u);
            put32(kData_Word_2d25dc, 0x00612000u);
            put32(0x00612000u, differ ? 3u : 0u);
        }
        void loadFileCases()
        {
            constexpr uint32_t kName = 0x00640000u;
            struct Case
            {
                uint32_t bound, differ, slots, length;
            };
            const Case cases[] = {{0u, 0u, 4u, 5u},    {0u, 0u, 4u, 0xfbu},  {0u, 0u, 4u, 0x120u},
                                  {0u, 1u, 4u, 5u},    {0u, 0u, 0u, 5u},     {0xffffffffu, 0u, 0u, 5u}};
            for (int which = 0; which < 3; ++which)
                for (const Case &k : cases)
                {
                    if (which != 1 && k.length != 5u)
                        continue;
                    World world;
                    const uint32_t client = kData_Sif_ClientLf_t190, block = kData_Buf_LfReceive_t190;
                    seedRpc(world, client, k.slots);
                    if (k.bound != 0u)
                        put32(client + 0x24u, 0u);
                    put32(kData_Word_LfBound_t190, k.bound);
                    seedCheck(k.differ != 0u);
                    std::memset(mem(block), 0xaa, 0x200u);
                    std::memset(mem(kName), 0, 0x200u);
                    for (uint32_t i = 0; i < k.length; ++i)
                        *mem(kName + i) = static_cast<uint8_t>('a' + i % 23u);
                    const bool sends = k.bound == 0u && k.differ == 0u && k.slots != 0u;
                    int32_t result = 1234;
                    clearStack();
                    const int turns = served(
                        world, client,
                        [&](R5900Context &c, PS2Runtime &rt) {
                            marks(c);
                            const uint64_t v =
                                which == 0 ? ::t169test::enter<&sceSifUnloadModule>(kAddr_sceSifUnloadModule, c, rt,
                                                                                    {0x80000005u})
                                : which == 1 ? ::t169test::enter<&sceSifSearchModuleByName>(
                                                   kAddr_sceSifSearchModuleByName, c, rt, {kName})
                                             : ::t169test::enter<&sceSifSearchModuleByAddress>(
                                                   kAddr_sceSifSearchModuleByAddress, c, rt, {0x00abcde0u});
                            result = static_cast<int32_t>(v);
                        },
                        [&](int) {
                            if (which == 1)
                            {
                                GA2T_CHECK(sent(client, 9u, 0x200u, block, 4u));
                                // strncpy of 0xfc characters at +8 (padded with zeros), then a terminator at +0x103
                                for (uint32_t i = 0; i < 0xfbu; ++i)
                                    GA2T_CHECK(*mem(block + 8u + i) == (i < k.length ? 'a' + i % 23u : 0u));
                                GA2T_CHECK(*mem(block + 0x103u) == 0u && *mem(block + 0x104u) == 0xaau);
                                GA2T_CHECK(get32(block) == 0xaaaaaaaau && get32(block + 4u) == 0xaaaaaaaau);
                            }
                            else
                            {
                                GA2T_CHECK(sent(client, which == 0 ? 8u : 0xau, 4u, block, 4u));
                                GA2T_CHECK(get32(block) == (which == 0 ? 0x80000005u : 0x00abcde0u));
                                GA2T_CHECK(get32(block + 4u) == 0xaaaaaaaau);
                            }
                            put32(block, 0x80000042u);
                            freePackets();
                        });
                    GA2T_CHECK(turns == (sends ? 1 : 0));
                    const int32_t want = k.bound != 0u ? -65536
                                         : k.differ != 0u ? -65540
                                         : k.slots == 0u ? -65537
                                                         : static_cast<int32_t>(0x80000042u);
                    GA2T_CHECK(result == want);
                    const uint32_t size = which == 1 ? 0x30u : 0x40u;
                    GA2T_CHECK(saved(size, 0x10u, 16u) && saved(size, size - 0x10u, 31u));
                    if (which != 1)
                        GA2T_CHECK(saved(size, 0x20u, 17u));
                }
        }

        // ----------------------------------------------------------------------- C05344 C05354 C05360 C05363
        void memoryCardCases()
        {
            const uint32_t plainEnd = perDisc(0x258eb0u, 0x272ab0u, 0x25a960u, 0x27f830u, 0x273b20u);
            struct Case
            {
                uint32_t bound, free, slots;
            };
            const Case cases[] = {{0u, 1u, 4u}, {1u, 0u, 4u}, {1u, 1u, 0u}, {1u, 1u, 4u}};
            for (int which = 0; which < 4; ++which)
                for (const Case &k : cases)
                {
                    World world;
                    const uint32_t client = kData_Obj_McClient_t189, send = kData_Buf_McSend_t189,
                                   receive = kData_Buf_McResult_t189;
                    seedRpc(world, client, k.slots);
                    put32(client + 0x24u, k.bound);
                    const int sema = world.semaphore(static_cast<int>(k.free));
                    put32(kData_Word_McSema_t189, static_cast<uint32_t>(sema));
                    put32(kData_Word_McCommand_t189, 0x5a5au);
                    std::memset(mem(send), 0x5a, 0x40u);
                    put32(receive, 0x80000007u);
                    const char *const message = "newcard failed|";
                    putText(kData_Str_McNewCardFail_t236, message);
                    int32_t result = 1234;
                    clearStack();
                    const bool waits = which < 2;
                    // the check for a new card looks at neither the bound word nor the semaphore
                    const bool guarded = which != 1;
                    const bool reaches = !guarded || (k.bound != 0u && k.free != 0u);
                    const auto checkSent = [&] {
                        const uint32_t numbers[4]{0x15u, 0x35u, 0xau, 0x11u};
                        GA2T_CHECK(sent(client, numbers[which], 0x30u, receive, 4u));
                        GA2T_CHECK(get32(client + 0x1cu) == (which == 0 ? 0u : plainEnd));
                        GA2T_CHECK(get32(client + 0x20u) == 0u);
                        GA2T_CHECK(get32(send) == (which == 2 ? 0x80000009u : 0x5a5a5a5au));
                        GA2T_CHECK(get32(send + 4u) == (which == 0 || which == 3 ? 0x80000009u : 0x5a5a5a5au));
                        GA2T_CHECK(get32(send + 8u) == (which == 3 ? 6u : 0x5a5a5a5au));
                    };
                    const auto body = [&](R5900Context &c, PS2Runtime &rt) {
                        marks(c);
                        const uint64_t v =
                            which == 0 ? ::t169test::enter<&sceMcGetSlotMax>(kAddr_sceMcGetSlotMax, c, rt, {0x80000009u})
                            : which == 1 ? ::t169test::enter<&sceMcUdCheckNewCard>(kAddr_sceMcUdCheckNewCard, c, rt, {})
                            : which == 2 ? ::t169test::enter<&sceMcFlush>(kAddr_sceMcFlush, c, rt, {0x80000009u})
                                         : ::t169test::enter<&sceMcUnformat>(kAddr_sceMcUnformat, c, rt, {0x80000009u, 6u});
                        result = static_cast<int32_t>(v);
                    };
                    if (waits)
                    {
                        const int turns = served(world, client, body, [&](int) {
                            checkSent();
                            put32(receive, 0x80000011u);
                            freePackets();
                        });
                        GA2T_CHECK(turns == (reaches && k.slots != 0u ? 1 : 0));
                    }
                    else
                    {
                        onThread(world, body);
                        if (reaches && k.slots != 0u)
                            checkSent();
                    }
                    int32_t want;
                    if (guarded && k.bound == 0u)
                        want = -100;
                    else if (guarded && k.free == 0u)
                        want = -200;
                    else if (k.slots == 0u)
                        want = -91;
                    else
                        want = waits ? static_cast<int32_t>(0x80000011u) : 0;
                    GA2T_CHECK(result == want);
                    // the semaphore stays taken only while a no-wait request is under way
                    const bool taken = !waits && reaches && k.slots != 0u;
                    GA2T_CHECK(world.count(sema) == (taken ? 0 : static_cast<int>(k.free)));
                    GA2T_CHECK(get32(kData_Word_McCommand_t189) == (taken ? (which == 2 ? 0xau : 0x11u) : 0x5a5au));
                    GA2T_CHECK(printed() == (which == 1 && k.slots == 0u ? std::string(message) : std::string()));
                    const uint32_t size = which == 0 || which == 3 ? 0x60u : which == 1 ? 0x30u : 0x50u;
                    const uint32_t raAt = which == 1 ? 0x20u : size - 0x10u;
                    GA2T_CHECK(saved(size, 0x10u, 16u) && saved(size, raAt, 31u));
                    if (which != 1)
                        GA2T_CHECK(saved(size, 0x20u, 17u) && saved(size, 0x30u, 18u));
                    if (which == 0 || which == 3)
                        GA2T_CHECK(saved(size, 0x40u, 19u));
                }
        }

        // ------------------------------------------------------------------------------------------------- C05913
        void dopenCases()
        {
            constexpr uint32_t kName = 0x00640000u;
            struct Case
            {
                uint32_t initDone, freeEntry, accepted;
                int32_t answer, want;
            };
            const Case cases[] = {{1u, 0u, 1u, 0x44, 0},   {1u, 2u, 1u, 0x44, 2},  {1u, 31u, 1u, 0, 31},
                                  {1u, 2u, 1u, -7, -7},    {1u, 2u, 0u, 0x44, -11}, {1u, 32u, 1u, 0x44, -19},
                                  {0u, 32u, 1u, 0x44, -19}};
            for (const Case &k : cases)
            {
                World world;
                const uint32_t client = kData_Sif_ClientFs_t200, send = kData_Buf_FsSend_t200;
                seedRpc(world, client, k.initDone != 0u ? 8u : 0u);
                const int fsSema = world.semaphore(1), iobSema = world.semaphore(1);
                put32(kData_Word_FsSema_t107, static_cast<uint32_t>(fsSema));
                put32(kData_Word_2d25c8_t119, static_cast<uint32_t>(iobSema));
                put32(kData_Word_FsInitDone_t200, k.initDone);
                if (k.initDone == 0u)
                    put32(client + 0x24u, 0u);
                put32(kData_Word_FsCmdPair_t190, 0x5a5au);
                for (uint32_t i = 0; i < 32u; ++i)
                {
                    put32(kData_Table_833980_t119 + 16u * i, 0x1000u + i);
                    put32(kData_Table_833980_t119 + 16u * i + 4u, i == k.freeEntry ? 0u : 3u);
                }
                std::memset(mem(send), 0xee, 0x500u);
                put32(kData_Buf_FsReceive_t200, 0x12345678u);
                std::memcpy(mem(kName), "host:dir", 9u);
                int32_t result = 1234;
                int own = 0;
                clearStack();
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        marks(c);
                        result = static_cast<int32_t>(::t169test::enter<&sceDopen>(kAddr_sceDopen, c, rt, {kName}));
                    },
                    [&](int) {
                        GA2T_CHECK(sent(client, 9u, 8u + 0xdu, kData_Buf_FsReceive_t200, 4u));
                        GA2T_CHECK(std::memcmp(mem(send + 0xcu), "host:dir", 9u) == 0);
                        own = static_cast<int32_t>(get32(send));
                        put32(kData_Buf_FsReceive_t200, k.accepted);
                        put32(get32(send + 4u), static_cast<uint32_t>(k.answer));
                        world.runtime.eeScheduler().signalSemaphore(own, false);
                        freePackets();
                    });
                const bool full = k.freeEntry >= 32u;
                GA2T_CHECK(turns == (full ? 0 : 1));
                GA2T_CHECK(result == k.want);
                GA2T_CHECK(world.count(fsSema) == 1 && world.count(iobSema) == 1);
                // sceFsInit ran only while the service was not up (it clears its two command words before it binds)
                GA2T_CHECK(get32(kData_Word_FsCmdPair_t190) == (k.initDone != 0u ? 0x5a5au : 0u));
                for (uint32_t i = 0; i < 32u; ++i)
                {
                    const uint32_t entry = kData_Table_833980_t119 + 16u * i;
                    const bool mine = i == k.freeEntry;
                    const bool kept = mine && k.want >= 0;
                    GA2T_CHECK(get32(entry) == (kept ? static_cast<uint32_t>(k.answer) : 0x1000u + i));
                    GA2T_CHECK(get32(entry + 4u) == (!mine ? 3u : kept ? 0x10000000u : 0u));
                }
                GA2T_CHECK(saved(0x40u, 0x00u, 16u) && saved(0x40u, 0x10u, 17u) && saved(0x40u, 0x20u, 18u) &&
                           saved(0x40u, 0x30u, 31u));
            }
        }
    }

    int runW236B()
    {
        const int before = ::ga2test::counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        w236b::heapCases();
        w236b::loadFileCases();
        w236b::memoryCardCases();
        w236b::dopenCases();
        ::ga2::g_env = kept;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW236B);
}
GA2_END_DISC_NS
