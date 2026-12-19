// t116: art-free tests of the small natives of the slice: C00431 (tree erase wrapper), C00081 (queue and notify), C01779
// (CLODModel::vfn_3), C01486 (Cg start and flag clear), C01814 (table entry release), C05288 (_sceMpegError) and C05619
// (fflush). Indirect calls go to stubs registered in the test function table (tests/w_t115_support.h); every case runs as a
// guest entry through the call-in thunk and as a C++ call. Expected values are computed from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t84.h"
#include "w_t115_support.h"

#include <cstdio>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        std::vector<uint8_t> bytes(uint32_t at, uint32_t size) { return std::vector<uint8_t>(mem(at), mem(at) + size); }

        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
    }

    // ------------------------------------------------------------------------------------------------ C00431
    int runW116TreeWrapper()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900400u, kTree = kSelf + 4u, kHeader = 0x00910000u, kBlock = 0x00a00000u, kBlockSize = 0x10000u;
        constexpr uint32_t kHeap = kData_RepallocHeap_2b6420;
        // not found: an empty tree (the header's leftmost word is the header itself); nothing but the frame changes
        for (bool guest : {true, false})
            for (uint64_t object : {0ull, 0x1234ull, 0xffffffff91234567ull, 0x0000000100000000ull})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kTree + 4u, kHeader);
                put32(kHeader + 8u, kHeader);
                put32(kHeader + 0xcu, kHeader);
                const auto image = bytes(kSelf, 0x40u);
                const auto header = bytes(kHeader, 0x20u);
                (void)invoke<&Common_RemoveTreeEntryByObjectWrapper_C00431>(env, guest, kAddr_Common_RemoveTreeEntryByObjectWrapper_C00431,
                                                                            gptr<void>(kSelf), object);
                GA2T_CHECK(bytes(kSelf, 0x40u) == image && bytes(kHeader, 0x20u) == header);
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn); // sd ra, 0($sp)
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        // found: a one-node tree of the heap, erased the same way as by C06162 itself
        const auto layout = [&](Env &env) {
            seedHeap(kHeap, kBlock, kBlockSize);
            put32(0x00930300u, 0u);
            const uint32_t node = C00022(gptr<void>(kHeap), 0x60u, 0x10u, gptr<const char>(0x00930300u),
                                         gptr<const char>(kData_RepallocFile_2d9ed0), 0x7Bu).addr;
            for (uint32_t o = 0; o < 0x60u; o += 4u)
                put32(node + o, 0u);
            put32(node, 1u);
            put32(node + 4u, kHeader);
            put32(kHeader + 4u, node);
            put32(kHeader + 8u, node);
            put32(kHeader + 0xcu, node);
            put32(kSelf, 0u);
            put32(kTree + 4u, kHeader);
            put32(kTree + 8u, 1u);
            (void)env;
            return node;
        };
        const auto snapshot = [&]() {
            std::vector<uint8_t> all = bytes(kSelf, 0x40u);
            for (auto part : {bytes(kHeader, 0x20u), bytes(kHeap - 0xa0u, 0x100u), bytes(kBlock, 0x400u)})
                all.insert(all.end(), part.begin(), part.end());
            return all;
        };
        for (bool guest : {true, false})
        {
            std::vector<uint8_t> viaWrapper, direct;
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                (void)layout(env);
                (void)invoke<&Common_RemoveTreeEntryByObjectWrapper_C00431>(env, guest, kAddr_Common_RemoveTreeEntryByObjectWrapper_C00431,
                                                                            gptr<void>(kSelf), 0ull);
                viaWrapper = snapshot();
                GA2T_CHECK(get32(kTree + 8u) == 0u && get32(kHeader + 4u) == 0u);
                GA2T_CHECK(env.preserved() && entered(env, guest));
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
            }
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                (void)layout(env);
                Common_RemoveTreeEntryByObject_C06162(gptr<void>(kSelf), 0ull);
                direct = snapshot();
            }
            GA2T_CHECK(viaWrapper == direct);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW116TreeWrapper);

    // ------------------------------------------------------------------------------------------------ C00081
    int runW116QueueNode()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u, kList = kSelf + 0x1430u, kObject = 0x00910000u, kVt = 0x00912000u, kOld = 0x00911000u;
        constexpr uint64_t kResult = 0x1122334455667788ull;
        struct Case
        {
            uint64_t object;   // a1
            uint32_t flags;    // the word at +0x3c
            uint32_t head, tail, count;
            int16_t adjust;
            int kind;          // 0 skipped (bit 1 set), 1 notify only, 2 enqueue
        };
        const Case cases[] = {
            {kObject, 2u, 0u, 0u, 5u, 0x20, 0},
            {kObject, 3u, kOld, kOld, 5u, 0x20, 0},
            {kObject, 4u, kOld, kOld, 5u, -0x10, 1},   // bit 2: not queued, still notified
            {kObject, 0u, 0u, 0u, 5u, 0x20, 2},        // empty list
            {0x0000000500000000ull | kObject, 0u, 0u, 0u, 0xffffffffu, 0x20, 2}, // upper bits of the register ignored; the count wraps
            {kObject, 0u, kOld, kOld, 7u, -0x10, 2},   // with a tail
            {kObject, 0u, kOld, 0u, 2u, 0x7ff0, 2},    // head without a tail
            {kObject, 0x10u, 0u, kOld, 9u, 0x20, 2},   // a tail without a head: the tail path
            {0ull, 0u, 0u, 0u, 3u, 0x20, 2},           // whole register zero: node 0 (the object is at guest address 0)
            {0x0000000100000000ull, 0u, 0u, 0u, 3u, 0x20, 2}, // nonzero register, zero low word: node 0x28
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const uint32_t object = static_cast<uint32_t>(c.object);
                put32(kList, c.head);
                put32(kList + 4u, c.tail);
                put32(kList + 8u, c.count);
                put32(kOld, 0x5a5a5a5au);
                put32(object + 0x3cu, c.flags);
                put32(object + 8u, kVt);
                put16(kVt + 0x18u, static_cast<uint16_t>(c.adjust));
                put32(kVt + 0x1cu, stubAddress(0));
                stubs().results[0] = {kResult};
                const uint64_t got = invoke<&Common_QueueNodeAndNotify_C00081>(env, guest, kAddr_Common_QueueNodeAndNotify_C00081,
                                                                                gptr<void>(kSelf), c.object);
                const uint32_t node = c.object == 0u ? 0u : object + 0x28u;
                const auto &seen = stubs().seen;
                if (c.kind == 0)
                {
                    GA2T_CHECK(got == 2u && seen.empty());
                    GA2T_CHECK(get32(kList) == c.head && get32(kList + 4u) == c.tail && get32(kList + 8u) == c.count);
                    GA2T_CHECK(get32(object + 0x3cu) == c.flags);
                }
                else
                {
                    GA2T_CHECK(got == kResult);
                    GA2T_CHECK(get32(object + 0x3cu) == (c.flags | 2u));
                    GA2T_CHECK(seen.size() == 1u);
                    if (seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].a0 == sx(object + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                        GA2T_CHECK(seen[0].a1 == stubAddress(0) && seen[0].a2 == sx(static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                        GA2T_CHECK(seen[0].sp == kStack - 0x30u - kCalloutGap);
                        GA2T_CHECK(seen[0].frame[0] == kReturn && seen[0].frame[2] == pattern(16) && seen[0].frame[3] == pattern(17) &&
                                   seen[0].frame[4] == kReturn);
                    }
                    if (c.kind == 1)
                    {
                        GA2T_CHECK(get32(kList) == c.head && get32(kList + 4u) == c.tail && get32(kList + 8u) == c.count);
                    }
                    else
                    {
                        GA2T_CHECK(get32(kList + 8u) == c.count + 1u);
                        if (c.tail != 0u)
                        {
                            GA2T_CHECK(get32(kOld) == node && get32(node) == 0u && get32(kList + 4u) == node && get32(kList) == c.head);
                        }
                        else if (c.head == 0u)
                        {
                            GA2T_CHECK(get32(kList) == node && get32(kList + 4u) == node && get32(node) == 0u && get32(kOld) == 0x5a5a5a5au);
                        }
                        else
                        {
                            GA2T_CHECK(get32(node) == c.head && get32(kList) == node && get32(kList + 4u) == 0u);
                        }
                    }
                }
                GA2T_CHECK(env.preserved() && entered(env, guest));
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW116QueueNode);
}
GA2_END_DISC_NS
