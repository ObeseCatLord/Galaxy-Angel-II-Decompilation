// t242: creation of the sound source controls: the constructors of the kept sources (C00867 one voice, C00873 two) and the
// two factories that allocate a source, construct it and append it to the handle list's chain (+0x20 sentinel, +0x24 last).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t149.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    constexpr bool kNear242c = !GA2_FAMILY_IS(A);
    constexpr uint32_t kSecondBlock242 = kNear242c ? 0xa0u : 0x90u;

    int64_t sx242c(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }
    uint32_t handles242() { return load<uint32_t>(kData_Ptr_HandleList_t237); }

    // With a zero `flag` (whole register): the quadword at word +0x10 to +0x30 and the floats +0x48, +0x40, +0x44 cleared.
    void startPosition242(uint32_t o, uint64_t flag)
    {
        if (flag != 0u)
            return;
        const uint32_t from = load<uint32_t>(o + 0x10u) & ~0xfu; // lq / sq ignore the low four bits
        const uint32_t to = (o + 0x30u) & ~0xfu;
        const uint64_t low = load<uint64_t>(from);
        const uint64_t high = load<uint64_t>(from + 8u);
        store<uint64_t>(to, low);
        store<uint64_t>(to + 8u, high);
        store<float>(o + 0x48u, 0.0f);
        store<float>(o + 0x40u, 0.0f);
        store<float>(o + 0x44u, 0.0f);
    }

    // The parameter block of a kept voice copied and its entry acquired (C06712; C00907 on families B and C).
    void copyVoice242(uint32_t block, uint32_t params)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        (void)Common_CopyWordAndFloats4ThenAcquireAngle(gptr<void>(block), gptr<const void>(params));
#else
        (void)Common_CopyAndAcquireEntry_C00907(gptr<void>(block), gptr<const void>(params));
#endif
    }

    // The new source (0 when the pool was empty: the original then writes through the null pointer) appended to the chain.
    void appendSource242(uint32_t node)
    {
        const uint32_t list = handles242();
        const uint32_t link = node + 4u;
        const uint32_t last = load<uint32_t>(list + 0x24u);
        store<uint32_t>(node + 4u, list + 0x20u);
        store<uint32_t>(node + 8u, last);
        store<uint32_t>(load<uint32_t>(list + 0x24u), link);
        store<uint32_t>(list + 0x24u, link);
    }

    // The volume of a voice of a newly made source (self[+0x1c] is not read): v = (c0 + c1 * d) + c2 * d * d of the
    // block, x = 1024 / v (1024 when v is not positive; times 1.0 on families B and C), at most 1024.
    float level242(uint32_t params, float d)
    {
        const float c1 = load<float>(params + 0x14u);
        const float c2 = load<float>(params + 0x18u);
        const float c0 = load<float>(params + 0x10u);
        const float v = (c0 + c1 * d) + (c2 * d) * d;
        float x = 1024.0f;
        if (Libgcc_cmpdf2(Libgcc_extendsfdf2(v), 0u) > 0)
            x = ::ga2::fdivS(x, v);
        if constexpr (kNear242c)
            x = x * 1.0f;
        if (1024.0f < x)
            x = 1024.0f;
        return x;
    }

    // Every bit clear in the mask word set, 0x401 or more (64-bit) as 0x400.
    int64_t masked242(float x, uint32_t mask)
    {
        const int64_t value = static_cast<int64_t>(::ga2::cvtWS(x)) | ~sx242c(mask);
        return value < 0x401 ? value : 0x400;
    }

    float near242(float d, uint32_t params)
    {
        if constexpr (kNear242c)
        {
            const float rest = d - load<float>(params + 0x20u);
            return rest < 0.0f ? 0.0f : rest;
        }
        else
            return d;
    }

    float listenerDistance242(uint32_t position)
    {
        const uint32_t list = handles242();
        const uint64_t listener = Common_ReturnArg0(static_cast<uint64_t>(sx242c(load<uint32_t>(list + 4u))));
        return Common_DistanceBetweenVec4_C00762(gptr<const void>(static_cast<uint32_t>(listener)),
                                                 gptr<const void>(position));
    }

    // The common head of a kept source: the base constructor and the members +0x50, +0x24 and the KeepBase table.
    void constructKeep242(gptr<void> self, uint32_t a, uint64_t flag, uint64_t b, uint32_t threshold, float c)
    {
        const uint32_t o = self.addr;
        CSpaceSoundSourceControlImp_CSpaceSoundSourceControlImp(self, a, b != 0u ? 1 : 0, c);
        store<uint32_t>(o + 0x50u, threshold);
        store<uint32_t>(o + 0x24u, static_cast<uint32_t>(flag));
        store<uint32_t>(o, kData_Vtbl_CSpaceSoundSourceControlKeepBase_t149);
        startPosition242(o, flag);
    }
}

// orig zettai 0x00131840, mugen-1 0x001321c0, mugen-2 0x00131f00, eigou-1 0x00132320, eigou-2 0x001321c0; cluster C00867
// The constructor of CSpaceSoundSourceControlKeep1: the KeepBase part (as C00865, inline), the voice of `params` at +0x60
// and the Keep1 table. Frame 0x30: s0..s3 +0..+0x18, ra +0x20.
void Common_ConstructSoundSourceKeep1_C00867(gptr<void> self, uint32_t a, uint64_t flag, uint64_t b, gptr<void> params,
                                             uint32_t threshold, float c)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 4u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x20u, w114::kRa);
    constructKeep242(self, a, flag, b, threshold, c);
    copyVoice242(self.addr + 0x60u, params.addr);
    store<uint32_t>(self.addr, kData_Vtbl_SourceKeep1_t237);
}

// orig zettai 0x00131980, mugen-1 0x001322f8, mugen-2 0x00132040, eigou-1 0x00132458, eigou-2 0x001322f8; cluster C00873
// The constructor of CSpaceSoundSourceControlKeep2: as C00867 with a second voice at +0x90 (+0xa0 on families B and C).
// Frame 0x30: s0..s4 +0..+0x20, ra +0x28.
void Common_ConstructSoundSourceKeep2_C00873(gptr<void> self, uint32_t a, uint64_t flag, uint64_t b, gptr<void> params0,
                                             gptr<void> params1, uint32_t threshold, float c)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 5u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x28u, w114::kRa);
    constructKeep242(self, a, flag, b, threshold, c);
    copyVoice242(self.addr + 0x60u, params0.addr);
    copyVoice242(self.addr + kSecondBlock242, params1.addr);
    store<uint32_t>(self.addr, kData_Vtbl_SourceKeep2_t237);
}

// orig zettai 0x00130a20, mugen-1 0x00131368, mugen-2 0x001310e0, eigou-1 0x001314c8, eigou-2 0x00131368; cluster C00853
// Creates a kept source (one voice, or two when `params1` is not zero) at `position` and appends it to the chain; nothing
// (0) while word +8 of the handle list is set or word +0x182c is zero. A negative delay is replaced by the travel time
// of the sound: the distance from the listener divided by C00901. The threshold +0x50 is word +0x10 of the handle list. a0 is not used. Frame 0x60: s0..s7 +0..+0x38, ra +0x40, f20 +0x48, f21 +0x50.
gptr<void> Common_CreateKeepSource_C00853(uint32_t unusedA0, uint32_t position, uint64_t flag, gptr<void> params0,
                                          uint64_t params1, uint64_t b, float delay)
{
    (void)unusedA0;
    ::ga2::GuestFrame frame(0x60u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40u, w114::kRa);
    store<float>(frame.addr() + 0x48u, ::ga2::g_env.ctx->f[20]);
    store<float>(frame.addr() + 0x50u, ::ga2::g_env.ctx->f[21]);
    uint32_t list = handles242();
    if (load<uint32_t>(list + 8u) != 0u)
        return gptr<void>(0u);
    if (load<uint32_t>(list + 0x182cu) == 0u)
        return gptr<void>(0u);
    float c = delay;
    if (c < 0.0f)
    {
        const float distance = listenerDistance242(position);
        c = ::ga2::fdivS(distance, Common_GetKeyedEntryTableFloat12());
    }
    const bool two = params1 != 0u;
    const uint32_t node = Common_AllocFromFixedPool_838aa0().addr;
    if (node != 0u)
    {
        const uint32_t threshold = load<uint32_t>(handles242() + 0x10u);
        CSpaceSoundSourceControlImp_CSpaceSoundSourceControlImp(gptr<void>(node), position, b != 0u ? 1 : 0, c);
        store<uint32_t>(node + 0x50u, threshold);
        store<uint32_t>(node, kData_Vtbl_CSpaceSoundSourceControlKeepBase_t149);
        store<uint32_t>(node + 0x24u, static_cast<uint32_t>(flag));
        startPosition242(node, flag);
        copyVoice242(node + 0x60u, params0.addr);
        if (two)
            copyVoice242(node + kSecondBlock242, static_cast<uint32_t>(params1));
        store<uint32_t>(node, two ? kData_Vtbl_SourceKeep2_t237 : kData_Vtbl_SourceKeep1_t237);
    }
    appendSource242(node);
    return gptr<void>(node);
}

// orig zettai 0x00130c48, mugen-1 0x00131590, mugen-2 0x00131308, eigou-1 0x001316f0, eigou-2 0x00131590; cluster C00854
// Creates a one-shot source at `position`: only the parameter blocks whose volume exceeds word +0x10 of the handle list are
// kept (params1 may be zero), and none, or a zero word +0x182c, gives 0. One kept block makes a Shot1 (C00849), two a
// Shot2 (C00850), appended to the chain. The distance of families B and C is less the block's near distance. The kept
// pointers are at +0 / +4 of the frame. a0 is only passed to C00901. Frame 0x90 on family A (s0..s7, fp +0x10..+0x50,
// ra +0x58, f20..f24 +0x60..+0x80), 0x70 else (s0..s6 +0x10..+0x40, ra +0x48, f20..f23 +0x50..+0x68).
gptr<void> Common_CreateShotSource_C00854(uint32_t unusedA0, uint32_t position, gptr<void> params0, uint64_t params1,
                                          uint64_t b, float delay)
{
    (void)unusedA0;
    ::ga2::GuestFrame frame(kNear242c ? 0x70u : 0x90u);
    const uint32_t sp = frame.addr();
    const uint32_t registers = kNear242c ? 7u : 8u;
    for (uint32_t i = 0; i < registers; ++i)
        w114::save(frame, 0x10u + 8u * i, w114::kS0 + i);
    if constexpr (!kNear242c)
        w114::save(frame, 0x50u, 30u);
    w114::save(frame, kNear242c ? 0x48u : 0x58u, w114::kRa);
    const uint32_t floats = kNear242c ? 4u : 5u;
    for (uint32_t i = 0; i < floats; ++i)
        store<float>(sp + (kNear242c ? 0x50u : 0x60u) + 8u * i, ::ga2::g_env.ctx->f[20u + i]);

    if (load<uint32_t>(handles242() + 8u) != 0u)
        return gptr<void>(0u);
    const float distance = listenerDistance242(position);
    float c = delay;
    if (c < 0.0f)
        c = ::ga2::fdivS(distance, Common_GetKeyedEntryTableFloat12());

    uint32_t count = 0u;
    uint32_t list = handles242();
    const float d0 = near242(distance, params0.addr);
    const float x0 = level242(params0.addr, d0);
    const int64_t volume0 = masked242(x0, load<uint32_t>(list + 0x14u));
    // families B and C read the global again between the mask and the threshold
    const uint32_t list1 = kNear242c ? handles242() : list;
    if (sx242c(load<uint32_t>(list1 + 0x10u)) < volume0)
    {
        store<uint32_t>(sp, params0.addr);
        count = 1u;
    }
    if (params1 != 0u)
    {
        const uint32_t second = static_cast<uint32_t>(params1);
        const float d1 = near242(distance, second);
        const float x1 = level242(second, d1);
        const uint32_t fresh = kNear242c ? handles242() : list1;
        const int64_t volume1 = masked242(x1, load<uint32_t>(list1 + 0x14u));
        if (sx242c(load<uint32_t>(fresh + 0x10u)) < volume1)
        {
            store<uint32_t>(sp + 4u * count, second);
            ++count;
        }
    }
    if (count == 0u)
        return gptr<void>(0u);
    if (load<uint32_t>(handles242() + 0x182cu) == 0u)
        return gptr<void>(0u);
    const uint32_t node = Common_AllocFromFixedPool_838aa0().addr;
    const uint32_t first = load<uint32_t>(sp);
    if (node != 0u)
    {
        const int32_t started = b != 0u ? 1 : 0;
        if (count == 1u)
            Common_ConstructShotSource1_C00849(gptr<void>(node), position, started, gptr<void>(first), c);
        else
            Common_ConstructShotSource2_C00850(gptr<void>(node), position, started, gptr<void>(first),
                                               gptr<void>(load<uint32_t>(sp + 4u)), c);
    }
    appendSource242(node);
    return gptr<void>(node);
}
GA2_END_DISC_NS
