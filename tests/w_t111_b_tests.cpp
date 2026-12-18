// t111 art-free tests, group b (compiled once per disc): C00361 (key dispatch to sixteen objects) and C00426 (list removal
// and virtual release). Indirect calls are served by the stubs of w_t111_stub.h; each case runs as a guest entry through the
// call-in thunk and as a C++ call.
#include "ga2gen.h"

#include "w_t111_stub.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kTable = 0x00910000u, kObj0 = 0x00a40000u, kVt0 = 0x00b00000u;
        uint32_t objectAddr(unsigned k) { return kObj0 + 0x100u * k; }
        uint32_t vtableAddr(unsigned k) { return kVt0 + 0x100u * k; }
        // adjustment of object k: alternates +0x20 / -8 / 0
        int16_t adjustOf(unsigned k) { return k % 3u == 0u ? 0x20 : (k % 3u == 1u ? -8 : 0); }
        void makeSlotObject(unsigned k, uint32_t fn)
        {
            put32(objectAddr(k), vtableAddr(k)); // the vtable pointer is the word at +0
            put16(vtableAddr(k) + 0x10u, static_cast<uint16_t>(adjustOf(k)));
            put32(vtableAddr(k) + 0x14u, fn);
            put32(kSelf + 4u * k, objectAddr(k));
        }
        void clearSlot5Hook(unsigned, size_t index)
        {
            if (index == 1u)
                put32(kSelf + 4u * 5u, 0u);
        }
    }

    // ------------------------------------------------------------------------------------------------ C00361
    int runW111DispatchKey()
    {
        const int before = counters().failures;
        Env57 env;
        struct Entry
        {
            uint32_t word;
            uint32_t flag4c;        // the word +0x4c: nonzero keeps the key as it is
            uint64_t expectKey;     // a1 of every call (the sign-extended word, masked when +0x4c is zero)
        };
        const Entry entries[] = {{0x00123456u, 1u, 0x0000000000123456ull},
                                 {0x00123456u, 0u, 0x0000000000003456ull},
                                 {0x80123456u, 1u, 0xffffffff80123456ull},
                                 {0x80123456u, 0u, 0xffffffff80003456ull},
                                 {0xff7fffffu, 0u, 0xffffffffff00ffffull & 0xffffffffff7fffffull},
                                 {0x00ff0000u, 0u, 0ull}};
        for (const bool guest : {true, false})
        {
            for (const Entry &en : entries)
            {
                // scenario 0: sixteen objects; 1: a few empty slots; 2: the callee returns nonzero only above bit 31;
                // 3: all callees return zero; 4: a call empties a later slot; 5: the entry is empty; 6: +0x40 nonzero (returns 0)
                for (unsigned scenario = 0; scenario < 7u; ++scenario)
                {
                    env.reseed();
                    auto &ctx = env.ctx;
                    StubScope stubs(env.scope.runtime);
                    junkRegisters(ctx, kStack57);
                    put32(kSelf + 0x48u, kTable);
                    put32(kTable + 4u * 3u, scenario == 5u ? 0u : en.word); // index 3
                    put32(kSelf + 0x4cu, en.flag4c);
                    put32(kSelf + 0x40u, scenario == 6u ? 0x80000001u : 0u);
                    unsigned objects = 0;
                    for (unsigned k = 0; k < 16u; ++k)
                    {
                        if (scenario == 1u && (k % 4u == 1u || k == 15u))
                            continue;
                        makeSlotObject(k, kStubAddr[k % 2u]);
                        ++objects;
                    }
                    if (scenario == 2u)
                        script(1).push_back(0x100000000ull);
                    if (scenario == 4u)
                        hook() = &clearSlot5Hook;
                    int32_t result;
                    const uint64_t a1 = 0xabcdef0000000003ull; // index 3; the upper half is ignored (SLL)
                    if (guest)
                    {
                        set(ctx, 4u, kSelf);
                        set(ctx, 5u, a1);
                        ctx.pc = kAddr_Common_DispatchKeyToObjects_C00361;
                        ::ga2::abi::callin<&Common_DispatchKeyToObjects_C00361, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                        GA2T_CHECK(ctx.pc == kReturn);
                        result = static_cast<int32_t>(get(ctx, 2u));
                        GA2T_CHECK(get(ctx, 2u) == sx(static_cast<uint32_t>(result)));
                    }
                    else
                    {
                        ctx.pc = 0x00400100u;
                        result = Common_DispatchKeyToObjects_C00361(gptr<void>(kSelf), static_cast<int32_t>(a1));
                    }
                    GA2T_CHECK(callerState(ctx, kStack57));
                    const auto &r = recs();
                    if (scenario == 5u)
                    {
                        GA2T_CHECK(result == 0 && r.empty());
                        continue;
                    }
                    if (scenario == 6u)
                    {
                        GA2T_CHECK(result == 0 && r.empty()); // the nonzero word +0x40 returns 0 (s3), not the word
                        continue;
                    }
                    // the frame: s0 .. s5 at +0 .. +0x28, ra at +0x30 of a 0x40-byte frame
                    for (unsigned i = 0; i < 6u; ++i)
                        GA2T_CHECK(get64(kStack57 - 0x40u + 8u * i) == kJunk + 16u + i);
                    GA2T_CHECK(get64(kStack57 - 0x40u + 0x30u) == kReturn);
                    const unsigned expectCalls = scenario == 4u ? objects - 1u : objects;
                    GA2T_CHECK(r.size() == expectCalls);
                    unsigned seen = 0;
                    for (unsigned k = 0; k < 16u && seen < r.size(); ++k)
                    {
                        if (scenario == 1u && (k % 4u == 1u || k == 15u))
                            continue;
                        if (scenario == 4u && k == 5u)
                            continue;
                        GA2T_CHECK(r[seen].id == k % 2u);
                        GA2T_CHECK(r[seen].a0 == sx(objectAddr(k) + static_cast<uint32_t>(static_cast<int32_t>(adjustOf(k)))));
                        GA2T_CHECK(r[seen].a1 == en.expectKey);
                        GA2T_CHECK(r[seen].sp < kStack57 - 0x40u);
                        ++seen;
                    }
                    // 1 when any callee returned nonzero (the whole 64-bit v0)
                    GA2T_CHECK(result == (scenario == 2u ? 1 : 0));
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW111DispatchKey);

    // ------------------------------------------------------------------------------------------------ C00426
    int runW111RemoveWordAndRelease()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t kObject = 0x00a40000u, kVt = 0x00b00000u, kList = kSelf + 0x28u, kSentinel = kSelf + 0x200u;
        struct Case
        {
            uint64_t object; // a1 (the whole register)
            uint32_t keyWord;
            bool release;    // an object is released (a nonzero register)
        };
        const Case cases[] = {{kObject, kObject, true},
                              {0x1234567800000000ull | kObject, kObject, true},
                              {0x1234567800000000ull, 0u, true}, // the register is nonzero though its low word is 0: the object is at guest address 0
                              {0ull, 0u, false}};
        for (const bool guest : {true, false})
        {
            for (const Case &c : cases)
            {
                env.reseed();
                auto &ctx = env.ctx;
                StubScope stubs(env.scope.runtime);
                junkRegisters(ctx, kStack57);
                // the list at self + 0x28: sentinel pointer at +4; nodes (next +0, previous +4, value +8) of heap blocks
                const gptr<void> n1 = allocate57(0x10u), n2 = allocate57(0x10u), n3 = allocate57(0x10u);
                const uint32_t node1 = n1.addr, node2 = n2.addr, node3 = n3.addr;
                put32(kList + 4u, kSentinel);
                put32(kSentinel, node1);
                put32(kSentinel + 4u, node3);
                put32(node1, node2);
                put32(node1 + 4u, kSentinel);
                put32(node1 + 8u, 0x7777u);
                put32(node2, node3);
                put32(node2 + 4u, node1);
                put32(node2 + 8u, c.keyWord);
                put32(node3, kSentinel);
                put32(node3 + 4u, node2);
                put32(node3 + 8u, 0x8888u);
                // the object: vtable pointer at +0x1c, slot at vtable + 8 (adjustment -0x18, function stub 2)
                const uint32_t objectAddr = static_cast<uint32_t>(c.object); // 0 in the third case: the object is at guest address 0
                put32(objectAddr + 0x1cu, kVt);
                put16(kVt + 8u, static_cast<uint16_t>(-0x18));
                put32(kVt + 0xcu, kStubAddr[2]);
                if (guest)
                {
                    set(ctx, 4u, kSelf);
                    set(ctx, 5u, c.object);
                    ctx.pc = kAddr_Common_RemoveWordAndRelease_C00426;
                    ::ga2::abi::callin<&Common_RemoveWordAndRelease_C00426, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    Common_RemoveWordAndRelease_C00426(gptr<void>(kSelf), c.object);
                }
                GA2T_CHECK(callerState(ctx, kStack57));
                // the node holding the key word is unlinked; the others stay in order
                GA2T_CHECK(get32(kSentinel) == node1 && get32(node1) == node3 && get32(node3 + 4u) == node1);
                GA2T_CHECK(get32(node1 + 8u) == 0x7777u && get32(node3 + 8u) == 0x8888u);
                // the frame: the key word at +0, s0 at +0x10, ra at +0x18 of a 0x20-byte frame
                GA2T_CHECK(get32(kStack57 - 0x20u) == static_cast<uint32_t>(c.object));
                GA2T_CHECK(get64(kStack57 - 0x20u + 0x10u) == kJunk + 16u && get64(kStack57 - 0x20u + 0x18u) == kReturn);
                const auto &r = recs();
                if (c.release)
                {
                    GA2T_CHECK(r.size() == 1u && r[0].id == 2u);
                    if (r.size() == 1u)
                    {
                        GA2T_CHECK(r[0].a0 == sx(objectAddr - 0x18u) && r[0].a1 == 3u);
                        GA2T_CHECK(r[0].sp < kStack57 - 0x20u);
                    }
                }
                else
                {
                    GA2T_CHECK(r.empty());
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW111RemoveWordAndRelease);
}
GA2_END_DISC_NS
