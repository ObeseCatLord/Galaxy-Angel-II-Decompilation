#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
using ::ga2::gptr;
using ::ga2::load;

void setV0_495(uint64_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2], value);
}
void setRa_495(uint64_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], value);
}
}

// orig zettai 0x176938, mugen-2 0x1783d8; cluster C06870
// Route an active old-crest unit by state, including its adjusted state-5 virtual update.
void CUnitOldCrest_vfn_4(gptr<void> self, float dt)
{
    enum class Tail : uint8_t { None, Select, Boundary, Retarget, Transition };
    Tail tail = Tail::None;
    uint64_t savedRa = w114::reg(31u);
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00u, 31u);

        const uint32_t active = load<uint32_t>(object + 0x2f0u);
        setV0_495(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(active))));
        if (active == 1u) {
            const uint32_t state = load<uint32_t>(object + 0x2f4u);
            setV0_495(state < 12u ? static_cast<uint64_t>(state << 2u) : 0u);
            if (state < 12u) {
                switch (state) {
                case 0u: tail = Tail::Select; break;
                case 1u: tail = Tail::Boundary; break;
                case 2u:
                case 3u:
                case 5u: {
                    const uint32_t offset = state == 2u ? 0x40u : state == 3u ? 0x48u : 0x50u;
                    const uint32_t entry = load<uint32_t>(object + 8u) + offset;
                    const int32_t adjust = static_cast<int32_t>(load<int16_t>(entry));
                    const uint32_t function = load<uint32_t>(entry + 4u);
                    ::ga2::call<void(gptr<void>, float)>(function,
                        gptr<void>(object + static_cast<uint32_t>(adjust)), dt);
                    break;
                }
                case 4u: tail = Tail::Retarget; break;
                case 6u: tail = Tail::Transition; break;
                case 7u:
                    // Unlike the other direct calls, jal keeps this 0x10-byte frame live.
                    setRa_495(GA2_DISC_IS(ZETTAI) ? 0x176a08u : 0x1784a8u);
                    C01961(self, dt);
                    break;
                default: break;
                }
            }
        }
    }

    setRa_495(savedRa);
    switch (tail) {
    case Tail::Select: Game_SelectNearbyUnit_C06887(self, dt); break;
    case Tail::Boundary: Game_UpdateBoundarySteering_C06888(self, dt); break;
    case Tail::Retarget: Game_UnitRetarget_C06858(self, dt); break;
    case Tail::Transition: C01960(self, dt); break;
    case Tail::None: break;
    }
    setRa_495(savedRa);
}
#endif
GA2_END_DISC_NS
