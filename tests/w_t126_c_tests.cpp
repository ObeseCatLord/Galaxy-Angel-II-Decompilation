// t126: art-free tests of C03703 (Game_ReleaseRaHandleWords_C03703), C04524 (Axl_AddRingNode_C04524) and C01811
// (Game_ClaimPickedRecordByKey_C01811). Each case runs as a guest entry (through the call-in thunk) and as a C++ call. The callees with
// effects the tests observe are the handle queue (the stub at stubAddress(0) is the object notification), the ring room check
// (Axl_MakeRoomInRing_C04523, only on paths where it needs no node release) and the weighted pick / claim (real callees on fixtures).
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t126.h"
#include "ga2/data_addr_wave_t15.h"
#include "ga2/data_addr_wave_t29.h"
#include "ga2/data_addr_wave_t36.h"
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
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
        std::vector<uint8_t> bytes(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
    }

    // ------------------------------------------------------------------------------------------------ C03703
    namespace
    {
        constexpr uint32_t kSelf = 0x00880000u, kTab = 0x00900000u, kFirst = 0x00910000u, kGen = 0x00911000u, kVt = 0x00922000u;
        constexpr uint32_t kObjects = 0x00920000u, kPool = 0x00a00000u, kPoolSize = 0x10000u;
        constexpr uint32_t kSentinel = 0x1234abcdu;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kWords = 17u;
#else
        constexpr uint32_t kWords = 16u;
#endif
        constexpr uint32_t objectOf(uint32_t i) { return kObjects + 0x100u * i; }
        constexpr uint32_t handleOf(uint32_t i) { return ((0x40u + i) << 16) | i; }

        void handleWorld()
        {
            put32(kData_Ptr_C03487_Handles, kTab);
            put32(kTab + 4u, kFirst);
            put32(kTab + 8u, kFirst + 16u);
            put32(kTab + 0x14u, kGen);
            for (uint32_t o = 0x1430u; o < 0x143cu; o += 4u)
                put32(kTab + o, 0u);
            put16(kVt + 0x18u, 0x20u);
            put32(kVt + 0x1cu, stubAddress(0));
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kFirst + 4u * i, objectOf(i));
                put32(kGen + 4u * i, 0x40u + i);
                put32(objectOf(i) + 0x3cu, 0u);
                put32(objectOf(i) + 8u, kVt);
            }
            stubs().results[0] = {0x55u};
            put32(kData_Word_C03703_Cleared, kSentinel);
        }
        void fillWords(const std::vector<uint32_t> &first)
        {
            for (uint32_t i = 0; i < 17u; ++i)
                put32(kSelf + 4u + 4u * i, i < first.size() ? first[i] : kSentinel);
        }
    }

    int runW126ReleaseRaHandles()
    {
        const int before = counters().failures;
        struct Case
        {
            const char *name;
            std::vector<uint32_t> words; // from +4; missing ones hold the sentinel
            std::vector<uint32_t> visits; // objects notified, in order
        };
        std::vector<uint32_t> last(17u, kSentinel);
        last[0] = handleOf(0);
        last[16] = handleOf(3);
        std::vector<Case> cases = {
            {"all sentinel", {}, {}},
            {"three handles", {handleOf(0), kSentinel, handleOf(1), handleOf(2)}, {0u, 1u, 2u}},
            {"handle zero has no slot", {0u, kSentinel, 0u}, {}},
            {"first and last word", last, {0u, 3u}},
            {"word 15 is the last of 16", {kSentinel, kSentinel, kSentinel, kSentinel, kSentinel, kSentinel, kSentinel, kSentinel, kSentinel,
                                            kSentinel, kSentinel, kSentinel, kSentinel, kSentinel, kSentinel, handleOf(2)}, {2u}},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                handleWorld();
                fillWords(c.words);
                // the word 16 (+0x44) is handled only where the disc's count reaches it
                std::vector<uint32_t> expectWords(17u);
                std::vector<uint32_t> expectVisits;
                for (uint32_t i = 0; i < 17u; ++i)
                {
                    const uint32_t w = get32(kSelf + 4u + 4u * i);
                    expectWords[i] = w;
                    if (i < kWords && w != kSentinel)
                    {
                        expectWords[i] = kSentinel;
                        if (w != 0u)
                            expectVisits.push_back(objectOf(w & 0xffffu) + 0x20u);
                    }
                }
                invoke<&Game_ReleaseRaHandleWords_C03703>(env, guest, kAddr_Game_ReleaseRaHandleWords_C03703, gptr<void>(kSelf));
                for (uint32_t i = 0; i < 17u; ++i)
                    GA2T_CHECK(get32(kSelf + 4u + 4u * i) == expectWords[i]);
                GA2T_CHECK(get32(kSelf) == 0u);
                std::vector<uint32_t> got;
                for (const auto &s : stubs().seen)
                    got.push_back(static_cast<uint32_t>(s.a0));
                if (got != expectVisits)
                    std::printf("t126 C03703 case '%s' visits %zu expected %zu\n", c.name, got.size(), expectVisits.size());
                GA2T_CHECK(got == expectVisits);
                GA2T_CHECK(get32(kData_Ptr_C03487_Handles) == kTab);
                for (unsigned n = 0; n < 6u; ++n)
                    GA2T_CHECK(get64(kStack - 0x40u + 8u * n) == pattern(16u + n));
                GA2T_CHECK(get64(kStack - 0x40u + 0x30u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        // no handle table yet: it is created from the default heap (C00059(0x144c), C00077) and stored before the first handle is queued.
        for (bool guest : {true, false})
            for (bool any : {false, true})
            {
                std::vector<uint8_t> expected;
                uint32_t expectedTable = 0u;
                for (int pass = 0; pass < 2; ++pass)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seedHeap(kData_Heap_Default, kPool, kPoolSize);
                    put32(kData_Ptr_C03487_Handles, 0u);
                    put32(kData_Word_C03703_Cleared, kSentinel);
                    put32(kData_Words_RaNames_C00077, 0x00D74A8u);
                    put32(kData_Words_RaNames_C00077 + 4u, 0x00D74B8u);
                    put32(kData_Words_RaNames_C00077 + 8u, 0x00D74C8u);
                    fillWords(any ? std::vector<uint32_t>{kSentinel, (0x35u << 16) | 2u, kSentinel, (0x36u << 16) | 3u} : std::vector<uint32_t>{});
                    const auto region = [&]() {
                        std::vector<uint8_t> all = bytes(kSelf, 0x100u);
                        for (auto part : {bytes(kPool, kPoolSize), bytes(kData_Heap_Default - 0x100u, 0x300u), bytes(kData_Ptr_C03487_Handles, 4u)})
                            all.insert(all.end(), part.begin(), part.end());
                        return all;
                    };
                    if (pass == 0)
                    {
                        if (any)
                        {
                            const gptr<void> block = C00059(0x144cu);
                            Common_InitRaHandleTables_C00077(block);
                            put32(kData_Ptr_C03487_Handles, block.addr);
                            expectedTable = block.addr;
                            (void)Common_QueueHandleObjectNode_C00098(block, (0x35u << 16) | 2u);
                            (void)Common_QueueHandleObjectNode_C00098(block, (0x36u << 16) | 3u);
                            put32(kSelf + 8u, kSentinel);
                            put32(kSelf + 0x10u, kSentinel);
                        }
                        expected = region();
                    }
                    else
                    {
                        invoke<&Game_ReleaseRaHandleWords_C03703>(env, guest, kAddr_Game_ReleaseRaHandleWords_C03703, gptr<void>(kSelf));
                        GA2T_CHECK(region() == expected);
                        GA2T_CHECK(get32(kData_Ptr_C03487_Handles) == expectedTable);
                        GA2T_CHECK((expectedTable != 0u) == any);
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                    }
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW126ReleaseRaHandles);

    // ------------------------------------------------------------------------------------------------ C04524
    namespace
    {
        constexpr uint32_t kRing = 0x00940000u, kList = 0x00950000u, kPrev = 0x00960000u, kBase = 0x00980000u;
    }

    int runW126AddRingNode()
    {
        const int before = counters().failures;
        struct Case
        {
            const char *name;
            uint32_t start, size, first, end, span, guard;
            uint32_t request; // the size argument
            uint32_t kind;
            uint32_t expectNode; // 0 = none returned
            bool changed;        // the ring bounds and the list change
            uint32_t newFirst, newEnd, newSpan;
        };
        const Case cases[] = {
            // rounded request 0x30; an empty ring starts at the buffer start
            {"empty ring", 0x1000u, 0x1000u, 0x1111u, 0x1800u, 0u, 0u, 0x24u, 0xabcd1234u, 0x1000u, true, 0x1000u, 0x1030u, 0x30u},
            {"free space after the used part", 0x1000u, 0x1000u, 0x1800u, 0x1400u, 0x400u, 0u, 0x21u, 0x77u, 0x1400u, true, 0x1800u, 0x1430u, 0x430u},
            {"exactly up to the buffer end", 0x1000u, 0x1000u, 0x2000u, 0x1fd0u, 0x800u, 0u, 0x30u, 0x88u, 0x1fd0u, true, 0x2000u, 0x2000u, 0x830u},
            {"wraps to the buffer start", 0x1000u, 0x1000u, 0x1100u, 0x1fe0u, 0xee0u, 0u, 0x2fu, 0x99u, 0x1000u, true, 0x1100u, 0x1030u, 0xf30u},
            {"request too large", 0x1000u, 0x1000u, 0x1111u, 0x1800u, 0u, 0u, 0x1001u, 0x5u, 0u, false, 0u, 0u, 0u},
            {"guard blocks the wrap", 0x100u, 0x1800u, 0x2000u, 0x1000u, 0x1000u, 0x500u, 0x1800u, 0x6u, 0u, false, 0u, 0u, 0u},
            {"node address zero", 0u, 0x1000u, 0x1111u, 0x800u, 0u, 0u, 0x10u, 0x7u, 0u, true, 0u, 0x10u, 0x10u},
            {"whole buffer, empty ring", 0x1000u, 0x1000u, 0x1111u, 0x1800u, 0u, 0u, 0x1000u, 0x8u, 0x1000u, true, 0x1000u, 0x2000u, 0x1000u},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                for (uint32_t o = 0; o < 0x100u; o += 4u)
                    put32(kRing + o, 0u);
                for (uint32_t o = 0; o < 0x40u; o += 4u)
                    put32(kList + o, 0u);
                put32(kRing + 0x20u, kList);
                // the ring lives in the block at kBase (the case numbers are offsets into it; 0 stays 0)
                const bool zeroStart = c.start == 0u; // that case uses the raw numbers
                const auto at = [&](uint32_t offset) { return offset != 0u && !zeroStart ? kBase + offset : offset; };
                const uint32_t expectNode = at(c.expectNode), newFirst = at(c.newFirst), newEnd = at(c.newEnd);
                put32(kRing + 0x24u, at(c.guard));
                put32(kRing + 0x28u, at(c.start));
                put32(kRing + 0x2cu, c.size);
                put32(kRing + 0x30u, at(c.first));
                put32(kRing + 0x34u, at(c.end));
                put32(kRing + 0x38u, c.span);
                put32(kList + 0x14u, kPrev);
                put32(kList + 0x18u, 5u);
                put32(kPrev, 0u);
                const std::vector<uint8_t> ringBefore = bytes(kRing, 0x100u), listBefore = bytes(kList, 0x40u);
                const uint64_t got = invoke<&Axl_AddRingNode_C04524>(env, guest, kAddr_Axl_AddRingNode_C04524, gptr<void>(kRing),
                                                                      c.kind, c.request);
                if (got != sx(expectNode))
                    std::printf("t126 C04524 case '%s' result %llx expected %x\n", c.name, static_cast<unsigned long long>(got), expectNode);
                GA2T_CHECK(got == sx(expectNode));
                if (!c.changed)
                {
                    GA2T_CHECK(bytes(kRing, 0x100u) == ringBefore && bytes(kList, 0x40u) == listBefore);
                }
                else
                {
                    GA2T_CHECK(get32(kRing + 0x30u) == newFirst && get32(kRing + 0x34u) == newEnd && get32(kRing + 0x38u) == c.newSpan);
                    GA2T_CHECK(get32(kRing + 0x24u) == at(c.guard) && get32(kRing + 0x28u) == at(c.start) && get32(kRing + 0x2cu) == c.size &&
                               get32(kRing + 0x20u) == kList);
                    if (expectNode == 0u)
                        GA2T_CHECK(bytes(kList, 0x40u) == listBefore && get32(kPrev) == 0u);
                    else
                    {
                        const uint32_t node = expectNode;
                        GA2T_CHECK(get32(node) == kList + 0x10u && get32(node + 4u) == kPrev);
                        GA2T_CHECK(get16(node + 8u) == 0u && get16(node + 0xau) == (c.kind & 0xffffu) && get32(node + 0xcu) == c.request);
                        GA2T_CHECK(get32(kPrev) == node && get32(kList + 0x14u) == node && get32(kList + 0x18u) == 6u);
                        GA2T_CHECK(get32(kList) == 0u && get32(kList + 0x10u) == 0u);
                    }
                }
                for (unsigned n = 0; n < 6u; ++n)
                    GA2T_CHECK(get64(kStack - 0x40u + 8u * n) == pattern(16u + n));
                GA2T_CHECK(get64(kStack - 0x40u + 0x30u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW126AddRingNode);

    // ------------------------------------------------------------------------------------------------ C01811
    namespace
    {
        constexpr uint32_t kPickSelf = 0x00a40000u, kElems = 0x00a50000u, kRecs = 0x00a60000u, kEntries = 0x00a70000u, kEntries1 = 0x00a71000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kStride = 0x24u, kFlagsAt = 0x20u, kCounterAt = 0x10u;
        constexpr uint64_t kSel = 1u;
#else
        constexpr uint32_t kStride = 0x20u, kFlagsAt = 0xfu, kCounterAt = 0x14u;
        constexpr uint64_t kSel = 0u;
#endif
        void pickWorld(uint32_t priority)
        {
            for (uint32_t o = 0; o < 0x300u; o += 4u)
                put32(kPickSelf + o, 0u);
            put32(kPickSelf + 4u, kElems);
            put32(kPickSelf + 8u, kElems + 3u * 0x14u);
            // ring at +0xbc: 16 eight-byte records that match no key, index word +0x84
            for (uint32_t i = 0; i < 16u; ++i)
            {
                put32(kPickSelf + 0xbcu + i * 8u, 0xffff0000u + i);
                put32(kPickSelf + 0xbcu + i * 8u + 4u, 0u);
            }
            // the elements (0x14 bytes, sorted by their first word) with their record vectors (+8 / +0xc)
            const uint32_t keys[3] = {5u, 9u, 12u};
            for (uint32_t j = 0; j < 3u; ++j)
            {
                for (uint32_t o = 0; o < 0x14u; o += 4u)
                    put32(kElems + 0x14u * j + o, 0u);
                put32(kElems + 0x14u * j, keys[j]);
            }
            put32(kElems + 0x14u + 8u, kRecs);
            put32(kElems + 0x14u + 0xcu, kRecs + 2u * 0x18u);
            // record 0: one entry; record 1: no entries
            for (uint32_t o = 0; o < 0x30u; o += 4u)
                put32(kRecs + o, 0u);
            put32(kRecs, priority);
            put32(kRecs + 0xcu, kEntries);
            put32(kRecs + 0x10u, kEntries + kStride);
            put32(kRecs + 0x18u, 0x1357u);
            put32(kRecs + 0x18u + 0xcu, kEntries1);
            put32(kRecs + 0x18u + 0x10u, kEntries1);
            for (uint32_t o = 0; o < 0x40u; o += 4u)
                put32(kEntries + o, 0u);
            put32(kEntries, 0xe0u);
            put32(kEntries + 4u, 0xe4u);
            mem(kEntries)[kFlagsAt] = 2u;
            put32(kEntries + kCounterAt, 9u);
#if GA2_DISC_IS(EIGOU_1)
            mem(kEntries)[0x1c] = 3u;
            mem(kEntries)[0x1f] = 0u;
            put32(kData_Thresholds_C01799 + 4u, 4u);
            put32(kData_RngState_7fd890, 3u);
            put32(kData_RngState_7fd890 + 20u, 5u << 1);
            put32(kData_RngState_7fd890 + 24u, 7u << 1);
#else
            mem(kEntries)[0xd] = 3u;
            mem(kEntries)[0xe] = 0u;
            mem(kEntries)[0xf] = 2u;
            const int32_t table[6] = {0, 1, 1, 1, 2, 2};
            for (uint32_t i = 0; i < 6u; ++i)
                put32(kData_Table6_2e0260 + i * 4u, static_cast<uint32_t>(table[i]));
            put32(kData_RngState_7fd890, 0u);
            put32(kData_RngState_7fd890 + 8u, 5u << 1);
            put32(kData_RngState_7fd890 + 12u, 7u << 1);
#endif
        }
        std::vector<uint8_t> pickImage()
        {
            std::vector<uint8_t> all = bytes(kPickSelf, 0x300u);
            for (auto part : {bytes(kElems, 0x100u), bytes(kRecs, 0x100u), bytes(kEntries, 0x100u), bytes(kEntries1, 0x100u)})
                all.insert(all.end(), part.begin(), part.end());
            return all;
        }
    }

    int runW126ClaimPicked()
    {
        const int before = counters().failures;
        struct Case
        {
            const char *name;
            uint64_t key;
            int64_t index;
            uint32_t priority;
            uint64_t result; // 1 = the claimed entry's word +0x20 address
            bool claims;
        };
        const uint64_t kMinusOne = 0xffffffffffffffffull;
        const Case cases[] = {
            {"key not found", 7u, 0, 0x77u, kMinusOne, false},
            {"key upper bits ignored (element 0 has no records)", 0x100000000ull + 5u, 0, 0x77u, 0, false},
            {"negative index", 9u, -1, 0x77u, 0u, false},
            {"index equal to the count", 9u, 2, 0x77u, 0u, false},
            {"index with upper bits", 9u, 0x100000000ll, 0x77u, 0u, false},
            {"index of the empty record", 9u, 1, 0x77u, 0u, false},
            {"element without records", 12u, 0, 0x77u, 0u, false},
            {"claimed", 9u, 0, 0x77u, 1u, true},
            {"claimed, negative priority", 9u, 0, 0xffffff00u, 1u, true},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                pickWorld(c.priority);
                const std::vector<uint8_t> start = pickImage();
                std::vector<uint8_t> expected = start;
                const auto put = [&](uint32_t address, uint32_t base, uint32_t value) { std::memcpy(&expected[address - base], &value, 4); };
                const uint64_t t0 = 0xaaaaaaaa11112222ull, t1 = 0xbbbbbbbb33334444ull, t2 = 0xcccccccc55556666ull;
                bool claims = c.claims && c.index == 0 && (c.key & 0xffffffffu) == 9u;
                if (claims)
                {
                    // the pick: counter + 1 and the flag byte's bit 3 cleared; the claim fills table entry 0 (the first free one)
                    put(kEntries + kCounterAt, kEntries - 0x500u, 10u); // the image: self +0, elements +0x300, records +0x400, entries +0x500
                    const uint32_t entry = kPickSelf + 0x10u;
                    put(entry, kPickSelf, kEntries);
                    put(entry + 4u, kPickSelf, 1u);
                    put(entry + 0x10u, kPickSelf, 0xe4u);
                    put(entry + 0x14u, kPickSelf, static_cast<uint32_t>(c.key));
                    put(entry + 0x18u, kPickSelf, c.priority);
                    put(entry + 0x2cu, kPickSelf, static_cast<uint32_t>(t0));
                    put(entry + 0x30u, kPickSelf, static_cast<uint32_t>(t1));
                    put(entry + 0x34u, kPickSelf, static_cast<uint32_t>(t2));
                }
                const uint64_t expectResult = claims ? sx(kPickSelf + 0x30u) : c.result;
                const uint64_t got = invoke<&Game_ClaimPickedRecordByKey_C01811>(env, guest, kAddr_Game_ClaimPickedRecordByKey_C01811,
                                                                                 static_cast<uint64_t>(kPickSelf), c.key, kSel, c.index, t0, t1, t2);
                if (got != expectResult)
                    std::printf("t126 C01811 case '%s' result %llx expected %llx\n", c.name, static_cast<unsigned long long>(got),
                                static_cast<unsigned long long>(expectResult));
                GA2T_CHECK(got == expectResult);
                GA2T_CHECK(pickImage() == expected);
                if (claims)
                    GA2T_CHECK(get32(kStack - 0x50u) == c.priority);
                for (unsigned n = 0; n < 7u; ++n)
                    GA2T_CHECK(get64(kStack - 0x50u + 0x10u + 8u * n) == pattern(16u + n));
                GA2T_CHECK(get64(kStack - 0x50u + 0x48u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW126ClaimPicked);
}
GA2_END_DISC_NS
