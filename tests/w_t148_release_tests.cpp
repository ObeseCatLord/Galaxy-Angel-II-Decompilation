// t148: art-free test of C02969 (src/game/w_t148_game.cpp): the record at self + 0x60 leaves the manager's list, its object is deleted
// through the vtable slot at +8 of the table the object's word +0x1c names (a stub here, jalr), and the nodes +0xC and +8 go back to
// the holder's free chain. Modelled on the C00426 test (tests/w_t111_b_tests.cpp): the list nodes are heap blocks of the t57 environment.
// Expected values are written from the listings: the frame (s0 +0, s1 +8, ra +0x10 of 0x20 bytes), the order of the calls, the jalr
// arguments (object + the signed halfword, 3), and the free chain words.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t148.h"
#include "w_t111_stub.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    int runW148ReleaseSlotRecord()
    {
        const int before = counters().failures;
        // the free list head word of the holder (the listing of C01736: +0x814 on zettai / mugen-2, +0xccc on mugen-1 / eigou-2, +0xeb8 on eigou-1)
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kFreeHead = 0xcccu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFreeHead = 0xeb8u;
#else
        constexpr uint32_t kFreeHead = 0x814u;
#endif
        Env57 env;
        constexpr uint32_t kSelf = 0x00900000u, kRecord = kSelf + 0x60u, kMgr = 0x00a50000u, kListOwner = 0x00a60000u;
        constexpr uint32_t kSentinel = kListOwner + 0x200u, kObject = 0x00a40000u, kVt = 0x00b00000u, kHolder = 0x00a70000u;
        constexpr uint32_t kNodeA = 0x00a80000u, kNodeA2 = 0x00a81000u, kNodeB = 0x00a82000u, kOldHead = 0x00a83000u;
        struct Case
        {
            uint32_t object;    // record word +0 (the key and the object)
            uint32_t nodeA;     // record word +8
            uint32_t nodeB;     // record word +0xC 
            bool twoInChain;    // node A has a successor
        };
        const Case cases[] = {{kObject, kNodeA, kNodeB, true},   {kObject, kNodeA, kNodeB, false}, {0u, kNodeA, kNodeB, true},
                              {kObject, 0u, kNodeB, false},      {kObject, kNodeA, 0u, true},      {kObject, 0u, 0u, false}};
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                env.reseed();
                auto &ctx = env.ctx;
                StubScope stubs(env.scope.runtime);
                junkRegisters(ctx, kStack57);
                // the manager word -> manager; its word +4 -> the object with the list at +0x28 (sentinel word at +4)
                put32(kData_Ptr_2b6640_t148, kMgr);
                put32(kMgr + 4u, kListOwner);
                const gptr<void> n1 = allocate57(0x10u), n2 = allocate57(0x10u), n3 = allocate57(0x10u);
                const uint32_t node1 = n1.addr, node2 = n2.addr, node3 = n3.addr;
                const uint32_t key = c.object;
                put32(kListOwner + 0x28u + 4u, kSentinel);
                put32(kSentinel, node1);
                put32(kSentinel + 4u, node3);
                put32(node1, node2);
                put32(node1 + 4u, kSentinel);
                put32(node1 + 8u, 0x7777u);
                put32(node2, node3);
                put32(node2 + 4u, node1);
                put32(node2 + 8u, key);
                put32(node3, kSentinel);
                put32(node3 + 4u, node2);
                put32(node3 + 8u, 0x8888u);
                // the record: +0 the object, +8 and +0xC the nodes of the chains
                put32(kRecord, c.object);
                put32(kRecord + 8u, c.nodeA);
                put32(kRecord + 0xcu, c.nodeB);
                // the object: vtable pointer at +0x1c, slot at vtable + 8 (adjustment -0x18, function stub 2)
                put32(c.object + 0x1cu, kVt);
                put16(kVt + 8u, static_cast<uint16_t>(-0x18));
                put32(kVt + 0xcu, kStubAddr[2]);
                // the holder and its free chain; chain of node A
                put32(kData_Holder_t148, kHolder);
                put32(kHolder + kFreeHead, kOldHead);
                put32(kNodeA + 0x74u, c.twoInChain ? kNodeA2 : 0u);
                put32(kNodeA2 + 0x74u, 0u);
                put32(kNodeB + 0x74u, 0u);
                if (guest)
                {
                    set(ctx, 4u, kSelf);
                    ctx.pc = kAddr_Game_ReleaseSlotRecord_C02969;
                    ::ga2::abi::callin<&Game_ReleaseSlotRecord_C02969, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    Game_ReleaseSlotRecord_C02969(gptr<void>(kSelf));
                }
                GA2T_CHECK(callerState(ctx, kStack57));
                // the node holding the key word leaves the list; the others stay in order
                GA2T_CHECK(get32(kSentinel) == node1 && get32(node1) == node3 && get32(node3 + 4u) == node1);
                GA2T_CHECK(get32(node1 + 8u) == 0x7777u && get32(node3 + 8u) == 0x8888u);
                // the frame: s0 +0, s1 +8, ra +0x10 of 0x20 bytes, the callers' values (the registers are junk)
                GA2T_CHECK(get64(kStack57 - 0x20u) == kJunk + 16u && get64(kStack57 - 0x20u + 8u) == kJunk + 17u && get64(kStack57 - 0x20u + 0x10u) == kReturn);
                // the object is deleted through the vtable: a0 = object - 0x18 (sign-extended), a1 = 3
                const auto &r = recs();
                if (c.object != 0u)
                {
                    GA2T_CHECK(r.size() == 1u && r[0].id == 2u);
                    if (r.size() == 1u)
                    {
                        GA2T_CHECK(r[0].a0 == sx(c.object - 0x18u) && r[0].a1 == 3u && r[0].sp < kStack57 - 0x20u);
                        GA2T_CHECK(r[0].s0 == kJunk + 16u);
                    }
                }
                else
                {
                    GA2T_CHECK(r.empty());
                }
                // the free chain: node +0xC first, then node +8; a zero node pushes nothing
                uint32_t head = kOldHead;
                if (c.nodeB != 0u)
                {
                    GA2T_CHECK(get32(c.nodeB + 0x74u) == head);
                    head = c.nodeB;
                }
                if (c.nodeA != 0u)
                {
                    // the last node of A's chain links to the head so far, the chain's first node becomes the head
                    const uint32_t last = c.twoInChain ? kNodeA2 : kNodeA;
                    GA2T_CHECK(get32(last + 0x74u) == head);
                    if (c.twoInChain)
                        GA2T_CHECK(get32(kNodeA + 0x74u) == kNodeA2);
                    head = c.nodeA;
                }
                GA2T_CHECK(get32(kHolder + kFreeHead) == head);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW148ReleaseSlotRecord);
}
GA2_END_DISC_NS
