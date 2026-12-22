// t187: unit target check and re-acquisition before the aim update.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t187.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;
namespace vu = ::ga2::vu0;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
    // The distance of two points (x, y, z of the quadwords), leaving vf4, vf5 and Q as the original does.
    float distance187(uint32_t a, uint32_t b)
    {
        const vu::Vec vf4 = vu::lqc2(a);
        vu::Vec vf5 = vu::lqc2(b);
        vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
        vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
        return vu::q();
    }
}

// orig zettai 0x001732f8, mugen-2 0x00174d98; cluster C06858
// When the target at +0x300 is gone or dead, the unit targets itself again. Else the units 0..79 are searched for one
// whose distance less its scaled radius is below +0x34c and whose slot of the target's flag array is set; it becomes the
// current target (+0x2fc). Then the aim is updated. Frame 0x50.
void Game_UnitRetarget_C06858(gptr<void> self, float dt)
{
    {
        ::ga2::GuestFrame frame(0x50u);
        const uint32_t target = field<uint32_t>(self, 0x300);
        if (target == 0u || at<uint32_t>(target + 0x364u) == 0u || at<int32_t>(target + 0x1d0u) <= 0)
        {
            const uint32_t again = field<uint32_t>(self, 0x1f4);
            field<uint32_t>(self, 0x2f4) = 0u;
            field<uint32_t>(self, 0x2f8) = 0u;
            field<uint32_t>(self, 0x5ec) = 0u;
            field<uint32_t>(self, 0x1fc) = 0u;
            field<uint32_t>(self, 0x300) = self.addr;
            field<uint32_t>(self, 0x2fc) = self.addr;
            if (again != 0u)
                Game_RandomizeFloatPair(self);
            return;
        }
        for (int32_t i = 0; i < 0x50; ++i)
        {
            if (Game_CheckRange168Transition(self, i) == 0)
                continue;
            const auto unit = [i]() {
                return Game_GetTableWord174(gptr<void>(at<uint32_t>(kData_Ptr_UnitList_t187)), i);
            };
            if (unit() == 0u)
                continue;
            if (at<uint32_t>(unit() + 0x364u) == 0u)
                continue;
            const uint32_t other = unit();
            const float range = Game_GetFloatByRange168(gptr<void>(field<uint32_t>(self, 0x2fc)));
            const float distance = distance187(self.addr + 0x180u, other + 0x180u);
            const float radius = at<float>(other + 0x7f0u);
            const uint32_t listed = at<uint32_t>(field<uint32_t>(self, 0x300) + static_cast<uint32_t>(i) * 4u + 0x374u);
            const float margin = distance - range * radius;
            if (listed == 0u)
                continue;
            if (unit() == field<uint32_t>(self, 0x2fc))
                continue;
            if (margin < field<float>(self, 0x34c))
            {
                field<uint32_t>(self, 0x304) = 1u;
                field<uint32_t>(self, 0x2fc) = other;
                field<uint32_t>(self, 0x2f4) = 5u;
                break;
            }
        }
    }
    Game_UnitAimUpdate_C06886(self, dt);
}
#endif
GA2_END_DISC_NS
