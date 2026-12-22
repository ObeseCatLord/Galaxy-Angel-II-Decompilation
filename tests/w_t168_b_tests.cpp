// t168: art-free tests of the camera vibration loader (C01838), the quaternion slerp (C00748) and the unit view camera
// (C02708). Expected values are host models written from the listings, compared bit for bit; library callees (sinf,
// acosf, the quaternion routines, the world point routine) are used as references.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t168.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t157_support.h"
#include "w_t44_idx_env.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;
    using namespace t157test;

    namespace
    {
        struct Restore168b
        {
            R5900Context *old = ::ga2::g_env.ctx;
            ~Restore168b() { ::ga2::g_env.ctx = old; }
        };
        uint32_t bitsB(float f) { return floatBitsOf(f); }
        void putFB(uint32_t at, float f) { put32(at, bitsB(f)); }
        float getFB(uint32_t at) { return floatOf(get32(at)); }
        const float kPiB = floatOf(0x40490FDAu), kTurnB = floatOf(0x40C90FDAu), kMinusPiB = floatOf(0xC0490FDAu);

        float foldB(float radians)
        {
            float value = radians / kTurnB;
            float whole = 0.0f;
            value = std::modf(value, &whole);
            value = value * kTurnB;
            if (kPiB < value)
                value = value - kTurnB;
            else if (value <= kMinusPiB)
                value = value + kTurnB;
            return value;
        }
        float radiansB(float degrees)
        {
            float value = degrees * kPiB;
            value = value / 180.0f;
            return value;
        }
    }

    // ---------------------------------------------------------------- C01838
    int runW168VibrateDefines()
    {
        const int before = counters().failures;
        using namespace t40;
        using namespace t44idx;
        Restore168b restore;
        GEnv f;
        seedStdio();
        setupLibc();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kGroups = 5u;
#else
        constexpr uint32_t kGroups = 6u;
#endif
        const uint32_t table = kData_Table_VibrateSections_t168, names = 0x00650000u, block = 0x00a00000u,
                       kHeaders = 0x00660000u;
        seedHeap(kData_Heap_Default, block, 0x20000u);
        const char *const sectionNames[]{"S0", "S1", "S2", "S3", "S4", "S5"};
        for (uint32_t g = 0; g < kGroups; ++g)
        {
            putText(names + 8u * g, std::string(sectionNames[g]));
            put32(table + 4u * g, names + 8u * g);
        }
        // the twelve formats: the time key at +0x18, the others from +0x28, 0x10 apart
        std::vector<std::string> prefix;
        for (uint32_t j = 0; j < 13u; ++j)
        {
            if (j == 0u)
                prefix.push_back("t");
            else
                prefix.push_back(std::string(1, static_cast<char>('a' + j - 1)));
        }
        prefix.resize(13u);
        putText(table + 0x18u, prefix[0] + "%d");
        for (uint32_t j = 1; j < 13u; ++j)
            putText(table + 0x28u + 0x10u * (j - 1u), prefix[j] + "%d");

        // per group: how many elements; group 2 has no section at all
        const uint32_t counts[]{3u, 1u, 0u, 0u, 5u, 2u};
        const float samples[]{30.0f, 270.0f, -270.0f, 725.0f, 0.0f, -45.5f, 180.0f, -180.0f, 359.0f, 1.5f, -1000.0f, 90.0f};
        const auto sample = [&](uint32_t g, uint32_t n, uint32_t field) { return samples[(g * 5u + n * 3u + field) % 12u]; };
        const auto text = [](float v) {
            char out[32];
            std::snprintf(out, sizeof out, "%g", static_cast<double>(v));
            return std::string(out);
        };
        std::vector<Section> sections;
        for (uint32_t g = 0; g < kGroups; ++g)
        {
            if (g == 2u)
                continue;
            Section section{sectionNames[g], {}};
            for (uint32_t n = 0; n < counts[g]; ++n)
            {
                const std::string at = std::to_string(n);
                section.entries.push_back({prefix[0] + at, text(static_cast<float>(n) + 0.5f)});
                if (n != 1u)
                    section.entries.push_back({prefix[1] + at, std::to_string(static_cast<int>(100u * g + n))});
                for (uint32_t j = 2; j < 13u; ++j)
                    section.entries.push_back({prefix[j] + at, text(sample(g, n, j))});
            }
            // a key past a gap is never read; a time of 0 ends the list
            section.entries.push_back({prefix[0] + std::to_string(counts[g] + 1u), "7"});
            sections.push_back(section);
        }
        buildTable(sections);
        for (uint32_t g = 0; g < 6u; ++g)
            for (uint32_t w = 0; w < 4u; ++w)
                put32(kHeaders + 16u * g + 4u * w, 0u);
        // the global is a pointer to the header array: the words after it belong to others and stay as they are
        put32(kData_Ptr_VibrateDefines_t168, kHeaders);
        for (uint32_t w = 1; w < 4u; ++w)
            put32(kData_Ptr_VibrateDefines_t168 + 4u * w, 0x5a5a0000u + w);

        for (unsigned pass = 0; pass < 2u; ++pass) // the second load empties the vectors first
        {
            Game_LoadCameraVibrateDefines_C01838(gptr<CIdxRead>(kReader));
            for (uint32_t g = 0; g < 6u; ++g)
            {
                const uint32_t header = kHeaders + 16u * g;
                const uint32_t expected = g < kGroups && g != 2u ? counts[g] : 0u;
                GA2T_CHECK(get32(header + 8u) - get32(header + 4u) == expected * 0x38u);
                for (uint32_t n = 0; n < expected; ++n)
                {
                    const uint32_t at = get32(header + 4u) + 0x38u * n;
                    GA2T_CHECK(get32(at) == n);
                    GA2T_CHECK(get32(at + 4u) == bitsB(static_cast<float>(n) + 0.5f));
                    GA2T_CHECK(get32(at + 8u) == (n != 1u ? 100u * g + n : 1u));
                    // j is the format's place; its element word is 4 * j + 4
                    for (uint32_t j = 2; j < 13u; ++j)
                    {
                        const float v = sample(g, n, j);
                        float want = v;
                        if (j == 2u)
                            want = v;
                        else if (j == 5u || j == 6u || j == 10u || j == 11u)
                            want = radiansB(v);
                        else
                            want = foldB(radiansB(v));
                        GA2T_CHECK(get32(at + 4u * j + 4u) == bitsB(want));
                    }
                }
            }
            GA2T_CHECK((rd(kReader + 4) & 2) != 0); // the listing closes no section
            GA2T_CHECK(get32(kData_Ptr_VibrateDefines_t168) == kHeaders);
            for (uint32_t w = 1; w < 4u; ++w)
                GA2T_CHECK(get32(kData_Ptr_VibrateDefines_t168 + 4u * w) == 0x5a5a0000u + w);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW168VibrateDefines);

    // ---------------------------------------------------------------- C00748
    int runW168Slerp()
    {
        const int before = counters().failures;
        Restore168b restore;
        constexpr uint32_t kQ = 0x00b00000u, kP = 0x00b00040u;
        struct Case
        {
            float q[4], p[4], t;
        };
        const Case cases[]{
            {{0, 0, 0, 1}, {0, 0, 1, 0}, 0.25f},
            {{0.5f, 0.5f, 0.5f, 0.5f}, {0.5f, -0.5f, 0.5f, -0.5f}, 0.75f},
            {{0, 0.6f, 0, 0.8f}, {0.8f, 0, 0.6f, 0}, 0.0f},
            {{1, 0, 0, 0}, {0.6f, 0.8f, 0, 0}, 1.0f},
            {{2, 0, 0, 0}, {2, 0, 0, 0}, 0.5f},      // dot above 1: clamped, angle 0, nothing written
            {{0, 0, 0, 1}, {0, 0, 0, 1}, 0.5f},      // angle 0
            {{0, 0, 0, 2}, {0, 0, 0, -2}, 0.3f},     // dot below -1: angle pi
        };
        const double threshold = 0.001;
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                std::memcpy(mem(kData_Double_SlerpThreshold_t168), &threshold, 8u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    putFB(kQ + 4u * i, c.q[i]);
                    putFB(kP + 4u * i, c.p[i]);
                }
                float dot = c.q[0] * c.p[0];
                dot = dot + c.q[1] * c.p[1];
                dot = dot + c.q[2] * c.p[2];
                dot = dot + c.q[3] * c.p[3];
                if (!(dot < 1.0f))
                    dot = 1.0f;
                else if (dot < -1.0f)
                    dot = -1.0f;
                const float angle = Libc_acosf_C05483(dot);
                float want[4]{c.q[0], c.q[1], c.q[2], c.q[3]};
                if (!(static_cast<double>(std::fabs(angle)) < threshold))
                {
                    const float sine = Libc_sinf(angle);
                    const float inverse = 1.0f / sine;
                    const float first = Libc_sinf((1.0f - c.t) * angle) * inverse;
                    const float second = Libc_sinf(c.t * angle) * inverse;
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        const float scaled = c.q[i] * first;
                        want[i] = scaled + c.p[i] * second;
                    }
                }
                env.prepare();
                if (guest)
                {
                    set(env.ctx, 4u, kQ);
                    set(env.ctx, 5u, kP);
                    env.ctx.f[12] = c.t;
                    env.ctx.pc = kAddr_Common_SlerpQuat_C00748;
                    ::ga2::abi::callin<&Common_SlerpQuat_C00748, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                }
                else
                    Common_SlerpQuat_C00748(gptr<float>(kQ), gptr<float>(kP), c.t);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    GA2T_CHECK(get32(kQ + 4u * i) == bitsB(want[i]));
                    GA2T_CHECK(get32(kP + 4u * i) == bitsB(c.p[i]));
                }
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW168Slerp);

    // ---------------------------------------------------------------- C02708
    namespace
    {
        struct M168
        {
            float r[4][4];
        };
        M168 identityB() { return M168{{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}}; }
        void putMatrixB(uint32_t at, const M168 &m)
        {
            for (uint32_t r = 0; r < 4u; ++r)
                for (uint32_t i = 0; i < 4u; ++i)
                    putFB(at + 16u * r + 4u * i, m.r[r][i]);
        }
        M168 getMatrixB(uint32_t at)
        {
            M168 m;
            for (uint32_t r = 0; r < 4u; ++r)
                for (uint32_t i = 0; i < 4u; ++i)
                    m.r[r][i] = getFB(at + 16u * r + 4u * i);
            return m;
        }
        // out = a.r0 * v.x + a.r1 * v.y + a.r2 * v.z + a.r3 * v.w, in that order
        void rowB(const M168 &a, const float (&v)[4], float (&out)[4])
        {
            float result[4];
            for (uint32_t i = 0; i < 4u; ++i)
            {
                float sum = a.r[0][i] * v[0];
                sum = sum + a.r[1][i] * v[1];
                sum = sum + a.r[2][i] * v[2];
                result[i] = sum + a.r[3][i] * v[3];
            }
            std::memcpy(out, result, sizeof result);
        }
        M168 mulB(const M168 &a, const M168 &b)
        {
            M168 out;
            for (uint32_t r = 0; r < 4u; ++r)
                rowB(a, b.r[r], out.r[r]);
            return out;
        }
        M168 invertB(const M168 &m)
        {
            M168 out{};
            for (uint32_t c = 0; c < 3u; ++c)
            {
                for (uint32_t r = 0; r < 3u; ++r)
                    out.r[c][r] = m.r[r][c];
                out.r[c][3] = 0.0f;
            }
            for (uint32_t i = 0; i < 3u; ++i)
            {
                float sum = out.r[0][i] * m.r[3][0];
                sum = sum + out.r[1][i] * m.r[3][1];
                sum = sum + out.r[2][i] * m.r[3][2];
                out.r[3][i] = 0.0f - sum;
            }
            out.r[3][3] = m.r[3][3];
            return out;
        }
    }

    int runW168Camera()
    {
        const int before = counters().failures;
        Restore168b restore;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kOwner = 0x514u, kUnitMatrix = 0x710u, kRecord = 0x624u, kPoint = 0x180u, kChild = 0x974u,
                           kOffset = 0x190u, kMode = 0x5ecu;
#elif GA2_FAMILY_IS(C)
        constexpr uint32_t kOwner = 0x5c4u, kUnitMatrix = 0x870u, kRecord = 0x764u, kPoint = 0x190u, kChild = 0xb54u,
                           kOffset = 0x1a0u, kMode = 0x720u;
#else
        constexpr uint32_t kOwner = 0x524u, kUnitMatrix = 0x780u, kRecord = 0x684u, kPoint = 0x190u, kChild = 0xa54u,
                           kOffset = 0x1a0u, kMode = 0x648u;
#endif
        (void)kChild;
        constexpr uint32_t kManager = 0x00b00000u, kOwnerObject = 0x00b08000u, kUnit = 0x00b10000u, kSelf = 0x00b20000u,
                           kRec = 0x00b30000u, kTable = 0x00b30400u, kRecordData = 0x00b40000u, kCurrent = 0x00b48000u,
                           kClump = 0x00b50000u, kFrames = 0x00b50100u, kHolders = 0x00b60000u, kScratch = 0x00b70000u;
        // path: 0 direct, 1 child by kind, 2 child by state, 3 offset from the virtual slot
        struct Case
        {
            unsigned path;
            bool clump, frameFound;
            float back, yaw, pitch;
            uint32_t mode;
        };
        const Case cases[]{{0u, false, false, 2.0f, 0.5f, -0.25f, 0u}, {1u, true, true, 3.5f, 4.0f, -4.0f, 7u},
                           {2u, true, false, 1.0f, 7.0f, 0.75f, 0u},   {2u, false, false, 0.5f, 0.0f, 3.0f, 7u},
                           {3u, false, false, -4.0f, -9.5f, 1.25f, 0u}};
        const M168 unitMatrix{{{0.0f, 0.0f, -1.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, {10.0f, -20.0f, 30.0f, 1.0f}}};
        const M168 attached{{{0.6f, 0.8f, 0.0f, 0.0f}, {-0.8f, 0.6f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, {1.0f, 2.0f, -3.0f, 1.0f}}};
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                put32(kData_Ptr_GameManager_t168, kManager);
                put32(kManager + kOwner, kOwnerObject);
                put32(kOwnerObject + 0x28u, kUnit);
                putMatrixB(kUnit + kUnitMatrix, unitMatrix);
                put32(kUnit + kRecord, kRec);
                put32(kUnit + kMode, c.mode);
#if GA2_FAMILY_IS(A)
                put32(kUnit + 0x168u, c.path == 0u ? 12u : c.path == 1u ? 3u : c.path == 2u ? 0x37u : 60u);
#else
                const uint32_t direct =
#if GA2_FAMILY_IS(C)
                    0x14u;
                const uint32_t state = 0x42u;
#else
                    0xau;
                const uint32_t state = 0x38u;
#endif
                put32(kUnit + 0x16cu, c.path == 0u ? direct : c.path == 1u ? 1u : 2u);
                put32(kUnit + 0x168u, c.path == 2u ? state : 0u);
#endif
                const float back[4]{1.0f, 2.0f, 3.0f, 0.0f}, point[4]{4.0f, 5.0f, 6.0f, 1.0f},
                    initial[4]{-1.0f, -2.0f, -3.0f, 1.0f};
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    putFB(kUnit + kOffset + 4u * i, back[i]);
                    putFB(kUnit + kPoint + 4u * i, point[i]);
                    putFB(kSelf + 4u * i, initial[i]);
                    putFB(kRec + 0x40u + 4u * i, 0.5f * static_cast<float>(i + 1u));
                }
                putFB(kSelf + 0x15cu, c.back);
                putFB(kSelf + 0x160u, c.yaw);
                putFB(kSelf + 0x164u, c.pitch);
                putMatrixB(kSelf + 0xd0u, attached);
                // the watched record: vtable, the pointer C02346 follows (+0x58) and the one C01785 follows (+4)
                vtableSlot(kRec, kTable, 0xa8u, -8, stubAddress(0));
                put32(kRec + 4u, kCurrent);
                put32(kRec + 0x58u, kRecordData);
                putMatrixB(kRecordData + 0x780u, identityB());
                putMatrixB(kRecordData + 0x870u, identityB());
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    putFB(kRecordData + 0x180u + 4u * i, 1.0f + static_cast<float>(i));
                    putFB(kRecordData + 0x190u + 4u * i, 2.0f + static_cast<float>(i));
                    putFB(kFrames + 0xc0u + 0xa0u + 4u * i, 7.0f + static_cast<float>(i));
                }
                put32(kClump + 4u, kFrames);
                put32(kClump + 8u, 2u);
                put32(kFrames + 4u, 1u);
                put32(kFrames + 0xc0u + 4u, c.frameFound ? 0x13ecu : 2u);

                float eye[4];
                std::memcpy(eye, initial, sizeof eye);
                std::vector<uint64_t> results;
                if (c.path == 0u)
                {
                    Game_ComputeWorldPoint(gptr<void>(kRec), gptr<void>(kScratch));
                    for (uint32_t i = 0; i < 4u; ++i)
                        eye[i] = getFB(kScratch + 4u * i);
                }
                else if (c.path == 1u || c.path == 2u)
                {
                    results = {c.clump ? uint64_t{kClump} : 0ull};
                    if (c.clump && c.frameFound)
                        for (uint32_t i = 0; i < 3u; ++i)
                            eye[i] = 7.0f + static_cast<float>(i);
                }
                else
                {
                    float local[4]{};
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        const uint32_t holder = kHolders + 0x100u * i, values = holder + 0x40u;
                        put32(holder + 0x20u, values);
                        local[i] = 1.5f * static_cast<float>(i + 1u);
                        putFB(values + 0x18u + 4u * i, local[i]);
                        results.push_back(holder);
                    }
                    rowB(unitMatrix, local, local);
                    for (uint32_t i = 0; i < 4u; ++i)
                        eye[i] = local[i] + point[i];
                }

                float offset[4];
                for (uint32_t i = 0; i < 4u; ++i)
                    offset[i] = back[i] * -c.back;
                constexpr uint32_t kQuat = kScratch + 0x100u, kAxis = kScratch + 0x120u, kTurn = kScratch + 0x140u;
                const auto turnAbout = [&](const float (&axis)[4], float angle) {
                    for (uint32_t i = 0; i < 3u; ++i)
                        putFB(kAxis + 4u * i, axis[i]);
                    putFB(kAxis + 0xcu, 0.0f);
                    putMatrixB(kTurn, identityB());
                    Axl_AxisAngleToQuat(gptr<float>(kQuat), gptr<float>(kAxis), foldB(angle));
                    Axl_QuatToMatrix(gptr<float>(kTurn), gptr<float>(kQuat));
                    return getMatrixB(kTurn);
                };
                const M168 first = turnAbout(unitMatrix.r[1], c.yaw);
                const M168 second = turnAbout(unitMatrix.r[0], c.pitch);
                const M168 product = mulB(first, second);
                rowB(product, offset, offset);
                offset[3] = 0.0f;
                for (uint32_t i = 0; i < 4u; ++i)
                    eye[i] = offset[i] + eye[i];
                const M168 body = mulB(mulB(product, unitMatrix), attached);
                M168 inverse = invertB(body);
                if (c.mode == 7u) // the zero stores at sp + 0x40 are the inverted matrix's translation
                    for (uint32_t i = 0; i < 3u; ++i)
                        inverse.r[3][i] = 0.0f;
                M168 view = identityB();
                for (uint32_t i = 0; i < 3u; ++i)
                    view.r[3][i] = view.r[3][i] + eye[i] * -1.0f;
                view = mulB(inverse, view);
                const M168 viewInverse = invertB(view);

                env.prepare();
                stubs().reset();
                stubs().results[0] = results;
                const uint32_t sp = kStack - 0x1a0u;
                for (uint32_t at = 0x40u; at < 0x50u; at += 4u)
                    put32(sp + at, 0xaaaaaaaau);
                if (guest)
                {
                    set(env.ctx, 4u, kSelf);
                    env.ctx.pc = kAddr_CCameraViewCamera_vfn_3;
                    ::ga2::abi::callin<&CCameraViewCamera_vfn_3, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                    GA2T_CHECK(env.preserved());
                }
                else
                    CCameraViewCamera_vfn_3(gptr<void>(kSelf));
                for (uint32_t i = 0; i < 4u; ++i)
                    GA2T_CHECK(get32(kSelf + 4u * i) == bitsB(eye[i]));
                for (uint32_t r = 0; r < 4u; ++r)
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        GA2T_CHECK(get32(kSelf + 0x20u + 16u * r + 4u * i) == bitsB(view.r[r][i]));
                        GA2T_CHECK(get32(kSelf + 0x60u + 16u * r + 4u * i) == bitsB(viewInverse.r[r][i]));
                    }
                const size_t calls = c.path == 0u ? 0u : c.path == 3u ? 3u : 1u;
                GA2T_CHECK(stubs().seen.size() == calls);
                for (const Seen &s : stubs().seen)
                    GA2T_CHECK(static_cast<uint32_t>(s.a0) == kRec - 8u);
                GA2T_CHECK((get32(sp + 0x40u) == 0u) == (c.mode == 7u));
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
#if !GA2_FAMILY_IS(A)
        {
            // a set word +0x184: only C02733 runs
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                env.prepare();
                put32(kSelf + 0x184u, 1u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    putFB(kSelf + 4u * i, static_cast<float>(i));
                    putFB(kSelf + 0x10u + 4u * i, static_cast<float>(i) * 2.0f + 3.0f);
                    putFB(kSelf + 0x1b0u + 4u * i, i == 1u ? 1.0f : 0.0f);
                }
                const std::vector<uint8_t> start(mem(kSelf), mem(kSelf) + 0x200u);
                Game_BuildInverseView_C02733(gptr<void>(kSelf));
                const std::vector<uint8_t> expected(mem(kSelf), mem(kSelf) + 0x200u);
                std::memcpy(mem(kSelf), start.data(), start.size());
                env.prepare();
                stubs().reset();
                CCameraViewCamera_vfn_3(gptr<void>(kSelf));
                GA2T_CHECK(std::vector<uint8_t>(mem(kSelf), mem(kSelf) + 0x200u) == expected);
                GA2T_CHECK(stubs().seen.empty() && get(env.ctx, 29u) == kStack);
            }
        }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW168Camera);
}
GA2_END_DISC_NS
