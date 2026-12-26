#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include "ga2/data_addr_wave_t422.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu0 = ::ga2::vu0;

namespace {

constexpr uint32_t kAngle = 0x3FA78D35u;
constexpr uint32_t kHalf = 0x3F000000u;

uint32_t cameraState()
{
    return load<uint32_t>(kData_Ptr_ChapterScene_t422);
}
uint32_t ensureCameraState()
{
    uint32_t p = cameraState();
    if (p == 0u) {
        p = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(p));
        store<uint32_t>(kData_Ptr_ChapterScene_t422, p);
    }
    return p;
}

}

// orig zettai 0x1be5f0, mugen-1 0x1c1d80, mugen-2 0x1c0090, eigou-1 0x1c9380, eigou-2 0x1c2918; cluster C02939
// Updates the demo camera's view angle, orientation, and active view object.
void C02939(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kRa);
    const float savedF20 = ::ga2::g_env.ctx->f[20];
    const float savedF21 = ::ga2::g_env.ctx->f[21];
    store<float>(sp + 0x38u, savedF20);
    store<float>(sp + 0x40u, savedF21);
    struct RestoreF20F21 {
        float f20, f21;
        ~RestoreF20F21() { ::ga2::g_env.ctx->f[20] = f20; ::ga2::g_env.ctx->f[21] = f21; }
    } restore{savedF20, savedF21};
    ::ga2::g_env.ctx->f[21] = dt;

    ::ga2::g_env.ctx->f[20] = ::ga2::floatFromBits(kAngle);
    uint32_t state = ensureCameraState();
    uint32_t angleAddress = load<uint32_t>(state + 0x10u);
    if (load<float>(angleAddress) != ::ga2::floatFromBits(kAngle)) {
        const uint32_t member = Axl_GetStateMember().addr;
        state = ensureCameraState();
        angleAddress = load<uint32_t>(state + 0x10u);
        store<uint32_t>(angleAddress, kAngle);

        state = ensureCameraState();
        angleAddress = load<uint32_t>(state + 0x10u);
        const float tangent = Libc_tanf(load<float>(angleAddress) * ::ga2::floatFromBits(kHalf));
        ::ga2::g_env.ctx->f[20] = tangent;

        state = ensureCameraState();
        angleAddress = load<uint32_t>(state + 0x10u);
        // Convert the unsigned word using the EE signed conversion, then halve it.
        const uint32_t raw = load<uint32_t>(member + 0x1Cu);
        float width;
        if ((raw & 0x80000000u) == 0) {
            width = static_cast<float>(static_cast<int32_t>(raw));
        } else {
            const float high = static_cast<float>(static_cast<int32_t>((raw >> 1) | (raw & 1u)));
            width = high + high;
        }
        const float numerator = width * ::ga2::floatFromBits(kHalf);
        store<float>(angleAddress + 0x1Cu, ::ga2::fdivS(numerator, tangent));
    }

    ::ga2::g_env.ctx->f[12] = dt;
#if GA2_FAMILY_IS(A)
    Game_PlaceFromHolderEntry_C07167(self);
#else
    Game_PlaceAndAimAtObject_C02941(self);
#endif

    const vu0::Vec at150 = vu0::lqc2(self.addr + 0x150u);
    const vu0::Vec at0 = vu0::lqc2(self.addr);
    const vu0::Vec delta = vu0::sub<vu0::XYZ>(at150, at150, at0);
    vu0::set(4, delta);
    vu0::set(5, at0);
    vu0::sqc2(sp, delta);
    const float dx = load<float>(sp);
    const float dy = load<float>(sp + 4u);
    const float dz = load<float>(sp + 8u);
    const float horizontal = vu0::sqrt((dx * dx) + (dz * dz));
    const float zero = ::ga2::floatFromBits(0u);

    if (horizontal == zero && dy == zero)
        store<uint32_t>(self.addr + 0x10u, 0u);
    else
        store<float>(self.addr + 0x10u, Libc_Atan2fWrapper_C05484(-dy, horizontal));

    if (dx == zero && dz == zero)
        store<uint32_t>(self.addr + 0x14u, 0u);
    else
        store<float>(self.addr + 0x14u, Libc_Atan2fWrapper_C05484(dx, dz));
    store<uint32_t>(self.addr + 0x18u, 0u);

    const uint32_t game = load<uint32_t>(kData_GamePtr_2cca6c);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if (Game_GetWord448(gptr<void>(game)) == 4u)
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kModeOffset = 0x4F0u;
#else
    constexpr uint32_t kModeOffset = 0x450u;
#endif
    if (load<uint32_t>(game + kModeOffset) == 4u)
#endif
        Common_ApplyViewObject_C00448(self);
}
GA2_END_DISC_NS
