// t197: two distorted redraws of a texture (the whole image waving, or random horizontal lines of it shifted).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    inline float bits197(uint32_t v) { return std::bit_cast<float>(v); }

    inline void saveFloat197(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[number]));
    }

    // The frame's x/y offset words, the texture size (C04715/C04716) and the size of its buffer (C04718).
    struct Sizes197
    {
        float width, height, bufferWidth, bufferHeight;
    };
    Sizes197 sizes197(uint32_t sp, uint32_t texture)
    {
        (void)Axl_GetScaledPair(0u, gptr<float>(sp), gptr<float>(sp + 0x4u));
        Sizes197 s;
        s.width = static_cast<float>(Axl_GetU16_54(gptr<void>(texture)));
        s.height = static_cast<float>(Axl_GetU16_56(gptr<void>(texture)));
        Axl_GetSizesFromWord(gptr<uint64_t>(texture), gptr<int32_t>(sp + 0x8u), gptr<int32_t>(sp + 0xcu));
        s.bufferWidth = static_cast<float>(at<uint32_t>(sp + 0x8u));
        s.bufferHeight = static_cast<float>(at<uint32_t>(sp + 0xcu));
        return s;
    }

    // Advances a phase word by `step` and wraps it.
    void advance197(uint32_t phase, float step)
    {
        const float value = at<float>(phase) + step;
        at<float>(phase) = value;
        at<float>(phase) = Axl_WrapAngle(value);
    }

    void draw197(uint32_t sp, uint32_t count)
    {
        Common_DrawVertices(0x1cu, gptr<void>(sp + 0x10u), static_cast<int32_t>(count), at<float>(sp), at<float>(sp + 0x4u));
    }

    void bind197(uint32_t texture)
    {
        (void)Axl_SetRasterTextureState_C04711(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(texture))), 0);
    }

    // One vertex: position, z 0, grey, texture coordinates.
    void vertex197(uint32_t address, float x, float y, float u, float v)
    {
        at<float>(address) = x;
        at<float>(address + 0x4u) = y;
        at<uint32_t>(address + 0x8u) = 0u;
        at<uint32_t>(address + 0xcu) = 0x80808080u;
        at<float>(address + 0x10u) = u;
        at<float>(address + 0x14u) = v;
    }
}

// orig zettai 0x0015a780, mugen-1 0x00161138, mugen-2 0x0015c220, eigou-1 0x00163180, eigou-2 0x00161bb0; cluster C01611
// Draws the texture over (x, y, w, h) as a strip of 32 bands whose rows are shifted sideways by 64 * sin(phase +
// i * 0.39269906); the phase word advances by 0.03490659 each call. Frame 0x6d0: x/y offsets +0, buffer size +8, 33
// vertex pairs +0x10; s0..s6 +0x640..+0x670, ra +0x678, f20..f29 +0x680..+0x6c8.
void Common_DrawWavyTexture_C01611(gptr<void> texture, float x, float y, float width, float height)
{
    ::ga2::GuestFrame frame(0x6d0u);
    const uint32_t sp = frame.addr();
    for (unsigned i = 0; i < 7u; ++i)
        w114::save(frame, 0x640u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x678, w114::kRa);
    for (unsigned i = 0; i < 10u; ++i)
        saveFloat197(frame, 0x680u + 8u * i, 20u + i);

    const Sizes197 size = sizes197(sp, texture.addr);
    const float uRight = ::ga2::fdivS(size.width, size.bufferWidth);
    const float vBottom = ::ga2::fdivS(size.height, size.bufferHeight);
    advance197(kData_Word_WavePhaseA_t197, bits197(0x3d0efa34u));
    const float right = x + width;
    const float bandStep = bits197(0x3ec90fdau);
    const float amplitude = 64.0f;
    const float vStep = vBottom * bits197(0x3d000000u);
    const float yStep = height * bits197(0x3d000000u);
    for (uint32_t i = 0; i < 0x21u; ++i)
    {
        const float n = static_cast<float>(static_cast<int32_t>(i));
        const float wave = Axl_Sin(at<float>(kData_Word_WavePhaseA_t197) + n * bandStep);
        const float down = n * yStep;
        const float shift = wave * amplitude;
        const float v = n * vStep;
        const float row = y + down;
        const uint32_t pair = sp + 0x10u + 0x30u * i;
        vertex197(pair, x + shift, row, 0.0f, v);
        vertex197(pair + 0x18u, right + shift, row, uRight, v);
    }
    bind197(texture.addr);
    draw197(sp, 0x42u);
}

// orig zettai 0x0015aa40, mugen-1 0x001613f8, mugen-2 0x0015c4e0, eigou-1 0x00163440, eigou-2 0x00161e70; cluster C01612
// Draws the texture over (x, y, w, h), then for each of the `count` rows in `rows` redraws a band of random half height
// (rand % 63, rounded half of one more) around that row with every line shifted sideways by rand % 65 - 32. Also
// advances the second phase word (which nothing here reads). Frame 0x5af0: x/y offsets +0, buffer size +8, vertices
// +0x10, rows +0x5a40, count +0x5a44, s0..fp +0x5a50..+0x5a90, ra +0x5a98, f20..f28 +0x5aa0..+0x5ae0.
void Common_DrawJitterLines_C01612(gptr<void> texture, gptr<int32_t> rows, int32_t count, float x, float y, float width,
                                   float height)
{
    ::ga2::GuestFrame frame(0x5af0u);
    const uint32_t sp = frame.addr();
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(frame, 0x5a50u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x5a90, 30u);
    w114::save(frame, 0x5a98, w114::kRa);
    for (unsigned i = 0; i < 9u; ++i)
        saveFloat197(frame, 0x5aa0u + 8u * i, 20u + i);
    at<uint32_t>(sp + 0x5a40u) = rows.addr;
    at<int32_t>(sp + 0x5a44u) = count;

    const Sizes197 size = sizes197(sp, texture.addr);
    const float halfU = ::ga2::fdivS(0.5f, size.bufferWidth);
    const float uScale = ::ga2::fdivS(size.width, size.bufferWidth);
    const float vScale = ::ga2::fdivS(size.height, size.bufferHeight);
    const float halfV = ::ga2::fdivS(0.5f, size.bufferHeight);
    const float right = x + width;
    const float uRight = uScale + halfU;
    advance197(kData_Word_WavePhaseB_t197, bits197(0x3d0efa34u));
    const float bottom = y + height;
    const float vBottom = vScale + halfV;
    const float zero = 0.0f;
    const float uLeft = halfU + zero;
    const float vTop = halfV + zero;
    const float line = bits197(0x3b088888u); // 1/480
    const float vLine = vScale * line;
    const float yLine = height * line;
    vertex197(sp + 0x10u, x, y, uLeft, vTop);
    vertex197(sp + 0x28u, right, y, uRight, vTop);
    vertex197(sp + 0x40u, x, bottom, uLeft, vBottom);
    vertex197(sp + 0x58u, right, bottom, uRight, vBottom);
    bind197(texture.addr);
    draw197(sp, 4u);
    if (at<int32_t>(sp + 0x5a44u) <= 0)
        return;

    int32_t index = 0;
    do
    {
        const int32_t random = static_cast<int32_t>(Common_RandomNext31());
        const uint32_t slot = (static_cast<uint32_t>(index) << 2u) + at<uint32_t>(sp + 0x5a40u);
        const int32_t center = at<int32_t>(slot);
        const int32_t more = random % 63 + 1;
        const int32_t half = static_cast<int32_t>(static_cast<uint32_t>(more) + (static_cast<uint32_t>(more) >> 31u)) >> 1;
        const int32_t last = static_cast<int32_t>(static_cast<uint32_t>(center) + static_cast<uint32_t>(half));
        int32_t current = static_cast<int32_t>(static_cast<uint32_t>(center) - static_cast<uint32_t>(half));
        uint32_t vertices = 0u;
        if (!(last < current))
        {
            uint32_t pair = sp + 0x10u;
            bool done;
            do
            {
                const int32_t shift = static_cast<int32_t>(Common_RandomNext31()) % 65;
                const int32_t end = static_cast<int32_t>(static_cast<uint32_t>(at<int32_t>(slot)) + static_cast<uint32_t>(half));
                const float n = static_cast<float>(current);
                current = static_cast<int32_t>(static_cast<uint32_t>(current) + 1u);
                done = end < current;
                const float u = halfU + zero;
                const float v = n * vLine + halfV;
                const float row = y + n * yLine;
                const float offset = static_cast<float>(shift - 0x20);
                vertex197(pair, x + offset, row, u, v);
                vertex197(pair + 0x18u, right + offset, row, uRight, v);
                vertices += 2u;
                pair += 0x30u;
            } while (!done);
        }
        draw197(sp, vertices);
        ++index;
    } while (index < at<int32_t>(sp + 0x5a44u));
}
GA2_END_DISC_NS
