// t111, game: the probe cast over the object list of a game object (C02335): the nearest object whose bounding sphere touches
// the probe segment and whose triangles the probe ray hits is found and the hit is delivered to Game_ConsumeNodeAmount_C02336.
// Two code variants: zettai and mugen-2 (vf8 is the vector at +0xd0 of the object) and mugen-1, eigou-1 and eigou-2 (vf8 is
// built on the frame from floats of the object the first indirect call returned).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t111.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu = ::ga2::vu0;
    using vu::Vec;
    using vu::XYZW;

    void saveReg(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned reg)
    {
        ::ga2::store<uint64_t>(frame.addr() + offset, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[reg])));
    }
    void saveFpr(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned reg)
    {
        float value = ::ga2::g_env.ctx->f[reg];
        uint32_t bits;
        std::memcpy(&bits, &value, 4);
        ::ga2::store<uint32_t>(frame.addr() + offset, bits);
    }

    // lqc2 vf4..vf7 from the matrix at `matrix`, lqc2 vf8 from `vector`; vmulax / vmadday / vmaddaz / vmaddw into vf9, stored to
    // `out` (the registers and ACC are written back as the listing leaves them)
    void transform(uint32_t out, uint32_t matrix, uint32_t vector)
    {
        const Vec vf4 = vu::lqc2(matrix + 0x00u);
        const Vec vf5 = vu::lqc2(matrix + 0x10u);
        const Vec vf6 = vu::lqc2(matrix + 0x20u);
        const Vec vf7 = vu::lqc2(matrix + 0x30u);
        const Vec vf8 = vu::lqc2(vector);
        Vec acc = vu::acc();
        acc = vu::mula<XYZW>(acc, vf4, vu::bc<vu::x>(vf8));
        acc = vu::madda<XYZW>(acc, vf5, vu::bc<vu::y>(vf8));
        acc = vu::madda<XYZW>(acc, vf6, vu::bc<vu::z>(vf8));
        const Vec vf9 = vu::madd<XYZW>(vu::reg(9), acc, vf7, vu::bc<vu::w>(vf8));
        vu::sqc2(out, vf9);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::set(8, vf8);
        vu::set(9, vf9);
        vu::setAcc(acc);
    }

    uint64_t signExtended(int32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(value)); }
}

// orig zettai 0x0018f3f8, mugen-1 0x0019ca08, mugen-2 0x00190e98, eigou-1 0x001a1e80, eigou-2 0x0019d590; cluster C02335
// descriptive name. Casts the probe (segment from the point at +0 to the point at +0x10, a1) over the objects whose pointers
// lie between the words +8 and +0xc of self (a0, kept as the whole 64-bit register for the C02336 call): the length of the segment is
// the limit (sqrt.s); the nearest hit distance starts at the float kData_Word_C02335_Far_t111. For each object whose count at
// +0x8c is positive, two virtual calls (slot at the vtable of the word +4 object: +0xa8 and +0x78, LH this-adjustment at +0, function at
// +4; jalr typed uint32_t(gptr<void>)) give a record (its word +0x20 leads to the radius at +0x24) and a transform matrix; the
// vector at +0xd0 of the object (the vector built from the floats +0x18, +0x1c, +0x20 of the +0x20 record with w = 1.0 on the
// frame, on mugen-1, eigou-1 and eigou-2) is transformed by the matrix (VU0 vmulax / vmadday / vmaddaz / vmaddw) and tested with
// Common_PointNearSegment_C00065 against the radius; a touching object transforms both probe points by the matrix at +0x40
// of the object, normalises the difference (vsqrt / vdiv, w = 0) and casts it with Game_FirstRayHit_C01788 (limit = the length)
// against the object + 0xa4 (+0xa0). The nearest non-negative hit wins (strictly smaller than the nearest so far). No winner: 0.
// A winner: Game_ConsumeNodeAmount_C02336(self, probe word +0x20, node, probe word +0x24) with node = the winner, or the first
// object when the probe word +0x34 is nonzero, then the distance is stored as a float in the probe (+0x50; +0x60 on the other
// variant), the winner object in +0x3c (+0x40; +0x44 on eigou-1) and 1 is returned. The frame is 0xa0 bytes (0xb0 on the other variant)
// with s0 .. s7, fp, ra, f20 and f21 saved at +0x40 (+0x50) onwards; the temporary vectors are at sp + 0 / +0x10 / +0x20 (+0x2c = 1.0f)
// / +0x30 (/ +0x40 on the other variant).
uint32_t Game_ProbeNearestHit_C02335(uint64_t self, gptr<void> probe)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFrame = 0xa0u, kSaves = 0x40u, kRayOffset = 0xa4u, kOutFloat = 0x50u, kOutObject = 0x3cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFrame = 0xb0u, kSaves = 0x50u, kRayOffset = 0xa0u, kOutFloat = 0x60u, kOutObject = 0x44u;
#else
    constexpr uint32_t kFrame = 0xb0u, kSaves = 0x50u, kRayOffset = 0xa0u, kOutFloat = 0x60u, kOutObject = 0x40u;
#endif
    ::ga2::GuestFrame frame(kFrame);
    const uint32_t sp = frame.addr();
    for (unsigned i = 0; i < 8u; ++i)
        saveReg(frame, kSaves + 8u * i, 16u + i);
    saveReg(frame, kSaves + 0x40u, 30u);
    saveReg(frame, kSaves + 0x48u, 31u);
    saveFpr(frame, kSaves + 0x50u, 20u);
    saveFpr(frame, kSaves + 0x58u, 21u);

    const uint32_t s2 = probe.addr;
    float f20 = at<float>(kData_Word_C02335_Far_t111);
    // the direction p1 - p0 on the frame (+0x20 .. +0x28, w = 1.0f at +0x2c), its length is the limit
    float f0 = field<float>(probe, 0);
    float f4 = field<float>(probe, 4);
    float f3 = field<float>(probe, 0x10);
    float f2 = field<float>(probe, 0x14);
    f3 = f3 - f0;
    f0 = field<float>(probe, 8);
    f2 = f2 - f4;
    float f1 = field<float>(probe, 0x18);
    field<uint32_t>(gptr<void>(sp), 0x2cu) = 0x3f800000u;
    f1 = f1 - f0;
    f0 = f3 * f3;
    field<float>(gptr<void>(sp), 0x20u) = f3;
    f4 = f2 * f2;
    field<float>(gptr<void>(sp), 0x24u) = f2;
    f3 = f1 * f1;
    field<float>(gptr<void>(sp), 0x28u) = f1;
    f0 = f0 + f4;
    f0 = f0 + f3;
    const float f21 = vu::sqrt(f0); // sqrt.s f21, f0 (FPU_SQRT_S)

    const uint32_t s4 = static_cast<uint32_t>(self) + 4u;
    uint32_t s1 = field<uint32_t>(gptr<void>(s4), 4u);
    uint32_t s5 = field<uint32_t>(gptr<void>(s4), 8u);
    if (s1 != s5)
    {
        const uint32_t s6 = sp + 0x30u, fp = sp + 0x10u, s3 = sp + 0x20u;
        for (;;)
        {
            const uint32_t object = field<uint32_t>(gptr<void>(s1), 0u);
            if (field<int32_t>(gptr<void>(object), 0x8cu) > 0)
            {
                // first indirect call: the record of the object
                const uint32_t a1 = object + 4u;
                const uint32_t vtable1 = field<uint32_t>(gptr<void>(a1), 0u) + 0xa8u;
                const int32_t adjust1 = field<int16_t>(gptr<void>(vtable1), 0u);
                const uint32_t function1 = field<uint32_t>(gptr<void>(vtable1), 4u);
                const uint32_t s0 = ::ga2::call<uint32_t(gptr<void>)>(function1, gptr<void>(a1 + static_cast<uint32_t>(adjust1)));
                uint32_t matrix;
                uint32_t vector;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                {
                    const uint32_t a0 = field<uint32_t>(gptr<void>(s1), 0u) + 4u;
                    const uint32_t vtable2 = field<uint32_t>(gptr<void>(a0), 0u) + 0x78u;
                    const int32_t adjust2 = field<int16_t>(gptr<void>(vtable2), 0u);
                    const uint32_t function2 = field<uint32_t>(gptr<void>(vtable2), 4u);
                    matrix = ::ga2::call<uint32_t(gptr<void>)>(function2, gptr<void>(a0 + static_cast<uint32_t>(adjust2)));
                    vector = field<uint32_t>(gptr<void>(s1), 0u) + 0xd0u;
                }
#else
                {
                    const uint32_t a0 = field<uint32_t>(gptr<void>(s1), 0u);
                    const uint32_t record = field<uint32_t>(gptr<void>(s0), 0x20u);
                    const uint32_t b0 = a0 + 4u;
                    field<float>(gptr<void>(sp), 0x40u) = field<float>(gptr<void>(record), 0x18u);
                    const uint32_t vtable2 = field<uint32_t>(gptr<void>(b0), 0u) + 0x78u;
                    field<float>(gptr<void>(sp), 0x44u) = field<float>(gptr<void>(record), 0x1cu);
                    const int32_t adjust2 = field<int16_t>(gptr<void>(vtable2), 0u);
                    const uint32_t function2 = field<uint32_t>(gptr<void>(vtable2), 4u);
                    const float z = field<float>(gptr<void>(record), 0x20u);
                    field<uint32_t>(gptr<void>(sp), 0x4cu) = 0x3f800000u;
                    field<float>(gptr<void>(sp), 0x48u) = z;
                    matrix = ::ga2::call<uint32_t(gptr<void>)>(function2, gptr<void>(b0 + static_cast<uint32_t>(adjust2)));
                    vector = sp + 0x40u;
                }
#endif
                transform(s6, matrix, vector);
                const uint32_t record = field<uint32_t>(gptr<void>(s0), 0x20u);
                const uint32_t s0b = s2 + 0x10u;
                const float radius = field<float>(gptr<void>(record), 0x24u);
                if (Common_PointNearSegment_C00065(radius, gptr<const void>(s6), gptr<const void>(s2), gptr<const void>(s0b)) != 0u)
                {
                    // both probe points through the object's matrix at +0x40
                    transform(sp, field<uint32_t>(gptr<void>(s1), 0u) + 0x40u, s2);
                    transform(fp, field<uint32_t>(gptr<void>(s1), 0u) + 0x40u, s0b);
                    f1 = field<float>(gptr<void>(sp), 0u);
                    f3 = field<float>(gptr<void>(sp), 0x10u);
                    f2 = field<float>(gptr<void>(sp), 0x14u);
                    f3 = f3 - f1;
                    f1 = field<float>(gptr<void>(sp), 8u);
                    f4 = field<float>(gptr<void>(sp), 4u);
                    f0 = field<float>(gptr<void>(sp), 0x18u);
                    f2 = f2 - f4;
                    f0 = f0 - f1;
                    field<float>(gptr<void>(sp), 0x20u) = f3;
                    field<float>(gptr<void>(sp), 0x24u) = f2;
                    field<float>(gptr<void>(sp), 0x28u) = f0;
                    // vector normalisation: vmul.xyz, vaddy.x, vaddz.x, vsqrt, vaddq.x, vdiv, vsub, vmulq.xyz
                    const Vec vf0 = vu::reg(0);
                    const Vec vf4 = vu::lqc2(s3);
                    vu::set(4, vf4);
                    Vec vf5 = vu::mul<vu::XYZ>(vu::reg(5), vf4, vf4);
                    vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<vu::y>(vf5));
                    vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<vu::z>(vf5));
                    vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
                    vf5 = vu::addq<vu::X>(vf5, vf0, vu::q());
                    vu::set(5, vf5);
                    vu::setQ(vu::div(vu::lane<vu::w>(vf0), vu::lane<vu::x>(vf5)));
                    Vec vf6 = vu::sub<XYZW>(vu::reg(6), vf0, vf0);
                    vf6 = vu::mulq<vu::XYZ>(vf6, vf4, vu::q());
                    vu::set(6, vf6);
                    vu::sqc2(s3, vf6);
                    const uint32_t ray = field<uint32_t>(gptr<void>(s1), 0u) + kRayOffset;
                    const float t = Game_FirstRayHit_C01788(f21, gptr<void>(ray), gptr<float>(sp), gptr<float>(s3));
                    if (0.0f <= t)
                    {
                        if (t < f20)
                        {
                            f20 = t;
                            s5 = s1;
                        }
                    }
                }
            }
            const uint32_t end = field<uint32_t>(gptr<void>(s4), 8u);
            s1 += 4u;
            if (s1 == end)
                break;
        }
    }
    if (s5 == field<uint32_t>(gptr<void>(s4), 8u))
        return 0u;
    const int32_t amount = field<int32_t>(probe, 0x20u);
    uint32_t node;
    if (field<uint32_t>(probe, 0x34u) == 0u)
    {
        node = field<uint32_t>(gptr<void>(s5), 0u);
    }
    else
    {
        const uint32_t first = field<uint32_t>(gptr<void>(s4), 4u);
        node = field<uint32_t>(gptr<void>(first), 0u);
    }
    Game_ConsumeNodeAmount_C02336(self, signExtended(amount), signExtended(static_cast<int32_t>(node)),
                                  signExtended(field<int32_t>(probe, 0x24u)));
    const uint32_t best = field<uint32_t>(gptr<void>(s5), 0u);
    field<float>(probe, kOutFloat) = f20;
    field<uint32_t>(probe, kOutObject) = best;
    return 1u;
}

GA2_END_DISC_NS
