// Synthetic file lookup, request lists and Scream bank entries.
#include "ga2gen.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t237.h"
#include "w_t181_support.h"
#include "runtime/ga2_abi.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace t181test;
        using ::ga2::gptr;
        constexpr uint32_t name = 0x00940000u, entry = 0x00941000u, header = 0x00942000u,
                           send = 0x00944000u, records = 0x00946000u;
        constexpr uint32_t msEnabled[] = {0x2b64d8u, 0x2d29d8u, 0x2b7fd8u, 0x2e0a58u, 0x2d3a58u};
        constexpr uint32_t callbacks[] = {0x12d708u, 0x12df80u, 0x12ddc8u, 0x12e0e0u, 0x12df80u};

        void reset285(Env &env)
        {
            clearArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            stubs().reset();
            env.prepare();
        }
        void lookup285(Env &env, bool guest)
        {
            reset285(env);
            std::memcpy(mem(name), "./AbC", 6u);
            std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
            put32(kData_FcacheEnabled_4e90e8, 0u);
            put32(kData_PathTableBase, 0u);
            put32(msEnabled[GA2_DISC], 0u);
            put32(kData_NamedTables + 4u, header);
            put32(kData_NamedTables + 8u, entry);
            put32(kData_NamedTables + 0x24u, 1u);
            put32(header + 4u, 1u);
            std::memcpy(mem(entry + 0x100u), "abc", 4u);
            put32(entry, entry + 0x100u);
            put32(entry + 8u, 123u);
            GA2T_CHECK(invoke<&C00153>(env, guest, kAddr_C00153, gptr<const char>(name)) == 123u);
            put32(kData_NamedTables + 4u, 0u);
            put32(kData_FcacheEnabled_4e90e8, 1u);
            put32(kData_FcacheHead_4e90ec, entry);
            std::memcpy(mem(entry), "abc", 4u);
            put32(entry + 0x80u, 456u);
            GA2T_CHECK(invoke<&C00153>(env, guest, kAddr_C00153, gptr<const char>(name)) == 456u);
            put32(kData_FcacheEnabled_4e90e8, 0u);
            GA2T_CHECK(invoke<&C00153>(env, guest, kAddr_C00153, gptr<const char>(name)) == UINT64_MAX);
            // The path record starts with archive metadata. Its third word is the size.
            put32(kData_PathTableBase, entry);
            put32(kData_PathTableCount, 1u);
            put32(entry, 0u);
            put32(entry + 4u, entry + 0x100u);
            put32(entry + 8u, 0x812345u);
            put32(entry + 12u, 0x1234u);
            put32(entry + 20u, 0x5678u);
            for (uint32_t bytes : {789u, 0u}) {
                put32(entry + 16u, bytes);
                GA2T_CHECK(invoke<&C00153>(env, guest, kAddr_C00153, gptr<const char>(name)) == bytes);
            }
            put32(kData_PathTableBase, 0u);
            put32(kData_PathTableCount, 0u);
            std::memcpy(mem(name), "abc/", 5u);
            GA2T_CHECK(invoke<&C00153>(env, guest, kAddr_C00153, gptr<const char>(name)) == UINT64_MAX);
        }

        void requests285(Env &env, bool guest, bool all, bool callback)
        {
            reset285(env);
            seedNodePool();
            seedDefaultHeap();
            const uint32_t heap = kData_Heap_t181, head = heap + 0x78u;
            const uint32_t a = heapTake(0xb0u), b = all ? heapTake(0xb0u) : 0u;
            GA2T_CHECK(a != 0u && (!all || b != 0u));
            if (!a || (all && !b)) return;
            std::memset(mem(a), 0, 0xb0u);
            if (b) std::memset(mem(b), 0, 0xb0u);
            const uint32_t an = a + 0x88u, bn = b + 0x88u;
            put32(head, an);
            put32(head + 4u, all ? bn : an);
            put32(heap + 0x80u, all ? 2u : 1u);
            put32(an, all ? bn : head);
            put32(an + 4u, head);
            if (all) { put32(bn, head); put32(bn + 4u, an); }
            put32(a + 0x9cu, 0x87654321u);
            put32(a + 0xa0u, callback ? stubAddress(0) : 0u);
            put32(a + 0xa4u, 0x80000001u);
            put32(a + 0xa8u, 0x12345678u);
            if (all) (void)invoke<&C00729>(env, guest, kAddr_C00729, gptr<void>(heap));
            else (void)invoke<&C00730>(env, guest, kAddr_C00730, gptr<void>(heap), gptr<void>(a));
            GA2T_CHECK(get32(head) == head && get32(head + 4u) == head && get32(heap + 0x80u) == 0u);
            GA2T_CHECK(stubs().seen.size() == (callback ? 1u : 0u));
            if (callback && !stubs().seen.empty())
            {
                const auto &s = stubs().seen[0];
                GA2T_CHECK(s.a0 == 0xffffffff87654321ull && s.a1 == a && s.a2 == 2u);
                GA2T_CHECK(s.a3 == 0xffffffff80000001ull);
            }
        }

        void queue285()
        {
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, send);
            put32(kData_Ptr_ScreamRecords_t200, records);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamPending_t200, 0u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_RpcPending_t159, 0u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
            std::memset(mem(send), 0, 0x1000u);
            std::memset(mem(records), 0, 0x20u);
            put32(kData_GlobalObjectPtr, 0u);
            put32(kData_Flag1CC, 0xffffffffu);
            put32(kData_Flag1D0, 0xffffffffu);
            put32(kData_Ptr_FileStream_t237, 0u);
        }
        void bank285(Env &env, bool guest)
        {
            reset285(env);
            queue285();
            const uint32_t vec = header;
            put32(vec + 4u, entry);
            put32(vec + 8u, entry + 0x11cu);
            put32(entry, 2u);
            GA2T_CHECK(invoke<&C00788>(env, guest, kAddr_C00788, gptr<void>(vec), int32_t{0}, uint64_t{1}) == 0u);
            seedNodePool();
            seedDefaultHeap();
            const uint32_t buffer = heapTake(0x40u);
            GA2T_CHECK(buffer != 0u);
            put32(entry + 0x14u, buffer);
            put32(entry, 3u);
            put32(entry + 4u, 0x89abcdefu);
            put32(entry + 0xcu, 99u);
            GA2T_CHECK(invoke<&C00788>(env, guest, kAddr_C00788, gptr<void>(vec), int32_t{0}, uint64_t{0x100000000ull}) == 1u);
            GA2T_CHECK(get32(entry) == 4u && get32(entry + 4u) == 0u && get32(entry + 0xcu) == 0u);
            GA2T_CHECK(get32(entry + 0x14u) == 0u);
            GA2T_CHECK(get32(records) == callbacks[GA2_DISC] && get64(records + 8u) == (0x1000000000000000ull | entry));
            GA2T_CHECK(get32(send) == 1u && get16(send + 0x800u) == 4u && get32(send + 0x804u) == 0x89abcdefu);
            put32(entry, 3u);
            (void)invoke<&C00798>(env, guest, kAddr_C00798, gptr<void>(entry));
            GA2T_CHECK(get32(entry) == 3u);
        }

        // The load-completion callback changes the bank state during the polling turn.
        void finishBank285(unsigned, R5900Context *) { put32(entry, 3u); }
        void waitBank285(Env &env, bool guest)
        {
            reset285(env);
            queue285();
            put32(entry, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 1u);
            put32(kData_Word_ScreamLoadResult_t190, 0u);
            put32(kData_Ptr_ScreamLoadCallback_t190, stubAddress(0));
            stubs().effect = &finishBank285;
            (void)invoke<&C00798>(env, guest, kAddr_C00798, gptr<void>(entry));
            GA2T_CHECK(get32(entry) == 3u && get32(kData_Word_ScreamLoadPending_t190) == 0u);
            GA2T_CHECK(stubs().seen.size() == 1u);
            stubs().effect = nullptr;

            // The synchronous submit path can also receive a completion during its first poll.
            queue285();
            put32(header + 4u, entry);
            put32(header + 8u, entry + 0x11cu);
            put32(entry, 3u);
            put32(kData_Word_ScreamLoadPending_t190, 1u);
            put32(kData_Word_ScreamLoadResult_t190, 0u);
            put32(kData_Ptr_ScreamLoadCallback_t190, stubAddress(0));
            stubs().effect = &finishBank285;
            GA2T_CHECK(invoke<&C00788>(env, guest, kAddr_C00788, gptr<void>(header), int32_t{0}, uint64_t{0}) == 1u);
            GA2T_CHECK(get32(entry) == 3u && get32(kData_Word_ScreamLoadPending_t190) == 0u);
            stubs().effect = nullptr;
        }
    }
    namespace
    {
        bool continue285(PS2Runtime &, R5900Context *) { return true; }
    }
    int runW285Common()
    {
        const int before = ::ga2test::counters().failures;
        const auto previous = ::ga2::abi::g_checkpointService;
        struct Restore
        {
            decltype(::ga2::abi::g_checkpointService) old;
            ~Restore() { ::ga2::abi::g_checkpointService = old; }
        } restore{previous};
        ::ga2::abi::g_checkpointService = &continue285;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return ::ga2test::counters().failures - before;
        for (bool guest : {false, true})
        {
            lookup285(env, guest);
            for (bool all : {false, true})
                for (bool callback : {false, true}) requests285(env, guest, all, callback);
            bank285(env, guest);
            waitBank285(env, guest);
            GA2T_CHECK(env.preserved());
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW285Common);
}
GA2_END_DISC_NS
