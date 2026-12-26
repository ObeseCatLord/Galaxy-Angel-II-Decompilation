#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t3.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
constexpr uint32_t kGameSlot604[5] = {
    0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kManagerOffset604[5] = {0x458u, 0x460u, 0x458u, 0x500u, 0x460u};
constexpr uint32_t kAfterGetFirst604[5] = {
    0x001a3384u, 0u, 0x001a4e24u, 0u, 0u};
constexpr uint32_t kAfterOpen604[5] = {
    0x001a3398u, 0x001b0e1cu, 0x001a4e38u, 0x001b68e4u, 0x001b19b4u};
constexpr uint32_t kAfterAppend604[5] = {
    0x001a33a8u, 0x001b0e2cu, 0x001a4e48u, 0x001b68f4u, 0x001b19c4u};
constexpr uint32_t kAfterGetRect604[5] = {
    0x001a33b0u, 0u, 0x001a4e50u, 0u, 0u};
constexpr uint32_t kAfterRect604[5] = {
    0x001a33c0u, 0x001b0e40u, 0x001a4e60u, 0x001b6908u, 0x001b19d8u};
constexpr uint32_t kAfterPosition604[5] = {
    0x001a3400u, 0x001b0e80u, 0x001a4ea0u, 0x001b6948u, 0x001b1a18u};

inline void setRa604(uint64_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], value);
}

inline uint32_t manager604(uint32_t game)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    return Game_GetWord458(gptr<void>(game));
#else
    return load<uint32_t>(game + kManagerOffset604[GA2_DISC]);
#endif
}
}

// orig zettai 0x1a3350, mugen-1 0x1b0de0, mugen-2 0x1a4df0, eigou-1 0x1b68a8, eigou-2 0x1b1978; cluster C02590
// Open and append the selected resource, measure its rectangle, store half extents, and apply the list's position.
void C02590(gptr<void> self, gptr<const char> path)
{
    constexpr unsigned d = GA2_DISC;
    const uint64_t callerRa = w114::reg(w114::kRa);
    {
        ::ga2::GuestFrame frame(0x40u);
        w114::save(frame, 0x10u, w114::kS0);
        w114::save(frame, 0x18u, w114::kS1);
        w114::save(frame, 0x20u, w114::kS2);
        w114::save(frame, 0x28u, w114::kS3);
        w114::save(frame, 0x30u, w114::kRa);

        const uint32_t list = self.addr + 0x60u;
        const uint32_t game = load<uint32_t>(kGameSlot604[d]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        setRa604(kAfterGetFirst604[d]);
        const uint32_t manager = manager604(game);
#else
        const uint32_t manager = manager604(game);
#endif
        const uint32_t extra = load<uint32_t>(self.addr + 0x84u);
        setRa604(kAfterOpen604[d]);
        const uint32_t object = C00546(gptr<void>(manager), path, extra, 0x17a2u).addr;

        setRa604(kAfterAppend604[d]);
        Game_AppendWordSelectFirst_C01631(gptr<void>(list), object);

        const uint32_t rectGame = load<uint32_t>(kGameSlot604[d]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        setRa604(kAfterGetRect604[d]);
        const uint32_t rectManager = manager604(rectGame);
#else
        const uint32_t rectManager = manager604(rectGame);
#endif
        setRa604(kAfterRect604[d]);
        (void)Cg_GetRect(gptr<void>(rectManager), gptr<void>(object), frame.ptr<float>(0u));

        const float half = ::ga2::floatFromBits(0x3f000000u);
        const float width = load<float>(frame.addr() + 8u) - load<float>(frame.addr());
        const float height = load<float>(frame.addr() + 0xcu) - load<float>(frame.addr() + 4u);
        ::ga2::store<float>(self.addr + 0x74u, width * half);
        ::ga2::store<float>(self.addr + 0x78u, height * half);

        const float x = load<float>(self.addr + 0x88u);
        const float y = load<float>(self.addr + 0x8cu);
        setRa604(kAfterPosition604[d]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_SetCgListPositionsW458(gptr<void>(list), x, y);
#else
        Game_SetCgListPositions(gptr<void>(list), x, y);
#endif
    }
    setRa604(callerRa);
}
GA2_END_DISC_NS
