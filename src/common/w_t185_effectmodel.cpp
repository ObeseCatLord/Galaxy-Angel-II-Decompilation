// The animation update of an effect model (t185). Name and file from the assert strings (common/effectmodel.c,
// EffectModelAnimUpdate).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kLineShift185 = 0u;
#else
    constexpr uint32_t kLineShift185 = 9u;
#endif

    void assert185(uint32_t line, uint32_t breakOffset)
    {
        trap::assertionFailed({kData_Str_EffAnimAssertFormat_t185, kData_Str_EffAnimAssertFile_t185, line + kLineShift185,
                               kData_Str_EffAnimAssertFunction_t185, kData_Str_EffAnimAssertExpr_t185},
                              kAddr_EffectModelAnimUpdate + breakOffset);
    }

    // Channel types 0..8 name a field of the part's transform (9 is the field at +4 in the first pass only).
    constexpr uint32_t kChannelField185[9]{0x10u, 0x14u, 0x18u, 0x20u, 0x24u, 0x28u, 0x30u, 0x34u, 0x38u};

    // A chunk: 0x10 bytes of header with the payload size at +4, then the payload.
    uint32_t payloadSize185(uint32_t chunk) { return at<uint32_t>(chunk + 4u); }
}

// orig zettai 0x124e38, mugen-1 0x125008, mugen-2 0x124eb8, eigou-1 0x125008, eigou-2 0x125008; cluster C00642
// Advances the animation time of the model (self+4: +4 time, +8 node count, +0xa second-list count, +0x1c chunk data)
// by dt, wraps or clamps it at the duration (frames / 60), then walks the chunk data: per node of the list self+8 the
// transform channels (written into the node's object at +0xc), per entry of the second list the values written through
// +0x10 and into the object at +0x14. Frame 0x70: f32 outputs at +0, +4, +8; s0..s7, fp, ra from +0x20.
void EffectModelAnimUpdate(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x70u);
    for (uint32_t r = 0; r < 8u; ++r)
        w114::save(frame, 0x20u + 8u * r, 16u + r);
    w114::save(frame, 0x60u, 30u);
    w114::save(frame, 0x68u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t model = self.addr;
    if (model == 0u)
        return;
    uint32_t info = at<uint32_t>(model + 4u);
    if (at<uint32_t>(info) == 0u)
        return;
    const uint32_t nodes = at<uint32_t>(model + 8u);
    if (nodes == 0u)
        return;

    const float time = at<float>(info + 4u) + dt;
    uint32_t cursor = at<uint32_t>(info + 0x1cu);
    const uint32_t first = cursor;
    cursor += 0x10u;
    const float scaled = time * 60.0f;
    at<float>(info + 4u) = time;
    cursor += payloadSize185(first);
    const float rounded = scaled + 0.5f;
    const uint32_t second = cursor;
    const uint32_t secondSize = payloadSize185(second);
    cursor += 0x10u;
    const uint32_t durationData = cursor;
    cursor += secondSize;
    uint32_t frameNumber;
    if (2147483648.0f <= rounded)
        frameNumber = static_cast<uint32_t>(::ga2::cvtWS(rounded - 2147483648.0f)) | 0x80000000u;
    else
        frameNumber = static_cast<uint32_t>(::ga2::cvtWS(rounded));
    const uint32_t frames = at<uint16_t>(durationData);
    if (!((frameNumber & 0xffffu) < frames))
    {
        const float duration = static_cast<float>(static_cast<int32_t>(frames)) / 60.0f;
        if ((at<uint32_t>(info) & 2u) == 0u)
        {
            at<float>(info + 4u) = duration;
            at<uint32_t>(info) = 0u;
        }
        else
        {
            const float now = at<float>(info + 4u);
            if (duration <= now)
                at<float>(info + 4u) = now - duration;
        }
    }

    // the time the channels are evaluated at, read again for every call
    const auto channelTime = [&] { return at<float>(at<uint32_t>(model + 4u) + 4u); };
    const auto out = [](uint32_t address) { return gptr<float>(address); };
    const auto word = [](uint32_t address) { return gptr<void>(address); };

    uint32_t node = nodes;
    if (at<uint16_t>(info + 8u) != 0u)
    {
        int32_t index = 0;
        for (;;)
        {
            const uint32_t object = at<uint32_t>(node + 0xcu);
            const uint32_t chunk = cursor;
            const uint32_t size = payloadSize185(chunk);
            cursor += 0x10u;
            const uint32_t flags = at<uint32_t>(object);
            const uint32_t header = cursor;
            const uint32_t channels = at<uint16_t>(header + 2u);
            cursor += size;
            bool skipped = false;
            if ((flags & 1u) != 0u)
            {
                if (channels != 0u)
                {
                    uint32_t left = channels;
                    do
                    {
                        const uint32_t a = cursor;
                        cursor += 0x10u;
                        cursor += payloadSize185(a);
                        const uint32_t b = cursor;
                        cursor += 0x10u;
                        cursor += payloadSize185(b);
                        --left;
                    } while (left != 0u);
                }
                node = at<uint32_t>(node + 0x18u);
                skipped = true;
            }
            else
            {
                int32_t channel = 0;
                if (channels != 0u)
                {
                    uint32_t key = cursor + 0x10u;
                    do
                    {
                        const uint32_t keySize = at<uint32_t>(cursor + 4u);
                        const uint32_t count = at<uint16_t>(key + 2u);
                        cursor = key + keySize;
                        if (count != 0u)
                        {
                            if (at<uint16_t>(key) == 10u)
                            {
                                const uint32_t values = cursor;
                                cursor += 0x10u;
                                Common_CalcChannelQuat_C00638(out(object + 0x40u), word(key), word(cursor), channelTime());
                                cursor += payloadSize185(values);
                            }
                            else
                            {
                                const uint32_t values = cursor;
                                cursor += 0x10u;
                                _CalcChannelKey_C00637(out(sp), word(key), word(cursor), channelTime());
                                const uint32_t valueSize = payloadSize185(values);
                                const uint32_t type = at<uint16_t>(key);
                                cursor += valueSize;
                                if (type < 9u)
                                    at<uint32_t>(object + kChannelField185[type]) = at<uint32_t>(sp);
                                else if (type == 9u)
                                    at<uint32_t>(object + 4u) = at<uint32_t>(sp);
                                else if (type != 10u)
                                    assert185(0x551u, 0x320u);
                            }
                        }
                        ++channel;
                        key = cursor + 0x10u;
                    } while (channel < static_cast<int32_t>(channels));
                }
                if ((at<uint16_t>(header) & 1u) == 0u)
                {
                    Axl_EulerToQuat(out(object + 0x40u), out(object + 0x20u));
                    Axl_NormalizeVec4InPlace(out(object + 0x40u));
                }
            }
            if (!skipped)
            {
                node = at<uint32_t>(node + 0x18u);
                info = at<uint32_t>(model + 4u);
            }
            ++index;
            if (!(index < static_cast<int32_t>(at<uint16_t>(info + 8u))))
                break;
        }
    }

    node = at<uint32_t>(model + 8u);
    if (at<uint16_t>(info + 0xau) == 0u)
        return;
    int32_t index = 0;
    for (;;)
    {
        const uint32_t chunk = cursor;
        cursor += 0x10u;
        const uint32_t size = payloadSize185(chunk);
        const uint32_t header = cursor;
        cursor += size;
        const uint32_t target = at<uint32_t>(node + 0x10u);
        const uint32_t list = cursor;
        cursor += 0x10u;
        const uint32_t listSize = payloadSize185(list);
        uint32_t channels = at<uint16_t>(cursor + 2u);
        cursor += listSize;
        if (channels != 0u)
        {
            uint32_t left = channels;
            uint32_t key = cursor + 0x10u;
            do
            {
                const uint32_t keySize = at<uint32_t>(cursor + 4u);
                const uint32_t count = at<uint16_t>(key + 2u);
                cursor = key + keySize;
                if (count != 0u)
                {
                    if (at<uint16_t>(key) == 10u)
                        assert185(0x58cu, 0x428u);
                    else
                    {
                        const uint32_t values = cursor;
                        cursor += 0x10u;
                        _CalcChannelKey_C00637(out(sp + 4u), word(key), word(cursor), channelTime());
                        const uint32_t valueSize = payloadSize185(values);
                        const uint32_t type = at<uint16_t>(key);
                        cursor += valueSize;
                        if (type == 9u)
                        {
                            const uint32_t bits = at<uint32_t>(sp + 4u);
                            at<uint32_t>(target + 0xcu) = bits;
                        }
                        else
                            assert185(0x5a1u, 0x494u);
                    }
                }
                --left;
                key = cursor + 0x10u;
            } while (left != 0u);
        }

        if (at<uint16_t>(header) != 0u)
        {
            const uint32_t extra = cursor;
            cursor += 0x10u;
            const uint32_t extraSize = payloadSize185(extra);
            int32_t channel = 0;
            channels = at<uint16_t>(cursor + 2u);
            const uint32_t object = at<uint32_t>(node + 0x14u);
            cursor += extraSize;
            if (channels != 0u)
            {
                uint32_t key = cursor + 0x10u;
                do
                {
                    const uint32_t keySize = at<uint32_t>(cursor + 4u);
                    const uint32_t count = at<uint16_t>(key + 2u);
                    cursor = key + keySize;
                    if (count != 0u)
                    {
                        if (at<uint16_t>(key) == 10u)
                            assert185(0x5c9u, 0x520u);
                        else
                        {
                            const uint32_t values = cursor;
                            cursor += 0x10u;
                            _CalcChannelKey_C00637(out(sp + 8u), word(key), word(cursor), channelTime());
                            const uint32_t valueSize = payloadSize185(values);
                            const uint32_t type = at<uint16_t>(key);
                            cursor += valueSize;
                            if (type < 9u)
                                at<uint32_t>(object + kChannelField185[type]) = at<uint32_t>(sp + 8u);
                            else if (type >= 11u)
                                assert185(0x5fbu, 0x638u);
                        }
                    }
                    ++channel;
                    key = cursor + 0x10u;
                } while (channel < static_cast<int32_t>(channels));
            }
        }
        node = at<uint32_t>(node + 0x18u);
        ++index;
        if (!(index < static_cast<int32_t>(at<uint16_t>(at<uint32_t>(model + 4u) + 0xau))))
            break;
    }
}
GA2_END_DISC_NS
