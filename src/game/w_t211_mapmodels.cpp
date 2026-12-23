// Wave t211, game: the map screen's model objects: placing nine of them at the current map state's position (C02256)
// and the drifting one that fades out and reappears around it (C02302). Names descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t211.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace vu = ::ga2::vu0;

namespace
{
    uint32_t game211() { return ::ga2::load<uint32_t>(kData_Ptr_Game_t211); }
    // The game's state word: a call on zettai / mugen-2, read in line on the others.
    uint32_t mapState211()
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return Game_GetWord448(gptr<void>(game211()));
#elif GA2_DISC_IS(EIGOU_1)
        return ::ga2::load<uint32_t>(game211() + 0x4f0u);
#else
        return ::ga2::load<uint32_t>(game211() + 0x450u);
#endif
    }
    void copyWord211(uint32_t to, uint32_t from) { ::ga2::store<uint32_t>(to, ::ga2::load<uint32_t>(from)); }

    // obj +0xD4 falls by dt / 0.3 while positive, not below 0.
    void fadeOut211(uint32_t object, float dt)
    {
        const float level = ::ga2::load<float>(object + 0xd4u);
        if (!(0.0f < level))
            return;
        const float next = level - dt / 0x1.333332p-2f; // 0x3E999999
        ::ga2::store<float>(object + 0xd4u, next);
        if (next < 0.0f)
            ::ga2::store<float>(object + 0xd4u, 0.0f);
    }
}

// orig zettai 0x00188248, mugen-1 0x00195738, mugen-2 0x00189ce8, eigou-1 0x0019ade8, eigou-2 0x00196298; cluster C02256
// Copies the state's position into the nine objects at +0x60 (+0x70) and steps their motion. State 0 also turns them
// by 0.01 of the position (+0x80 = -z, +0x88 = x); any other state clears the angles.
void Game_PlaceMapModels_C02256(gptr<void> self, float dt)
{
    const uint32_t me = self.addr;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    ::ga2::store<float>(frame.addr() + 0x28u, ::ga2::g_env.ctx->f[21]);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    ::ga2::store<float>(frame.addr() + 0x20u, ::ga2::g_env.ctx->f[20]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t table = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(kData_Ptr_MapTable_t211) + 0xcu);
    const uint32_t index = mapState211();
    const uint32_t entry = table + (index << 2);
    // the second call's delay slot reads the entry before the call runs
    const uint32_t here = game211();
    const uint32_t place = ::ga2::load<uint32_t>(entry);
    const uint32_t state = Game_GetWord448(gptr<void>(here));
#else
    const uint32_t tableObject = ::ga2::load<uint32_t>(kData_Ptr_MapTable_t211);
    const uint32_t state = mapState211();
    const uint32_t place = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(tableObject + 0xcu) + (state << 2));
#endif
    for (uint32_t n = 0u; n < 9u; ++n)
    {
        const uint32_t object = ::ga2::load<uint32_t>(me + 0x60u + n * 4u);
        if (object == 0u)
            continue;
        const uint32_t position = object + 0x70u, angles = object + 0x80u;
        if (state == 0u)
        {
            const float px = ::ga2::load<float>(place);
            ::ga2::store<float>(position, px);
            const float scaled = px * 0x1.47ae14p-7f; // 0x3C23D70A
            copyWord211(position + 4u, place + 4u);
            copyWord211(position + 8u, place + 8u);
            ::ga2::store<float>(angles + 8u, scaled);
            const float pz = -::ga2::load<float>(position + 8u);
            ::ga2::store<float>(angles, pz * 0x1.47ae14p-7f);
        }
        else
        {
            copyWord211(position, place);
            copyWord211(position + 4u, place + 4u);
            copyWord211(position + 8u, place + 8u);
            ::ga2::store<uint32_t>(angles + 8u, 0u);
            ::ga2::store<uint32_t>(angles, 0u);
            ::ga2::store<uint32_t>(angles + 4u, 0u);
        }
        Common_UpdateModelMotion_C00398(gptr<void>(object), dt);
    }
}

// orig zettai 0x00189dc8, mugen-1 0x001973e0, mugen-2 0x0018b868, eigou-1 0x0019ca90, eigou-2 0x00197f40; cluster C02302
// The object at +0x60. State 0: hides it (+0xD0 = 0). Otherwise shows it: while the state's position lies on a map
// cell, fades it out when outside the view planes or farther than 400 from that position, else in; once fully faded
// out it moves to a random point at 200..400 from the screen centre, turned by the matrix at position +0x20. Then +0x90
// takes the matrix at +0x60 of the position entry, with the object's position as translation. Finally steps the motion.
void Game_StepDriftingModel_C02302(gptr<void> self, float dt)
{
    const uint32_t me = self.addr;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kPlanes = 0x510u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kPlanes = 0x470u;
#else
    constexpr uint32_t kPlanes = 0x460u;
#endif
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x58u, w114::kS1);
    w114::save(frame, 0x68u, w114::kS3);
    ::ga2::store<float>(frame.addr() + 0x88u, ::ga2::g_env.ctx->f[22]);
    w114::save(frame, 0x50u, w114::kS0);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x70u, w114::kRa);
    ::ga2::store<float>(frame.addr() + 0x80u, ::ga2::g_env.ctx->f[21]);
    ::ga2::store<float>(frame.addr() + 0x78u, ::ga2::g_env.ctx->f[20]);
    const uint32_t sp = frame.addr();
    const uint32_t slot = me + 0x60u;

    if (mapState211() == 0u)
    {
        const uint32_t hidden = ::ga2::load<uint32_t>(slot);
        ::ga2::store<uint32_t>(hidden + 0xd0u, 0u);
        Common_UpdateModelMotion_C00398(gptr<void>(hidden), dt);
        return;
    }
    ::ga2::store<uint32_t>(::ga2::load<uint32_t>(slot) + 0xd0u, 1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t table = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(kData_Ptr_MapTable_t211) + 0xcu);
    const uint32_t index = mapState211();
#else
    const uint32_t tableObject = ::ga2::load<uint32_t>(kData_Ptr_MapTable_t211);
    const uint32_t index = mapState211();
    const uint32_t table = ::ga2::load<uint32_t>(tableObject + 0xcu);
#endif
    const uint32_t place = ::ga2::load<uint32_t>(table + (index << 2));
    const float cellX = ::ga2::load<float>(place);
    const float cellZ = ::ga2::load<float>(place + 8u);
    if (Game_GetMapAttributeCell_C01702(gptr<void>(game211()), cellX, cellZ) == 0)
    {
        const uint32_t object = ::ga2::load<uint32_t>(slot);
        fadeOut211(object, dt);
        Common_UpdateModelMotion_C00398(gptr<void>(object), dt);
        return;
    }

    {
        const uint32_t position = ::ga2::load<uint32_t>(slot) + 0x70u;
        copyWord211(sp, position);
        copyWord211(sp + 4u, position + 4u);
        const float z = ::ga2::load<float>(position + 8u);
        ::ga2::store<float>(sp + 0xcu, 1.0f);
        ::ga2::store<float>(sp + 8u, z);
        const float dx = ::ga2::load<float>(position) - ::ga2::load<float>(place);
        const float dy = ::ga2::load<float>(position + 4u) - ::ga2::load<float>(place + 4u);
        const float dz = ::ga2::load<float>(position + 8u) - ::ga2::load<float>(place + 8u);
        const float distance = dx * dx + dy * dy + dz * dz;
        const int32_t inside =
            Common_TestSixPlanes(gptr<float>(game211() + kPlanes), gptr<float>(sp), 2000.0f);
        const uint32_t object = ::ga2::load<uint32_t>(slot);
        if (inside == 0 || 160000.0f < distance)
            fadeOut211(object, dt);
        else
        {
            const float level = ::ga2::load<float>(object + 0xd4u);
            if (level < 1.0f)
            {
                const float next = level + dt / 0x1.333332p-2f;
                ::ga2::store<float>(object + 0xd4u, next);
                if (1.0f < next)
                    ::ga2::store<float>(object + 0xd4u, 1.0f);
            }
        }
    }

    const uint32_t object = ::ga2::load<uint32_t>(slot);
    uint32_t oriented = object + 0x90u;
    if (::ga2::load<float>(object + 0xd4u) == 0.0f)
    {
        constexpr float kRange = 2147483520.0f; // 0x4EFFFFFF
        const auto random = [] { return static_cast<float>(static_cast<int32_t>(Common_RandomNext31())); };
        float value = random() * 640.0f / kRange - 320.0f;
        ::ga2::store<float>(sp, value);
        value = random() * 480.0f / kRange - 240.0f;
        ::ga2::store<float>(sp + 4u, value);
        copyWord211(sp + 8u, place + 0xbcu);
        ::ga2::store<float>(sp + 0xcu, 1.0f);
        vu::Vec point = vu::lqc2(sp);
        vu::Vec square = vu::mul<vu::XYZ>(point, point, point);
        square = vu::add<vu::X>(square, square, vu::bc<vu::y>(square));
        square = vu::add<vu::X>(square, square, vu::bc<vu::z>(square));
        const float length = std::sqrt(std::fabs(vu::lane<vu::x>(square)));
        const float scale = ::ga2::fdivS(random() * 200.0f / kRange + 200.0f, length);
        point = vu::lqc2(sp);
        point = vu::mul<vu::XYZ>(point, point, _mm_set1_ps(scale));
        vu::sqc2(sp, point);

        // the inverse of the rigid matrix at place + 0x20: transposed rotation, translation -R^T t
        const uint32_t matrix = sp + 0x10u;
        const uint32_t source = place + 0x20u;
        const vu::Vec row0 = vu::lqc2(source), row1 = vu::lqc2(source + 0x10u), row2 = vu::lqc2(source + 0x20u);
        vu::Vec moved = vu::lqc2(source + 0x30u);
        const vu::Vec translation = moved;
        moved = vu::sub<vu::XYZ>(moved, moved, moved);
        const vu::Vec zero = moved; // vf9
        const __m128i t0 = vu::qmfc2(row0), t1 = vu::qmfc2(row1), t2 = vu::qmfc2(row2), t3 = vu::qmfc2(moved);
        const __m128i low01 = _mm_unpacklo_epi32(t0, t1), high01 = _mm_unpackhi_epi32(t0, t1);
        const __m128i low23 = _mm_unpacklo_epi32(t2, t3), high23 = _mm_unpackhi_epi32(t2, t3);
        const vu::Vec column0 = vu::qmtc2(_mm_unpacklo_epi64(low01, low23));
        const vu::Vec column1 = vu::qmtc2(_mm_unpackhi_epi64(low01, low23));
        const vu::Vec column2 = vu::qmtc2(_mm_unpacklo_epi64(high01, high23));
        vu::Vec acc = vu::mula<vu::XYZ>(vu::acc(), column0, vu::bc<vu::x>(translation));
        acc = vu::madda<vu::XYZ>(acc, column1, vu::bc<vu::y>(translation));
        moved = vu::madd<vu::XYZ>(moved, acc, column2, vu::bc<vu::z>(translation));
        moved = vu::sub<vu::XYZ>(moved, zero, moved);
        vu::sqc2(matrix, column0);
        vu::sqc2(matrix + 0x10u, column1);
        vu::sqc2(matrix + 0x20u, column2);
        vu::sqc2(matrix + 0x30u, moved);

        const vu::Vec m0 = vu::lqc2(matrix), m1 = vu::lqc2(matrix + 0x10u);
        const vu::Vec m2 = vu::lqc2(matrix + 0x20u), m3 = vu::lqc2(matrix + 0x30u);
        const vu::Vec input = vu::lqc2(sp);
        acc = vu::mula<vu::XYZW>(acc, m0, vu::bc<vu::x>(input));
        acc = vu::madda<vu::XYZW>(acc, m1, vu::bc<vu::y>(input));
        acc = vu::madda<vu::XYZW>(acc, m2, vu::bc<vu::z>(input));
        const vu::Vec turned = vu::madd<vu::XYZW>(input, acc, m3, vu::bc<vu::w>(input));
        vu::sqc2(sp, turned);
        vu::set(4, m0);
        vu::set(5, m1);
        vu::set(6, m2);
        vu::set(7, m3);
        vu::set(8, input);
        vu::set(9, turned);
        vu::setAcc(acc);

        const uint32_t fresh = ::ga2::load<uint32_t>(slot);
        const uint32_t target = fresh + 0x70u;
        oriented = fresh + 0x90u;
        copyWord211(target, sp);
        copyWord211(target + 4u, sp + 4u);
        copyWord211(target + 8u, sp + 8u);
    }
    {
        __m128i row[4];
        for (uint32_t i = 0u; i < 4u; ++i)
            row[i] = ::ga2::load128(place + 0x60u + i * 0x10u);
        for (uint32_t i = 0u; i < 4u; ++i)
            ::ga2::store128(oriented + i * 0x10u, row[i]);
    }
    const uint32_t moved = ::ga2::load<uint32_t>(slot);
    const uint32_t position = moved + 0x70u, translation = moved + 0x90u + 0x30u;
    copyWord211(translation, position);
    copyWord211(translation + 4u, position + 4u);
    copyWord211(translation + 8u, position + 8u);
    Common_UpdateModelMotion_C00398(gptr<void>(moved), dt);
}

GA2_END_DISC_NS
