// AxlAnimUpdate (t185). Name and file from the assert strings (axl_anim.c, AxlAnimUpdate).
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
    void animAssert185(uint32_t line, uint32_t breakOffset)
    {
        trap::assertionFailed({kData_Str_AxlAnimAssertFormat_t185, kData_Str_AxlAnimAssertFile_t185, line,
                               kData_Str_AxlAnimAssertFunction_t185, kData_Str_AxlAnimAssertExpr_t185},
                              kAddr_AxlAnimUpdate + breakOffset);
    }

    // Channel types 0..8 name a field of the object's transform.
    constexpr uint32_t kAnimField185[9]{0x10u, 0x14u, 0x18u, 0x20u, 0x24u, 0x28u, 0x30u, 0x34u, 0x38u};

    // A chunk: 0x10 bytes of header with the payload size at +4, then the payload.
    uint32_t chunkSize185(uint32_t chunk) { return at<uint32_t>(chunk + 4u); }
}

// orig zettai 0x23b1b8, mugen-1 0x254c38, mugen-2 0x23cc68, eigou-1 0x261938, eigou-2 0x255ca8; cluster C04885
// Advances the model's animation time (self: +0 flags, +4 time, +8 object count, +0xa material count, +0x14 objects of
// 0x50 bytes, +0x18 materials of 0x20 bytes, +0x1c chunk data) by dt, wraps or clamps it at the duration (frames / 60),
// then walks the chunk data: per object its transform channels, per material its channel (written at +0xc) and the
// channels of its sub-objects (0x80 bytes each, array at material +0x14). Frame 0x70: f32 outputs at +0, +4, +8.
void AxlAnimUpdate(gptr<void> self, float dt)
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
    const uint32_t objects = at<uint32_t>(model + 0x14u);
    if (objects == 0u)
        return;
    const uint32_t data = at<uint32_t>(model + 0x1cu);
    if (data == 0u)
        return;
    const uint32_t state = at<uint32_t>(model);
    if (state == 0u)
        return;

    const float time = at<float>(model + 4u) + dt;
    uint32_t cursor = data + 0x10u;
    cursor += chunkSize185(data);
    const float scaled = time * 60.0f;
    at<float>(model + 4u) = time;
    const uint32_t second = cursor;
    cursor += 0x10u;
    const uint32_t secondSize = chunkSize185(second);
    const uint32_t durationData = cursor;
    const float rounded = scaled + 0.5f;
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
        if ((state & 2u) == 0u)
        {
            at<float>(model + 4u) = duration;
            at<uint32_t>(model) = 0u;
        }
        else
        {
            const float now = at<float>(model + 4u);
            if (duration <= now)
                at<float>(model + 4u) = now - duration;
        }
    }

    const auto out = [](uint32_t address) { return gptr<float>(address); };
    const auto word = [](uint32_t address) { return gptr<void>(address); };
    const auto channelTime = [&] { return at<float>(model + 4u); };

    uint32_t object = objects;
    uint32_t count = at<uint16_t>(model + 8u);
    if (count != 0u)
    {
        int32_t index = 0;
        do
        {
            const uint32_t chunk = cursor;
            cursor += 0x10u;
            const uint32_t flags = at<uint32_t>(object);
            const uint32_t header = cursor;
            const uint32_t size = chunkSize185(chunk);
            const uint32_t channels = at<uint16_t>(header + 2u);
            cursor += size;
            if ((flags & 1u) != 0u)
            {
                for (uint32_t left = 0; left < channels; ++left)
                {
                    const uint32_t a = cursor;
                    cursor += 0x10u;
                    cursor += chunkSize185(a);
                    const uint32_t b = cursor;
                    cursor += 0x10u;
                    cursor += chunkSize185(b);
                }
            }
            else
            {
                if (channels != 0u)
                {
                    int32_t channel = 0;
                    uint32_t key = cursor + 0x10u;
                    do
                    {
                        const uint32_t keySize = at<uint32_t>(cursor + 4u);
                        const uint32_t keys = at<uint16_t>(key + 2u);
                        cursor = key + keySize;
                        if (keys != 0u)
                        {
                            if (at<uint16_t>(key) == 10u)
                            {
                                const uint32_t values = cursor;
                                cursor += 0x10u;
                                Axl_CalcChannelQuat_C04889(out(object + 0x40u), word(key), word(cursor), channelTime());
                                cursor += chunkSize185(values);
                            }
                            else
                            {
                                const uint32_t values = cursor;
                                cursor += 0x10u;
                                _CalcChannelKey(out(sp), word(key), word(cursor), channelTime());
                                const uint32_t valueSize = chunkSize185(values);
                                const uint32_t type = at<uint16_t>(key);
                                cursor += valueSize;
                                if (type < 9u)
                                    at<uint32_t>(object + kAnimField185[type]) = at<uint32_t>(sp);
                                else if (type == 9u)
                                    at<uint32_t>(object + 4u) = at<uint32_t>(sp);
                                else if (type != 10u)
                                    animAssert185(0x340u, 0x310u);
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
                // A skipped object keeps the count read before it.
                count = at<uint16_t>(model + 8u);
            }
            ++index;
            object += 0x50u;
        } while (index < static_cast<int32_t>(count));
    }

    const uint32_t materialCount = at<uint16_t>(model + 0xau);
    uint32_t material = at<uint32_t>(model + 0x18u);
    if (materialCount == 0u)
        return;
    int32_t index = 0;
    for (;;)
    {
        const uint32_t chunkSize = chunkSize185(cursor);
        cursor += 0x10u;
        const uint32_t header = cursor;
        cursor += chunkSize;
        const uint32_t list = cursor;
        cursor += 0x10u;
        const uint32_t listSize = chunkSize185(list);
        uint32_t channels = at<uint16_t>(cursor + 2u);
        cursor += listSize;
        if (channels != 0u)
        {
            uint32_t left = channels;
            uint32_t key = cursor + 0x10u;
            do
            {
                const uint32_t keySize = at<uint32_t>(cursor + 4u);
                const uint32_t keys = at<uint16_t>(key + 2u);
                cursor = key + keySize;
                if (keys != 0u)
                {
                    if (at<uint16_t>(key) == 10u)
                        animAssert185(0x377u, 0x3f8u);
                    else
                    {
                        const uint32_t values = cursor;
                        cursor += 0x10u;
                        _CalcChannelKey(out(sp + 4u), word(key), word(cursor), channelTime());
                        const uint32_t valueSize = chunkSize185(values);
                        const uint32_t type = at<uint16_t>(key);
                        cursor += valueSize;
                        if (type == 9u)
                        {
                            const uint32_t bits = at<uint32_t>(sp + 4u);
                            at<uint32_t>(material + 0xcu) = bits;
                        }
                        else
                            animAssert185(0x38cu, 0x45cu);
                    }
                }
                --left;
                key = cursor + 0x10u;
            } while (left != 0u);
        }

        if (at<uint16_t>(header) != 0u)
        {
            int32_t sub = 0;
            do
            {
                const uint32_t extra = cursor;
                cursor += 0x10u;
                const uint32_t extraSize = chunkSize185(extra);
                channels = at<uint16_t>(cursor + 2u);
                const uint32_t target = at<uint32_t>(material + 0x14u) + (static_cast<uint32_t>(sub) << 7u);
                cursor += extraSize;
                if (channels != 0u)
                {
                    int32_t channel = 0;
                    uint32_t key = cursor + 0x10u;
                    do
                    {
                        const uint32_t keySize = at<uint32_t>(cursor + 4u);
                        const uint32_t keys = at<uint16_t>(key + 2u);
                        cursor = key + keySize;
                        if (keys != 0u)
                        {
                            if (at<uint16_t>(key) == 10u)
                                animAssert185(0x3b4u, 0x4f8u);
                            else
                            {
                                const uint32_t values = cursor;
                                cursor += 0x10u;
                                _CalcChannelKey(out(sp + 8u), word(key), word(cursor), channelTime());
                                const uint32_t valueSize = chunkSize185(values);
                                const uint32_t type = at<uint16_t>(key);
                                cursor += valueSize;
                                if (type < 9u)
                                    at<uint32_t>(target + kAnimField185[type]) = at<uint32_t>(sp + 8u);
                                else if (type >= 11u)
                                    animAssert185(0x3e6u, 0x608u);
                            }
                        }
                        ++channel;
                        key = cursor + 0x10u;
                    } while (channel < static_cast<int32_t>(channels));
                }
                ++sub;
            } while (sub < static_cast<int32_t>(at<uint16_t>(header)));
        }
        ++index;
        const uint32_t total = at<uint16_t>(model + 0xau);
        material += 0x20u;
        if (!(index < static_cast<int32_t>(total)))
            break;
    }
}
GA2_END_DISC_NS
