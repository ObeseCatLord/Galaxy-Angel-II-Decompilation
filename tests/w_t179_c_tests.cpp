// t179: CRearViewCamera::vfn_3 (C02632). The expected matrices are computed here with scalar arithmetic from the listing
// (all inputs are small dyadic numbers, so every step is exact); the fourth float of the local vector is the stale stack
// word at entry sp - 0x80 + 0xc, which several values are written to.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t170.h"
#include "ga2/data_addr_wave_t179.h"
#include "w_t36_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t36test;
    using ::ga2::gptr;

    namespace t179c
    {
        constexpr uint32_t kHolder = 0x00a00000u, kView = 0x00a10000u, kSelf = 0x00a20000u, kStack = 0x01f00000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIndexAt = 0x5fcu, kMountAt = 0x870u, kEyeAt = 0x190u, kOffsetAt = 0x1a0u, kViews = 0x178u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kIndexAt = 0x554u, kMountAt = 0x780u, kEyeAt = 0x190u, kOffsetAt = 0x1a0u, kViews = 0x178u;
#else
        constexpr uint32_t kIndexAt = 0x544u, kMountAt = 0x710u, kEyeAt = 0x180u, kOffsetAt = 0x190u, kViews = 0x174u;
#endif
        struct M
        {
            float v[4][4];
        };
        inline float getF(uint32_t a)
        {
            float f;
            std::memcpy(&f, mem(a), 4);
            return f;
        }
        inline void putF(uint32_t a, float f) { std::memcpy(mem(a), &f, 4); }
        inline void putM(uint32_t a, const M &m) { std::memcpy(mem(a), m.v, 64); }

        // rows of the result: rows[0] * from[r][0] + rows[1] * from[r][1] + ...
        inline M multiply(const M &rows, const M &from)
        {
            M out{};
            for (int r = 0; r < 4; ++r)
                for (int i = 0; i < 4; ++i)
                    out.v[r][i] = rows.v[0][i] * from.v[r][0] + rows.v[1][i] * from.v[r][1] + rows.v[2][i] * from.v[r][2] +
                                  rows.v[3][i] * from.v[r][3];
            return out;
        }
        inline M invertRigid(const M &m)
        {
            M out{};
            for (int r = 0; r < 3; ++r)
                for (int i = 0; i < 3; ++i)
                    out.v[r][i] = m.v[i][r];
            for (int i = 0; i < 3; ++i)
                out.v[3][i] = 0.0f - (m.v[i][0] * m.v[3][0] + m.v[i][1] * m.v[3][1] + m.v[i][2] * m.v[3][2]);
            out.v[3][3] = m.v[3][3];
            return out;
        }
        inline bool sameM(uint32_t a, const M &m)
        {
            for (int r = 0; r < 4; ++r)
                for (int i = 0; i < 4; ++i)
                    if (getF(a + 16u * r + 4u * i) != m.v[r][i])
                    {
                        std::fprintf(stderr, "t179 matrix at %x [%d][%d]: %g, want %g\n", a, r, i, getF(a + 16u * r + 4u * i),
                                     m.v[r][i]);
                        return false;
                    }
            return true;
        }
    }

    int runW179RearViewCamera()
    {
        using namespace t179c;
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        installArena();
        {
            R5900Context c{};
            RuntimeScope scope(c);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return counters().failures - before;
            // a mount with no translation (the inverse's x is 0, the branch at +0x224 is not taken) and two with one
            const M mounts[3] = {{{{0, 1, 0, 0}, {0, 0, 1, 0}, {1, 0, 0, 0}, {0, 0, 0, 1}}},
                                 {{{0, 1, 0, 0}, {0, 0, 1, 0}, {1, 0, 0, 0}, {3, 5, 7, 1}}},
                                 {{{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}, {13, 14, 15, 1}}}};
            const M others[2] = {{{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}},
                                 {{{0, 0, 2, 0}, {3, 0, 0, 0}, {0, 0.5f, 0, 0}, {-1, -2, -4, 1}}}};
            const float eye[4] = {100.0f, 200.0f, 300.0f, 1.0f}, offset[4] = {2.0f, -4.0f, 8.0f, 0.5f};
            int centredSeen = 0, offSeen = 0;
            for (const M &mount : mounts)
                for (const M &other : others)
                    for (const float stale : {0.0f, 3.0f, -5.0f, 1024.0f})
                    {
                        std::memset(mem(kSelf), 0, 0x200u);
                        std::memset(mem(kStack - 0x100u), 0xcc, 0x100u);
                        putF(kStack - 0x80u + 0xcu, stale);
                        put32(kData_Ptr_Scene_C02666, kHolder);
                        put32(kHolder + kIndexAt, 3u);
                        put32(kHolder + kViews + 12u, kView);
                        putM(kView + kMountAt, mount);
                        for (int i = 0; i < 4; ++i)
                        {
                            putF(kView + kEyeAt + 4u * i, eye[i]);
                            putF(kView + kOffsetAt + 4u * i, offset[i]);
                        }
                        putF(kSelf + 0x160u, 3.0f);
                        putF(kSelf + 0x164u, 10.0f);
                        putF(kSelf + 0x168u, 2.0f);
                        putF(kData_Float_RearViewOffset_t179, 0.5f);
                        putM(kSelf + 0xd0u, other);

                        // eye + offset * ((10 - 3) - 0.5) + (mount row 1, stale) * -2
                        const float local[4] = {mount.v[1][0], mount.v[1][1], mount.v[1][2], stale};
                        float position[4];
                        for (int i = 0; i < 4; ++i)
                            position[i] = eye[i] + offset[i] * 6.5f + local[i] * -2.0f;
                        const M inverse = invertRigid(multiply(mount, other));
                        M view{{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};
                        const bool centred = inverse.v[3][0] == 0.0f;
                        (centred ? centredSeen : offSeen)++;
                        if (centred)
                            for (int i = 0; i < 3; ++i)
                                view.v[3][i] = -position[i];
                        const M viewMatrix = multiply(inverse, view);

                        c = {};
                        c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                        set(c, 29u, kStack);
                        set(c, 31u, 0x00401230u);
                        set(c, 4u, kSelf);
                        c.fcr31 = centred ? 0u : 0x800000u;
                        c.pc = kAddr_CRearViewCamera_vfn_3;
                        ::ga2::g_env.ctx = &c;
                        ::ga2::abi::callin<&CRearViewCamera_vfn_3, 0u>(::ga2::g_arena, &c, &scope.runtime);
                        ::ga2::g_env.ctx = &c;
                        for (int i = 0; i < 4; ++i)
                            GA2T_CHECK(getF(kSelf + 4u * i) == position[i]);
                        GA2T_CHECK(sameM(kSelf + 0x20u, viewMatrix));
                        GA2T_CHECK(sameM(kSelf + 0x60u, invertRigid(viewMatrix)));
                        GA2T_CHECK(((c.fcr31 & 0x800000u) != 0u) == centred);
                        GA2T_CHECK(c.pc == 0x00401230u && get(c, 29u) == kStack);
                        // t9: the upper half of the eye quadword under the last mfc1 (-2.0f)
                        uint64_t upper;
                        std::memcpy(&upper, mem(kView + kEyeAt + 8u), 8);
                        GA2T_CHECK(high(c, 25u) == upper && get(c, 25u) == sx(0xc0000000u));
                    }
            GA2T_CHECK(centredSeen > 0 && offSeen > 0);
        }
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW179RearViewCamera);
}
GA2_END_DISC_NS
