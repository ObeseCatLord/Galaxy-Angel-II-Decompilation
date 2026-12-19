// t120 art-free tests, group b (compiled once per disc): the destructors C03211 (a vector of 0x28 byte elements destroyed through
// their vtables) and C03216 (two vectors of string records and eight elements destroyed backwards). The callees C06529, C00024
// and C00060 run for real on a seeded heap; the expected state is the one the same callees leave when the listing's calls are
// made by hand on an identical world (same allocations, same addresses). The element destructors are stubs of w_t111_stub.h.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t120.h"
#include "w_t111_stub.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        constexpr uint32_t kVt0 = 0x00b00000u, kAltVt = 0x00b80000u;
        uint32_t vtableOf(unsigned j) { return kVt0 + 0x100u * j; }
        int16_t adjustOf(unsigned j) { return static_cast<int16_t>(j % 3u == 0u ? 0x20 : (j % 3u == 1u ? -8 : 0)); }
        void makeVtable(uint32_t vtable, int16_t adjustment, uint32_t function)
        {
            put16(vtable + 8u, static_cast<uint16_t>(adjustment));
            put32(vtable + 0xcu, function);
        }

        template <auto Fn>
        uint64_t invoke(Env57 &env, bool guest, uint32_t entry, std::initializer_list<uint64_t> regs, const std::function<uint64_t()> &cpp)
        {
            auto &ctx = env.ctx;
            if (guest)
            {
                unsigned reg = 4u;
                for (const uint64_t value : regs)
                    set(ctx, reg++, value);
                ctx.pc = entry;
                ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                GA2T_CHECK(ctx.pc == kReturn);
                return get(ctx, 2u);
            }
            ctx.pc = 0x00400100u;
            return cpp();
        }

        void junkStrings(uint32_t begin, uint32_t count, uint32_t stride, uint32_t stringOffset)
        {
            for (uint32_t i = 0; i < count; ++i)
            {
                put32(begin + i * stride + stringOffset, 0x41414141u); // the first byte is cleared by C06529
                put16(begin + i * stride + stringOffset + 0x20u, 0x1234u);
            }
        }

        // ------------------------------------------------------------------------------------------------ C03211
        struct World211
        {
            uint32_t self = 0, buffer = 0;
        };
        World211 build211(Env57 &env, unsigned count, bool hasBuffer)
        {
            env.reseed();
            World211 w;
            w.self = allocate57(0x80u).addr;
            w.buffer = hasBuffer ? allocate57((count ? count : 1u) * 0x28u).addr : 0u;
            put32(w.self, 0x41414141u);
            put16(w.self + 0x20u, 0x4321u);
            put32(w.self + 0x2cu, w.buffer);
            put32(w.self + 0x30u, w.buffer + count * 0x28u);
            put32(w.self + 0x34u, w.buffer + count * 0x28u);
            for (unsigned i = 0; i < count; ++i)
            {
                put32(w.buffer + i * 0x28u + 0x24u, vtableOf(i));
                makeVtable(vtableOf(i), adjustOf(i), kStubAddr[0]);
            }
            return w;
        }

        void case211(Env57 &env, bool guest, unsigned count, bool hasBuffer, uint64_t flags, bool swapVtable)
        {
            // the reference: the callees by hand on an identical world
            const World211 world = build211(env, count, hasBuffer);
            if (world.buffer != 0u)
                (void)C00024(gptr<void>(kData_Heap_2b6420_t120), gptr<void>(world.buffer), kData_Str_2e43d0_t120, 0x86u);
            C06529(gptr<void>(world.self), 2u);
            const uint64_t refResult = (flags & 1u) != 0u ? C00060(gptr<void>(world.self)) : 0u;
            if (swapVtable && count >= 2u)
                put32(world.buffer + 0x28u + 0x24u, kAltVt); // the hook of the real run writes this word into the old buffer
            const std::vector<uint8_t> heapRef = heapImage57();
            const std::vector<uint8_t> selfRef = snapshot57(world.self, 0x80u);

            const World211 w = build211(env, count, hasBuffer);
            GA2T_CHECK(w.self == world.self && w.buffer == world.buffer);
            auto &ctx = env.ctx;
            StubScope stubs(env.scope.runtime);
            junkRegisters(ctx, kStack57);
            static unsigned s_count;
            static uint32_t s_buffer;
            s_count = count;
            s_buffer = w.buffer;
            if (swapVtable && count >= 2u)
            {
                makeVtable(kAltVt, 0x44, kStubAddr[0]);
                hook() = [](unsigned, size_t index) {
                    if (index == 0u)
                        put32(s_buffer + 0x28u + 0x24u, kAltVt); // the second element's vtable word is read after the first call
                };
            }
            const uint64_t result = invoke<&Game_DestroyElementVectorObject_C03211>(
                env, guest, kAddr_Game_DestroyElementVectorObject_C03211, {w.self, flags},
                [&] { return Game_DestroyElementVectorObject_C03211(gptr<void>(w.self), flags); });
            GA2T_CHECK(result == refResult);
            if (heapImage57() != heapRef)
                std::fprintf(stderr, "[t120] 211 heap differs: count %u buffer %d flags %llx swap %d guest %d\n", count, hasBuffer ? 1 : 0, static_cast<unsigned long long>(flags), swapVtable ? 1 : 0, guest ? 1 : 0);
            GA2T_CHECK(heapImage57() == heapRef);
            if ((flags & 1u) == 0u)
                GA2T_CHECK(snapshot57(w.self, 0x80u) == selfRef); // C06529 cleared the first byte and the halfword at +0x20 only
            // the frame: the begin word at +0, s0 .. s4 at +0x10 .. +0x30, ra at +0x38 of a 0x40 byte frame
            GA2T_CHECK(get32(kStack57 - 0x40u) == w.buffer);
            for (unsigned i = 0; i < 5u; ++i)
                GA2T_CHECK(get64(kStack57 - 0x40u + 0x10u + 8u * i) == kJunk + 16u + i);
            GA2T_CHECK(get64(kStack57 - 0x40u + 0x38u) == kReturn);
            const auto &r = recs();
            GA2T_CHECK(r.size() == count);
            for (unsigned i = 0; i < count && i < r.size(); ++i)
            {
                const int16_t adjustment = (swapVtable && i == 1u) ? 0x44 : adjustOf(i);
                GA2T_CHECK(r[i].id == 0u);
                GA2T_CHECK(r[i].a0 == sx(w.buffer + i * 0x28u + static_cast<uint32_t>(static_cast<int32_t>(adjustment))));
                GA2T_CHECK(r[i].a1 == 2u);
                GA2T_CHECK(r[i].sp < kStack57 - 0x40u);
            }
            GA2T_CHECK(callerState(ctx, kStack57));
        }

        // ------------------------------------------------------------------------------------------------ C03216
        struct World216
        {
            uint32_t self = 0, first = 0, second = 0;
        };
        World216 build216(Env57 &env, unsigned count1, unsigned count2)
        {
            env.reseed();
            World216 w;
            w.self = allocate57(0x200u).addr;
            w.first = count1 != 0u ? allocate57(count1 * 0x2Cu).addr : 0u;
            w.second = count2 != 0u ? allocate57(count2 * 0x2Cu).addr : 0u;
            junkStrings(w.first, count1, 0x2Cu, 4u);
            junkStrings(w.second, count2, 0x2Cu, 4u);
            put32(w.self + 0x154u, w.first);
            put32(w.self + 0x158u, w.first + count1 * 0x2Cu);
            put32(w.self + 0x15cu, w.first + count1 * 0x2Cu);
            put32(w.self + 0x144u, w.second);
            put32(w.self + 0x148u, w.second + count2 * 0x2Cu);
            put32(w.self + 0x14cu, w.second + count2 * 0x2Cu);
            for (unsigned j = 0; j < 8u; ++j)
            {
                put32(w.self + 0x28u * j + 0x24u, vtableOf(j));
                makeVtable(vtableOf(j), adjustOf(j), kStubAddr[j % 2u]);
            }
            return w;
        }

        void case216(Env57 &env, bool guest, unsigned count1, unsigned count2, uint64_t flags)
        {
            const World216 world = build216(env, count1, count2);
            for (unsigned i = 0; i < count1; ++i)
                C06529(gptr<void>(world.first + i * 0x2Cu + 4u), 2u);
            if (world.first != 0u)
                (void)C00024(gptr<void>(kData_Heap_2b6420_t120), gptr<void>(world.first), kData_Str_2e43d0_t120, 0x86u);
            for (unsigned i = 0; i < count2; ++i)
                C06529(gptr<void>(world.second + i * 0x2Cu + 4u), 2u);
            if (world.second != 0u)
                (void)C00024(gptr<void>(kData_Heap_2b6420_t120), gptr<void>(world.second), kData_Str_2e43d0_t120, 0x86u);
            const uint64_t refResult = (flags & 1u) != 0u ? C00060(gptr<void>(world.self)) : 0u;
            const std::vector<uint8_t> heapRef = heapImage57();
            const std::vector<uint8_t> selfRef = snapshot57(world.self, 0x200u);
            const std::vector<uint8_t> firstRef = snapshot57(world.first, count1 * 0x2Cu);
            const std::vector<uint8_t> secondRef = snapshot57(world.second, count2 * 0x2Cu);

            const World216 w = build216(env, count1, count2);
            GA2T_CHECK(w.self == world.self && w.first == world.first && w.second == world.second);
            auto &ctx = env.ctx;
            StubScope stubs(env.scope.runtime);
            junkRegisters(ctx, kStack57);
            const uint64_t result = invoke<&Game_DestroyTwoRecordVectorsObject_C03216>(
                env, guest, kAddr_Game_DestroyTwoRecordVectorsObject_C03216, {w.self, flags},
                [&] { return Game_DestroyTwoRecordVectorsObject_C03216(w.self, flags); });
            GA2T_CHECK(result == refResult);
            GA2T_CHECK(heapImage57() == heapRef);
            if ((flags & 1u) == 0u)
                GA2T_CHECK(snapshot57(w.self, 0x200u) == selfRef);
            GA2T_CHECK(snapshot57(w.first, count1 * 0x2Cu) == firstRef);
            GA2T_CHECK(snapshot57(w.second, count2 * 0x2Cu) == secondRef);
            // the frame: the begin word of the second vector at +0, s0 .. s4 at +0x10 .. +0x30, ra at +0x38 of a 0x40 byte frame
            GA2T_CHECK(get32(kStack57 - 0x40u) == w.second);
            for (unsigned i = 0; i < 5u; ++i)
                GA2T_CHECK(get64(kStack57 - 0x40u + 0x10u + 8u * i) == kJunk + 16u + i);
            GA2T_CHECK(get64(kStack57 - 0x40u + 0x38u) == kReturn);
            // the eight elements, from the last to the first
            const auto &r = recs();
            GA2T_CHECK(r.size() == 8u);
            for (unsigned n = 0; n < 8u && n < r.size(); ++n)
            {
                const unsigned j = 7u - n;
                GA2T_CHECK(r[n].id == j % 2u);
                GA2T_CHECK(r[n].a0 == sx(w.self + 0x28u * j + static_cast<uint32_t>(static_cast<int32_t>(adjustOf(j)))));
                GA2T_CHECK(r[n].a1 == 2u);
                GA2T_CHECK(r[n].sp < kStack57 - 0x40u);
            }
            GA2T_CHECK(callerState(ctx, kStack57));
        }

        // the null object: the vectors are read at +0x150 / +0x140 of address 0 (zero memory), no element is destroyed
        void case216Null(Env57 &env, bool guest)
        {
            env.reseed();
            const std::vector<uint8_t> heapRef = heapImage57();
            auto &ctx = env.ctx;
            StubScope stubs(env.scope.runtime);
            junkRegisters(ctx, kStack57);
            const uint64_t result = invoke<&Game_DestroyTwoRecordVectorsObject_C03216>(
                env, guest, kAddr_Game_DestroyTwoRecordVectorsObject_C03216, {0u, 0xfffffffeull},
                [&] { return Game_DestroyTwoRecordVectorsObject_C03216(0u, 0xfffffffeull); });
            GA2T_CHECK(result == 0u);
            GA2T_CHECK(heapImage57() == heapRef);
            GA2T_CHECK(recs().empty());
            GA2T_CHECK(callerState(ctx, kStack57));
        }
    }

    int runW120DestroyElementVector()
    {
        const int before = counters().failures;
        Env57 env;
        for (const bool guest : {true, false})
        {
            for (const unsigned count : {0u, 1u, 2u, 5u, 8u})
                for (const uint64_t flags : {0ull, 1ull, 2ull, 3ull, 0xff00ull, 0x100000001ull, 0x100000000ull})
                    case211(env, guest, count, true, flags, false);
            case211(env, guest, 0u, false, 0u, false); // no buffer at all
            case211(env, guest, 0u, false, 1u, false);
            case211(env, guest, 3u, true, 0u, true);   // the second element's vtable word changes during the first call
            case211(env, guest, 2u, true, 1u, true);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW120DestroyElementVector);

    int runW120DestroyTwoVectors()
    {
        const int before = counters().failures;
        Env57 env;
        for (const bool guest : {true, false})
        {
            for (const unsigned count1 : {0u, 1u, 3u})
                for (const unsigned count2 : {0u, 1u, 4u})
                    for (const uint64_t flags : {0ull, 1ull, 2ull, 0x100000001ull})
                        case216(env, guest, count1, count2, flags);
            case216Null(env, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW120DestroyTwoVectors);
}
GA2_END_DISC_NS
