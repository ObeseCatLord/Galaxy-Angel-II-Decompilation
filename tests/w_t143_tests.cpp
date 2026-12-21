// t143: art-free tests of the common/game/axl/sdk natives of slice t143: the child dispatchers C00364..C00366, the tail forwarder
// C00899, the angle routine C00763, the node routines C02990 and C00776, the hash taker C04469, the view row builder C04744 and
// _sdrCB (C05238). Indirect calls go to the stub handlers of w_t115_support.h (registered in the test function table at addresses
// with no function). Every case runs as a guest entry (the real call-in thunk) and as a C++ call. Expected values come from the
// listings; where a native tail-calls or calls other natives on guest memory, the expected memory is that of running those natives
// by hand in the listing's order on an identical image.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t112.h"
#include "ga2/data_addr_wave_t143.h"
#include "w_t115_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        uint32_t sx32(uint32_t v) { return v; }
        uint64_t sext(int32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(v)); }
        std::vector<uint8_t> image(uint32_t at, uint32_t size) { return std::vector<uint8_t>(mem(at), mem(at) + size); }

        // ----------------------------------------------------------------------------------------------- C00364..C00366
        constexpr uint32_t kSelf = 0x00900400u, kChild = 0x00910000u, kVt = 0x00920000u, kTable = 0x00930000u;

        struct Slot
        {
            bool present = true;
            int16_t adjust = 0;
        };
        struct DCase
        {
            Slot slots[16];
            uint32_t flag40 = 0, flag4c = 0;
            int32_t index = 0;
            uint32_t word = 0x00AA55AAu;
            std::vector<uint64_t> answers;
        };

        template <auto Fn>
        void dispatchRun(const DCase &c, bool guest, uint32_t entry, uint32_t offset)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            for (unsigned i = 0; i < 16; ++i)
            {
                put32(kSelf + i * 4u, c.slots[i].present ? kChild + i * 0x40u : 0u);
                if (!c.slots[i].present)
                    continue;
                put32(kChild + i * 0x40u, kVt + i * 0x40u);
                put16(kVt + i * 0x40u + offset, static_cast<uint16_t>(c.slots[i].adjust));
                put32(kVt + i * 0x40u + offset + 4u, stubAddress(0));
            }
            put32(kSelf + 0x40u, c.flag40);
            put32(kSelf + 0x4cu, c.flag4c);
            put32(kSelf + 0x48u, kTable);
            put32(kTable + (static_cast<uint32_t>(c.index) << 2), c.word);
            stubs().results[0] = c.answers;
            const uint64_t got = invoke<Fn>(env, guest, entry, gptr<void>(kSelf), c.index);
            // expected, from the listing
            int32_t want = 0;
            std::vector<std::pair<uint32_t, uint64_t>> calls;
            if (c.word != 0u && c.flag40 == 0u)
            {
                uint64_t arg = sext(static_cast<int32_t>(c.word));
                if (c.flag4c == 0u)
                    arg &= 0xFFFFFFFFFF00FFFFull;
                std::vector<uint64_t> answers = c.answers;
                for (unsigned i = 0; i < 16; ++i)
                    if (c.slots[i].present)
                    {
                        calls.push_back({kChild + i * 0x40u + static_cast<uint32_t>(static_cast<int32_t>(c.slots[i].adjust)), arg});
                        const size_t n = calls.size() - 1;
                        if (n < answers.size() && answers[n] != 0u)
                            want = 1;
                    }
            }
            GA2T_CHECK(static_cast<int32_t>(got) == want);
            GA2T_CHECK(got == sext(want));
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == calls.size());
            for (size_t i = 0; i < seen.size() && i < calls.size(); ++i)
            {
                GA2T_CHECK(static_cast<uint32_t>(seen[i].a0) == calls[i].first);
                GA2T_CHECK(seen[i].a1 == calls[i].second);
                GA2T_CHECK(static_cast<uint32_t>(seen[i].sp) == kStack - 0x40u - kCalloutGap);
                for (unsigned r = 0; r < 6; ++r)
                    GA2T_CHECK(seen[i].frame[r] == pattern(16u + r));
                GA2T_CHECK(seen[i].frame[6] == kReturn);
            }
            // the frame stays written
            for (unsigned r = 0; r < 6; ++r)
                GA2T_CHECK(get64(kStack - 0x40u + r * 8u) == pattern(16u + r));
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(env.preserved());
            GA2T_CHECK(!guest || env.ctx.pc == kReturn);
        }

        template <auto Fn>
        void dispatchCases(uint32_t entry, uint32_t offset)
        {
            const int16_t adjusts[16] = {0x10, -0x20, 0x7fff, -0x8000, 0, 8, -8, 0x100, -0x100, 0x30, -1, 1, 0x40, -0x40, 0x7ff0, -0x7ff0};
            auto base = [&]() {
                DCase c;
                for (unsigned i = 0; i < 16; ++i)
                    c.slots[i].adjust = adjusts[i];
                return c;
            };
            for (bool guest : {true, false})
            {
                for (const uint32_t flag : {1u, 0x80000000u})
                {
                    DCase c = base();
                    c.flag40 = flag;
                    c.answers = {1, 1};
                    dispatchRun<Fn>(c, guest, entry, offset);
                }
                {
                    DCase c = base(); // +0x4c zero: byte 2 cleared; nobody answers
                    dispatchRun<Fn>(c, guest, entry, offset);
                }
                for (const uint32_t flag4c : {1u, 0x80000000u})
                {
                    DCase c = base(); // argument unchanged (negative word); one answer with a zero low word
                    c.flag4c = flag4c;
                    c.word = 0xFF55AAEEu;
                    c.answers.assign(16, 0);
                    c.answers[5] = 0x0000000100000000ull;
                    dispatchRun<Fn>(c, guest, entry, offset);
                }
                {
                    DCase c = base(); // some slots empty, the last answers
                    for (unsigned i : {0u, 3u, 4u, 9u})
                        c.slots[i].present = false;
                    c.word = 0x80000001u;
                    c.answers.assign(12, 0);
                    c.answers[11] = 0x80000000ull;
                    dispatchRun<Fn>(c, guest, entry, offset);
                }
                {
                    DCase c = base(); // no child at all
                    for (auto &s : c.slots)
                        s.present = false;
                    dispatchRun<Fn>(c, guest, entry, offset);
                }
                for (const int32_t index : {0, 5, 0x40000002, -1})
                {
                    DCase c = base(); // a zero table word gives 0 (also with answers ready)
                    c.index = index;
                    c.word = 0;
                    c.answers = {1, 1, 1};
                    dispatchRun<Fn>(c, guest, entry, offset);
                }
                for (const int32_t index : {1, 5, 0x40000002, -1, -3})
                {
                    DCase c = base(); // the index shifted as 32 bits; the last child answers
                    c.index = index;
                    c.word = 0x8055AABBu;
                    c.answers.assign(16, 0);
                    c.answers[15] = 1;
                    dispatchRun<Fn>(c, guest, entry, offset);
                }
            }
        }
    }

    int runW143ChildDispatchers()
    {
        const int before = counters().failures;
        dispatchCases<&Common_AnyChildVfn28ByIndex_C00364>(kAddr_Common_AnyChildVfn28ByIndex_C00364, 0x28u);
        dispatchCases<&Common_AnyChildVfn30ByIndex_C00365>(kAddr_Common_AnyChildVfn30ByIndex_C00365, 0x30u);
        dispatchCases<&Common_AnyChildVfn38ByIndex_C00366>(kAddr_Common_AnyChildVfn38ByIndex_C00366, 0x38u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW143ChildDispatchers);

    // ------------------------------------------------------------------------------------------------------- C00899
    namespace
    {
        constexpr uint32_t kKeyTable = 0x00a00000u, kHolder = 0x00900800u, kObject = 0x00900a00u, kObjVt = 0x00900c00u,
                           kListA = 0x00900e00u, kListB = 0x00900e40u;

        void keyedCase(bool guest, uint32_t keyWord, bool stale)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            std::memset(mem(kKeyTable), 0, 0x1900u);
            put32(kData_Ptr_KeyedSlotTable_C00855, kKeyTable);
            const uint32_t slot = keyWord & 0x1ffu;
            put32(kKeyTable + 0x82cu + slot * 4u, stale ? keyWord ^ 0x200u : keyWord);
            put32(kKeyTable + 0x2cu + slot * 4u, kObject);
            put32(kKeyTable + 0x28u, 0x1234u);       // free head
            put32(kKeyTable + 0x182cu, 3u);         // free count
            put32(kHolder + 0xCu, keyWord);
            put32(kObject, kObjVt);
            put32(kObject + 4u, kListA);
            put32(kObject + 8u, kListB);
            put16(kObjVt + 0x18u, static_cast<uint16_t>(-0x10));
            put32(kObjVt + 0x1cu, stubAddress(0));
            stubs().results[0] = {0};
            const uint64_t got = invoke<&Common_ReleaseKeyedSlotOfWordC_C00899>(env, guest, kAddr_Common_ReleaseKeyedSlotOfWordC_C00899,
                                                                                 static_cast<uint64_t>(0x1122334455667788ull),
                                                                                 gptr<void>(kHolder));
            const auto &seen = stubs().seen;
            if (stale)
            {
                GA2T_CHECK(static_cast<uint32_t>(got) == 0u);
                GA2T_CHECK(seen.empty());
                GA2T_CHECK(get32(kKeyTable + 0x82cu + slot * 4u) == (keyWord ^ 0x200u));
            }
            else
            {
                GA2T_CHECK(static_cast<uint32_t>(got) == 1u);
                GA2T_CHECK(seen.size() == 1u);
                if (!seen.empty())
                {
                    GA2T_CHECK(static_cast<uint32_t>(seen[0].a0) == kObject - 0x10u);
                    GA2T_CHECK(seen[0].a1 == 3u);
                }
                const uint32_t generation = keyWord >> 9;
                const uint32_t successor = generation != 0x7fffffu ? generation + 1u : 1u;
                GA2T_CHECK(get32(kKeyTable + 0x82cu + slot * 4u) == ((successor << 9) | slot));
                GA2T_CHECK(get32(kKeyTable + 0x2cu + slot * 4u) == 0x1234u);
                GA2T_CHECK(get32(kKeyTable + 0x182cu) == 4u);
                GA2T_CHECK(get32(kKeyTable + 0x102cu + 3u * 4u) == slot);
            }
            GA2T_CHECK(env.preserved());
            GA2T_CHECK(get(env.ctx, 29u) == kStack);
        }
    }

    int runW143TailForwarder()
    {
        const int before = counters().failures;
        for (bool guest : {true, false})
            for (const uint32_t key : {0x00000a05u, 0x80000a05u, 0xFFFFFE05u, 0xFFFFFFFFu})
                for (bool stale : {false, true})
                    keyedCase(guest, key, stale);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW143TailForwarder);
}
GA2_END_DISC_NS
