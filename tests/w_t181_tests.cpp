// t181: the release functions (C01062, C01141, C01163, C01180, C01204, C01293, C03349, C03501, C03505, C03669, C04157).
// Expected values are read off the instruction listings of each disc. The nodes are observed in the pools they return to.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t40.h"
#include "w_t181_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t181test;
    using V = std::vector<uint32_t>;

    namespace
    {
        constexpr uint32_t kOwner181 = 0x00910000u, kChild181 = 0x00920000u, kTable181 = 0x00921000u;

        // ---------------------------------------------------------------- C01062
        void sceneCases181()
        {
            for (const bool guest : {true, false})
                for (uint32_t which = 0; which < 4u; ++which)
                {
                    Fixture f;
                    GA2T_CHECK(f.env.ok);
                    const uint32_t a = (which & 1u) ? 0x80001110u : 0u, b = (which == 0u || which == 2u) ? 0x2220u : 0u;
                    const uint32_t node = which < 2u ? cgNode(1u) : 0u;
                    put32(kSelf + 0x20u, kOwner181);
                    put32(kSelf + 0x24u, node);
                    put32(kSelf + 0x30u, 0x3030u);
                    put32(kSelf + 0x34u, a);
                    put32(kSelf + 0x38u, b);
                    put32(kSelf + 0x3cu, 0x3c3cu);
                    invoke<&Game_ReleaseSceneNodes_C01062>(f.env, guest, kAddr_Game_ReleaseSceneNodes_C01062, gptr<void>(kSelf));
                    V expect;
                    if (a)
                        expect.push_back(a);
                    if (b)
                        expect.push_back(b);
                    GA2T_CHECK(released() == expect);
                    GA2T_CHECK(freedCg() == (node ? V{node} : V{}));
                    GA2T_CHECK(get32(kSelf + 0x34u) == 0u && get32(kSelf + 0x38u) == 0u && get32(kSelf + 0x24u) == 0u);
                    GA2T_CHECK(get32(kSelf + 0x30u) == 0x3030u && get32(kSelf + 0x3cu) == 0x3c3cu &&
                               get32(kSelf + 0x20u) == kOwner181);
                    GA2T_CHECK(!guest || f.env.preserved());
                }
        }

        // ---------------------------------------------------------------- C01180, C01204
#if GA2_DISC_IS(EIGOU_1)
        void soundCases181()
        {
            for (const bool guest : {true, false})
            {
                Fixture f;
                put32(kSelf + 4u, kOwner181);
                put32(kSelf + 0x14u, cgNode(0u));
                V expect;
                for (uint32_t i = 0; i < 8u; ++i)
                {
                    const uint32_t a = i == 3u ? 0u : 0x3000u + i, b = i == 5u ? 0u : 0x4000u + i,
                                   c = (i & 1u) ? 0u : 0x80005000u + i;
                    put32(kSelf + 0x3cu + 8u * i, a);
                    put32(kSelf + 0x40u + 8u * i, b);
                    put32(kSelf + 0x7cu + 4u * i, c);
                    for (const uint32_t v : {a, b, c})
                        if (v)
                            expect.push_back(v);
                }
                put32(kSelf + 0x9cu, 0x9999u);
                invoke<&Game_ReleaseBgmPlayer_C01180>(f.env, guest, kAddr_Game_ReleaseBgmPlayer_C01180, gptr<void>(kSelf));
                GA2T_CHECK(released() == expect);
                GA2T_CHECK(freedCg() == V{kCgNodes});
                GA2T_CHECK(get32(kSelf + 0x3cu) == 0x3000u && get32(kSelf + 0x98u) == 0u && get32(kSelf + 0x7cu) == 0x80005000u &&
                           get32(kSelf + 0x14u) == kCgNodes);
                GA2T_CHECK(!guest || f.env.preserved());
            }
            for (const bool guest : {true, false})
                for (const bool full : {true, false})
                {
                    Fixture f;
                    const uint32_t before = heapUsed();
                    const uint32_t block = full ? heapTake(0x200u) : 0u;
                    GA2T_CHECK(!full || (block != 0u && heapUsed() != before));
                    put32(kSelf + 4u, kOwner181);
                    V expect;
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        const uint32_t node = full ? cgNode(i) : 0u;
                        put32(kSelf + 0x14u + 4u * i, node);
                        if (node)
                            expect.push_back(node);
                    }
                    put32(kSelf + 0x20u, 0x2020u);
                    put32(kSelf + 0x58u, block);
                    put32(kSelf + 0x5cu, 0x5c5cu);
                    invoke<&Game_ReleaseSoundTest_C01204>(f.env, guest, kAddr_Game_ReleaseSoundTest_C01204, gptr<void>(kSelf));
                    GA2T_CHECK(heapUsed() == before && freedCg() == expect && released().empty());
                    for (uint32_t offset : {0x14u, 0x18u, 0x1cu, 0x58u, 0x5cu})
                        GA2T_CHECK(get32(kSelf + offset) == 0u);
                    GA2T_CHECK(get32(kSelf + 0x20u) == 0x2020u);
                    GA2T_CHECK(!guest || f.env.preserved());
                }
        }
#endif

        // ---------------------------------------------------------------- C01163
        void omakeCases181()
        {
            for (const bool guest : {true, false})
                for (const int variant : {0, 1})
                {
                    Fixture f;
                    put32(kSelf + 4u, kOwner181);
                    for (uint32_t offset = 0x20u; offset < 0xa0u; offset += 4u)
                        put32(kSelf + offset, 0x7000u + offset);
                    put32(kSelf + 0x14u, cgNode(0u));
                    put32(kSelf + 0x18u, cgNode(1u));
                    V expect, cg{kCgNodes};
                    uint32_t childAt = 0u;
                    const auto take = [&](uint32_t offset) {
                        if (get32(kSelf + offset) != 0u)
                            expect.push_back(get32(kSelf + offset));
                    };
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
                    put32(kSelf + 0x74u, 0u);
                    put32(kSelf + 0x88u, 0u);
                    put32(kSelf + 0x40u, 0u);
                    for (uint32_t i = 0; i < 7u; ++i)
                    {
                        take(0x38u + 8u * i);
                        take(0x3cu + 8u * i);
                        take(0x70u + 4u * i);
                    }
#if GA2_DISC_IS(MUGEN_1)
                    childAt = 0x90u;
#endif
#elif GA2_DISC_IS(MUGEN_2)
                    put32(kSelf + 0x28u, 0u);
                    for (uint32_t i = 0; i < 2u; ++i)
                    {
                        take(0x20u + 8u * i);
                        take(0x24u + 8u * i);
                    }
#elif GA2_DISC_IS(EIGOU_1)
                    cg.push_back(kCgNodes + 0x40u);
                    put32(kSelf + 0x38u, 0u);
                    for (uint32_t i = 0; i < 5u; ++i)
                        take(0x34u + 4u * i);
                    take(0x70u);
                    childAt = 0x78u;
#else
                    put32(kSelf + 0x2cu, 0u);
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        take(0x24u + 8u * i);
                        take(0x28u + 8u * i);
                    }
                    childAt = 0x40u;
#endif
                    const int16_t adjust = variant ? -0x10 : 0x24;
                    if (childAt != 0u)
                    {
                        put32(kSelf + childAt, variant ? kChild181 : 0u);
                        put32(kChild181 + 0x24u, kTable181);
                        put16(kTable181 + 8u, static_cast<uint16_t>(adjust));
                        put32(kTable181 + 0xcu, stubAddress(0));
                    }
                    const uint32_t untouched = get32(kSelf + 0x9cu);
                    invoke<&Game_ReleaseOmakePage_C01163>(f.env, guest, kAddr_Game_ReleaseOmakePage_C01163, gptr<void>(kSelf));
                    GA2T_CHECK(released() == expect);
                    GA2T_CHECK(freedCg() == cg);
                    GA2T_CHECK(get32(kSelf + 0x9cu) == untouched);
                    if (childAt != 0u && variant)
                    {
                        GA2T_CHECK(stubs().seen.size() == 1u);
                        if (stubs().seen.size() == 1u)
                        {
                            const Seen &s = stubs().seen[0];
                            GA2T_CHECK(s.a0 == sx(kChild181 + 0x1cu + static_cast<uint32_t>(static_cast<int32_t>(adjust))) &&
                                       s.a1 == 3u);
#if GA2_DISC_IS(MUGEN_1)
                            GA2T_CHECK(s.sp == kStack - 0x30u - kCalloutGap);
                            GA2T_CHECK(!guest || (s.frame[0] == pattern(16) && s.frame[1] == pattern(17) &&
                                                  s.frame[2] == pattern(18) && s.frame[3] == pattern(19) && s.frame[4] == kReturn));
#else
                            GA2T_CHECK(s.sp == kStack - 0x20u - kCalloutGap);
                            GA2T_CHECK(!guest || (s.frame[0] == pattern(16) && s.frame[1] == pattern(17) &&
                                                  s.frame[2] == pattern(18) && s.frame[3] == kReturn));
#endif
                        }
                        GA2T_CHECK(get32(kSelf + childAt) == 0u);
                    }
                    else
                        GA2T_CHECK(stubs().seen.empty());
                    GA2T_CHECK(!guest || f.env.preserved());
                }
        }

        // ---------------------------------------------------------------- C01141
        void scoreCases181()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kCount = 0x40u, kArray = 0x64u, kMember = 0x98u, kStride = 0x9cu, kBlock = 0x58u;
            constexpr uint32_t kCg0 = 0x18u, kCg1 = 0x20u, kFixed = 0x24u, kFixedCount = 6u, kGrid = 0u, kSecond = 0u;
#else
            constexpr uint32_t kCg0 = 0x1cu, kCg1 = 0x24u, kFixed = 0x34u, kFixedCount = 10u;
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kCount = 0xc0u, kArray = 0xe8u, kMember = 0x9cu, kStride = 0xa0u, kBlock = 0xd8u, kGrid = 6u,
                               kSecond = 0x8cu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kCount = 0xe0u, kArray = 0x108u, kMember = 0xb8u, kStride = 0xbcu, kBlock = 0xf8u, kGrid = 8u,
                               kSecond = 0x9cu;
#else
            constexpr uint32_t kCount = 0xc0u, kArray = 0xe8u, kMember = 0xb4u, kStride = 0xb8u, kBlock = 0xd8u, kGrid = 6u,
                               kSecond = 0x8cu;
#endif
#endif
            for (const bool guest : {true, false})
                for (const int32_t count : {4, 0, -1})
                {
                    Fixture f;
                    const uint32_t before = heapUsed();
                    const bool full = count > 0;
                    const uint32_t array = full ? heapTake(4u * kStride) : 0u;
                    const uint32_t block = full ? heapTake(0x80u) : 0u;
                    put32(kSelf + 4u, kOwner181);
                    put32(kSelf + kCount, static_cast<uint32_t>(count));
                    put32(kSelf + kArray, array);
                    put32(kSelf + kBlock, block);
                    V expect, cg;
                    if (full)
                        for (uint32_t i = 0; i < 4u; ++i)
                        {
                            const uint32_t v = i == 1u ? 0u : 0x80006000u + i;
                            put32(array + kStride * i + kMember, v);
                            if (v)
                                expect.push_back(v);
                        }
                    put32(kSelf + kCg0, cgNode(0u));
                    put32(kSelf + kCg1, cgNode(1u));
                    cg = {kCgNodes, kCgNodes + 0x40u};
                    for (uint32_t i = 0; i < kFixedCount; ++i)
                    {
                        const uint32_t v = i == 2u ? 0u : 0x7000u + i;
                        put32(kSelf + kFixed + 4u * i, v);
                        if (v)
                            expect.push_back(v);
                    }
                    for (uint32_t row = 0; row < kGrid; ++row)
                        for (uint32_t j = 0; j < 2u; ++j)
                        {
                            const uint32_t k = 2u * row + j;
                            const uint32_t a = (k % 3u) == 1u ? 0u : 0x8000u + k, b = (k % 4u) == 2u ? 0u : 0x9000u + k;
                            put32(kSelf + 0x5cu + 8u * row + 4u * j, a);
                            put32(kSelf + kSecond + 8u * row + 4u * j, b);
                            for (const uint32_t v : {a, b})
                                if (v)
                                    expect.push_back(v);
                        }
                    invoke<&Game_ReleaseScorePage_C01141>(f.env, guest, kAddr_Game_ReleaseScorePage_C01141, gptr<void>(kSelf));
                    GA2T_CHECK(released() == expect);
                    GA2T_CHECK(freedCg() == cg);
                    GA2T_CHECK(heapUsed() == before);
                    GA2T_CHECK(get32(kSelf + kArray) == 0u && get32(kSelf + kBlock) == 0u);
                    GA2T_CHECK(get32(kSelf + kCount) == static_cast<uint32_t>(count) && get32(kSelf + kCg0) == kCgNodes);
                    GA2T_CHECK(get32(kSelf + kFixed) == 0x7000u);
                    for (uint32_t row = 0; row < kGrid; ++row)
                        for (uint32_t j = 0; j < 2u; ++j)
                            GA2T_CHECK(get32(kSelf + 0x5cu + 8u * row + 4u * j) == 0u &&
                                       get32(kSelf + kSecond + 8u * row + 4u * j) == 0u);
                    GA2T_CHECK(!guest || f.env.preserved());
                }
            // the count is read again after a release: put it on the word that receives the first released value
            {
                Fixture f;
                const uint32_t self = kPoolNodes + 8u - kCount;
                const uint32_t array = heapTake(4u * kStride);
                put32(self + 4u, kOwner181);
                put32(self + kCount, 4u);
                put32(self + kArray, array);
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(array + kStride * i + kMember, i == 0u ? 1u : 0x6100u + i);
                invoke<&Game_ReleaseScorePage_C01141>(f.env, false, kAddr_Game_ReleaseScorePage_C01141, gptr<void>(self));
                const V got = released();
                GA2T_CHECK(!got.empty() && got[0] == 1u);
                for (const uint32_t v : got)
                    GA2T_CHECK(v < 0x6100u || v > 0x6103u);
            }
        }

        // ---------------------------------------------------------------- C01293, C03505, C03669, C04157
        void smallCases181()
        {
            for (const bool guest : {true, false})
                for (uint32_t which = 0; which < 4u; ++which)
                {
                    { // C01293
                        Fixture f;
                        const uint32_t a = (which & 1u) ? cgNode(0u) : 0u, b = (which & 2u) ? cgNode(1u) : 0u;
                        put32(kSelf, kOwner181);
                        put32(kSelf + 4u, a);
                        put32(kSelf + 8u, b);
                        put32(kSelf + 0xcu, 0xccccu);
                        invoke<&Game_ReleaseNodePair_C01293>(f.env, guest, kAddr_Game_ReleaseNodePair_C01293, gptr<void>(kSelf));
                        V cg;
                        if (a)
                            cg.push_back(a);
                        if (b)
                            cg.push_back(b);
                        GA2T_CHECK(freedCg() == cg && get32(kSelf + 4u) == 0u && get32(kSelf + 8u) == 0u);
                        GA2T_CHECK(get32(kSelf) == kOwner181 && get32(kSelf + 0xcu) == 0xccccu);
                        GA2T_CHECK(!guest || f.env.preserved());
                    }
                }
            for (const bool guest : {true, false})
                for (const bool set : {true, false})
                {
                    { // C03505
                        Fixture f;
                        const uint32_t node = set ? cgNode(2u) : 0u;
                        put32(kSelf, kOwner181);
                        put32(kOwner181 + 0x48u, 0x00911000u);
                        put32(kSelf + 4u, 0x44u);
                        put32(kSelf + 0x18u, 0x1818u);
                        put32(kSelf + 0x1cu, 0x1cu);
                        put32(kSelf + 0x20u, 0x20u);
                        put32(kSelf + 0x24u, node);
                        put32(kSelf + 0x28u, 0x2828u);
                        invoke<&Game_ResetMatEffect_C03505>(f.env, guest, kAddr_Game_ResetMatEffect_C03505, gptr<void>(kSelf));
                        GA2T_CHECK(freedCg() == (set ? V{node} : V{}));
                        GA2T_CHECK(get32(kSelf + 4u) == 0u && get32(kSelf + 0x1cu) == 0u && get32(kSelf + 0x20u) == 0xffffffffu &&
                                   get32(kSelf + 0x24u) == 0u);
                        GA2T_CHECK(get32(kSelf) == kOwner181 && get32(kSelf + 0x18u) == 0x1818u && get32(kSelf + 0x28u) == 0x2828u);
                        GA2T_CHECK(!guest || f.env.preserved());
                    }
                    { // C03669
                        Fixture f;
                        const uint32_t node = set ? cgNode(3u) : 0u;
                        put32(kSelf + 0x48u, kOwner181);
                        put32(kSelf + 0x4cu, node);
                        put32(kSelf + 0x50u, 0x5050u);
                        invoke<&Game_ReleaseInfoWinNode_C03669>(f.env, guest, kAddr_Game_ReleaseInfoWinNode_C03669,
                                                                gptr<void>(kSelf));
                        GA2T_CHECK(freedCg() == (set ? V{node} : V{}) && get32(kSelf + 0x4cu) == 0u);
                        GA2T_CHECK(get32(kSelf + 0x48u) == kOwner181 && get32(kSelf + 0x50u) == 0x5050u);
                        GA2T_CHECK(!guest || f.env.preserved());
                    }
                    { // C04157
                        Fixture f;
                        V expect, cg;
                        put32(kSelf + 0x48u, kOwner181);
                        for (uint32_t i = 0; i < 2u; ++i)
                        {
                            const uint32_t node = (set || i == 1u) ? cgNode(i) : 0u;
                            put32(kSelf + 0x4cu + 4u * i, node);
                            if (node)
                                cg.push_back(node);
                        }
                        for (uint32_t i = 0; i < 10u; ++i)
                        {
                            const uint32_t v = (i % 3u) == (set ? 1u : 0u) ? 0u : 0x80002000u + i;
                            put32(kSelf + 0x8cu + 4u * i, v);
                            if (v)
                                expect.push_back(v);
                        }
                        put32(kSelf + 0xb4u, 0xb4b4u);
                        invoke<&Game_ReleaseRmbPhase_C04157>(f.env, guest, kAddr_Game_ReleaseRmbPhase_C04157, gptr<void>(kSelf));
                        GA2T_CHECK(released() == expect && freedCg() == cg);
                        GA2T_CHECK(get32(kSelf + 0x90u) == (set ? 0u : 0x80002001u) && get32(kSelf + 0x50u) == kCgNodes + 0x40u);
                        GA2T_CHECK(!guest || f.env.preserved());
                    }
                }
        }

        // ---------------------------------------------------------------- C03501
        void effectCases181()
        {
            for (const bool guest : {true, false})
                for (const int32_t count : {3, 0, -2})
                {
                    uint64_t direct = 0u, got = 0u;
                    {
                        Fixture f;
                        const uint32_t self = heapTake(0x100u);
                        direct = C00024(gptr<void>(kData_Heap_t181), gptr<void>(self), kData_Str_File_C03501, 0x31u);
                    }
                    Fixture f;
                    const uint32_t before = heapUsed();
                    const uint32_t self = heapTake(0x100u);
                    put32(self + 8u, static_cast<uint32_t>(count));
                    V cg;
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        const uint32_t node = i == 1u ? 0u : cgNode(i);
                        put32(self + 0x14u + 0xcu * i, node);
                        if (node && static_cast<int32_t>(i) < count)
                            cg.push_back(node);
                    }
                    got = invoke<&Game_ReleaseAdvEffect_C03501>(f.env, guest, kAddr_Game_ReleaseAdvEffect_C03501, gptr<void>(self),
                                                                gptr<void>(kOwner181));
                    GA2T_CHECK(freedCg() == cg && heapUsed() == before && got == direct);
                    GA2T_CHECK(!guest || f.env.preserved());
                }
            // the count is read again after a release: the unlink of the first node writes 0 over it
            {
                Fixture f;
                const uint32_t self = heapTake(0x100u);
                put32(self + 8u, 3u);
                const uint32_t first = cgNode(0u), second = cgNode(1u);
                put32(first, 0u);
                put32(first + 4u, self + 8u);
                put32(self + 0x14u, first);
                put32(self + 0x20u, second);
                invoke<&Game_ReleaseAdvEffect_C03501>(f.env, false, kAddr_Game_ReleaseAdvEffect_C03501, gptr<void>(self),
                                                      gptr<void>(kOwner181));
                GA2T_CHECK(freedCg() == V{first});
            }
        }

        // ---------------------------------------------------------------- C03349
        void bgModelCases181()
        {
            constexpr uint32_t kHolder = 0x00930000u, kTree = 0x00930400u, kHeader = 0x00930800u, kModel = 0x00931000u,
                               kModelTable = 0x00931800u, kAnim = 0x00932000u, kRecord = 0x00932800u;
            enum { kNone, kVirtual, kInTree };
            for (const bool guest : {true, false})
                for (const int kind : {kNone, kVirtual, kInTree})
                    for (const bool extras : {true, false})
                    {
                        Fixture f;
                        const uint32_t before = heapUsed();
                        const uint32_t node = extras ? cgNode(0u) : 0u;
                        const uint32_t buffer = (extras && kind == kInTree) ? heapTake(0x100u) : 0u;
                        const uint32_t anim = extras ? kAnim : 0u;
                        const uint32_t model = kind == kNone ? 0u : kModel;
                        const int16_t adjust = extras ? -8 : 0x14;
                        put32(kModel + 8u, kModelTable);
                        put16(kModelTable + 8u, static_cast<uint16_t>(adjust));
                        put32(kModelTable + 0xcu, stubAddress(0));
                        put32(kAnim + 0x10u, kRecord);
                        put32(kRecord, 0x00121234u);
                        put32(kRecord + 8u, stubAddress(1));
                        put32(kData_Ptr_Holder_C03349, kHolder);
                        put32(kHolder + 4u, kTree);
                        std::memset(mem(kTree), 0, 0x20u);
                        std::memset(mem(kHeader), 0, 0x20u);
                        put32(kTree + 8u, kHeader);
                        uint32_t entry = 0u;
                        if (kind == kInTree)
                        {
                            entry = heapTake(0x60u);
                            for (uint32_t o = 0; o < 0x60u; o += 4u)
                                put32(entry + o, 0u);
                            put32(entry, 1u);
                            put32(entry + 4u, kHeader);
                            put32(entry + 0x58u, model);
                            put32(kHeader + 4u, entry);
                            put32(kHeader + 8u, entry);
                            put32(kHeader + 0xcu, entry);
                            put32(kTree + 0xcu, 1u);
                        }
                        else
                        {
                            put32(kHeader + 8u, kHeader);
                            put32(kHeader + 0xcu, kHeader);
                        }
                        // bit 0 selects the tree path; the other bits stay
                        put32(kSelf + 0x50u, kind == kInTree ? 0x105u : 0x104u);
                        put32(kSelf + 0x54u, 0x5454u);
                        put32(kSelf + 0x58u, model);
                        put32(kSelf + 0x5cu, buffer);
                        put32(kSelf + 0x60u, anim);
                        put32(kSelf + 0x64u, kOwner181);
                        put32(kSelf + 0x68u, node);
                        invoke<&Game_ReleaseBgModel_C03349>(f.env, guest, kAddr_Game_ReleaseBgModel_C03349, gptr<void>(kSelf));
                        GA2T_CHECK(freedCg() == (node ? V{node} : V{}));
                        GA2T_CHECK(heapUsed() == before);
                        GA2T_CHECK(get32(kSelf + 0x50u) == 0x104u && get32(kSelf + 0x54u) == 0x5454u);
                        for (uint32_t offset : {0x58u, 0x5cu, 0x60u, 0x64u})
                            GA2T_CHECK(get32(kSelf + offset) == 0u);
                        GA2T_CHECK(get32(kSelf + 0x68u) == node);
                        const size_t calls = (model ? 1u : 0u) + (anim ? 1u : 0u);
                        GA2T_CHECK(stubs().seen.size() == calls);
                        if (stubs().seen.size() == calls && model)
                        {
                            const Seen &s = stubs().seen[0];
                            GA2T_CHECK(s.stub == 0u && s.a0 == sx(kModel + static_cast<uint32_t>(static_cast<int32_t>(adjust))) &&
                                       s.a1 == 3u);
                            if (kind == kVirtual)
                            {
                                GA2T_CHECK(s.sp == kStack - 0x10u - kCalloutGap);
                                GA2T_CHECK(!guest || (s.frame[0] == pattern(16) && s.frame[1] == kReturn));
                            }
                            else // C00431 (0x10) and C06162 (0x80) below the frame
                                GA2T_CHECK(s.sp == kStack - 0x10u - 0x10u - 0x80u - kCalloutGap);
                        }
                        if (stubs().seen.size() == calls && anim)
                        {
                            const Seen &s = stubs().seen[calls - 1u];
                            GA2T_CHECK(s.stub == 1u && s.a0 == 0x00121234u && s.a1 == kAnim && s.a3 == 0x204u);
                        }
                        if (kind == kInTree)
                            GA2T_CHECK(get32(kTree + 0xcu) == 0u && get32(kHeader + 4u) == 0u);
                        GA2T_CHECK(!guest || f.env.preserved());
                    }
        }
    }

    int runW181Release()
    {
        const int before = counters().failures;
        sceneCases181();
#if GA2_DISC_IS(EIGOU_1)
        soundCases181();
#endif
        omakeCases181();
        scoreCases181();
        smallCases181();
        effectCases181();
        bgModelCases181();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW181Release);
}
GA2_END_DISC_NS
