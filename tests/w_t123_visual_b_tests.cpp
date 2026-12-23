// t123: art-free test of C02211 (Game_StepSceneObjectVisual_C02211, mugen-1, eigou-1, eigou-2). The sub-object's vtable slots go to
// stubs (tests/w_t115_support.h; the slots 0x68 / 0x60 / 0x78 + 0x40 + 0x48 / 0x20 are stubs 0 / 1 / 2 / 3) that hand out the addresses
// of words in synthetic guest memory. The expected effects come from a second, structured transcription of the instruction listing in
// this file (nested ifs instead of the labels of the native), run on an identical state and compared as memory images and as the
// sequence of stub calls (stub, this pointer, f12); the cases are chosen to reach every branch of the listing.
#include "ga2gen.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t30.h"
#include "ga2/vu0.h"
#include "w_t115_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;
    namespace vu0 = ::ga2::vu0;

    namespace
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSubW = 0x764u, kLimW = 0x208u, kShowW = 0x3ECu, kCopyA = 0x930u, kCopyB = 0x934u, kM1 = 0x8B0u, kM0 = 0x870u,
                           kVis = 0x938u, kPlanes = 0x93Cu, kRange = 0x7FCu, kModeW = 0x720u, kGMode = 0x4F0u, kGSlot = 0x5FCu, kKind = 0x14u,
                           kPlaneLimit = 0x7C0u;
        constexpr bool kEigou1 = true;
        constexpr uint32_t kBlend = 0x768u;
#else
        constexpr uint32_t kSubW = 0x684u, kLimW = 0x204u, kShowW = 0x3BCu, kCopyA = 0x840u, kCopyB = 0x844u, kM1 = 0x7C0u, kM0 = 0x780u,
                           kVis = 0x848u, kPlanes = 0x84Cu, kRange = 0x71Cu, kModeW = 0x648u, kGMode = 0x450u, kGSlot = 0x554u, kKind = 0xAu,
                           kPlaneLimit = 0x6E0u;
        constexpr bool kEigou1 = false;
        constexpr uint32_t kBlend = 0x6A4u;
#endif
        constexpr uint32_t kSelf = 0x00900000u, kSub = 0x00901000u, kVt = 0x00902000u, kGame = 0x00910000u, kHolder = 0x00911000u,
                           kTable = 0x00912000u, kPositions = 0x00913000u, kAlpha = 0x00920000u, kFlag = 0x00920010u, kW40 = 0x00920020u,
                           kW48 = 0x00920030u, kDest = 0x00920100u, kMatB = 0x00920200u, kMatC = 0x00920300u;
        constexpr uint32_t kOne = 0x3f800000u;

        struct Case
        {
            uint32_t w168, w16c, wLim, wShow, w160, wMode, wRange, wVis, wPlanes, wCopyA, wCopyB;
            float w1d8;
            uint32_t gMode, gAux, gSlot, g55c;
            float distance, alpha, planeLimit;
            uint32_t blend5f4;
        };

        void setup(const Case &c)
        {
            put32(kData_GameObjPtr_2cca6c_t30, kGame);
            put32(kData_Ptr_2b6640_t106, kHolder);
            put32(kSelf + kSubW, kSub);
            vtableSlot(kSub, kVt, 0x68u, 0x10, stubAddress(0));
            put16(kVt + 0x60u, 0x20);
            put32(kVt + 0x64u, stubAddress(1));
            put16(kVt + 0x78u, 0x30);
            put32(kVt + 0x7cu, stubAddress(2));
            put16(kVt + 0x40u, 0x40);
            put32(kVt + 0x44u, stubAddress(2));
            put16(kVt + 0x48u, 0x50);
            put32(kVt + 0x4cu, stubAddress(2));
            put16(kVt + 0x20u, 0x60);
            put32(kVt + 0x24u, stubAddress(3));
            stubs().results[0] = std::vector<uint64_t>(16, kAlpha);
            stubs().results[1] = std::vector<uint64_t>(16, kFlag);
            stubs().results[2] = {kW40, kW48, kDest, kMatB, kMatC};
            put32(kSelf + 0x168u, c.w168);
            put32(kSelf + 0x16cu, c.w16c);
            put32(kSelf + kLimW, c.wLim);
            put32(kSelf + kShowW, c.wShow);
            put32(kSelf + 0x160u, c.w160);
            put32(kSelf + kModeW, c.wMode);
            put32(kSelf + kRange, c.wRange);
            put32(kSelf + kVis, c.wVis);
            put32(kSelf + kPlanes, c.wPlanes);
            put32(kSelf + kCopyA, c.wCopyA);
            put32(kSelf + kCopyB, c.wCopyB);
            put32(kSelf + 0x1d8u, floatBitsOf(c.w1d8));
            put32(kSelf + kPlaneLimit, floatBitsOf(c.planeLimit));
            put32(kGame + kGMode, c.gMode);
            put32(kGame + kGSlot, c.gSlot);
            put32(kGame + 0x4f4u, c.gAux);
            put32(kGame + 0x55cu, c.g55c);
            put32(kGame + kBlend, c.blend5f4);
            put32(kHolder + 0xcu, kTable);
            put32(kTable + 4u * c.gMode, kPositions);
            put32(kPositions, floatBitsOf(c.distance)); // x of the entry; the object's position +0x190 is the origin
            put32(kAlpha, floatBitsOf(c.alpha));
            put32(kFlag, 0x77u);
            put32(kW40, 0x11u);
            put32(kW48, 0x22u);
            for (unsigned i = 0; i < 16u; ++i)
            {
                put32(kSelf + kM1 + 4u * i, floatBitsOf(0.5f * static_cast<float>(i + 1u)));
                put32(kSelf + kM0 + 4u * i, floatBitsOf(static_cast<float>(i) - 3.0f));
                put32(kDest + 4u * i, 0u);
                put32(kMatB + 4u * i, floatBitsOf(static_cast<float>(i)));
                put32(kMatC + 4u * i, 0u);
            }
            for (unsigned i = 0; i < 3u; ++i)
                put32(kSelf + 0x190u + 4u * i, 0u);
        }
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> all(mem(kSelf), mem(kSelf) + 0x1000u);
            for (auto range : {std::pair<uint32_t, uint32_t>{kGame, 0x800u}, {kAlpha, 0x400u}, {kSub, 0x20u}, {0u, 0x100u}})
                all.insert(all.end(), mem(range.first), mem(range.first) + range.second);
            return all;
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        // ---- the structured transcription of the listing (a second implementation, run in the test) ----
        uint32_t W(uint32_t off) { return get32(kSelf + off); }
        uint32_t call(uint32_t slot, uint32_t sub)
        {
            const uint32_t table = get32(sub);
            const int16_t adjust = static_cast<int16_t>(get16(table + slot));
            const uint32_t fn = get32(table + slot + 4u);
            return static_cast<uint32_t>(::ga2::call<uint64_t(gptr<void>)>(fn, gptr<void>(sub + static_cast<uint32_t>(static_cast<int32_t>(adjust)))));
        }
        void update(float f12)
        {
            const uint32_t sub = W(kSubW);
            const uint32_t table = get32(sub);
            const int16_t adjust = static_cast<int16_t>(get16(table + 0x20u));
            const uint32_t fn = get32(table + 0x24u);
            ::ga2::call<void(gptr<void>, float)>(fn, gptr<void>(sub + static_cast<uint32_t>(static_cast<int32_t>(adjust))), f12);
        }
        void setAlpha(uint32_t bits) { put32(call(0x68u, W(kSubW)), bits); }
        void setFlag(uint32_t v) { put32(call(0x60u, W(kSubW)), v); }
        float getAlpha() { return floatOf(get32(call(0x68u, W(kSubW)))); }
        uint32_t G() { return get32(kData_GameObjPtr_2cca6c_t30); }

        void reference(uint64_t selfRegister, float dt)
        {
            const gptr<void> self(kSelf);
            if (W(kSubW) == 0u)
                return;
            const bool firstSide = W(0x16cu) != kKind && static_cast<int32_t>(W(kLimW)) < 1;
            if (firstSide)
            {
                if (kEigou1)
                {
                    const bool show = W(kShowW) != 0u && get32(G() + 0x4F0u) != 0u && get32(G() + 0x4F4u) != 0u;
                    setAlpha(show ? kOne : 0u);
                    setFlag(show ? 1u : 0u);
                }
                else
                {
                    if (W(kShowW) != 0u)
                    {
                        setAlpha(kOne);
                        setFlag(1u);
                    }
                    if (get32(G() + 0x55cu) != 0u && (W(0x168u) == get32(G() + kGSlot) || Game_IsWord16CZeroOrLimit(self) != 0u))
                    {
                        setAlpha(kOne);
                        setFlag(1u);
                    }
                }
                update(dt);
                return;
            }
            {
                const uint32_t a = call(0x40u, W(kSubW));
                const uint32_t v = W(kCopyA);
                const uint32_t sub2 = W(kSubW);
                put32(a, v);
                const uint32_t b = call(0x48u, sub2);
                put32(b, W(kCopyB));
            }
            const bool composes = selfRegister != 0u && W(kShowW) != 0u && static_cast<int32_t>(W(kLimW)) > 0 &&
                                  (W(0x168u) != get32(G() + kGSlot) || W(kModeW) != 7u);
            if (composes)
            {
                const uint32_t dest = call(0x78u, W(kSubW));
                const vu0::Vec vf4 = vu0::lqc2(kSelf + kM1), vf5 = vu0::lqc2(kSelf + kM1 + 0x10u), vf6 = vu0::lqc2(kSelf + kM1 + 0x20u),
                               vf7 = vu0::lqc2(kSelf + kM1 + 0x30u);
                for (unsigned row = 0; row < 4u; ++row)
                {
                    const vu0::Vec vf8 = vu0::lqc2(kSelf + kM0 + 0x10u * row);
                    __m128 acc = _mm_mul_ps(vf4, _mm_shuffle_ps(vf8, vf8, 0x00));
                    acc = _mm_add_ps(acc, _mm_mul_ps(vf5, _mm_shuffle_ps(vf8, vf8, 0x55)));
                    acc = _mm_add_ps(acc, _mm_mul_ps(vf6, _mm_shuffle_ps(vf8, vf8, 0xAA)));
                    acc = _mm_add_ps(acc, _mm_mul_ps(vf7, _mm_shuffle_ps(vf8, vf8, 0xFF)));
                    vu0::sqc2(dest + 0x10u * row, acc);
                }
                const uint32_t m = call(0x78u, W(kSubW));
                const uint32_t out = call(0x78u, W(kSubW));
                sceVu0TransMatrix(gptr<float>(out), gptr<float>(m), gptr<float>(kSelf + 0x190u));
            }
            // the object's visibility
            const uint32_t index = get32(G() + kGMode);
            const bool known = kEigou1 ? (index != 0u && get32(G() + 0x4F4u) != 0u) : (index != 0u);
            if (!known)
            {
                put32(kSelf + kVis, 0u);
            }
            else if (W(0x168u) == get32(G() + kGSlot))
            {
                put32(kSelf + kVis, 1u);
            }
            else
            {
                const uint32_t table = get32(get32(kData_Ptr_2b6640_t106) + 0xcu);
                const uint32_t entry = get32(table + 4u * index);
                vu0::Vec d = _mm_sub_ps(vu0::lqc2(kSelf + 0x190u), vu0::lqc2(entry));
                d = _mm_mul_ps(d, d);
                float sum = vu0::lane<0>(d);
                sum = sum + vu0::lane<1>(d);
                sum = sum + vu0::lane<2>(d);
                const float dist = vu0::sqrt(sum);
                const float near = floatOf(W(0x1d8u));
                const bool tailRule = false;
                (void)tailRule;
                if (dist < near)
                {
                    put32(kSelf + kVis, 1u);
                    const uint32_t a = call(0x68u, W(kSubW));
                    const float blend = Game_BlendOfSlotKind_C01680(gptr<void>(G()), self);
                    const uint32_t lim = W(kLimW);
                    put32(a, floatBitsOf(blend));
                    if (!(static_cast<int32_t>(lim) > 0) && getAlpha() < 1.0f && W(0x16cu) == kKind && W(kRange) == 0u)
                        setAlpha(kOne);
                }
                else if (!(near <= dist))
                {
                    put32(kSelf + kVis, 0u);
                }
                else if (!(dist <= near + 1000.0f))
                {
                    put32(kSelf + kVis, 0u);
                }
                else
                {
                    put32(kSelf + kVis, 1u);
                    const uint32_t a = call(0x68u, W(kSubW));
                    const float blend = Game_BlendOfSlotKind_C01680(gptr<void>(G()), self);
                    float f1 = dist - floatOf(W(0x1d8u));
                    const uint32_t lim = W(kLimW);
                    f1 = f1 / 1000.0f;
                    f1 = 1.0f - f1;
                    f1 = f1 * blend;
                    put32(a, floatBitsOf(f1));
                    if (!(static_cast<int32_t>(lim) > 0) && getAlpha() < 1.0f && W(0x16cu) == kKind && W(kRange) == 0u)
                    {
                        const uint32_t b = call(0x68u, W(kSubW));
                        float f0 = dist - floatOf(W(0x1d8u));
                        f0 = f0 / 1000.0f;
                        f0 = 1.0f - f0;
                        put32(b, floatBitsOf(f0));
                    }
                }
            }
            bool on = false;
            if (W(kVis) != 0u && W(kPlanes) != 0u && Game_TestUnitPointAgainstPlanes(self) != 0)
                on = getAlpha() != 0.0f;
            setFlag(on ? 1u : 0u);
            const uint32_t mode = get32(G() + kGMode);
            bool compare = false;
            if (mode == 2u)
                compare = true;
            else if (mode == 5u && getAlpha() <= floatOf(0x3D851EB8u))
                compare = true;
            if (compare && W(0x168u) == get32(G() + kGSlot))
                setFlag(0u);
            if (W(0x160u) == 0u)
                update(0.0f);
            else
                update(dt);
        }
    }

    int runW123StepSceneObjectVisualB()
    {
        const int before = counters().failures;
        const float kDt = 0.25f;
        Case base{};
        base.w168 = 12u;
        base.w16c = kKind;
        base.wLim = 0u;
        base.wShow = 1u;
        base.w160 = 0u;
        base.wMode = 3u;
        base.wRange = 0u;
        base.wVis = 0u;
        base.wPlanes = 1u;
        base.wCopyA = 0xa1u;
        base.wCopyB = 0xa2u;
        base.w1d8 = 100.0f;
        base.gMode = 3u;
        base.gAux = 1u;
        base.gSlot = 4u;
        base.g55c = 1u;
        base.distance = 50.0f;
        base.alpha = 0.5f;
        base.planeLimit = 1.0f;
        base.blend5f4 = 0x3f000000u;
        std::vector<Case> cases;
        auto add = [&](auto edit) {
            Case c = base;
            edit(c);
            cases.push_back(c);
        };
        // the first side: the kind is not the special one and +limit is below 1
        for (const uint32_t w16c : {1u, 0u, 0x32u, 0x3cu})
            for (const uint32_t w168 : {12u, 4u})
                for (const uint32_t gSlot : {4u, 3u})
                    for (const uint32_t g55c : {0u, 1u})
                        for (const uint32_t wShow : {0u, 1u})
                            for (const uint32_t gMode : {0u, 3u})
                                for (const uint32_t gAux : {0u, 1u})
                                    add([&](Case &c) {
                                        c.w16c = w16c;
                                        c.w168 = w168;
                                        c.gSlot = gSlot;
                                        c.g55c = g55c;
                                        c.wShow = wShow;
                                        c.gMode = gMode;
                                        c.gAux = gAux;
                                        c.wLim = 0xffffffffu;
                                    });
        // the other side
        for (const uint32_t gMode : {0u, 2u, 3u, 5u})
            for (const uint32_t gSlot : {12u, 4u})
                for (const uint32_t wLim : {0u, 1u})
                    for (const uint32_t wShow : {0u, 1u})
                        for (const uint32_t wMode : {3u, 7u})
                            for (const uint32_t gAux : {0u, 1u})
                                add([&](Case &c) {
                                    c.gMode = gMode;
                                    c.gSlot = gSlot;
                                    c.wLim = wLim;
                                    c.wShow = wShow;
                                    c.wMode = wMode;
                                    c.gAux = gAux;
                                });
        for (const float distance : {50.0f, 99.0f, 100.0f, 400.0f, 1099.0f, 1100.0f, 1101.0f, 5000.0f})
            for (const uint32_t wLim : {0u, 5u})
                for (const float alpha : {0.0f, 0.5f, 1.0f, 2.0f})
                    for (const uint32_t wRange : {0u, 1u})
                        for (const uint32_t gMode : {2u, 5u, 3u})
                            for (const uint32_t wVis : {0u, 1u})
                                for (const float limit : {1.0f, -1.0f})
                                    for (const uint32_t w16c : {kKind, 1u})
                                        add([&](Case &c) {
                                            c.distance = distance;
                                            c.wLim = wLim;
                                            c.alpha = alpha;
                                            c.wRange = wRange;
                                            c.gMode = gMode;
                                            c.wPlanes = wVis;
                                            c.planeLimit = limit;
                                            c.w16c = w16c;
                                            c.gSlot = 4u;
                                            c.w168 = 12u;
                                            c.wShow = 1u;
                                            c.w160 = (wLim == 0u && wRange == 0u) ? 0u : 1u;
                                        });
        add([](Case &c) { c.gMode = 5u; c.alpha = 0.05f; c.gSlot = 12u; c.distance = 400.0f; });
        add([](Case &c) { c.gMode = 5u; c.alpha = 0.07f; c.gSlot = 12u; c.distance = 400.0f; });
        add([](Case &c) { c.gMode = 2u; c.alpha = 0.5f; c.gSlot = 12u; c.distance = 400.0f; });
        add([](Case &c) { c.gMode = 2u; c.alpha = 0.5f; c.gSlot = 4u; c.distance = 400.0f; });
        for (const bool guest : {true, false})
            for (size_t index = 0; index < cases.size(); ++index)
            {
                const Case &c = cases[index];
                const uint64_t selfRegister = (index % 7u == 3u) ? 0x0000000500000000ull + kSelf : static_cast<uint64_t>(kSelf);
                std::vector<uint8_t> viaFunction, viaReference;
                std::vector<Seen> seenFunction, seenReference;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    setup(c);
                    (void)invoke<&Game_StepSceneObjectVisual_C02211>(env, guest, kAddr_Game_StepSceneObjectVisual_C02211, selfRegister, kDt);
                    viaFunction = image();
                    seenFunction = stubs().seen;
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                    for (unsigned i = 0; i < 5u; ++i)
                        GA2T_CHECK(get64(kStack - 0x50u + 8u * i) == pattern(16u + i));
                    GA2T_CHECK(get64(kStack - 0x50u + 0x28u) == kReturn);
                    for (unsigned n = 0; n < 4u; ++n)
                        GA2T_CHECK(get32(kStack - 0x50u + 0x30u + 8u * n) == floatBitsOf(floatOf(0x3f000000u + 20u + n)));
                }
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    setup(c);
                    reference(selfRegister, kDt);
                    viaReference = image();
                    seenReference = stubs().seen;
                }
                GA2T_CHECK(viaFunction == viaReference);
                GA2T_CHECK(seenFunction.size() == seenReference.size());
                for (size_t n = 0; n < seenFunction.size() && n < seenReference.size(); ++n)
                {
                    // slot 0x48 (this + 0x50) takes an index: a1 = 0
                    if (seenFunction[n].stub == 2u && static_cast<uint32_t>(seenFunction[n].a0) == kSub + 0x50u)
                        GA2T_CHECK(seenFunction[n].a1 == 0u);
                    GA2T_CHECK(seenFunction[n].stub == seenReference[n].stub && seenFunction[n].a0 == seenReference[n].a0);
                    if (seenFunction[n].stub == 3u)
                        GA2T_CHECK(seenFunction[n].f12 == seenReference[n].f12);
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW123StepSceneObjectVisualB);
}
GA2_END_DISC_NS
#endif
