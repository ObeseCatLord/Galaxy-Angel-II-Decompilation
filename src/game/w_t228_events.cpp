// orig zettai 0x001d9de0, mugen-1 0x001f2480, mugen-2 0x001db888, eigou-1 0x001fc7b8, eigou-2 0x001f3060; cluster C03497
// AdvMode::CMatEffect: advances the effect's key animation and keeps the CG node of the current key.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx228e(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // releases the node and the animation: the effect is over
    uint32_t finishEffect228(uint32_t object)
    {
        const uint32_t node = load<uint32_t>(object + 0x24u);
        if (node != 0u)
        {
            Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(load<uint32_t>(object) + 0x48u)), gptr<void>(node));
            store<uint32_t>(object + 0x24u, 0u);
        }
        store<uint32_t>(object + 0x1cu, 0u);
        store<uint32_t>(object + 0x20u, 0xffffffffu);
        store<uint32_t>(object + 4u, 0u);
        return 0u;
    }
}

// The key animation at +0x1c: flags (+0, bit 0 holds the last key, bit 1 loops), the key count +8, the loop key +0xc,
// the end time +0x10; keys are 12 bytes from +0x14 (source, start, end). +4 is the effect's time, +0x20 the current key.
uint32_t AdvMode_CMatEffect_vfn_4(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t object = self.addr;
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(frame.addr() + 0x28u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    uint32_t anim = load<uint32_t>(object + 0x1cu);
    if (anim == 0u)
        return 0u;

    float time = load<float>(object + 4u) + dt;
    const float end = load<float>(anim + 0x10u);
    int32_t key = -1;
    if (end <= time)
    {
        uint32_t flags = load<uint32_t>(anim);
        if ((flags & 1u) != 0u)
        {
            key = static_cast<int32_t>(load<uint32_t>(anim + 8u)) - 1;
            time = end;
        }
        else
        {
            for (;;)
            {
                if ((flags & 2u) == 0u)
                    return finishEffect228(object);
                const uint32_t loop = load<uint32_t>(anim + 0xcu);
                const float past = time - load<float>(anim + 0x10u);
                time = load<float>(anim + loop * 12u + 0x18u) + past;
                const float limit = load<float>(anim + 0x10u);
                if (!(limit <= time))
                    break;
                if ((load<uint32_t>(anim) & 1u) != 0u)
                {
                    key = static_cast<int32_t>(load<uint32_t>(anim + 8u)) - 1;
                    time = limit;
                    break;
                }
                flags = load<uint32_t>(anim);
            }
        }
    }
    if (key < 0)
    {
        if (static_cast<int32_t>(load<uint32_t>(anim + 8u)) > 0)
        {
            if (time < load<float>(anim + 0x1cu))
                key = 0;
            else
            {
                for (int32_t i = 1; i < static_cast<int32_t>(load<uint32_t>(anim + 8u)); ++i)
                {
                    if (time < load<float>(anim + static_cast<uint32_t>(i) * 12u + 0x1cu))
                    {
                        key = i;
                        break;
                    }
                }
            }
        }
    }

    const uint32_t manager = load<uint32_t>(load<uint32_t>(object) + 0x48u);
    const int32_t current = static_cast<int32_t>(load<uint32_t>(object + 0x20u));
    if (current != key)
    {
        if (current >= 0)
        {
            Common_ReleaseCgNode_C00549(gptr<void>(manager), gptr<void>(load<uint32_t>(object + 0x24u)));
            anim = load<uint32_t>(object + 0x1cu);
        }
        if (key < 0)
            store<uint32_t>(object + 0x24u, 0u);
        else
        {
            const uint32_t source = load<uint32_t>(anim + static_cast<uint32_t>(key) * 12u + 0x14u);
            const uint32_t node = Common_NewCgNode_C00585(gptr<void>(manager), sx228e(source), 1u).addr;
            store<uint32_t>(object + 0x24u, node);
            (void)Unknown_C00595(sx228e(manager), sx228e(node));
            (void)Common_ReinsertNodesShifted(gptr<void>(manager), gptr<void>(load<uint32_t>(object + 0x24u)),
                                              static_cast<int32_t>(load<uint32_t>(object + 0x14u)));
            if (static_cast<int32_t>(load<uint32_t>(object + 8u)) < 0)
            {
                const float x = load<float>(object + 0xcu);
                const float y = load<float>(object + 0x10u);
                (void)Cg_SetFloatPair(x - 320.0f, y - 240.0f, gptr<void>(manager),
                                      gptr<void>(load<uint32_t>(object + 0x24u)));
            }
            anim = load<uint32_t>(object + 0x1cu);
        }
    }
    // with no key the word 12 bytes before the first key is read as the start time, as the program does
    const float start = load<float>(anim + static_cast<uint32_t>(key) * 12u + 0x18u);
    (void)Cg_SetTime(time - start, gptr<void>(manager), gptr<void>(load<uint32_t>(object + 0x24u)));
    if (static_cast<int32_t>(load<uint32_t>(object + 8u)) >= 0 && Game_SetCgPositionFromSlotKey_C03498(self) == 0u)
        return finishEffect228(object);
    store<float>(object + 4u, time);
    store<uint32_t>(object + 0x20u, static_cast<uint32_t>(key));
    return 1u;
}
GA2_END_DISC_NS
