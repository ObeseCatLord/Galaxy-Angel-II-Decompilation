// t140: art-free test of C02839 (Game_ClaimKeyedItemFromScriptByte0_C02839, src/game/w_t140_game.cpp). Runs as a guest entry (call-in
// thunk) and as a C++ call. World: the table of C01730 (three entries in use, released through stub 0, which proves the call ran), the
// keyed table of C01724 (the claim and its idx store into the object the global word of C02839 names), and a script object whose byte
// (signed, at +2 of the block the word +8 of the object *self points to names) and table word 0 (block + 4) are the claim's idx / sub.
// Expected values come from the listings of the callees (as tests/w_t131_game_tests.cpp), not from calling the native twice.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t127.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t140.h"
#include "w_t128_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        constexpr uint32_t kRecord = 0x00940000u;
        constexpr uint32_t kKSelf = 0x00900000u, kKRecs = 0x00970000u, kKElems = 0x00980000u, kKItems = 0x00990000u;
        constexpr uint32_t kObject = 0x00b00000u, kScript = 0x00a00000u, kInner = 0x00a01000u, kBlock = 0x00a02000u;
        constexpr uint32_t kRel = kKSelf; // C01730's table and C01724's keyed table are the same global word (all five discs)
        static_assert(kData_Ptr_C01730_Table_t127 == kData_Ptr_C01724_Table_t131, "one table object");
        constexpr uint32_t kKeys[3] = {0u, 5u, 0xFu};
        constexpr unsigned kElemCount[3] = {2u, 3u, 1u};
        constexpr unsigned kItemCount[3][3] = {{1u, 2u, 0u}, {2u, 1u, 3u}, {2u, 0u, 0u}};
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kDiscKey = 0xFu, kStoreAt = 0x6ACu;
        constexpr unsigned kDiscRec = 2u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kDiscKey = 0u, kStoreAt = 0xC70u;
        constexpr unsigned kDiscRec = 0u;
#else
        constexpr uint32_t kDiscKey = 0u, kStoreAt = 0xB04u;
        constexpr unsigned kDiscRec = 0u;
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kItemSize = 0x24u;
        constexpr bool kIsC06828 = false;
#else
        constexpr uint32_t kItemSize = 0x20u;
        constexpr bool kIsC06828 = true;
#endif
        std::vector<uint8_t> bytes(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        uint32_t priorityOf(unsigned r, unsigned e) { return r == 2u ? 0xfffffff0u : 0x40u * r + e + 0x11u; }
        uint32_t itemAddr(unsigned r, unsigned e, unsigned i) { return kKItems + 0x10000u * r + 0x1000u * e + kItemSize * i; }

        void buildKeyed()
        {
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kKSelf + o, 0u);
            put32(kKSelf + 4u, kKRecs);
            put32(kKSelf + 8u, kKRecs + 3u * 0x14u);
            for (unsigned r = 0; r < 3u; ++r)
            {
                const uint32_t rec = kKRecs + 0x14u * r;
                const uint32_t elems = kKElems + 0x1000u * r;
                put32(rec, kKeys[r]);
                put32(rec + 4u, 0x1000u + r);
                put32(rec + 8u, elems);
                put32(rec + 0xcu, elems + 0x18u * kElemCount[r]);
                for (unsigned e = 0; e < kElemCount[r]; ++e)
                {
                    const uint32_t el = elems + 0x18u * e;
                    put32(el, priorityOf(r, e));
                    put32(el + 0xcu, itemAddr(r, e, 0u));
                    put32(el + 0x10u, itemAddr(r, e, kItemCount[r][e]));
                    for (unsigned i = 0; i < kItemCount[r][e]; ++i)
                        put32(itemAddr(r, e, i) + 4u, 0x7000u + 0x100u * r + 0x10u * e + i);
                }
            }
        }
        struct Expect
        {
            bool claim = false;
            uint64_t v0 = 0u;
            uint32_t item = 0u, id = 0u, priority = 0u;
        };
        // the claim callees' rules (idx and sub as whole 64-bit registers: here the sign-extended byte and word)
        Expect expectFor(int64_t idx, int64_t sub)
        {
            Expect x;
            const unsigned r = kDiscRec;
            const int64_t count = kElemCount[r];
            if (idx < 0)
            {
                x.v0 = kIsC06828 ? static_cast<uint64_t>(count) : 0u;
                return x;
            }
            if (!(idx < count))
                return x;
            if (sub < 0)
            {
                x.v0 = kIsC06828 ? sext32(static_cast<uint32_t>(idx) * 24u) : 0u;
                return x;
            }
            const int64_t items = kItemCount[r][idx];
            if (!(static_cast<uint64_t>(sub) < static_cast<uint64_t>(items)))
                return x;
            x.claim = true;
            x.item = itemAddr(r, static_cast<unsigned>(idx), static_cast<unsigned>(sub));
            x.id = 0x7000u + 0x100u * r + 0x10u * static_cast<uint32_t>(idx) + static_cast<uint32_t>(sub);
            x.priority = priorityOf(r, static_cast<unsigned>(idx));
            return x;
        }
    }

    int runW140ClaimKeyedItemFromScript()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const int8_t byteValues[] = {0, 1, 2, 3, -1, 127, -128};
        const uint32_t wordValues[] = {0u, 1u, 2u, 3u, 0x80000000u, 0xffffffffu, 0x7fffffffu};
        for (bool guest : {true, false})
            for (int8_t b : byteValues)
                for (uint32_t w : wordValues)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    buildKeyed();
                    put32(kData_Ptr_C01724_Table_t131, kKSelf);
                    // C01730's table (the same object): three entries in use (record, first word nonzero), the release callback is stub 0
                    put32(kData_Ptr_C01730_Table_t127, kRel);
                    put32(kRel + 0x144u, stubAddress(0));
                    put32(kRel + 0x148u, 0xcafe0148u);
                    for (uint32_t n = 0; n < 4u; ++n)
                    {
                        const uint32_t e = kRel + 0x38u * n;
                        put32(e + 0x10u, kRecord + 0x40u * n);
                        put32(e + 0x14u, 1u);
                        put32(e + 0x18u, 0x18181818u);
                        put32(e + 0x1cu, 0x00000a00u + n);
                        put32(e + 0x2cu, 0u);
                        put32(e + 0x20u, 0x80000030u + n);
                    }
                    stubs().results[0] = {1u, 2u, 3u};
                    // the object C02839's global names (a word 4 bytes below the table word)
                    put32(kData_Ptr_C02839_Global_t140, kObject);
                    for (uint32_t o = 0; o < 0x1000u; o += 4u)
                        put32(kObject + o, 0x6c6c0000u + o);
                    // the script object: *self = kInner, [kInner + 8] = kBlock, byte at kBlock + 2, word at kBlock + 4
                    put32(kScript, kInner);
                    put32(kInner + 8u, kBlock);
                    mem(kBlock + 2u)[0] = static_cast<uint8_t>(b);
                    put32(kBlock + 4u, w);
                    const std::vector<uint8_t> objectBefore = bytes(kObject, 0x1000u);
                    const std::vector<uint8_t> scriptBefore = bytes(kScript, 0x3000u);
                    const uint64_t got = invoke<&Game_ClaimKeyedItemFromScriptByte0_C02839>(env, guest, kAddr_Game_ClaimKeyedItemFromScriptByte0_C02839,
                                                                                            gptr<void>(kScript));
                    GA2T_CHECK(got == 1u);
                    // C01730: entries 0 .. 2 released through the stub
                    const auto &seen = stubs().seen;
                    GA2T_CHECK(seen.size() == 3u);
                    for (uint32_t n = 0; n < 3u && n < seen.size(); ++n)
                    {
                        GA2T_CHECK(seen[n].a1 == 3u && seen[n].a2 == sext32(0x00000a00u + n) && seen[n].a3 == sext32(0x80000030u + n));
                        if (n > 0u) // entry 0 may be claimed again afterwards
                            GA2T_CHECK(get32(kRel + 0x38u * n + 0x10u) == 0u);
                    }
                    // C01724 with idx = the signed byte, sub = the sign-extended word
                    const Expect x = expectFor(static_cast<int64_t>(b), static_cast<int32_t>(w));
                    const uint32_t entry = kKSelf + 0x10u;
                    if (x.claim)
                    {
                        GA2T_CHECK(get32(entry) == x.item && get32(entry + 4u) == 1u && get32(entry + 8u) == 0u);
                        GA2T_CHECK(get32(entry + 0x10u) == x.id && get32(entry + 0x14u) == kDiscKey && get32(entry + 0x18u) == x.priority);
                    }
                    else
                    {
                        // no claim: the released entry 0 stays free (record words +0 .. +8 clear)
                        for (uint32_t o = 0; o < 0xcu; o += 4u)
                            GA2T_CHECK(get32(entry + o) == 0u);
                    }
                    std::vector<uint8_t> objectAfter = objectBefore;
                    const uint32_t low = static_cast<uint32_t>(static_cast<int32_t>(b));
                    std::memcpy(&objectAfter[kStoreAt], &low, 4);
                    GA2T_CHECK(bytes(kObject, 0x1000u) == objectAfter);
                    GA2T_CHECK(bytes(kScript, 0x3000u) == scriptBefore);
                    // frames: C02839's 0x20 at the top (s0 +0, s1 +8, s2 +0x10, ra +0x18); the callees ran below it
                    GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) &&
                               get64(kStack - 0x10u) == pattern(18) && get64(kStack - 8u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW140ClaimKeyedItemFromScript);
}
GA2_END_DISC_NS
