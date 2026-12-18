// t111 art-free tests, group e (compiled once per disc): C02335 (probe cast over a list of objects). The real callees run
// (Common_PointNearSegment_C00065, Game_FirstRayHit_C01788 with Game_RayTriangleDistance_C01789, Game_ConsumeNodeAmount_C02336);
// the two virtual calls per object are stubs of w_t111_stub.h (stub 0 gives the record of the object, stub 1 the matrix).
// Each case runs as a guest entry through the call-in thunk and as a C++ call.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t111.h"
#include "ga2/field.h"
#include "ga2/data_addr_wave_t35.h"
#include "w_t111_stub.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        uint32_t fb(float f)
        {
            uint32_t v;
            std::memcpy(&v, &f, 4);
            return v;
        }
        void wf(uint32_t a, float f) { put32(a, fb(f)); }

        // the per-disc numbers of each listing: the far float word (lui / offset), the output words of the probe, the ray offset
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kFar = 0x2E0000u + 0x2680u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kFar = 0x300000u - 0x458u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFar = 0x2E0000u + 0x4320u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFar = 0x310000u - 0x1EF8u;
#else
        constexpr uint32_t kFar = 0x300000u + 0xFD8u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr bool kVariantA = true;
        constexpr uint32_t kFrame = 0xA0u, kRay = 0xA4u, kOutFloat = 0x50u, kOutObject = 0x3Cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr bool kVariantA = false;
        constexpr uint32_t kFrame = 0xB0u, kRay = 0xA0u, kOutFloat = 0x60u, kOutObject = 0x44u;
#else
        constexpr bool kVariantA = false;
        constexpr uint32_t kFrame = 0xB0u, kRay = 0xA0u, kOutFloat = 0x60u, kOutObject = 0x40u;
#endif
        constexpr uint32_t kSelf = 0x00900000u, kList = 0x00900100u, kProbe = 0x00910000u;
        constexpr uint32_t kObj = 0x00a40000u, kVt = 0x00b00000u, kHost = 0x00c00000u, kRecord = 0x00c10000u, kMatrix = 0x00d00000u,
                           kHeader = 0x00e00000u;
        uint32_t objectAddr(unsigned k) { return kObj + 0x1000u * k; }
        uint32_t hostAddr(unsigned k) { return kHost + 0x1000u * k; }
        uint32_t recordAddr(unsigned k) { return kRecord + 0x1000u * k; }
        uint32_t headerAddr(unsigned k) { return kHeader + 0x1000u * k; }

        // object k: kind of test sphere / hit (see the table in the test)
        struct Obj
        {
            int32_t count;
            float cx, cy, cz; // sphere centre
            float radius;
            int records;      // number of ray triangle records
            float oz;         // origin z of the record (the hit distance is 4 - oz)
        };
    }

    int runW111ProbeNearestHit()
    {
        const int before = counters().failures;
        GA2T_CHECK(kData_Word_C02335_Far_t111 == kFar);
        Env57 env;
        // objects: 0 sphere far; 1 count 0 (skipped); 2 hit at 3.0; 3 hit at 2.0 (the winner); 4 hit at 2.5; 5 sphere touched, no
        // record; 6 hit at 2.0 again (not strictly nearer: the first stays); the hit distance is 4 - oz
        const Obj objs[7] = {{100, 50.0f, 50.0f, 50.0f, 0.5f, 1, 1.0f}, {0, 0.25f, 0.25f, 2.0f, 1.0f, 1, 0.5f},
                             {100, 0.25f, 0.25f, 2.0f, 1.0f, 1, 1.0f}, {100, 0.25f, 0.25f, 1.0f, 1.0f, 1, 2.0f},
                             {100, 0.25f, 0.25f, 3.0f, 1.0f, 1, 1.5f}, {100, 0.25f, 0.5f, 2.0f, 1.0f, 0, 0.0f},
                             {100, 0.25f, 0.25f, 2.5f, 1.0f, 1, 2.0f}};
        // scenarios: 0 the seven objects; 1 the same with probe word +0x34 set (the first object is the node); 2 only objects
        // 0 and 5 (no hit: 0 and nothing written); 3 an empty list; 4 the nearest hit is below the far float (nothing is nearer than
        // 1.0: far = 1.0f and every hit is at least 2.0)
        for (const bool guest : {true, false})
        {
            for (unsigned scenario = 0; scenario < 5u; ++scenario)
            {
                env.reseed();
                auto &ctx = env.ctx;
                StubScope stubs(env.scope.runtime);
                junkRegisters(ctx, kStack57);
                ::ga2::store<uint64_t>(kStack57 - 0x40u, 0u);
                // the rodata doubles of the ray test (-1e-6, +1e-6, 1e-5)
                ::ga2::at<uint64_t>(kData_Double_2e01d0) = 0xbeb0c6f7a0b5ed8dull;
                ::ga2::at<uint64_t>(kData_Double_2e01d8) = 0x3eb0c6f7a0b5ed8dull;
                ::ga2::at<uint64_t>(kData_Double_2e01e0) = 0x3ee4f8b588e368f0ull;
                wf(kFar, scenario == 4u ? 1.0f : 100.0f);
                // identity matrix for the stubbed second call
                for (unsigned row = 0; row < 4u; ++row)
                    wf(kMatrix + 0x10u * row + 4u * row, 1.0f);
                // the probe: points (0.25, 0.25, 4, 1) and (0.25, 0.25, 0, 1); amount 5, extra 7
                wf(kProbe + 0, 0.25f);
                wf(kProbe + 4, 0.25f);
                wf(kProbe + 8, 4.0f);
                wf(kProbe + 0xc, 1.0f);
                wf(kProbe + 0x10, 0.25f);
                wf(kProbe + 0x14, 0.25f);
                wf(kProbe + 0x18, 0.0f);
                wf(kProbe + 0x1c, 1.0f);
                put32(kProbe + 0x20, 5u);
                put32(kProbe + 0x24, 7u);
                put32(kProbe + 0x34, scenario == 1u ? 0x55u : 0u);
                put32(kProbe + 0x3c, 0x11111111u);
                put32(kProbe + 0x40, 0x22222222u);
                put32(kProbe + 0x44, 0x33333333u);
                put32(kProbe + 0x50, 0x44444444u);
                put32(kProbe + 0x60, 0x55555555u);
                put16(kVt + 0xA8u, 0xfff8u); // adjustments -8 and +0x20
                put32(kVt + 0xACu, kStubAddr[0]);
                put16(kVt + 0x78u, 0x0020u);
                put32(kVt + 0x7Cu, kStubAddr[1]);
                unsigned listed = 0;
                std::vector<unsigned> order;
                for (unsigned k = 0; k < 7u; ++k)
                {
                    if (scenario == 2u && k != 0u && k != 5u)
                        continue;
                    if (scenario == 3u)
                        continue;
                    const Obj &o = objs[k];
                    const uint32_t obj = objectAddr(k);
                    put32(kList + 4u * listed++, obj);
                    order.push_back(k);
                    put32(obj + 4u, kVt);
                    put32(obj + 0x8cu, static_cast<uint32_t>(o.count));
                    // matrix at +0x40: identity (translation 0)
                    for (unsigned row = 0; row < 4u; ++row)
                        wf(obj + 0x40u + 0x10u * row + 4u * row, 1.0f);
                    if (kVariantA)
                    {
                        wf(obj + 0xd0u, o.cx);
                        wf(obj + 0xd4u, o.cy);
                        wf(obj + 0xd8u, o.cz);
                        wf(obj + 0xdcu, 1.0f);
                    }
                    put32(obj + kRay, headerAddr(k));
                    put32(headerAddr(k) + 8u, headerAddr(k) + 0x100u);
                    put32(headerAddr(k) + 0xcu, static_cast<uint32_t>(o.records));
                    for (int r = 0; r < o.records; ++r)
                    {
                        const uint32_t rec = headerAddr(k) + 0x100u + 0x40u * static_cast<uint32_t>(r);
                        wf(rec + 0x00, 1.0f);
                        wf(rec + 0x14, 1.0f);
                        wf(rec + 0x28, 1.0f);
                        wf(rec + 0x38, o.oz);
                    }
                    // the record of the first call: word +0x20 leads to the record with the radius at +0x24 (and the centre on the
                    // other variant)
                    put32(hostAddr(k) + 0x20u, recordAddr(k));
                    wf(recordAddr(k) + 0x24u, o.radius);
                    if (!kVariantA)
                    {
                        wf(recordAddr(k) + 0x18u, o.cx);
                        wf(recordAddr(k) + 0x1cu, o.cy);
                        wf(recordAddr(k) + 0x20u, o.cz);
                    }
                    if (o.count > 0)
                    {
                        script(0).push_back(hostAddr(k));
                        script(1).push_back(kMatrix);
                    }
                }
                put32(kSelf + 8u, kList);
                put32(kSelf + 0xcu, kList + 4u * listed);
                put32(kSelf + 0x64u, 0xdeadbeefu);
                uint32_t result;
                if (guest)
                {
                    set(ctx, 4u, 0xabcd000000000000ull | kSelf); // a whole 64-bit register: passed on to C02336
                    set(ctx, 5u, kProbe);
                    ctx.pc = kAddr_Game_ProbeNearestHit_C02335;
                    ::ga2::abi::callin<&Game_ProbeNearestHit_C02335, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                    result = static_cast<uint32_t>(get(ctx, 2u));
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    result = Game_ProbeNearestHit_C02335(kSelf, gptr<void>(kProbe));
                }
                GA2T_CHECK(callerState(ctx, kStack57));
                const auto &r = recs();
                // the calls: for each object with a positive count, stub 0 (this = object + 4 - 8) then stub 1 (this = object + 4 + 0x20)
                size_t at = 0;
                for (const unsigned k : order)
                {
                    if (objs[k].count <= 0)
                        continue;
                    if (at + 1u < r.size())
                    {
                        GA2T_CHECK(r[at].id == 0u && r[at].a0 == sx(objectAddr(k) + 4u - 8u));
                        GA2T_CHECK(r[at + 1].id == 1u && r[at + 1].a0 == sx(objectAddr(k) + 4u + 0x20u));
                        GA2T_CHECK(r[at].sp < kStack57 - kFrame);
                    }
                    at += 2u;
                }
                GA2T_CHECK(r.size() == at);
                if (scenario == 0u || scenario == 1u)
                {
                    // the winner is object 3 (distance 2.0): the amount 5 is taken from its counter (or from the first object's in
                    // scenario 1), +0x64 of self gets the extra word, and the probe receives the distance and the object
                    GA2T_CHECK(result == 1u);
                    GA2T_CHECK(get32(kProbe + kOutFloat) == fb(2.0f) && get32(kProbe + kOutObject) == objectAddr(3));
                    const unsigned taken = scenario == 0u ? 3u : 0u;
                    for (unsigned k = 0; k < 7u; ++k)
                        if (objs[k].count > 0)
                            GA2T_CHECK(get32(objectAddr(k) + 0x8cu) == (k == taken ? 95u : 100u));
                    GA2T_CHECK(get32(kSelf + 0x64u) == 7u);
                }
                else if (scenario == 4u)
                {
                    // far = 1.0: every hit is at least 2.0, so nothing is nearer than the start value: no winner
                    GA2T_CHECK(result == 0u);
                    GA2T_CHECK(get32(kSelf + 0x64u) == 0xdeadbeefu && get32(kProbe + kOutFloat) == (kOutFloat == 0x50u ? 0x44444444u : 0x55555555u));
                }
                else
                {
                    GA2T_CHECK(result == 0u);
                    GA2T_CHECK(get32(kSelf + 0x64u) == 0xdeadbeefu && get32(kProbe + 0x3cu) == 0x11111111u && get32(kProbe + 0x40u) == 0x22222222u);
                    GA2T_CHECK(get32(kProbe + 0x44u) == 0x33333333u && get32(kProbe + 0x50u) == 0x44444444u && get32(kProbe + 0x60u) == 0x55555555u);
                }
                // the frame: s0 .. s7, fp, ra saved
                const uint32_t saves = kVariantA ? 0x40u : 0x50u;
                for (unsigned i = 0; i < 8u; ++i)
                    GA2T_CHECK(get64(kStack57 - kFrame + saves + 8u * i) == kJunk + 16u + i);
                GA2T_CHECK(get64(kStack57 - kFrame + saves + 0x40u) == kJunk + 30u && get64(kStack57 - kFrame + saves + 0x48u) == kReturn);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW111ProbeNearestHit);
}
GA2_END_DISC_NS
