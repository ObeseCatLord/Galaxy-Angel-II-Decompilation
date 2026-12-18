// Wave t109, game: the per-frame update C03711 of an object (callers: C03708) that eases a two float offset toward a random target.
// Field names are descriptive (no symbols); the discs differ only in the layout: eigou-1 has every field from +0x44 on four bytes
// further (the struct has one more word before them), so the offsets below are written as base + kShift.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "w_t104_singletons.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kShift = 4u;
#else
    constexpr uint32_t kShift = 0u;
#endif
    // the fields, at their zettai offsets + kShift
    constexpr uint32_t kHold = 0x44u + kShift;        // hold time left (f6): non-zero or the fade running keeps the update going
    constexpr uint32_t kPeriod = 0x48u + kShift;      // period of one ease step
    constexpr uint32_t kElapsed = 0x4Cu + kShift;     // time in the current step
    constexpr uint32_t kFadeTotal = 0x50u + kShift;   // fade-out length
    constexpr uint32_t kFadeElapsed = 0x54u + kShift; // fade-out time so far
    constexpr uint32_t kScaleX = 0x58u + kShift;      // scale of the random target
    constexpr uint32_t kScaleY = 0x5Cu + kShift;
    constexpr uint32_t kOutX = 0x60u + kShift;        // result pair (read by C03712)
    constexpr uint32_t kOutY = 0x64u + kShift;
    constexpr uint32_t kFromX = 0x68u + kShift;       // start of the step
    constexpr uint32_t kFromY = 0x6Cu + kShift;
    constexpr uint32_t kToX = 0x70u + kShift;         // target of the step
    constexpr uint32_t kToY = 0x74u + kShift;
}

// orig zettai 0x001e7668, mugen-1 0x001ffd48, mugen-2 0x001e9110, eigou-1 0x0020a6f0, eigou-2 0x00200948; cluster C03711
// descriptive name: dt in f12, self in a0 (the callees leave the result in v0 unused: void). Does nothing when the hold time is 0
// and the fade length is not positive. Otherwise the step time grows by dt; when it reaches the period it restarts at 0, the target
// becomes the new start, and a new target is drawn: (r & 0xffff) * 2^-15 - 1.0 times the scale, once per axis, from
// Axl_NextRandomFromGlobalState (the factor is 3.0517578e-05 = 0x38000000). Targets are zeroed when the state owner's word +0x48 has
// bit 0 set, or when (the RA handle table is created when missing, as is the interface manager) Game_GetBit6OfWord48 of the object
// of the interface manager's table entry 0 is set. The output pair is the start plus (target - start) * (elapsed / period); with the
// hold time at 0 and a positive fade length the fade time grows by dt and scales the pair by (fade - time) / fade, ending (pair, fade
// length zeroed) when the time reaches the length. A positive hold time decreases by dt and is zeroed at <= 0 (the pair too when the
// fade length is 0). Ends with Game_SetRaHandleNodePairs_C03712(self).
void Game_StepRandomOffsetEase_C03711(float dt, gptr<void> self)
{
    const float zero = ::ga2::floatFromBits(0u);
    float hold = field<float>(self, kHold);
    if (hold == zero)
    {
        if (!(zero < field<float>(self, kFadeTotal)))
            return;
    }
    float f0 = field<float>(self, kElapsed) + dt;
    float period = field<float>(self, kPeriod);
    field<float>(self, kElapsed) = f0;
    if (period <= f0)
    {
        const float oldToX = field<float>(self, kToX);
        const float oldToY = field<float>(self, kToY);
        field<float>(self, kElapsed) = zero;
        field<float>(self, kFromX) = oldToX;
        const float k = ::ga2::floatFromBits(0x38000000u);
        const float one = ::ga2::floatFromBits(0x3F800000u);
        field<float>(self, kFromY) = oldToY;
        uint32_t r = Axl_NextRandomFromGlobalState();
        float scale = field<float>(self, kScaleX);
        r &= 0xFFFFu;
        f0 = static_cast<float>(static_cast<int32_t>(r));
        f0 = f0 * k;
        f0 = f0 - one;
        f0 = f0 * scale;
        field<float>(self, kToX) = f0;
        r = Axl_NextRandomFromGlobalState();
        scale = field<float>(self, kScaleY);
        r &= 0xFFFFu;
        f0 = static_cast<float>(static_cast<int32_t>(r));
        f0 = f0 * k;
        f0 = f0 - one;
        f0 = f0 * scale;
        field<float>(self, kToY) = f0;
        const gptr<void> owner(at<uint32_t>(kData_Ptr_StateOwner_t104));
        if (Game_GetBit0OfWord48Dup(owner) != 0u)
        {
            field<uint32_t>(self, kToX) = 0u;
            field<uint32_t>(self, kToY) = 0u;
        }
        else
        {
            const gptr<void> table = t104::handleTable();
            const gptr<void> manager = t104::interfaceMgr();
            const uint32_t handle = Game_GetTableWord4OrDefault(manager, 0u);
            const uint32_t object = HandleTable_GetValue(table, handle);
            if (Game_GetBit6OfWord48(gptr<void>(object)) != 0u)
            {
                field<uint32_t>(self, kToX) = 0u;
                field<uint32_t>(self, kToY) = 0u;
            }
        }
        hold = field<float>(self, kHold);
        period = field<float>(self, kPeriod);
    }
    float elapsed = field<float>(self, kElapsed);
    float fromX = field<float>(self, kFromX);
    elapsed = ::ga2::fdivS(elapsed, period);
    float toX = field<float>(self, kToX);
    float fromY = field<float>(self, kFromY);
    float toY = field<float>(self, kToY);
    toX = toX - fromX;
    toY = toY - fromY;
    const bool holdIsZero = hold == zero;
    toY = toY * elapsed;
    toX = toX * elapsed;
    float outY = fromY + toY;
    float outX = fromX + toX;
    field<float>(self, kOutY) = outY;
    field<float>(self, kOutX) = outX;
    if (holdIsZero)
    {
        const float fade = field<float>(self, kFadeTotal);
        if (zero < fade)
        {
            float time = field<float>(self, kFadeElapsed);
            time = time + dt;
            field<float>(self, kFadeElapsed) = time;
            if (fade <= time)
            {
                field<float>(self, kOutY) = zero;
                field<float>(self, kFadeTotal) = zero;
                field<float>(self, kOutX) = zero;
            }
            else
            {
                float ratio = fade - time;
                ratio = ::ga2::fdivS(ratio, fade);
                const float fadedY = outY * ratio;
                const float fadedX = outX * ratio;
                field<float>(self, kOutY) = fadedY;
                field<float>(self, kOutX) = fadedX;
            }
        }
    }
    if (zero < hold)
    {
        const float remaining = hold - dt;
        field<float>(self, kHold) = remaining;
        if (remaining <= zero)
        {
            const float fade = field<float>(self, kFadeTotal);
            field<float>(self, kHold) = zero;
            if (fade == zero)
            {
                field<float>(self, kOutY) = zero;
                field<float>(self, kOutX) = zero;
            }
        }
    }
    Game_SetRaHandleNodePairs_C03712(self);
}
GA2_END_DISC_NS
