// t123: art-free test of C06915 (Game_StepSceneObjectVisual_C06915, zettai and mugen-2). The sub-object's vtable slots go to stubs
// (tests/w_t115_support.h; the slots 0x68 / 0x60 / 0x78 + 0x40 + 0x48 / 0x20 are stubs 0 / 1 / 2 / 3) that hand out the addresses of
// words in synthetic guest memory. The expected effects come from a second, structured transcription of the instruction listing in this
// file (nested ifs instead of the labels of the native), run on an identical state and compared as memory images and as the sequence
// of stub calls (stub, this pointer, f12); the cases are chosen to reach every branch of the listing, and a few results are checked
// against the values the listing gives directly.
#include "ga2gen.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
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
        constexpr uint32_t kSelf = 0x00900000u, kSub = 0x00901000u, kVt = 0x00902000u, kGame = 0x00910000u, kHolder = 0x00911000u,
                           kTable = 0x00912000u, kPositions = 0x00913000u, kAlpha = 0x00920000u, kFlag = 0x00920010u, kW40 = 0x00920020u,
                           kW48 = 0x00920030u, kDest = 0x00920100u, kMatB = 0x00920200u, kMatC = 0x00920300u;
        constexpr uint32_t kOne = 0x3f800000u;

        struct Case
        {
            uint32_t w168, w1d0, w364, w160, w5ec, w6b8, w7d8, w7dc, w7d0, w7d4;
            float w1c8;
            uint32_t g544, g54c, g448;
            uint32_t entry;       // the entry (table index g448) is at distance `distance` from self +0x180
            float distance;       // x offset of the table entry's position
            float alpha;          // the word the slot 0x68 hands out
            float limit680;       // the plane test limit for the range 10 (the planes are zero: 1 below +limit, 0 above -limit)
            uint32_t blend5f4;
            bool selfZero;
        };

        void setup(const Case &c)
        {
            put32(kData_GameObjPtr_2cca6c_t30, kGame);
            put32(kData_Ptr_2b6640_t106, kHolder);
            put32(kSelf + 0x624u, kSub);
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
            std::vector<uint64_t> r0(16, kAlpha), r1(16, kFlag);
            stubs().results[0] = r0;
            stubs().results[1] = r1;
            stubs().results[2] = {kW40, kW48, kDest, kMatB, kMatC};
            put32(kSelf + 0x168u, c.w168);
            put32(kSelf + 0x1d0u, c.w1d0);
            put32(kSelf + 0x364u, c.w364);
            put32(kSelf + 0x160u, c.w160);
            put32(kSelf + 0x5ecu, c.w5ec);
            put32(kSelf + 0x6b8u, c.w6b8);
            put32(kSelf + 0x7d8u, c.w7d8);
            put32(kSelf + 0x7dcu, c.w7dc);
            put32(kSelf + 0x7d0u, c.w7d0);
            put32(kSelf + 0x7d4u, c.w7d4);
            put32(kSelf + 0x1c8u, floatBitsOf(c.w1c8));
            put32(kSelf + 0x680u, floatBitsOf(c.limit680));
            put32(kGame + 0x544u, c.g544);
            put32(kGame + 0x54cu, c.g54c);
            put32(kGame + 0x448u, c.g448);
            put32(kGame + 0x5f4u, c.blend5f4);
            put32(kHolder + 0xcu, kTable);
            put32(kTable + 4u * c.g448, kPositions);
            put32(kPositions, floatBitsOf(c.distance)); // x of the entry; the object's position +0x180 is the origin
            put32(kAlpha, floatBitsOf(c.alpha));
            put32(kFlag, 0x77u);
            put32(kW40, 0x11u);
            put32(kW48, 0x22u);
            for (unsigned i = 0; i < 16u; ++i)
            {
                put32(kSelf + 0x750u + 4u * i, floatBitsOf(0.5f * static_cast<float>(i + 1u)));
                put32(kSelf + 0x710u + 4u * i, floatBitsOf(static_cast<float>(i) - 3.0f));
                put32(kDest + 4u * i, 0u);
                put32(kMatB + 4u * i, floatBitsOf(static_cast<float>(i)));
                put32(kMatC + 4u * i, 0u);
            }
            for (unsigned i = 0; i < 3u; ++i)
                put32(kSelf + 0x180u + 4u * i, 0u);
            put32(kSelf + 0x184u, 0u);
            (void)c.entry;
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
            const uint32_t sub = W(0x624u);
            const uint32_t table = get32(sub);
            const int16_t adjust = static_cast<int16_t>(get16(table + 0x20u));
            const uint32_t fn = get32(table + 0x24u);
            ::ga2::call<void(gptr<void>, float)>(fn, gptr<void>(sub + static_cast<uint32_t>(static_cast<int32_t>(adjust))), f12);
        }
        void setAlphaOne() { put32(call(0x68u, W(0x624u)), kOne); }
        void setFlag(uint32_t v) { put32(call(0x60u, W(0x624u)), v); }
        float getAlpha() { return floatOf(get32(call(0x68u, W(0x624u)))); }
        uint32_t G() { return get32(kData_GameObjPtr_2cca6c_t30); }

        void reference(uint64_t selfRegister, float dt)
        {
            const gptr<void> self(kSelf);
            if (W(0x624u) == 0u)
                return;
            const bool visible = Game_RangeBaseOfWord168(self) != 0xA && static_cast<int32_t>(W(0x1d0u)) < 1;
            if (visible)
            {
                if (W(0x168u) != get32(G() + 0x544u) && W(0x364u) != 0u)
                {
                    setAlphaOne();
                    setFlag(1u);
                }
                if (get32(G() + 0x54cu) != 0u)
                {
                    const bool same = W(0x168u) == get32(G() + 0x544u);
                    if (same || Game_RangeBaseOfWord168(self) == 0 || Game_RangeBaseOfWord168(self) == 0x32)
                    {
                        setAlphaOne();
                        setFlag(1u);
                    }
                }
                update(dt);
                return;
            }
            // the other side: two words copied into the sub-object, then the matrix and the visibility
            {
                const uint32_t a = call(0x40u, W(0x624u));
                const uint32_t v = W(0x7d0u);
                const uint32_t sub2 = W(0x624u);
                put32(a, v);
                const uint32_t b = call(0x48u, sub2);
                put32(b, W(0x7d4u));
            }
            const bool composes = selfRegister != 0u && W(0x364u) != 0u && static_cast<int32_t>(W(0x1d0u)) > 0 &&
                                  (W(0x168u) != get32(G() + 0x544u) || W(0x5ecu) != 7u);
            if (composes)
            {
                const uint32_t dest = call(0x78u, W(0x624u));
                vu0::Vec vf4 = vu0::lqc2(kSelf + 0x750u), vf5 = vu0::lqc2(kSelf + 0x760u), vf6 = vu0::lqc2(kSelf + 0x770u),
                         vf7 = vu0::lqc2(kSelf + 0x780u);
                for (unsigned row = 0; row < 4u; ++row)
                {
                    const vu0::Vec vf8 = vu0::lqc2(kSelf + 0x710u + 0x10u * row);
                    // x * row0 + y * row1 + z * row2 + w * row3, each product and sum rounded as the VU0 does
                    __m128 acc = _mm_mul_ps(vf4, _mm_shuffle_ps(vf8, vf8, 0x00));
                    acc = _mm_add_ps(acc, _mm_mul_ps(vf5, _mm_shuffle_ps(vf8, vf8, 0x55)));
                    acc = _mm_add_ps(acc, _mm_mul_ps(vf6, _mm_shuffle_ps(vf8, vf8, 0xAA)));
                    acc = _mm_add_ps(acc, _mm_mul_ps(vf7, _mm_shuffle_ps(vf8, vf8, 0xFF)));
                    vu0::sqc2(dest + 0x10u * row, acc);
                }
                const uint32_t m = call(0x78u, W(0x624u));
                const uint32_t out = call(0x78u, W(0x624u));
                sceVu0TransMatrix(gptr<float>(out), gptr<float>(m), gptr<float>(kSelf + 0x180u));
            }
            // visibility of the object: 0x7d8
            if (Game_GetWord448(gptr<void>(G())) == 0u)
            {
                put32(kSelf + 0x7d8u, 0u);
            }
            else if (W(0x168u) == get32(G() + 0x544u))
            {
                put32(kSelf + 0x7d8u, 1u);
            }
            else
            {
                const uint32_t table = get32(get32(kData_Ptr_2b6640_t106) + 0xcu);
                const uint32_t entry = get32(table + 4u * Game_GetWord448(gptr<void>(G())));
                vu0::Vec d = _mm_sub_ps(vu0::lqc2(kSelf + 0x180u), vu0::lqc2(entry));
                d = _mm_mul_ps(d, d);
                float sum = vu0::lane<0>(d);
                sum = sum + vu0::lane<1>(d);
                sum = sum + vu0::lane<2>(d);
                const float dist = vu0::sqrt(sum);
                const float near = floatOf(W(0x1c8u));
                if (dist < near)
                {
                    put32(kSelf + 0x7d8u, 1u);
                    const uint32_t a = call(0x68u, W(0x624u));
                    const float blend = Game_BlendOfSlotMode_C06816(gptr<void>(G()), self);
                    put32(a, floatBitsOf(blend));
                    if (!(static_cast<int32_t>(W(0x1d0u)) > 0) && getAlpha() < 1.0f && Game_RangeBaseOfWord168(self) == 10 && W(0x6b8u) == 0u)
                        put32(call(0x68u, W(0x624u)), kOne);
                }
                else if (!(near <= dist))
                {
                    put32(kSelf + 0x7d8u, 0u);
                }
                else if (!(dist <= near + 1000.0f))
                {
                    put32(kSelf + 0x7d8u, 0u);
                }
                else
                {
                    put32(kSelf + 0x7d8u, 1u);
                    const uint32_t a = call(0x68u, W(0x624u));
                    const float blend = Game_BlendOfSlotMode_C06816(gptr<void>(G()), self);
                    const uint32_t d1d0 = W(0x1d0u);
                    float f1 = dist - floatOf(W(0x1c8u));
                    f1 = f1 / 1000.0f;
                    f1 = 1.0f - f1;
                    f1 = f1 * blend;
                    put32(a, floatBitsOf(f1));
                    if (!(static_cast<int32_t>(d1d0) > 0) && getAlpha() < 1.0f && Game_RangeBaseOfWord168(self) == 10 && W(0x6b8u) == 0u)
                    {
                        const uint32_t b = call(0x68u, W(0x624u));
                        float f0 = dist - floatOf(W(0x1c8u));
                        f0 = f0 / 1000.0f;
                        f0 = 1.0f - f0;
                        put32(b, floatBitsOf(f0));
                    }
                }
            }
            // the flag word of the sub-object
            bool on = false;
            if (W(0x7d8u) != 0u && W(0x7dcu) != 0u && Game_TestObjectInPlanes(self) != 0)
                on = getAlpha() != 0.0f;
            setFlag(on ? 1u : 0u);
            const uint32_t mode = Game_GetWord448(gptr<void>(G()));
            bool compare = false;
            if (mode == 2u)
                compare = true;
            else if (mode == 5u && getAlpha() <= floatOf(0x3D851EB8u))
                compare = true;
            if (compare && W(0x168u) == get32(G() + 0x544u))
                setFlag(0u);
            if (selfRegister != 0u && W(0x364u) != 0u && W(0x160u) == 0u)
                update(0.0f);
            else
                update(dt);
        }
    }

    int runW123StepSceneObjectVisual()
    {
        const int before = counters().failures;
        const float kDt = 0.25f;
        Case base{};
        base.w168 = 12u; // range 10
        base.w1d0 = 0u;
        base.w364 = 1u;
        base.w160 = 0u;
        base.w5ec = 3u;
        base.w6b8 = 0u;
        base.w7d8 = 0u;
        base.w7dc = 1u;
        base.w7d0 = 0xa1u;
        base.w7d4 = 0xa2u;
        base.w1c8 = 100.0f;
        base.g544 = 4u;
        base.g54c = 1u;
        base.g448 = 3u;
        base.entry = 0u;
        base.distance = 50.0f;
        base.alpha = 0.5f;
        base.limit680 = 1.0f;
        base.blend5f4 = 0x3f000000u;
        base.selfZero = false;
        std::vector<Case> cases;
        auto add = [&](auto edit) {
            Case c = base;
            edit(c);
            cases.push_back(c);
        };
        // the first side (range base not 10 and +0x1d0 below 1)
        for (const uint32_t w168 : {0u, 3u, 12u, 50u, 55u, 90u})
            for (const uint32_t g544 : {4u, 3u})
                for (const uint32_t g54c : {0u, 1u})
                    for (const uint32_t w364 : {0u, 1u})
                        add([&](Case &c) {
                            c.w168 = w168;
                            c.g544 = g544;
                            c.g54c = g54c;
                            c.w364 = w364;
                            c.w1d0 = (w168 == 12u) ? 0u : 0xffffffffu;
                        });
        add([](Case &c) { c.w168 = 0u; c.g544 = 0u; c.g54c = 1u; c.w1d0 = 0u; });
        add([](Case &c) { c.w168 = 50u; c.g544 = 7u; c.g54c = 1u; c.w364 = 1u; });
        add([](Case &c) { c.w168 = 55u; c.g544 = 7u; c.g54c = 1u; c.w364 = 1u; });
        // the other side: +0x1d0 positive or range base 10
        for (const uint32_t g448 : {0u, 1u, 2u, 3u, 5u})
            for (const uint32_t g544 : {12u, 4u})
                for (const uint32_t w1d0 : {0u, 1u})
                    for (const uint32_t w364 : {0u, 1u})
                        for (const uint32_t w5ec : {3u, 7u})
                            add([&](Case &c) {
                                c.g448 = g448;
                                c.g544 = g544;
                                c.w1d0 = w1d0;
                                c.w364 = w364;
                                c.w5ec = w5ec;
                            });
        // distances: inside the near limit, in the fade band, beyond it; with +0x1d0 zero and positive; alpha cases for the end block
        for (const float distance : {50.0f, 99.0f, 100.0f, 400.0f, 1099.0f, 1100.0f, 1101.0f, 5000.0f})
            for (const uint32_t w1d0 : {0u, 5u})
                for (const float alpha : {0.0f, 0.5f, 1.0f, 2.0f})
                    for (const uint32_t w6b8 : {0u, 1u})
                        for (const uint32_t g448 : {2u, 5u, 3u})
                            for (const uint32_t w7dc : {0u, 1u})
                                for (const float limit : {1.0f, -1.0f})
                                    for (const uint32_t w168 : {12u, 3u})
                                        add([&](Case &c) {
                                            c.distance = distance;
                                            c.w1d0 = w1d0;
                                            c.alpha = alpha;
                                            c.w6b8 = w6b8;
                                            c.g448 = g448;
                                            c.w7dc = w7dc;
                                            c.limit680 = limit;
                                            c.w168 = w168;
                                            c.w364 = 1u;
                                            c.g544 = 4u;
                                            c.w5ec = 3u;
                                            c.w160 = (w1d0 == 0u && w6b8 == 0u) ? 0u : 1u;
                                        });
        // alpha small enough for the mode 5 compare, with the slot equal and unequal
        add([](Case &c) { c.g448 = 5u; c.alpha = 0.05f; c.g544 = 12u; c.distance = 400.0f; });
        add([](Case &c) { c.g448 = 5u; c.alpha = 0.07f; c.g544 = 12u; c.distance = 400.0f; });
        add([](Case &c) { c.g448 = 2u; c.alpha = 0.5f; c.g544 = 12u; c.distance = 400.0f; });
        add([](Case &c) { c.g448 = 2u; c.alpha = 0.5f; c.g544 = 4u; c.distance = 400.0f; });
        for (const bool guest : {true, false})
            for (size_t index = 0; index < cases.size(); index += (guest ? 1u : 1u))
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
                    (void)invoke<&Game_StepSceneObjectVisual_C06915>(env, guest, kAddr_Game_StepSceneObjectVisual_C06915, selfRegister, kDt);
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
    GA2T_REGISTER(runW123StepSceneObjectVisual);
}
GA2_END_DISC_NS
#endif
