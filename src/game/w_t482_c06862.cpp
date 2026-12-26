#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_n6_b.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

gptr<void> game06862()
{
    return gptr<void>(load<uint32_t>(kData_GamePtr_2cca6c));
}

int32_t getMode06862()
{
    return static_cast<int32_t>(Game_GetWord448(game06862()));
}

void setSelectedFloat06862(gptr<void> self)
{
    const uint32_t object = load<uint32_t>(self.addr + 0x624u);
    const uint32_t table = load<uint32_t>(object);
    const uint32_t slot = table + 0x68u;
    const int32_t adjust = load<int16_t>(slot);
    const uint32_t target = ::ga2::call<gptr<void>(gptr<void>)>(load<uint32_t>(slot + 4u),
                                                               gptr<void>(object + static_cast<uint32_t>(adjust))).addr;
    ::ga2::store<float>(target, 1.0f);
}

void stepRamp06862()
{
    const uint32_t object = load<uint32_t>(kData_ObjPtr_2b6640);
    const uint32_t child = load<uint32_t>(object + 0xcu);
    const uint32_t ramp = load<uint32_t>(child + 4u);
    Game_StepTimedRamp_C02633(0.0f, gptr<void>(ramp), 1u);
}
}

// orig zettai 0x1742f0, mugen-2 0x175d90; cluster C06862
// Step the crest PC state, dispatch the selected float update, then run its base unit update.
void CUnitCrestPC_vfn_2(gptr<void> self, float dt)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, 16u);
        w114::save(frame, 0x08u, 17u);
        w114::save(frame, 0x10u, 31u);
        ::ga2::store<float>(frame.addr() + 0x18u, ::ga2::g_env.ctx->f[20]);
        struct RestoreF20
        {
            uint32_t address;
            ~RestoreF20() { ::ga2::g_env.ctx->f[20] = ::ga2::load<float>(address); }
        } restore{frame.addr() + 0x18u};

        ::ga2::g_env.ctx->f[20] = dt;
        const int32_t state = load<int32_t>(self.addr + 0x5ecu);
        uint32_t secondary = 0u;
        if (state < 7) {
            if (load<uint32_t>(self.addr + 0xaacu) == 0u) {
                secondary = load<uint32_t>(self.addr + 0xad0u);
            } else {
                store<uint32_t>(self.addr + 0xad0u, 0u);
                store<uint32_t>(self.addr + 0xaacu, 0u);
                secondary = load<uint32_t>(self.addr + 0xad0u);
            }
        } else {
            secondary = load<uint32_t>(self.addr + 0xad0u);
        }

        if (secondary != 0u && getMode06862() == 1)
            stepRamp06862();
        else if (getMode06862() != 5)
            setSelectedFloat06862(self);

        uint32_t active = load<uint32_t>(self.addr + 0xaacu);
        if (active != 0u) {
            const uint32_t state2 = load<uint32_t>(self.addr + 0x2f4u);
            active = state2 == 2u || state2 == 5u ? 1u : 0u;
            store<uint32_t>(self.addr + 0xaacu, active);
        }

        CUnitCrest_vfn_2(self, dt);
    }
}
#endif
GA2_END_DISC_NS
