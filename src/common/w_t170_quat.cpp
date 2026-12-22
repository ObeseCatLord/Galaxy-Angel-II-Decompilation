#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/fpu.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x103e88, mugen-1 0x103ee8, mugen-2 0x103f10, eigou-1 0x103ee8, eigou-2 0x103ee8; cluster C00066
// A quaternion (x, y, z, w) from a 4x4 float matrix (rows of four floats; the fourth diagonal element is part of the
// trace). The descriptive name is from the arithmetic; no symbol is known. Loads and stores are in the listing's order,
// so an output that overlaps the matrix reads what the original reads.
void Common_MatrixToQuaternion_C00066(gptr<float> out, gptr<const float> matrix)
{
    const uint32_t o = out.addr, m = matrix.addr;
    const auto el = [m](uint32_t index) { return static_cast<float>(::ga2::at<float>(m + index * 4u)); };
    const auto put = [o](uint32_t index, float v) { ::ga2::at<float>(o + index * 4u) = v; };

    const float m0 = el(0u), m5 = el(5u), m10 = el(10u);
    float trace = m0 + m5;
    const float m15 = el(15u);
    trace = trace + m10;
    trace = trace + m15;
    if (1.0f <= trace)
    {
        const float root = sqrtf(fabsf(trace)); // sqrt.s f2, f1 (FPU_SQRT_S)
        const float m9 = el(9u);
        const float twice = root + root;
        const float m6 = el(6u);
        const float w = root * 0.5f;
        put(0u, ::ga2::fdivS(m6 - m9, twice));
        const float m2 = el(2u), m8 = el(8u);
        put(1u, ::ga2::fdivS(m8 - m2, twice));
        const float m4 = el(4u), m1 = el(1u);
        put(3u, w);
        put(2u, ::ga2::fdivS(m1 - m4, twice));
        return;
    }

    // The largest diagonal element of the 3x3 part picks the first component (max.s is the reference's std::max).
    const float high = std::max(std::max(m0, m5), m10);
    uint32_t i = 0u;
    if (!(m0 == high))
    {
        for (uint32_t k = 1u; k < 3u; ++k)
        {
            if (el(5u * k) == high)
            {
                i = k;
                break;
            }
        }
    }
    const uint32_t j = (i + 1u) % 3u;
    const uint32_t k = (j + 1u) % 3u;

    float v = el(5u * i) - el(5u * j);
    v = v - el(5u * k);
    v = v + 1.0f;
    v = sqrtf(fabsf(v));
    v = v * 0.5f;
    put(i, v);
    const float scaled = v * 4.0f;
    const float ji = el(4u * j + i);
    const float ij = el(4u * i + j);
    put(j, ::ga2::fdivS(ij + ji, scaled));
    const float ki = el(4u * k + i);
    const float ik = el(4u * i + k);
    const float first = static_cast<float>(::ga2::at<float>(o + i * 4u));
    put(k, ::ga2::fdivS(ik + ki, first * 4.0f));
    const float jk = el(4u * j + k);
    const float kj = el(4u * k + j);
    const float again = static_cast<float>(::ga2::at<float>(o + i * 4u));
    put(3u, ::ga2::fdivS(jk - kj, again * 4.0f));
}

GA2_END_DISC_NS
