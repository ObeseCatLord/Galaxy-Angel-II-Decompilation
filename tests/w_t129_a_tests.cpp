// t129: art-free tests of C00390 (entry callbacks), C04405 (counted allocation hook), C04865 (slot +0x38 call) and C06021
// (seconds / microseconds to bus clock ticks). Each case runs as a guest entry (call-in thunk, ctx->pc == entry) and as a C++
// call. Indirect calls go to stubs in the test function table (tests/w_t129_support.h); expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t129.h"
#include "ga2/data_addr_heap_lock.h"
#include "w_d1_support.h"
#include "w_t129_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    namespace t = ::t129test;
    using namespace ::t115test;

    namespace
    {
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
    }

    // ------------------------------------------------------------------------------------------------ C00390
    int runW129EntryCallbacks()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u, kArray = 0x00910000u, kRec = 0x00920000u;
        struct Case
        {
            unsigned count;    // entries in the array
            bool shrink;       // the first callback moves the end pointer back to the second entry
        };
        const Case cases[] = {{3u, false}, {3u, true}, {0u, false}, {1u, false}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                t::CtxGuard guard;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                t::Binding wide(env.scope.runtime, stubAddress(2), &t::wideStub);
                t::wideCalls().clear();
                t::wideShrinkAddress() = c.shrink ? kSelf + 8u : 0u;
                t::wideShrinkValue() = kArray + 4u;
                put32(kSelf + 0x14u, 0xdeadbeefu);
                put32(kSelf + 0x34u, 0xdeadbeefu);
                put32(kSelf + 4u, kArray);
                put32(kSelf + 8u, kArray + 4u * c.count);
                for (unsigned i = 0; i < 3u; ++i)
                {
                    const uint32_t rec = kRec + 0x40u * i;
                    put32(kArray + 4u * i, rec);
                    put32(rec + 4u, 0xfffffff0u + i);        // negative: sign-extended into a1
                    put32(rec + 8u, 0x7fffff00u + i);
                    put32(rec + 0x18u, i == 1u ? 0u : stubAddress(2)); // the middle record has no callback
                    put32(rec + 0x1cu, 0x80000000u + i);
                    put32(rec + 0x20u, 5u + i);
                }
                const uint64_t self = 0x1111222200000000ull | kSelf; // a0 passes on whole
                invoke<&Common_CallEntryCallbacks_C00390>(env, guest, kAddr_Common_CallEntryCallbacks_C00390, self, 0xfedcba98u);
                GA2T_CHECK(get32(kSelf + 0x14u) == 1u && get32(kSelf + 0x34u) == 0xfedcba98u);
                // the records visited: all with a callback among the first `count`, or just the first when it shrank the list
                std::vector<unsigned> visited;
                if (c.count != 0u)
                {
                    visited.push_back(0u);
                    if (!c.shrink)
                        for (unsigned i = 1u; i < c.count; ++i)
                            if (i != 1u)
                                visited.push_back(i);
                }
                const auto &calls = t::wideCalls();
                GA2T_CHECK(calls.size() == visited.size());
                for (size_t n = 0; n < calls.size() && n < visited.size(); ++n)
                {
                    const unsigned i = visited[n];
                    GA2T_CHECK(calls[n].a0 == self && calls[n].a2 == 2u);
                    GA2T_CHECK(calls[n].a1 == sx(0xfffffff0u + i) && calls[n].a3 == sx(0x7fffff00u + i));
                    GA2T_CHECK(calls[n].t0 == sx(0x80000000u + i) && calls[n].t1 == 5u + i);
                    GA2T_CHECK(calls[n].sp == kStack - 0x20u - kCalloutGap);
                }
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) &&
                           get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW129EntryCallbacks);

    // ------------------------------------------------------------------------------------------------ C04405
    int runW129CountedAllocate()
    {
        const int before = counters().failures;
        constexpr uint64_t kResult = 0x8877665544332211ull;
        constexpr uint32_t kTop = 0x00800400u;
        // the listing's lui / lw pairs: the counter, and the hook word 8 below it
        constexpr uint32_t kCounters[5] = {0x2d0000u - 0x1bf0u, 0x2f0000u - 0x55f0u, 0x2d0000u - 0xf0u, 0x300000u - 0x74f0u,
                                           0x2f0000u - 0x4530u};
        GA2T_CHECK(kData_Word_Counter_2ce410_t129 == kCounters[GA2_DISC]);
        GA2T_CHECK(kData_Ptr_Hook_2ce408_t129 == kCounters[GA2_DISC] - 8u);
        for (bool guest : {true, false})
            for (const uint32_t counter : {0u, 7u, 0xffffffffu})
                for (const bool hooked : {true, false})
                {
                    t::CtxGuard guard;
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    put32(kData_Word_Counter_2ce410_t129, counter);
                    put32(kData_Ptr_Hook_2ce408_t129, hooked ? stubAddress(0) : 0u);
                    stubs().results[0] = {kResult};
                    const uint64_t a0 = 0xabcd000000000008ull, a1 = 0x1357000000000020ull;
                    uint64_t got;
                    if (hooked)
                    {
                        got = invoke<&Common_CountedAllocate_C04405>(env, guest, kAddr_Common_CountedAllocate_C04405, a0, a1);
                        const auto &seen = stubs().seen;
                        GA2T_CHECK(seen.size() == 1u && got == kResult);
                        if (seen.size() == 1u)
                            GA2T_CHECK(seen[0].a0 == a0 && seen[0].a1 == a1 && seen[0].sp == kStack - 0x10u - kCalloutGap);
                        // the ra the original stores before touching anything is at sp + 0 of the frame (the tail call of the
                        // other path lets Libc_Memalign's own frame reuse that slot)
                        GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                    }
                    else
                    {
                        // the original tail-calls Libc_Memalign(a0, a1): a plain allocation from a newlib heap with room
                        strtodenv::seedDivisionTables();
                        d1::seedNewlibHeap(kTop, 0x4000u);
                        const int sema = env.scope.runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
                        GA2T_CHECK(sema > 0);
                        ::ga2::store<uint32_t>(kData_HeapLockOwner, 0xffffffffu);
                        ::ga2::store<uint32_t>(kData_HeapLockDepth, 0u);
                        ::ga2::store<uint32_t>(kData_HeapLockSema, static_cast<uint32_t>(sema));
                        const uint64_t m0 = 8ull | (a0 & ~0xffull), m1 = 0x20ull | (a1 & ~0xffull);
                        got = invoke<&Common_CountedAllocate_C04405>(env, guest, kAddr_Common_CountedAllocate_C04405, m0, m1);
                        GA2T_CHECK(stubs().seen.empty());
                        GA2T_CHECK(got == kTop + 8u); // an alignment up to 0x10 takes the top chunk's payload
                    }
                    GA2T_CHECK(get32(kData_Word_Counter_2ce410_t129) == counter + 1u);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW129CountedAllocate);

    // ------------------------------------------------------------------------------------------------ C04865
    int runW129CallSlot38()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u, kFirst = 0x00910000u, kSecond = 0x00920000u;
        constexpr uint64_t kResult = 0x0102030405060708ull;
        struct Case
        {
            uint32_t first, second, slot;
            bool called;
        };
        const Case cases[] = {
            {0u, kSecond, stubAddress(0), false},       // no +0xC object
            {kFirst, 0u, stubAddress(0), false},        // no +0x1C object
            {kFirst, kSecond, 0u, false},               // no function
            {kFirst, kSecond, stubAddress(0), true},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
                for (const uint64_t self : std::initializer_list<uint64_t>{kSelf, 0x5555000000000000ull | kSelf})
                {
                    t::CtxGuard guard;
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    put32(kSelf + 0xcu, c.first);
                    put32(kSelf + 0x1cu, c.second);
                    put32(kFirst + 0x38u, c.slot);
                    put32(kSecond + 8u, 0x80001234u);
                    stubs().results[0] = {kResult};
                    const uint64_t arg = 0xfeed0000cafe0001ull;
                    const uint64_t got = invoke<&Axl_CallSlot38OfWord0C_C04865>(env, guest, kAddr_Axl_CallSlot38OfWord0C_C04865, self, arg);
                    const auto &seen = stubs().seen;
                    if (!c.called)
                    {
                        GA2T_CHECK(seen.empty() && got == 0u);
                    }
                    else
                    {
                        GA2T_CHECK(seen.size() == 1u && got == kResult);
                        if (seen.size() == 1u)
                        {
                            GA2T_CHECK(seen[0].a0 == kSelf + 8u && seen[0].a1 == sx(0x80001234u) && seen[0].a2 == arg);
                            GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap);
                        }
                    }
                    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW129CallSlot38);

    // ------------------------------------------------------------------------------------------------ C06021
    int runW129BusClockTicks()
    {
        const int before = counters().failures;
        struct Case
        {
            uint64_t seconds, micro;
        };
        const Case cases[] = {{0u, 0u},          {1u, 0u},          {0u, 1u},          {2u, 999999u},     {10u, 1000000u},
                              {0xffffffffu, 0xffffffffu}, {0x12345678u, 0x9abcdef0u},
                              {0xabcd000000000003ull, 0x1357000000000007ull}}; // only the low words count
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                t::CtxGuard guard;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                strtodenv::seedDivisionTables(); // the guest body of Libgcc_udivdi3 reads the normalisation tables
                const uint64_t s = static_cast<uint32_t>(c.seconds), us = static_cast<uint32_t>(c.micro);
                const uint64_t expected = s * 147456000ull + us * 147456000ull / 1000000ull; // 0x8ca0000 = 147456000
                const uint64_t got = invoke<&Sce_SecUsecToBusClockTicks_C06021>(env, guest, kAddr_Sce_SecUsecToBusClockTicks_C06021,
                                                                                 c.seconds, c.micro);
                GA2T_CHECK(got == expected);
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW129BusClockTicks);
}
GA2_END_DISC_NS
