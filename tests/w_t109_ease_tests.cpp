// Art-free tests of the wave t109 update C03711 (src/game/w_t109_ease.cpp, compiled once per disc). The expected image is made from the
// listing's float arithmetic written out with host floats (add, sub, mul and compare are the EE's; the two divisions use the DIV.S rule of a
// zero divisor), the random words are planted in the generator state, and the callees (native, tested elsewhere) that the listing
// calls with a computed argument (the handle lookup, C03712) run for real on the same memory in the listing's order.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_c.h"
#include "w_t104_env.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using namespace t104env;

    namespace
    {
        constexpr uint32_t L109(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_HandleTable_t104 == L109(0x2B, 0x64C0) && kData_Ptr_InterfaceMgr_t104 == L109(0x2D, 0x481C) &&
                      kData_Ptr_StateOwner_t104 == L109(0x2D, -0x2480));
        constexpr uint32_t kShift = 0u;
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_HandleTable_t104 == L109(0x2D, 0x29C0) && kData_Ptr_InterfaceMgr_t104 == L109(0x2F, 0xE60) &&
                      kData_Ptr_StateOwner_t104 == L109(0x2F, -0x5E50));
        constexpr uint32_t kShift = 0u;
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_HandleTable_t104 == L109(0x2B, 0x7FC0) && kData_Ptr_InterfaceMgr_t104 == L109(0x2D, 0x631C) &&
                      kData_Ptr_StateOwner_t104 == L109(0x2D, -0x960));
        constexpr uint32_t kShift = 0u;
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_HandleTable_t104 == L109(0x2E, 0xA40) && kData_Ptr_InterfaceMgr_t104 == L109(0x30, -0x1010) &&
                      kData_Ptr_StateOwner_t104 == L109(0x30, -0x7D50));
        constexpr uint32_t kShift = 4u; // every field from +0x44 on sits four bytes further (listing: lwc1 f6, 0x48($s1) ...)
#else
        static_assert(kData_Ptr_HandleTable_t104 == L109(0x2D, 0x3A40) && kData_Ptr_InterfaceMgr_t104 == L109(0x2F, 0x1F20) &&
                      kData_Ptr_StateOwner_t104 == L109(0x2F, -0x4DA0));
        constexpr uint32_t kShift = 0u;
#endif
        // zettai offsets of the listing (+ kShift)
        constexpr uint32_t oHold = 0x44u + kShift, oPeriod = 0x48u + kShift, oElapsed = 0x4Cu + kShift, oFadeLen = 0x50u + kShift,
                           oFadeTime = 0x54u + kShift, oScaleX = 0x58u + kShift, oScaleY = 0x5Cu + kShift, oOutX = 0x60u + kShift,
                           oOutY = 0x64u + kShift, oFromX = 0x68u + kShift, oFromY = 0x6Cu + kShift, oToX = 0x70u + kShift,
                           oToY = 0x74u + kShift;

        constexpr uint32_t kRng = kData_RngState_7fd890;

        float rf(uint32_t a) { float f; std::memcpy(&f, mem(a), 4); return f; }
        void wf(uint32_t a, float f) { std::memcpy(mem(a), &f, 4); }
        uint32_t fb(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }

        // DIV.S: a zero divisor gives the largest float of the quotient's sign (ps2_runtime_macros.h)
        float divS(float a, float b)
        {
            if (b == 0.0f)
                return (std::signbit(a) != std::signbit(b)) ? -3.402823466e+38f : 3.402823466e+38f;
            return a / b;
        }

        std::vector<uint8_t> img()
        {
            std::vector<uint8_t> out = image();
            out.insert(out.end(), mem(kRng), mem(kRng) + 0x40);
            return out;
        }
        void back(const std::vector<uint8_t> &saved)
        {
            restore(saved);
            std::memcpy(mem(kRng), saved.data() + (saved.size() - 0x40), 0x40);
        }

        const float kHolds[] = {0.0f, 0.0f, 0.5f, 2.0f, -1.0f, 0.001f};
        const float kDts[] = {0.016f, 0.5f, 1.0f, 3.0f, 0.25f};
        const float kPeriods[] = {0.25f, 1.0f, 2.5f, 1.0f, 0.0f};
        const float kElapsed[] = {0.0f, 0.1f, 0.9f, 2.0f, 0.75f};
        const float kFadeLens[] = {0.0f, 0.5f, 1.0f, -1.0f, 4.0f, 0.0f};
        const float kFadeTimes[] = {0.0f, 0.2f, 0.9f, 3.9f};
        const float kScales[] = {1.0f, 2.5f, -3.0f, 0.0f, 100.0f};
        const float kPoints[] = {0.0f, 1.0f, -1.0f, 12.75f, -0.3f, 100.0f, 0.125f};

        template <class T, size_t N>
        T pick(Rng &rng, const T (&a)[N]) { return a[rng.below(static_cast<uint32_t>(N))]; }
    } // namespace

    int runW109StepRandomOffsetEase()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3711u);
        for (unsigned round = 0; round < 400; ++round)
        {
            e.reset();
            // singletons: present in three rounds out of four, otherwise created on the way (only when the step is reached)
            // a fresh (empty) table resolves nothing, so C03712 then runs on the object at address 0, whose pairs at +0x50 .. overlap the
            // words it has just written at +0x88 / +0x8c on the discs with more than three pairs per group: only zettai / mugen-2 do that
            const bool freshOk = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2);
            const bool preset = round % 4 != 3 || !freshOk;
            if (preset)
            {
                buildTable();
                presetHandleTable();
                presetInterfaceMgr();
            }
            const uint32_t slot = rng.below(kSlotCount);
            const uint32_t handleKind = rng.below(4);
            const uint32_t entry0 = handleKind == 0 ? handleOf(slot) : (handleKind == 1 ? 0u : (handleKind == 2 ? handleOf(slot) ^ 0x00010000u : 0xFFFFFFFFu));
            if (preset)
                w32(kMgr + 4u, entry0);
            w32(kData_Ptr_StateOwner_t104, kOwner);
            const bool ownerBit0 = rng.below(3) == 0;
            w32(kOwner + 0x48u, (rng.next() & ~1u) | (ownerBit0 ? 1u : 0u));
            const bool bit6 = rng.below(2) == 0;
            for (uint32_t i = 0; i < kSlotCount; ++i)
                w32(node(i) + 0x48u, (rng.next() & ~0x40u) | ((bit6 || i % 2) ? 0x40u : 0u));
            w32(0x48u, (rng.next() & ~0x40u) | (bit6 ? 0x40u : 0u)); // the object of the zero handle
            // the generator: planted so the two draws are known; the count word is 0..3
            const uint32_t count = rng.below(4);
            w32(kRng, count);
            for (uint32_t i = 1; i < 12; ++i)
                w32(kRng + 4u * i, rng.next());
            const uint32_t draw1 = (r32(kRng + 4u * (count + 2u)) >> 1) & 0xFFFFu;
            const uint32_t draw2 = (r32(kRng + 4u * (count + 3u)) >> 1) & 0xFFFFu;
            // the object
            constexpr uint32_t kSelfObj = kSelf;
            std::memset(mem(kSelfObj), 0, 0x100);
            // two different nodes: the first receives the pair at +0x88 / +0x8c, which on the discs with four or more pairs per group
            // lies inside the pointer pairs (+0x50 ..) the second one is read through
            const uint32_t firstSlot = rng.below(kSlotCount);
            const uint32_t secondSlot = (firstSlot + 1u + rng.below(kSlotCount - 1u)) % kSlotCount;
            w32(kSelfObj + 0x14u, handleOf(firstSlot));
            w32(kSelfObj + 0x18u, handleOf(secondSlot));
            const float hold = pick(rng, kHolds), dt = pick(rng, kDts), period = pick(rng, kPeriods);
            wf(kSelfObj + oHold, hold);
            wf(kSelfObj + oPeriod, period);
            wf(kSelfObj + oElapsed, pick(rng, kElapsed));
            wf(kSelfObj + oFadeLen, pick(rng, kFadeLens));
            wf(kSelfObj + oFadeTime, pick(rng, kFadeTimes));
            wf(kSelfObj + oScaleX, pick(rng, kScales));
            wf(kSelfObj + oScaleY, pick(rng, kScales));
            wf(kSelfObj + oOutX, pick(rng, kPoints));
            wf(kSelfObj + oOutY, pick(rng, kPoints));
            wf(kSelfObj + oFromX, pick(rng, kPoints));
            wf(kSelfObj + oFromY, pick(rng, kPoints));
            wf(kSelfObj + oToX, pick(rng, kPoints));
            wf(kSelfObj + oToY, pick(rng, kPoints));

            const auto start = img();
            Game_StepRandomOffsetEase_C03711(dt, gptr<void>(kSelfObj));
            const auto got = img();
            back(start);

            // ---- the model
            const float zero = 0.0f;
            if (hold == zero && !(zero < rf(kSelfObj + oFadeLen)))
            {
                // nothing happens at all
                GA2T_CHECK(got == start);
                continue;
            }
            const float elapsedNew = rf(kSelfObj + oElapsed) + dt;
            wf(kSelfObj + oElapsed, elapsedNew);
            if (period <= elapsedNew)
            {
                const float oldToX = rf(kSelfObj + oToX), oldToY = rf(kSelfObj + oToY);
                wf(kSelfObj + oElapsed, 0.0f);
                wf(kSelfObj + oFromX, oldToX);
                wf(kSelfObj + oFromY, oldToY);
                const float k = fromBits(0x38000000u); // 2^-15
                wf(kSelfObj + oToX, (static_cast<float>(draw1) * k - 1.0f) * rf(kSelfObj + oScaleX));
                wf(kSelfObj + oToY, (static_cast<float>(draw2) * k - 1.0f) * rf(kSelfObj + oScaleY));
                w32(kRng, count + 2u);
                bool zeroTargets = ownerBit0;
                if (!ownerBit0)
                {
                    const uint32_t table = preset ? kHT : modelHandleTable();
                    uint32_t mgr = preset ? kMgr : modelInterfaceMgr();
                    const uint32_t handle = preset ? entry0 : r32(mgr + 4u);
                    const uint32_t object = HandleTable_GetValue(gptr<void>(table), handle);
                    zeroTargets = ((r32(object + 0x48u) >> 6) & 1u) != 0u;
                }
                if (zeroTargets)
                {
                    wf(kSelfObj + oToX, 0.0f);
                    wf(kSelfObj + oToY, 0.0f);
                }
            }
            {
                const float t = divS(rf(kSelfObj + oElapsed), rf(kSelfObj + oPeriod));
                const float fromX = rf(kSelfObj + oFromX), fromY = rf(kSelfObj + oFromY);
                float outX = fromX + (rf(kSelfObj + oToX) - fromX) * t;
                float outY = fromY + (rf(kSelfObj + oToY) - fromY) * t;
                wf(kSelfObj + oOutY, outY);
                wf(kSelfObj + oOutX, outX);
                const float holdNow = rf(kSelfObj + oHold);
                if (holdNow == zero)
                {
                    const float len = rf(kSelfObj + oFadeLen);
                    if (len > zero)
                    {
                        const float time = rf(kSelfObj + oFadeTime) + dt;
                        wf(kSelfObj + oFadeTime, time);
                        if (len <= time)
                        {
                            wf(kSelfObj + oOutY, 0.0f);
                            wf(kSelfObj + oFadeLen, 0.0f);
                            wf(kSelfObj + oOutX, 0.0f);
                        }
                        else
                        {
                            const float ratio = divS(len - time, len);
                            wf(kSelfObj + oOutY, outY * ratio);
                            wf(kSelfObj + oOutX, outX * ratio);
                        }
                    }
                }
                if (holdNow > zero)
                {
                    const float left = holdNow - dt;
                    wf(kSelfObj + oHold, left);
                    if (left <= zero)
                    {
                        wf(kSelfObj + oHold, 0.0f);
                        if (rf(kSelfObj + oFadeLen) == zero)
                        {
                            wf(kSelfObj + oOutY, 0.0f);
                            wf(kSelfObj + oOutX, 0.0f);
                        }
                    }
                }
            }
            Game_SetRaHandleNodePairs_C03712(gptr<void>(kSelfObj));
            const auto expected = img();
            GA2T_CHECK(got == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW109StepRandomOffsetEase);
} // namespace tests
GA2_END_DISC_NS
