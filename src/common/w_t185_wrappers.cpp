// Three small common/game wrappers (t185).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x1122e0, mugen-1 0x112348, mugen-2 0x112360, eigou-1 0x112348, eigou-2 0x112348; cluster C00287
// Drops one reference of the font texture; the last one releases the texture and its block and marks the block -1.
// Returns what the original leaves in v0: the remaining count, or -1 after the release.
int32_t Common_ReleaseFontTexture_C00287()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t count = at<uint32_t>(kData_Word_FontRefs_t173) - 1u;
    at<uint32_t>(kData_Word_FontRefs_t173) = count;
    if (count != 0u)
        return static_cast<int32_t>(count);
    (void)Axl_ReleaseTexture_C04692(gptr<void>(at<uint32_t>(kData_Word_FontTexture_t173)));
    Axl_ReleaseBlockEntries(at<int32_t>(kData_Word_FontBlock_t173));
    at<uint32_t>(kData_Word_FontBlock_t173) = 0xffffffffu;
    return -1;
}

// orig zettai 0x118d98, mugen-1 0x118ef0, mugen-2 0x118e18, eigou-1 0x118ef0, eigou-2 0x118ef0; cluster C00448
// Sets the view screen from the object, calls the virtual function of the table at +0xc8 (entry +0x18) and adds the
// object's matrix (+0x20) to list 0.
void Common_ApplyViewObject_C00448(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t object = self.addr;
    Common_SetViewScreenFromObject(self);
    const uint32_t entry = at<uint32_t>(object + 0xc8u) + 0x18u;
    const int16_t adjust = at<int16_t>(entry);
    const uint32_t function = at<uint32_t>(entry + 4u);
    ::ga2::call<void(uint32_t)>(function, object + static_cast<uint32_t>(static_cast<int32_t>(adjust)));
    AxlAddMatrix(0u, gptr<float>(object + 0x20u));
}

// orig zettai 0x1790d8, mugen-1 0x183dd0, mugen-2 0x17ab78, eigou-1 0x187cf0, eigou-2 0x1848f0; cluster C02036
// Steers toward a point: the unit vector (w = 0) from the object's position (+0xa0) to the target goes to the frame
// and to C02037 with the float arguments unchanged. vf4, vf5, vf6 and Q are left as the original leaves them.
void Game_SteerToPoint_C02036(gptr<void> self, gptr<float> target, float dt, float lowest, float highest, float rate,
                              float speedUpFrom, float brakeBelow, float turnRate)
{
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t sp = frame.addr();
    vu::Vec vf4 = vu::lqc2(target.addr);
    vu::Vec vf5 = vu::lqc2(self.addr + 0xa0u);
    vf4 = vu::sub<vu::XYZ>(vf4, vf4, vf5);
    vu::sqc2(sp, vf4);
    vf4 = vu::lqc2(sp);
    vf5 = vu::mul<vu::XYZ>(vf5, vf4, vf4);
    vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<vu::y>(vf5));
    vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<vu::z>(vf5));
    const vu::Vec vf0 = vu::reg(0);
    float q = vu::sqrt(vu::lane<vu::x>(vf5));
    vf5 = vu::addq<vu::X>(vf5, vf0, q);
    q = vu::div(vu::lane<vu::w>(vf0), vu::lane<vu::x>(vf5));
    vu::setQ(q);
    vu::Vec vf6 = vu::sub<vu::XYZW>(vu::reg(6), vf0, vf0);
    vf6 = vu::mulq<vu::XYZ>(vf6, vf4, q);
    vu::sqc2(sp, vf6);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    Game_SteerAndAdvance_C02037(self, gptr<float>(sp), dt, lowest, highest, rate, speedUpFrom, brakeBelow, turnRate);
}
GA2_END_DISC_NS
