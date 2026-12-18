// t114: art-free tests of get_iob (C05888) and FreeTimerCounter (C06006) in src/sdk/w_t114_sce.cpp and of the pending-list drain
// C00085 (src/common/w_t114_list.cpp; vtable calls through ga2::call to stub handlers registered in the test function table).
// Expected values come from the instruction listings; the per-disc data addresses are checked against their lui / addiu pairs.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t114.h"
#include "runtime/ee_scheduler.h"
#include "w_t114_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t114;

    namespace
    {
        constexpr uint32_t L114(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Table_833980_t114 == L114(0x83, 0x3980) && kData_Word_2d25c8_t106 == L114(0x2D, 0x25C8));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Table_833980_t114 == L114(0x55, 0x14C0) && kData_Word_2d25c8_t106 == L114(0x2F, -0x1438));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Table_833980_t114 == L114(0x83, 0x5600) && kData_Word_2d25c8_t106 == L114(0x2D, 0x40C8));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Table_833980_t114 == L114(0x56, -0x2C0) && kData_Word_2d25c8_t106 == L114(0x30, -0x3338));
#else
        static_assert(kData_Table_833980_t114 == L114(0x55, 0x2940) && kData_Word_2d25c8_t106 == L114(0x2F, -0x378));
#endif
        constexpr uint32_t kStack = 0x01fc0000u;
        constexpr uint64_t kReturn = 0x0000000000401230ull;
        constexpr uint64_t kSaved[5] = {0x1111000000000010ull, 0x2222000000000020ull, 0x3333000000000030ull,
                                        0x4444000000000040ull, 0x5555000000000050ull};

        void seed(R5900Context &ctx)
        {
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, 0x4b5a690000000000ull + reg);
            for (unsigned i = 0; i < 5; ++i)
                set(ctx, 16u + i, kSaved[i]);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
        }

        // ------------------------------------------------------------------------------------------- C05888
        void iobOnce(uint64_t index, bool createFirst, bool guest)
        {
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            auto &scheduler = scope.runtime.eeScheduler();
            scheduler.bindMainContextForSyscall(ctx, ::ga2::g_arena);
            int32_t sema = -1;
            if (createFirst)
            {
                sema = scheduler.createSemaphore(1, 1, 0, 0);
                GA2T_CHECK(sema > 0);
                w32(kData_Word_2d25c8_t106, static_cast<uint32_t>(sema));
            }
            else
                w32(kData_Word_2d25c8_t106, 0xFFFFFFFFu); // _sceFsIobSemaMK creates both semaphores
            seed(ctx);
            const uint32_t want = index < 0x20u ? kData_Table_833980_t114 + static_cast<uint32_t>(index) * 16u : 0u;
            uint32_t got;
            if (guest)
            {
                set(ctx, 4u, index);
                ctx.pc = kAddr_get_iob;
                ::ga2::abi::callin<&get_iob, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                got = static_cast<uint32_t>(get(ctx, 2u));
                GA2T_CHECK(get(ctx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(want))));
                GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
            }
            else
            {
                ctx.pc = 0x00400100u;
                got = get_iob(index).addr;
            }
            GA2T_CHECK(got == want);
            const int32_t id = static_cast<int32_t>(r32(kData_Word_2d25c8_t106));
            GA2T_CHECK(id > 0 && (!createFirst || id == sema));
            const auto *s = scheduler.semaphore(id);
            GA2T_CHECK(s != nullptr);
            if (s)
                GA2T_CHECK(s->count == 1 && s->maxCount == 1); // taken and given back
            GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn);
            for (unsigned i = 0; i < 2; ++i)
                GA2T_CHECK(get(ctx, 16u + i) == kSaved[i]);
        }

        // ------------------------------------------------------------------------------------------- C06006
        void freeOnce(int64_t id, bool enabled, bool guest, int32_t want, bool freed)
        {
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            ctx.cop0_status = enabled ? 0x00010001u : 0x00000001u;
            const uint32_t statusBefore = ctx.cop0_status;
            // the entry of id 0xC05 is at 0xC0 (the id's high bits >> 10 << 6): word +8 = the low ten bits, flags +0xC, link +0
            const uint32_t entry = 0xC0u;
            w32(entry + 8u, 5u);
            w32(entry + 0xCu, 1u);
            w32(entry, 0x12345678u);
            w32(kData_Word_2d358c_t106, 0x77777777u);
            w32(kData_Word_2d3584_t106, 0x00990000u);
            w32(kData_Word_2d3580_t106, 10u);
            seed(ctx);
            int32_t result;
            if (guest)
            {
                set(ctx, 4u, static_cast<uint64_t>(id));
                ctx.pc = kAddr_FreeTimerCounter;
                ::ga2::abi::callin<&FreeTimerCounter, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                result = static_cast<int32_t>(get(ctx, 2u));
                GA2T_CHECK(get(ctx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(want)));
                GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
            }
            else
            {
                ctx.pc = 0x00400100u;
                result = FreeTimerCounter(id);
            }
            GA2T_CHECK(result == want);
            GA2T_CHECK(ctx.cop0_status == statusBefore); // interrupts as they were (EIntr only after a DIntr that disabled them)
            if (freed)
            {
                GA2T_CHECK(r32(entry + 8u) == 0u && r32(entry + 0xCu) == 0u);
                GA2T_CHECK(r32(entry) == 0x00990000u && r32(kData_Word_2d3584_t106) == entry && r32(kData_Word_2d3580_t106) == 9u);
            }
            else
            {
                GA2T_CHECK(r32(entry + 8u) == 5u && r32(entry + 0xCu) == 1u && r32(entry) == 0x12345678u);
                GA2T_CHECK(r32(kData_Word_2d3584_t106) == 0x00990000u && r32(kData_Word_2d3580_t106) == 10u);
            }
            GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn && get(ctx, 16u) == kSaved[0]);
        }
    }

    int runW114Sdk()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            for (const uint64_t index : {0ull, 1ull, 0x1Full, 0x20ull, 0x21ull, 0xFFFFFFFFull, 0x100000000ull, 0xFFFFFFFFFFFFFFFFull})
            {
                iobOnce(index, true, guest);
                iobOnce(index, false, guest);
            }
            // a valid id frees the entry; a negative id (the whole register), a wrong low-ten-bits word and the id equal to the word
            // kData_Word_2d358c_t106 give the error codes; interrupts end as they began in all cases
            for (const bool enabled : {true, false})
            {
                freeOnce(0xC05, enabled, guest, 0, true);
                freeOnce(0xC06, enabled, guest, static_cast<int32_t>(0x80008002u), false);
                freeOnce(static_cast<int64_t>(0xFFFFFFFF00000C05ull), enabled, guest, static_cast<int32_t>(0x80008002u), false);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW114Sdk);

    // ------------------------------------------------------------------------------------------------ C00085
    namespace
    {
        constexpr uint32_t kOwner = 0x00900000u, kObjects = 0x00910000u, kVtable = 0x00920000u, kSlots = 0x00940000u,
                           kGens = 0x00941000u, kMoveNode = 0x00950000u;
        uint32_t objectAt(unsigned i) { return kObjects + i * 0x100u; }
        uint32_t nodeAt(unsigned i) { return objectAt(i) + 0x28u; }

        struct NodeSpec
        {
            uint32_t flags = 0;
            int16_t adjust = 0;
            uint32_t handle = 0;
            int32_t list = 0;
        };

        constexpr uint32_t kHandle = 0x12340001u;

        struct Observed
        {
            unsigned node;      // the node the vtable call received (index into the objects)
            uint32_t head, tail, count;
            uint32_t a1;
        };

        void drainOnce(const std::vector<NodeSpec> &specs, bool guest, bool pushDuringFirstCall)
        {
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            scope.runtime.eeScheduler().bindMainContextForSyscall(ctx, ::ga2::g_arena);
            StubScope stubs(scope.runtime);
            const unsigned n = static_cast<unsigned>(specs.size());
            // the owner doubles as the handle table: slots at +4..+8, generations at +0x14, the lists from +0x30 (12 bytes each)
            w32(kOwner + 4u, kSlots);
            w32(kOwner + 8u, kSlots + 16u);
            w32(kOwner + 0x14u, kGens);
            w32(kGens + 4u, 0x1234u);
            w32(kSlots + 4u, kMoveNode);
            w32(kMoveNode + 0x34u, 1u);
            w32(kOwner + 0x30u + 12u * 1u, kMoveNode + 0x1Cu);
            w32(kOwner + 0x30u + 12u * 1u + 4u, kMoveNode + 0x1Cu);
            w32(kOwner + 0x30u + 12u * 1u + 8u, 1u);
            w32(kVtable + 8u, 0u);
            for (unsigned i = 0; i < n + 2u; ++i)
            {
                const uint32_t obj = objectAt(i);
                std::memset(mem(obj), 0x5C, 0x100);
                const NodeSpec &s = i < n ? specs[i] : NodeSpec{};
                w32(nodeAt(i), i + 1 < n ? nodeAt(i + 1) : 0u);
                w32(obj + 0x2Cu, kVtable + i * 0x40u);
                w16(kVtable + i * 0x40u + 8u, static_cast<uint16_t>(s.adjust));
                w32(kVtable + i * 0x40u + 0xCu, stubAddress(i % 3u));
                w32(obj + 0x30u, s.handle);
                w32(obj + 0x38u, static_cast<uint32_t>(s.list));
                w32(obj + 0x3Cu, s.flags);
            }
            w32(kOwner + 0x1430u, n != 0 ? nodeAt(0) : 0u);
            w32(kOwner + 0x1434u, n != 0 ? nodeAt(n - 1) : 0u);
            w32(kOwner + 0x1438u, n);
            std::vector<Observed> observed;
            log().frameBase = kStack - 0x30u;
            const uint32_t pushed = n; // the extra object (index n) a handler pushes at the head
            log().hook = [&](unsigned, unsigned index) {
                Observed o{};
                o.head = r32(kOwner + 0x1430u);
                o.tail = r32(kOwner + 0x1434u);
                o.count = r32(kOwner + 0x1438u);
                observed.push_back(o);
                if (pushDuringFirstCall && index == 0)
                {
                    // a new node goes in front of the list (its flags: 2)
                    w32(objectAt(pushed) + 0x3Cu, 2u);
                    w32(nodeAt(pushed), r32(kOwner + 0x1430u));
                    w32(kOwner + 0x1430u, nodeAt(pushed));
                    w32(kOwner + 0x1438u, r32(kOwner + 0x1438u) + 1u);
                    if (r32(kOwner + 0x1434u) == 0u)
                        w32(kOwner + 0x1434u, nodeAt(pushed));
                }
            };
            seed(ctx);
            if (guest)
            {
                set(ctx, 4u, kOwner);
                ctx.pc = kAddr_Common_DrainPendingList_C00085;
                ::ga2::abi::callin<&Common_DrainPendingList_C00085, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
            }
            else
            {
                ctx.pc = 0x00400100u;
                Common_DrainPendingList_C00085(gptr<void>(kOwner));
            }
            // the model: nodes in order (the pushed one second, when pushed), each unlinked, then handled by its flags
            std::vector<unsigned> order;
            for (unsigned i = 0; i < n; ++i)
            {
                order.push_back(i);
                if (pushDuringFirstCall && i == 0 && (specs[0].flags & 2u) != 0u)
                    order.push_back(n);
            }
            std::vector<unsigned> calls; // the nodes whose vtable entry runs: flags bit 1 set
            for (const unsigned i : order)
            {
                const uint32_t flags = i < n ? specs[i].flags : 2u;
                if ((flags & 2u) != 0u)
                    calls.push_back(i);
            }
            const auto &seen = log().calls;
            GA2T_CHECK(seen.size() == calls.size());
            for (size_t k = 0; k < seen.size() && k < calls.size(); ++k)
            {
                const unsigned i = calls[k];
                const int16_t adjust = i < n ? specs[i].adjust : 0;
                GA2T_CHECK(static_cast<uint32_t>(seen[k].a0) == nodeAt(i) + static_cast<uint32_t>(static_cast<int32_t>(adjust)));
                GA2T_CHECK(seen[k].a1 == 3u);
                GA2T_CHECK(seen[k].stub == i % 3u);
                GA2T_CHECK(static_cast<uint32_t>(seen[k].sp) == kStack - 0x40u);
                for (unsigned r = 0; r < 5; ++r)
                    GA2T_CHECK(seen[k].frame[r] == kSaved[r]);
                GA2T_CHECK(seen[k].frame[5] == kReturn);
            }
            // the list is empty at the end: head 0, tail 0, count 0 (the tail is cleared when the count reaches 0)
            GA2T_CHECK(r32(kOwner + 0x1430u) == 0u && r32(kOwner + 0x1434u) == 0u && r32(kOwner + 0x1438u) == 0u);
            // every node's link is cleared; flags: bit 4 is cleared (without bit 2), the other bits stay
            for (unsigned i = 0; i < n; ++i)
            {
                GA2T_CHECK(r32(nodeAt(i)) == 0u);
                const uint32_t flags = specs[i].flags;
                const uint32_t want = (flags & 2u) == 0u && (flags & 4u) != 0u ? (flags & ~4u) : flags;
                GA2T_CHECK(r32(objectAt(i) + 0x3Cu) == want);
            }
            // the first handler's view: the first node is unlinked (the head moved on) but the tail and the count still describe the rest
            if (!observed.empty() && n >= 2 && !pushDuringFirstCall && (specs[0].flags & 2u) != 0u)
            {
                GA2T_CHECK(observed[0].head == nodeAt(1) && observed[0].count == n - 1u && observed[0].tail == nodeAt(n - 1));
            }
            if (pushDuringFirstCall)
                GA2T_CHECK(r32(nodeAt(n)) == 0u);
            // the handle move of a flag 4 node: the node of the handle goes from list 1 to the node's list word
            bool moved = false;
            for (unsigned i = 0; i < n; ++i)
                if ((specs[i].flags & 6u) == 4u && specs[i].handle == kHandle)
                    moved = true;
            if (moved)
            {
                GA2T_CHECK(r32(kMoveNode + 0x34u) == 2u);
                GA2T_CHECK(r32(kOwner + 0x30u + 12u * 1u + 8u) == 0u && r32(kOwner + 0x30u + 12u * 2u + 8u) == 1u);
                GA2T_CHECK(r32(kOwner + 0x30u + 12u * 2u) == kMoveNode + 0x1Cu);
            }
            else
                GA2T_CHECK(r32(kMoveNode + 0x34u) == 1u && r32(kOwner + 0x30u + 12u * 1u + 8u) == 1u);
            GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn);
            for (unsigned i = 0; i < 5; ++i)
                GA2T_CHECK(get(ctx, 16u + i) == kSaved[i]);
        }
    }

    int runW114DrainList()
    {
        const int before = counters().failures;
        const auto spec = [](uint32_t flags, int16_t adjust = 0, uint32_t handle = 0, int32_t list = 2) {
            NodeSpec s;
            s.flags = flags;
            s.adjust = adjust;
            s.handle = handle;
            s.list = list;
            return s;
        };
        const std::vector<std::vector<NodeSpec>> cases = {
            {},                                                    // an empty list
            {spec(0)},                                             // one node, nothing to do
            {spec(0x1), spec(0x8), spec(0x80000000u)},             // bits that select nothing
            {spec(2, 0x10)},                                       // a vtable call: (node + 0x10, 3)
            {spec(2, -0x20), spec(2, 0x7FFF), spec(2, -0x8000)},   // three calls, signed adjustments
            {spec(4, 0, kHandle, 2)},                              // a handle move
            {spec(4, 0, 0, 2)},                                    // an unresolved handle: the flag is cleared all the same
            {spec(4, 0, kHandle, 2), spec(0x105, 0)},              // other bits stay with the 4 (0x105: bit 2 clear, bit 4 set -> 0x101)
            {spec(2, 8), spec(4, 0, kHandle, 2), spec(6, -8), spec(0xFFFFFFFFu, 4)},  // bit 2 wins over bit 4 (flags stay)
        };
        for (const auto &c : cases)
        {
            drainOnce(c, true, false);
            drainOnce(c, false, false);
        }
        // a handler pushes a node in front: the head is read again after the round, so it is handled next
        for (const bool guest : {true, false})
        {
            drainOnce({spec(2, 0x10), spec(0), spec(2, 0x20)}, guest, true);
            drainOnce({spec(2, 0x10)}, guest, true);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW114DrainList);
}
GA2_END_DISC_NS
