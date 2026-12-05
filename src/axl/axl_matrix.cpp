// Axl matrix and quaternion helpers (N1). The quaternion is (x, y, z, w) as four floats; the matrix is the 3x3 rotation
// part written as the first three floats of each of three 16-byte rows.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

    inline float q(gptr<float> p, uint32_t i) { return p[i]; }
}

// orig zettai 0x00234038, mugen-1 0x0024da98, mugen-2 0x00235ae8, eigou-1 0x0025a798, eigou-2 0x0024eb08; cluster 4806
// Rotation matrix of a unit quaternion q = (x, y, z, w): m[row * 4 + column]. Every element reads q again (the output may
// overlap the input in the original's order of loads and stores, which is kept).
void Axl_QuatToMatrix(gptr<float> m, gptr<float> p)
{
    float t;
    t = q(p, 1) * q(p, 1) + q(p, 2) * q(p, 2);
    m[0] = 1.0f - (t + t);
    t = q(p, 0) * q(p, 1) - q(p, 3) * q(p, 2);
    m[4] = t + t;
    t = q(p, 0) * q(p, 2) + q(p, 3) * q(p, 1);
    m[8] = t + t;
    t = q(p, 0) * q(p, 1) + q(p, 3) * q(p, 2);
    m[1] = t + t;
    t = q(p, 0) * q(p, 0) + q(p, 2) * q(p, 2);
    m[5] = 1.0f - (t + t);
    t = q(p, 1) * q(p, 2) - q(p, 3) * q(p, 0);
    m[9] = t + t;
    t = q(p, 0) * q(p, 2) - q(p, 3) * q(p, 1);
    m[2] = t + t;
    t = q(p, 1) * q(p, 2) + q(p, 3) * q(p, 0);
    m[6] = t + t;
    t = q(p, 0) * q(p, 0) + q(p, 1) * q(p, 1);
    m[10] = 1.0f - (t + t);
}

// orig zettai 0x002349f8, mugen-1 0x0024e458, mugen-2 0x002364a8, eigou-1 0x0025b158, eigou-2 0x0024f4c8; cluster 4810
// Brings an angle in radians into [-pi, pi]: one reduction by whole turns (truncated) and one more turn if it is still
// outside, as the original does (an angle many turns out is not exactly reduced).
float Axl_WrapAngle(float a)
{
    const float pi = ::ga2::floatFromBits(0x40490fdau);
    const float turn = ::ga2::floatFromBits(0x40c90fdau);       // 2 pi
    const float invTurn = ::ga2::floatFromBits(0x3e22f983u);    // 1 / (2 pi)
    if (a < -pi)
    {
        a = a - static_cast<float>(::ga2::cvtWS(a * invTurn)) * turn;
        if (a < -pi)
            a = a + turn;
        return a;
    }
    if (pi < a)
    {
        a = a - static_cast<float>(::ga2::cvtWS(a * invTurn)) * turn;
        if (pi < a)
            a = a - turn;
        return a;
    }
    return a;
}

// orig zettai 0x00234ac0, mugen-1 0x0024e520, mugen-2 0x00236570, eigou-1 0x0025b220, eigou-2 0x0024f590; cluster 4811
// The identity quaternion (0, 0, 0, 1).
void Axl_QuatIdentity(gptr<float> p)
{
    p[0] = 0.0f;
    p[3] = 1.0f;
    p[1] = 0.0f;
    p[2] = 0.0f;
}
GA2_END_DISC_NS
