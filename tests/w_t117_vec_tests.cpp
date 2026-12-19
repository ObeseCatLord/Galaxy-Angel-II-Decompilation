// t117: art-free test of C00858 (Common_HeadingOfTransformedPoint_C00858, src/common/w_t117_vec.cpp). The matrix product is written out
// with host floats in the order of the listing's VU0 sequence (vmulax, vmadday, vmaddaz, vmaddw: each product and each sum rounded
// to single); the atan2 comes from the wrapper native (own test), the scaling and the truncation are the listing's mul.s and cvt.w.s.
// Cases run as a guest entry (through the real call-in thunk) and as a C++ call.
#include "ga2gen.h"

#include <cstdio>

#include "ga2/data_addr_wave_t117.h"
#include "w_t112_support.h"

#include <bit>
#include <cmath>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t112test;

    namespace
    {
        constexpr uint32_t L117(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_C00858 == L117(0x2C, -0x5210));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_C00858 == L117(0x2D, 0x72F0));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_C00858 == L117(0x2C, -0x3710));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_C00858 == L117(0x2E, 0x5370));
#else
        static_assert(kData_Ptr_C00858 == L117(0x2E, -0x7C90));
#endif
        uint32_t bitsOf(float v) { return std::bit_cast<uint32_t>(v); }
        float floatOf(uint32_t b) { return std::bit_cast<float>(b); }

        void caseHeading(bool guest, uint32_t flags, const float (&vec)[3], const float (&m)[16], uint32_t matrixAddress)
        {
            Fixture f(0);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            constexpr uint32_t self = 0x00900400u, vectorAt = 0x00900800u, holder = 0x00901000u, manager = 0x00901400u, owner = 0x00901800u;
            for (uint32_t offset = 0; offset < 0x40u; offset += 4u)
                put32(self + offset, 0x11110000u + offset);
            put32(self + 0x14u, flags);
            put32(self + 0x10u, vectorAt);
            ::ga2::store<float>(vectorAt, vec[0]);
            ::ga2::store<float>(vectorAt + 4u, vec[1]);
            ::ga2::store<float>(vectorAt + 8u, vec[2]);
            put32(vectorAt + 12u, 0x7777u); // the w word of the source is not used (overwritten by 1.0f)
            put32(kData_Ptr_C00858, manager);
            put32(manager + 4u, owner);
            put32(owner + 0x20u, matrixAddress);
            for (unsigned i = 0; i < 16u; ++i)
                ::ga2::store<float>((matrixAddress & ~15u) + 4u * i, m[i]);
            // dirty vector registers to see which ones the original leaves changed
            for (unsigned r = 4; r <= 9; ++r)
                f.ctx.vu0_vf[r] = _mm_set1_ps(100.0f + static_cast<float>(r));
            f.ctx.vu0_acc = _mm_set1_ps(55.0f);
            set(f.ctx, 4u, self);
            uint64_t result;
            if (guest)
            {
                f.ctx.pc = kAddr_Common_HeadingOfTransformedPoint_C00858;
                ::ga2::abi::callin<&Common_HeadingOfTransformedPoint_C00858, 0u>(::ga2::g_arena, &f.ctx, &f.runtime());
                GA2T_CHECK(f.ctx.pc == static_cast<uint32_t>(kReturn));
                result = get(f.ctx, 2u);
            }
            else
            {
                f.ctx.pc = 0x00400100u;
                result = static_cast<uint64_t>(static_cast<int64_t>(Common_HeadingOfTransformedPoint_C00858(gptr<void>(self))));
            }
            GA2T_CHECK(ld64(kStack - 0x30u + 0x20u) == kReturn); // ra at +0x20 of the frame
            GA2T_CHECK(get(f.ctx, 29u) == kStack && get(f.ctx, 31u) == kReturn);
            if ((flags & 1u) == 0u)
            {
                GA2T_CHECK(result == 0u);
                GA2T_CHECK(bitsOf(f.ctx.vu0_vf[4][0]) == bitsOf(104.0f));
                return;
            }
            // the model of the VU0 sequence
            const float v[4] = {vec[0], vec[1], vec[2], 1.0f};
            float acc[4], out[4];
            for (unsigned lane = 0; lane < 4u; ++lane)
            {
                acc[lane] = m[lane] * v[0];
                acc[lane] = acc[lane] + m[4 + lane] * v[1];
                acc[lane] = acc[lane] + m[8 + lane] * v[2];
                out[lane] = acc[lane] + m[12 + lane] * v[3];
            }
            for (unsigned lane = 0; lane < 4u; ++lane)
            {
                GA2T_CHECK(get32(kStack - 0x30u + 4u * lane) == bitsOf(out[lane]));
                GA2T_CHECK(bitsOf(f.ctx.vu0_vf[9][lane]) == bitsOf(out[lane]));
                GA2T_CHECK(bitsOf(f.ctx.vu0_acc[lane]) == bitsOf(acc[lane]));
                GA2T_CHECK(bitsOf(f.ctx.vu0_vf[8][lane]) == bitsOf(v[lane]));
                for (unsigned row = 0; row < 4u; ++row)
                    GA2T_CHECK(bitsOf(f.ctx.vu0_vf[4 + row][lane]) == bitsOf(m[4 * row + lane]));
            }
            // the copied vector in the frame: x, y, z and w = 1.0f at +0x10
            GA2T_CHECK(get32(kStack - 0x30u + 0x10u) == bitsOf(vec[0]) && get32(kStack - 0x30u + 0x14u) == bitsOf(vec[1]));
            GA2T_CHECK(get32(kStack - 0x30u + 0x18u) == bitsOf(vec[2]) && get32(kStack - 0x30u + 0x1Cu) == bitsOf(1.0f));
            const float angle = Libc_Atan2fWrapper_C05484(out[0], out[2]);
            const float scaled = angle * floatOf(0x42652EE1u);
            double truncated = std::trunc(static_cast<double>(scaled));
            int64_t heading = static_cast<int64_t>(truncated);
            if (heading > 0x7fffffffll)
                heading = 0x7fffffffll;
            if (heading < -0x80000000ll)
                heading = -0x80000000ll;
            if (heading < 0)
                heading += 0x168;
            GA2T_CHECK(result == static_cast<uint64_t>(heading));
            // the object itself is only read
            for (uint32_t offset = 0; offset < 0x40u; offset += 4u)
                if (offset != 0x14u && offset != 0x10u)
                    GA2T_CHECK(get32(self + offset) == 0x11110000u + offset);
        }
    }

    int runW117Heading()
    {
        const int before = counters().failures;
        const int checksBefore = counters().checks;
        const float identity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        const float rotated[16] = {0.8f, 0.1f, -0.6f, 0.0f, 0.25f, 1.5f, 0.3f, 0.0f, 0.6f, -0.2f, 0.8f, 0.0f, 3.5f, -2.25f, 0.125f, 1.0f};
        const float skew[16] = {-1.7f, 0.3f, 0.9f, 0.01f, 0.4f, -2.2f, 1.1f, 0.02f, -0.35f, 0.65f, -1.45f, 0.03f, -10.5f, 7.75f, 5.0f, 1.0f};
        const float vectors[][3] = {{0, 0, 1}, {1, 0, 0}, {-1, 0, 0}, {0, 0, -1}, {1, 2, 3}, {-4.5f, 0.25f, 2.0f}, {3, -1, -7}, {-0.001f, 5, 0.002f},
                                    {1e-3f, 0, 1e-3f}, {-2, 1, -0.5f}, {0.5f, 0.5f, -0.5f}, {0, 0, 0}};
        for (const bool guest : {true, false})
        {
            for (const uint32_t flags : {0u, 1u, 0xfffffffeu, 0xffffffffu, 0x80000001u, 2u})
            {
                for (const auto &vec : vectors)
                {
                    caseHeading(guest, flags, vec, identity, 0x00902000u);
                    caseHeading(guest, flags, vec, rotated, 0x00902010u);
                    caseHeading(guest, flags, vec, skew, 0x00902020u);
                }
            }
            // an unaligned matrix pointer: lqc2 ignores the low four bits
            caseHeading(guest, 1u, vectors[4], rotated, 0x00902038u);
            caseHeading(guest, 1u, vectors[5], skew, 0x0090203fu);
        }
        std::printf("[t117] %s %s: %d checks\n", GA2_DISC_NAME, __func__, counters().checks - checksBefore);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW117Heading);
}
GA2_END_DISC_NS
