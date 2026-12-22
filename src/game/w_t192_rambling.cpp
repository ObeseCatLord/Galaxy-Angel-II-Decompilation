// t192: the per frame update of AdvMode::CRamblingObj (the walking character of the adventure part).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x001f3ec8, mugen-1 0x0020d2f0, mugen-2 0x001f5980, eigou-1 0x00219918, eigou-2 0x0020e050; cluster C03913
// Updates the object by dt. With a handle at +0x44 it takes the position (+0x30, from the target object +0x50) and the
// wanted motion (word +0x80) of that object. The state at +0x124 runs the timed motions (time at +0x128, status +0x12c):
// 1: motion 9, still after 0.64 s, ends after 1.5 s into state 2; 2: motions 10 and 11, the second stops at 2.1 s, state
// 3 after 5.2 s; 3: ends after 0.5 s; 0 clears the second motion. Changed motions (+0x50, and +0x54, -1 for none) are
// restarted, then both models (at self+0x88, their frame records at self+0x58) are advanced and their clumps updated with
// the matrix at self. With the two words of the debug gate equal the animation time is printed. Frame 0x50: a quadword at
// +0.
void Game_UpdateRamblingObj_C03913(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x38u, w114::kRa);
    store<float>(frame.addr() + 0x40u, ::ga2::g_env.ctx->f[20]);
    store<float>(frame.addr() + 0x48u, ::ga2::g_env.ctx->f[21]);
    const uint32_t o = self.addr;
    const uint32_t sentinel = load<uint32_t>(kData_Word_RamblingSentinel_t192);
    int32_t want = at<int32_t>(o + 0x50u);
    int32_t current = want;
    uint32_t handle = at<uint32_t>(o + 0x44u);
    int32_t second = at<int32_t>(o + 0x54u);
    if (handle != sentinel)
    {
        uint32_t tables = load<uint32_t>(kData_Ptr_RaHandleTables_t186);
        if (tables == 0u)
        {
            tables = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(tables));
            store<uint32_t>(kData_Ptr_RaHandleTables_t186, tables);
            handle = at<uint32_t>(o + 0x44u);
        }
        const uint32_t target = HandleTable_GetValue(gptr<void>(tables), handle);
        const uint32_t position = (target + 0x50u) & ~15u;
        ::ga2::store128(frame.addr(), ::ga2::load128(position));
        store<float>(frame.addr() + 4u, load<float>(frame.addr() + 4u) - 1.0f);
        ::ga2::store128((o + 0x30u) & ~15u, ::ga2::load128(position));
        want = load<int32_t>(target + 0x80u);
        current = at<int32_t>(o + 0x50u);
    }

    const int32_t state = at<int32_t>(o + 0x124u);
    // the steps of the first and second motion
    float firstStep = dt, secondStep = dt;
    if (state == 1)
    {
        const float time = at<float>(o + 0x128u) + secondStep;
        at<uint32_t>(o + 0x12cu) = 5u;
        second = -1;
        want = 9;
        at<float>(o + 0x128u) = time;
        if (0.64f < time)
            firstStep = 0.0f;
        if (1.5f < time)
        {
            at<uint32_t>(o + 0x12cu) = 1u;
            at<uint32_t>(o + 0x124u) = 2u;
            at<uint32_t>(o + 0x128u) = 0u;
        }
    }
    else if (state == 0)
    {
        second = -1;
        at<int32_t>(o + 0x12cu) = -1;
    }
    else if (state == 2)
    {
        want = 10;
        second = 11;
        const float time = at<float>(o + 0x128u) + secondStep;
        at<float>(o + 0x128u) = time;
        if (5.2f < time)
        {
            at<uint32_t>(o + 0x128u) = 0u;
            at<uint32_t>(o + 0x124u) = 3u;
        }
        else if (2.1f <= time)
            secondStep = 0.0f;
    }
    else if (state == 3)
    {
        want = 10;
        second = 11;
        const float time = at<float>(o + 0x128u) + secondStep;
        at<float>(o + 0x128u) = time;
        if (0.5f < time)
        {
            at<uint32_t>(o + 0x124u) = 0u;
            at<int32_t>(o + 0x12cu) = -1;
        }
    }

    const uint32_t base = o + 8u;
    const auto model = [base](int32_t index) { return gptr<void>(at<uint32_t>(base + (static_cast<uint32_t>(index) << 2) + 0x80u)); };
    const auto restart = [&](uint32_t field, int32_t index) {
        Axl_SetFloat_4(model(index), 0.0f);
        Axl_SetWord_0(model(at<int32_t>(o + field)), 3u);
    };
    if (want != current)
    {
        at<int32_t>(o + 0x50u) = want;
        restart(0x50u, want);
    }
    if (second != at<int32_t>(o + 0x54u))
    {
        at<int32_t>(o + 0x54u) = second;
        if (second >= 0)
            restart(0x54u, second);
    }

    const auto advance = [&](uint32_t field, float amount) {
        AxlAnimUpdate(model(at<int32_t>(o + field)), amount);
        Axl_UpdateClumpFrames(model(at<int32_t>(o + field)));
        const uint32_t record = at<uint32_t>(base + (static_cast<uint32_t>(at<int32_t>(o + field)) << 2) + 0x50u);
        (void)AxlClumpUpdateFrame(gptr<void>(at<uint32_t>(record + 4u)), gptr<float>(o));
    };
    advance(0x50u, firstStep);
    if (at<int32_t>(o + 0x54u) >= 0)
        advance(0x54u, secondStep);

    if (load<uint32_t>(kData_Word_AnimDebugLeft_t192) == load<uint32_t>(kData_Word_AnimDebugLeft_t192 + 4u))
    {
        const float time = C04894(model(at<int32_t>(o + 0x50u)));
        const uint64_t wide = Libgcc_extendsfdf2(time);
        Common_AppendFormattedText_C00291(gptr<void>(kData_Obj_AnimDebugText_t192), gptr<const char>(kData_Str_AnimDebug_t192), wide,
                                          0u, 0u, 0u, 0u, 0u, time, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}
GA2_END_DISC_NS
